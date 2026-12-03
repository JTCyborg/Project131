#include "std.h"

#ifndef DIVMMC_LOG
#define DIVMMC_LOG(...) ((void)0)
#endif

#include "emul.h"
#include "vars.h"
#include "divmmc.h"

#include <stdio.h>
#include <string.h>
#ifdef _MSC_VER
#include <io.h>
#else
#include <sys/types.h>
#endif

// Project131 DivMMC device rewrite.
// The device is deliberately split into three state machines:
//   1. ROMCS/MAPRAM/banked SRAM and M1 automapping;
//   2. E7 physical card selection;
//   3. EB SPI bit shifter + SD command/data protocol.
// No CPU memory pointers are patched: the existing memory callbacks query
// this device and fall through to the machine memory when it is not driving
// the bus.

namespace
{
    enum { PAGE_SIZE = 0x2000, PAGE_COUNT = 16, ROM_SIZE = 0x2000 };
    enum { SPI_IDLE, SPI_SAMPLE, SPI_SHIFT };

    struct Card
    {
        FILE* file;
        unsigned long sectors;
        bool idle, app, sdhc;
        unsigned acmd41_count;
        unsigned char command[6];
        unsigned command_bytes;
        unsigned char response[520];
        unsigned response_size, response_pos;
        unsigned char block[512];
        unsigned block_pos;
        unsigned long block_sector;
        bool write_wait, write_data, multi_read, multi_write;
        unsigned write_crc_bytes;
        unsigned long next_sector;
        bool trace_data_response;
        unsigned long trace_sector;
        unsigned trace_payload_bytes, trace_payload_mismatch;
        unsigned trace_source_hash, trace_cpu_hash;
        unsigned char cid[16], csd[16];

        Card() : file(0), sectors(0), idle(true), app(false), sdhc(false),
            acmd41_count(0), command_bytes(0), response_size(0),
            response_pos(0), block_pos(0), block_sector(0),
            write_wait(false), write_data(false), multi_read(false),
            multi_write(false), write_crc_bytes(0), next_sector(0),
            trace_data_response(false), trace_sector(0),
            trace_payload_bytes(0), trace_payload_mismatch(0),
            trace_source_hash(0), trace_cpu_hash(2166136261U)
        {
            memset(command, 0, sizeof(command));
            memset(response, 0xFF, sizeof(response));
            memset(block, 0, sizeof(block));
            memset(cid, 0, sizeof(cid));
            memset(csd, 0, sizeof(csd));
        }
    };

    static bool g_enabled = false;
    static bool g_eprom = false;
    static bool g_conmem = false;
    static bool g_mapram = false;
    static bool g_automap = false;
    static bool g_mapcond = false;
    static bool g_pending = false;
    static bool g_map_after = false;
    static bool g_unmap_after = false;
    static unsigned g_bank = 0;
    // Spectron DivMmcMemory state: lower 8K window selects EEPROM or SRAM bank 3;
    // upper 8K window selects one of 16 SRAM banks.
    static bool g_lower_bank_is_mapram = false;
    static bool g_upper_bank_writable = true;
    static bool g_shadow_rom_active = false;
    static unsigned g_transition_address = 0;
    static unsigned char g_rom[ROM_SIZE];
    static unsigned char g_ram[PAGE_COUNT * PAGE_SIZE];
    static Card g_cards[2];
    static unsigned g_card = 0;
    static bool g_cs_valid = false;
    static unsigned char g_cs_value = 3;

    // MicroDRV-compatible SPI shifter. One complete byte is transferred
    // over sixteen half-clock states; the last state latches the CPU byte.
    static unsigned char g_spi_tx = 0xFF;
    static unsigned char g_spi_rx = 0xFF;
    static unsigned char g_spi_cpu = 0xFF;
    static unsigned char g_miso = 0xFF;
    static unsigned char g_mosi = 0;
    static unsigned char g_tstate = 0;
    static unsigned g_spi_state = SPI_IDLE;
    static unsigned long long g_last_time = 0;
    static bool g_time_valid = false;
    // Temporary SPI diagnostics. These counters reset on every hardware reset.
    static unsigned char g_card_rx = 0xFF;
    static unsigned g_spi_pc = 0;
    static unsigned g_spi_byte_trace_count = 0;
    static unsigned g_spi_io_trace_count = 0;
    // Targeted CMD17 payload trace: record bytes as they are presented to the
    // SPI shifter, then compare the byte latched for the Z80 at TState 15.
    static bool g_spi_trace_byte_active = false;
    static unsigned g_spi_trace_response_pos = 0;

    static Card& card() { return g_cards[g_card]; }
    static void response_clear()
    {
        card().response_size = card().response_pos = 0;
    }
    static void response_put(unsigned char b)
    {
        Card& c = card();
        if (c.response_size < sizeof(c.response))
            c.response[c.response_size++] = b;
    }
    static unsigned short crc16(const unsigned char* p, unsigned n)
    {
        unsigned short crc = 0;
        while (n--)
        {
            crc ^= (unsigned short)(*p++) << 8;
            for (unsigned i = 0; i != 8; ++i)
                crc = (unsigned short)((crc << 1) ^ ((crc & 0x8000) ? 0x1021 : 0));
        }
        return crc;
    }
    static void response_data(const unsigned char* p, unsigned n)
    {
        response_put(0xFE);
        for (unsigned i = 0; i < n; ++i) response_put(p[i]);
        const unsigned short crc = crc16(p, n);
        response_put((unsigned char)(crc >> 8));
        response_put((unsigned char)crc);
    }
    static unsigned hash_bytes(const unsigned char* p, unsigned n)
    {
        unsigned hash = 2166136261U;
        while (n--) hash = (hash ^ *p++) * 16777619U;
        return hash;
    }
    static bool seek_sector(Card& c, unsigned long sector)
    {
        if (!c.file || sector >= c.sectors) return false;
#ifdef _MSC_VER
        return _fseeki64(c.file, (__int64)sector * 512, SEEK_SET) == 0;
#else
        return fseeko(c.file, (off_t)sector * 512, SEEK_SET) == 0;
#endif
    }
    static bool read_sector(Card& c, unsigned long sector)
    {
        return seek_sector(c, sector) &&
            fread(c.block, 1, sizeof(c.block), c.file) == sizeof(c.block);
    }
    static void make_registers(Card& c)
    {
        memset(c.cid, 0, sizeof(c.cid));
        c.cid[0] = 0x03; c.cid[1] = 'P'; c.cid[2] = '1';
        c.cid[3] = '3'; c.cid[4] = '1'; c.cid[8] = 0x10;
        c.cid[15] = 1;

        memset(c.csd, 0, sizeof(c.csd));
        c.csd[1] = 0x0E; c.csd[3] = 0x32; c.csd[4] = 0x5B;
        c.csd[12] = 0x0A; c.csd[13] = 0x40; c.csd[15] = 1;
        if (c.sdhc)
        {
            // CSD v2.0: capacity is expressed in 1024-sector units.
            const unsigned long size = c.sectors >= 1024 ? c.sectors / 1024 - 1 : 0;
            c.csd[0] = 0x40;
            c.csd[5] = 0x59;
            c.csd[10] = 0x7E;
            c.csd[7] = (unsigned char)((size >> 16) & 0x3F);
            c.csd[8] = (unsigned char)(size >> 8);
            c.csd[9] = (unsigned char)size;
        }
        else
        {
            // CSD v1.0: select a C_SIZE_MULT that represents the image
            // capacity without changing the 512-byte logical block size.
            unsigned mult = 0;
            unsigned long unit = 4;
            unsigned long size = 0;
            bool exact = false;
            for (mult = 0; mult <= 7; ++mult)
            {
                unit = 1UL << (mult + 2);
                if (c.sectors && (c.sectors % unit) == 0 &&
                    (c.sectors / unit) <= 4096)
                {
                    size = c.sectors / unit - 1;
                    exact = true;
                    break;
                }
            }
            if (!exact)
            {
                mult = 7; unit = 512;
                size = c.sectors / unit;
                if (size) --size;
                if (size > 4095) size = 4095;
            }
            c.csd[0] = 0x00;
            c.csd[5] = 0x09; // READ_BL_LEN = 512 bytes
            c.csd[6] = (unsigned char)((size >> 10) & 0x03);
            c.csd[7] = (unsigned char)(size >> 2);
            c.csd[8] = (unsigned char)((size & 0x03) << 6);
            c.csd[9] = (unsigned char)((mult >> 1) & 0x03);
            c.csd[10] = (unsigned char)((mult & 1) << 7);
        }
    }
    static void execute_command()
    {
        Card& c = card();
        const unsigned cmd = c.command[0] & 0x3F;
        const unsigned long arg = ((unsigned long)c.command[1] << 24) |
            ((unsigned long)c.command[2] << 16) |
            ((unsigned long)c.command[3] << 8) | c.command[4];
        response_clear();
        c.trace_data_response = false;
        bool read_ok = true;
        unsigned long read_sector_number = 0;
        switch (cmd)
        {
        case 0: // CMD0
            c.idle = true; c.app = false; c.acmd41_count = 0;
            c.multi_read = c.multi_write = c.write_wait = c.write_data = false;
            response_put(0x01);
            break;
        case 8: // CMD8 / R7
            response_put(0xFF); response_put(c.idle ? 0x01 : 0x00);
            response_put((unsigned char)(arg >> 24));
            response_put((unsigned char)(arg >> 16));
            response_put((unsigned char)(arg >> 8));
            response_put((unsigned char)arg);
            break;
        case 55: // CMD55
            c.app = true; response_put(c.idle ? 0x01 : 0x00);
            break;
        case 41: // ACMD41
            if (c.app && ++c.acmd41_count >= 2) c.idle = false;
            c.app = false; response_put(c.idle ? 0x01 : 0x00);
            break;
        case 58: // CMD58 / OCR
            response_put(0xFF); response_put(c.idle ? 1 : 0);
            response_put(c.idle ? 0x00 : (c.sdhc ? 0xC0 : 0x80));
            response_put(0xFF); response_put(0x80); response_put(0x00);
            break;
        case 16: // CMD16
            // SDHC cards have a fixed 512-byte block length.
            response_put((c.sdhc || arg == 512) ? 0 : 4);
            break;
        case 23: // CMD23 / SET_BLOCK_COUNT (ACMD23 pre-erase is accepted too)
        case 59: // CMD59 / CRC_ON_OFF
            response_put(c.idle ? 1 : 0);
            break;
        case 9: // CMD9 / CSD
        case 10: // CMD10 / CID
            if (c.idle || !c.file) { response_put(c.idle ? 1 : 4); break; }
            response_put(0xFF); response_put(0);
            response_data(cmd == 9 ? c.csd : c.cid, 16);
            break;
        case 13: // CMD13 / R2
            response_put(c.idle ? 1 : 0); response_put(0);
            break;
        case 12: // CMD12
            c.multi_read = false; response_put(0xFF); response_put(0);
            break;
        case 17: // CMD17
        case 18: // CMD18
        {
            const unsigned long sector = c.sdhc ? arg : arg / 512;
            read_sector_number = sector;
            if (c.idle || (!c.sdhc && (arg & 511)) ||
                !read_sector(c, sector))
            { read_ok = false; response_put(c.idle ? 1 : 4); break; }
            response_put(0xFF); response_put(0);
            response_data(c.block, 512);
            if (cmd == 17)
            {
                c.trace_data_response = true;
                c.trace_sector = sector;
                c.trace_payload_bytes = 0;
                c.trace_payload_mismatch = 0;
                c.trace_source_hash = hash_bytes(c.block, 512);
                c.trace_cpu_hash = 2166136261U;
            }
            if (cmd == 18) { c.multi_read = true; c.next_sector = sector + 1; }
            break;
        }
        case 24: // CMD24
        case 25: // CMD25
        {
            const unsigned long sector = c.sdhc ? arg : arg / 512;
            if (c.idle || !c.file || (!c.sdhc && (arg & 511)) ||
                sector >= c.sectors)
            { response_put(c.idle ? 1 : 4); break; }
            response_put(0);
            c.block_sector = sector;
            c.multi_write = cmd == 25;
            c.write_wait = true; c.write_data = false; c.block_pos = 0; c.write_crc_bytes = 0;
            break;
        }
        default:
            response_put((unsigned char)((c.idle ? 1 : 0) | 4));
            break;
        }
        if (cmd == 17 || cmd == 18)
            DIVMMC_LOG("[DIVMMC] SD-READ CMD%u CARD=%u SECTOR=%lu RESULT=%s IDLE=%d\n",
                cmd, g_card, read_sector_number, read_ok ? "OK" : "FAIL", c.idle ? 1 : 0);
        else
            DIVMMC_LOG("[DIVMMC] SD-CMD CMD%u CARD=%u ARG=%08lX IDLE=%d RSP=%u\n",
                cmd, g_card, arg, c.idle ? 1 : 0, c.response_size);
    }
    static void card_write_byte(unsigned char b)
    {
        Card& c = card();
        if (!g_cs_valid || !c.file) return;
        if (c.write_data)
        {
            if (c.block_pos < 512) c.block[c.block_pos++] = b;
            else if (++c.write_crc_bytes >= 2)
            {
                if (seek_sector(c, c.block_sector))
                {
                    fwrite(c.block, 1, 512, c.file);
                    fflush(c.file);
                }
                response_clear(); response_put(0x05);
                c.write_data = false; c.block_pos = 0;
                if (c.multi_write) { ++c.block_sector; c.write_wait = c.block_sector < c.sectors; }
                else c.write_wait = false;
            }
            return;
        }
        if (c.write_wait)
        {
            if (c.multi_write && b == 0xFD) { c.write_wait = false; c.multi_write = false; return; }
            if (b == 0xFE || (c.multi_write && b == 0xFC))
            { c.write_wait = false; c.write_data = true; c.block_pos = 0; c.acmd41_count = 0; }
            return;
        }
        if (!c.command_bytes)
        {
            if ((b & 0xC0) == 0x40) c.command[c.command_bytes++] = b;
            return;
        }
        c.command[c.command_bytes++] = b;
        if (c.command_bytes == 6) { c.command_bytes = 0; execute_command(); }
    }
    static unsigned char card_read_byte()
    {
        Card& c = card();
        g_spi_trace_byte_active = false;
        if (!g_cs_valid) return 0xFF;
        if (c.response_pos >= c.response_size)
        {
            response_clear();
            if (c.multi_read)
            {
                if (c.next_sector < c.sectors && read_sector(c, c.next_sector++))
                    response_data(c.block, 512);
                else c.multi_read = false;
            }
        }
        if (c.response_pos >= c.response_size) return 0xFF;

        const unsigned pos = c.response_pos;
        const unsigned char value = c.response[c.response_pos++];
        if (c.trace_data_response)
        {
            g_spi_trace_byte_active = true;
            g_spi_trace_response_pos = pos;
        }
        return value;
    }

    static void spi_edge(bool active, bool write, unsigned char data)
    {
        switch (g_spi_state)
        {
        case SPI_IDLE:
            if (active) g_spi_state = SPI_SAMPLE;
            break;
        case SPI_SAMPLE:
            if (write) g_spi_tx = data;
            g_spi_state = SPI_SHIFT;
            break;
        case SPI_SHIFT:
        {
            const unsigned old = g_tstate;
            g_tstate = (unsigned char)((g_tstate + 1) & 15);
            if (old == 0) { g_card_rx = card_read_byte(); g_miso = g_card_rx; g_mosi = 0; }
            if (old < 15)
            {
                if (old & 1)
                {
                    g_spi_rx = (unsigned char)((g_spi_rx << 1) |
                        ((g_cs_valid ? (g_miso >> 7) : 1) & 1));
                    g_miso = (unsigned char)((g_miso << 1) | 1);
                    g_spi_tx = (unsigned char)((g_spi_tx << 1) | 1);
                }
                else g_mosi = (unsigned char)((g_mosi << 1) | ((g_spi_tx >> 7) & 1));
            }
            else
            {
                g_spi_cpu = (unsigned char)((g_spi_rx << 1) |
                    ((g_cs_valid ? (g_miso >> 7) : 1) & 1));

                if (g_spi_trace_byte_active)
                {
                    Card& trace_card = card();
                    const unsigned pos = g_spi_trace_response_pos;
                    if (pos == 2)
                    {
                        DIVMMC_LOG("[DIVMMC] SPI-DATA TOKEN SECTOR=%lu SD=%02X CPU=%02X MATCH=%d\n",
                            trace_card.trace_sector, g_card_rx, g_spi_cpu,
                            g_card_rx == g_spi_cpu ? 1 : 0);
                    }
                    else if (pos >= 3 && pos < 515)
                    {
                        const unsigned index = pos - 3;
                        ++trace_card.trace_payload_bytes;
                        trace_card.trace_cpu_hash =
                            (trace_card.trace_cpu_hash ^ g_spi_cpu) * 16777619U;
                        if (g_card_rx != g_spi_cpu)
                            ++trace_card.trace_payload_mismatch;
                        if (index < 8 || index >= 504 || g_card_rx != g_spi_cpu)
                        {
                            DIVMMC_LOG("[DIVMMC] SPI-DATA BYTE SECTOR=%lu INDEX=%u SD=%02X CPU=%02X MATCH=%d\n",
                                trace_card.trace_sector, index, g_card_rx, g_spi_cpu,
                                g_card_rx == g_spi_cpu ? 1 : 0);
                        }
                    }
                    else if (pos >= 515)
                    {
                        DIVMMC_LOG("[DIVMMC] SPI-DATA CRC SECTOR=%lu INDEX=%u BYTE=%02X\n",
                            trace_card.trace_sector, pos - 515, g_spi_cpu);
                        if (pos == 516)
                        {
                            DIVMMC_LOG("[DIVMMC] SPI-DATA END SECTOR=%lu BYTES=%u MISMATCH=%u SOURCE_HASH=%08X CPU_HASH=%08X\n",
                                trace_card.trace_sector, trace_card.trace_payload_bytes,
                                trace_card.trace_payload_mismatch,
                                trace_card.trace_source_hash, trace_card.trace_cpu_hash);
                            trace_card.trace_data_response = false;
                        }
                    }
                    g_spi_trace_byte_active = false;
                }

                card_write_byte(g_mosi);
                if (g_spi_byte_trace_count < 8192)
                {
                    ++g_spi_byte_trace_count;
                    DIVMMC_LOG("[DIVMMC] SPI-BYTE n=%u PC=%04X CS=%02X SELECTED=%u MOSI=%02X CARD-RX=%02X CPU=%02X T=%llu\n",
                        g_spi_byte_trace_count, g_spi_pc & 0xFFFF, g_cs_value,
                        g_cs_valid ? 1 : 0, g_mosi, g_card_rx, g_spi_cpu,
                        (unsigned long long)g_last_time);
                }
                if (active && write) g_spi_tx = data;
                else g_spi_state = SPI_IDLE;
            }
            break;
        }
        }
    }
    static void spi_advance(unsigned long long now)
    {
        if (!g_enabled) return;
        if (!g_time_valid) { g_last_time = now; g_time_valid = true; return; }
        if (now < g_last_time) { g_last_time = now; return; }
        while (g_last_time < now) { spi_edge(false, false, 0xFF); ++g_last_time; }
    }

    // Spectron DivMmcMemory.Paging(): ShadowRom is a latched bus mapping.
    // PagingControl(CONMEM=0) does not unmap it; only Paging(Off) does.
    // EEPROM programming suppresses automatic Paging(On/Off), but not the
    // explicit CONMEM action performed by PagingControl().
    static void paging(bool on)
    {
        if (g_eprom) return;
        g_shadow_rom_active = on;
    }
    static bool mapped(unsigned address)
    {
        return g_enabled && g_shadow_rom_active && address < 0x4000;
    }
    static unsigned ram_page(unsigned address)
    {
        // Spectron maps SRAM bank 3 into 0000-1FFF in MAPRAM mode;
        // the selected low-nibble bank occupies 2000-3FFF.
        return address < 0x2000 ? 3U : (g_bank & 0x0F);
    }
    static void close_card(Card& c)
    {
        if (c.file) fclose(c.file);
        c.file = 0; c.sectors = 0; c.idle = true; c.app = false;
        c.acmd41_count = 0;
        c.command_bytes = c.response_size = c.response_pos = 0;
        c.block_pos = c.write_crc_bytes = 0;
        c.block_sector = c.next_sector = 0;
        c.write_wait = c.write_data = c.multi_read = c.multi_write = false;
    }
}

void divmmc_reset()
{
    g_enabled = GetPrivateProfileInt("DIVMMC", "Enabled", 0, ininame) != 0;
    g_eprom = GetPrivateProfileInt("DIVMMC", "EPROM", 0, ininame) != 0;
    g_conmem = g_mapram = g_automap = g_mapcond = false;
    g_pending = g_map_after = g_unmap_after = false;
    g_transition_address = 0;
    g_bank = 0;
    // F12 is Project131's hardware reset. Spectron keeps SRAM contents,
    // but clears the MAPRAM latch on hardware reset. Rebuild the default
    // EEPROM + SRAM-bank-0 mapping and its write permissions.
    g_lower_bank_is_mapram = false;
    g_upper_bank_writable = true;
    g_shadow_rom_active = false;
    memset(g_rom, 0xFF, sizeof(g_rom));

    char path[MAX_PATH] = "";
    GetPrivateProfileString("DIVMMC", "ROM", "esxdos.rom", path, sizeof(path), ininame);
    if (g_enabled && path[0])
    {
        FILE* f = fopen(path, "rb");
        if (f)
        {
            const size_t n = fread(g_rom, 1, sizeof(g_rom), f);
            const int extra = fgetc(f);
            fclose(f);
            if (n != sizeof(g_rom) || extra != EOF) memset(g_rom, 0xFF, sizeof(g_rom));
        }
    }
    for (unsigned i = 0; i < 2; ++i)
    {
        close_card(g_cards[i]);
        char key[16], image[MAX_PATH] = "";
        sprintf(key, "Image%u", i + 1);
        GetPrivateProfileString("DIVMMC", key, "", image, sizeof(image), ininame);
        if (i == 0 && !image[0])
            GetPrivateProfileString("DIVMMC", "Image", "", image, sizeof(image), ininame);
        if (g_enabled && image[0])
        {
            Card& c = g_cards[i];
            c.file = fopen(image, "r+b");
            if (c.file)
            {
#ifdef _MSC_VER
                _fseeki64(c.file, 0, SEEK_END);
                const __int64 bytes = _ftelli64(c.file);
                _fseeki64(c.file, 0, SEEK_SET);
#else
                fseeko(c.file, 0, SEEK_END);
                const off_t bytes = ftello(c.file);
                fseeko(c.file, 0, SEEK_SET);
#endif
                if (bytes > 0) c.sectors = (unsigned long)(bytes / 512);
                c.sdhc = c.sectors > 4194304UL;
                make_registers(c);
            }
        }
    }
    g_card = 0; g_cs_value = 3; g_cs_valid = false;
    g_spi_tx = g_spi_rx = g_spi_cpu = g_miso = 0xFF;
    g_mosi = g_tstate = 0; g_spi_state = SPI_IDLE;
    g_last_time = 0; g_time_valid = false;
    g_card_rx = 0xFF; g_spi_pc = 0;
    g_spi_byte_trace_count = 0; g_spi_io_trace_count = 0;
    g_spi_trace_byte_active = false; g_spi_trace_response_pos = 0;
    DIVMMC_LOG("[DIVMMC] REWRITE RESET enabled=%d ROM=%s CS0=%lu sectors CS1=%lu sectors\n",
        g_enabled ? 1 : 0, path, g_cards[0].sectors, g_cards[1].sectors);
}

void divmmc_debug_mbr_post_inir_begin(unsigned pc, unsigned hl)
{
    ((void)0);
}
bool divmmc_take_mbr_field_trace_trigger() { return false; }
bool divmmc_enabled() { return g_enabled; }

void divmmc_write_control(unsigned char value)
{
    if (!g_enabled) return;

    const bool old_conmem = g_conmem;
    const bool old_mapram = g_mapram;
    const unsigned old_bank = g_bank;
    g_conmem = (value & 0x80) != 0;
    // Spectron: MAPRAM is sticky until reset.
    if (value & 0x40) g_mapram = true;
    g_bank = value & 0x0F;

    // Direct port of Spectron DivMmcMemory.PagingControl().
    // In CONMEM|MAPRAM the lower-bank selection and upper write protection
    // retain their previous state.
    switch ((g_conmem ? 0x80 : 0) | (g_mapram ? 0x40 : 0))
    {
    case 0x00:
        g_lower_bank_is_mapram = false;
        g_upper_bank_writable = true;
        break;
    case 0x40:
        g_lower_bank_is_mapram = true;
        g_upper_bank_writable = g_bank != 3;
        break;
    case 0x80:
        g_lower_bank_is_mapram = false;
        g_upper_bank_writable = true;
        break;
    }

    // Spectron PagingControl(): setting CONMEM explicitly installs this
    // memory as the shadow ROM. Clearing CONMEM alone does not remove it.
    if (g_conmem) g_shadow_rom_active = true;
    if (old_conmem != g_conmem || old_mapram != g_mapram || old_bank != g_bank)
        DIVMMC_LOG("[DIVMMC] CONTROL value=%02X CONMEM=%d MAPRAM=%d BANK=%u LOWER_MAPRAM=%d UPPER_WR=%d SHADOW=%d\n",
            value, g_conmem ? 1 : 0, g_mapram ? 1 : 0, g_bank,
            g_lower_bank_is_mapram ? 1 : 0, g_upper_bank_writable ? 1 : 0,
            g_shadow_rom_active ? 1 : 0);

}
bool divmmc_mem_read(unsigned address, unsigned char& value)
{
    if (!mapped(address)) return false;

    const unsigned offset = address & (PAGE_SIZE - 1);
    if (address < ROM_SIZE)
    {
        if (g_lower_bank_is_mapram)
            value = g_ram[3 * PAGE_SIZE + offset];
        else
            value = g_rom[address];
    }
    else
    {
        const unsigned page = g_bank & 0x0F;
        value = g_ram[page * PAGE_SIZE + offset];
    }
    if ((address >= 0x3D80 && address <= 0x3D90)) {
        static unsigned trace_reads = 0;
        if (trace_reads < 64) {
            ((void)0);
        }
    }
    return true;
}
bool divmmc_mem_write(unsigned address, unsigned char value)
{
    if (!mapped(address)) return false;

    const unsigned offset = address & (PAGE_SIZE - 1);
    if (address < ROM_SIZE)
    {
        // Spectron only writes the EEPROM window when EEPROM programming
        // is enabled. MAPRAM bank 3 is protected in the lower window.
        if (!g_lower_bank_is_mapram && g_eprom)
            g_rom[address] = value;
        return true;
    }

    const unsigned page = g_bank & 0x0F;
    const unsigned index = page * PAGE_SIZE + offset;
    const unsigned char old_value = g_ram[index];
    if (g_upper_bank_writable)
        g_ram[index] = value;
    static unsigned trace_writes = 0;
    if (trace_writes < 128) {
        ((void)0);
    }
    return true;
}

// Debugger-only patch: update the currently visible DivMMC backing store
// without applying the hardware EEPROM/MAPRAM write-protection rules.
bool divmmc_debug_mem_write(unsigned address, unsigned char value)
{
    if (!mapped(address)) return false;

    const unsigned offset = address & (PAGE_SIZE - 1);
    if (address < ROM_SIZE)
    {
        if (g_lower_bank_is_mapram)
            g_ram[3 * PAGE_SIZE + offset] = value;
        else
            g_rom[address] = value;
    }
    else
    {
        const unsigned page = g_bank & 0x0F;
        g_ram[page * PAGE_SIZE + offset] = value;
    }
    return true;
}

void divmmc_m1_pre_fetch(unsigned address)
{
    if (!g_enabled) return;
    address &= 0xFFFF;
    g_pending = true; g_map_after = g_unmap_after = false;
    const bool entry = address == 0x0000 || address == 0x0008 ||
        address == 0x0038 || address == 0x0066 ||
        address == 0x04C6 || address == 0x0562;
    const bool map3d = address >= 0x3D00 && address <= 0x3DFF;
    const bool exit = address >= 0x1FF8 && address <= 0x1FFF;
    // Spectron BeforeFetch(): 3Dxx pages the DivMMC ROM immediately;
    // vectors/tape entry points page it after the current opcode; 1FF8-1FFF
    // pages it out after the current opcode.
    if (map3d)
    {
        if (!g_automap)
            DIVMMC_LOG("[DIVMMC] AUTOMAP-SET SOURCE=3DXX FETCH=%04X\n", address);
        g_automap = true;
        g_mapcond = true;
        paging(true);
    }
    else if (entry)
    {
        g_map_after = true;
        g_transition_address = address;
    }
    else if (exit)
    {
        g_unmap_after = true;
        g_transition_address = address;
    }
}
void divmmc_m1_post_fetch()
{
    if (!g_enabled || !g_pending) return;
    if (g_map_after)
    {
        if (!g_automap)
            DIVMMC_LOG("[DIVMMC] AUTOMAP-SET SOURCE=ENTRY FETCH=%04X\n", g_transition_address);
        g_automap = true;
        g_mapcond = true;
        paging(true);
    }
    if (g_unmap_after)
    {
        if (g_automap)
            DIVMMC_LOG("[DIVMMC] AUTOMAP-CLEAR FETCH=%04X\n", g_transition_address);
        g_automap = false;
        g_mapcond = false;
        paging(false);
    }
    g_pending = g_map_after = g_unmap_after = false;
}
bool divmmc_take_history_dump_request() { return false; }
void divmmc_debug_trace_state(unsigned address) { (void)address; }

void divmmc_spi_reset_clock(unsigned long long now)
{
    g_last_time = now; g_time_valid = true;
}
void divmmc_spi_advance_time(unsigned long long now) { spi_advance(now); }

void divmmc_sd_select(unsigned char value, unsigned pc)
{
    spi_advance((unsigned long long)comp.t_states + cpu.t);
    const unsigned char old_cs_value = g_cs_value;
    const bool old_cs_valid = g_cs_valid;
    g_cs_value = value & 3;
    g_cs_valid = (g_cs_value == 2 || g_cs_value == 1);
    if (g_cs_valid)
    {
        g_card = (g_cs_value == 2) ? 0 : 1;

        // E7 is a pair of independent active-low CS latches in the
        // MicroDRV hardware. Rewriting the same CS value does not create
        // a card-select edge and must not discard an in-flight SD response
        // or command. Abort transient transfer state only when the CS
        // value actually changes.
        if (old_cs_value != g_cs_value || old_cs_valid != g_cs_valid)
        {
            Card& c = card();
            c.command_bytes = 0;
            c.response_size = c.response_pos = 0;
            c.write_wait = c.write_data = c.multi_read = c.multi_write = false;
        }
    }
    if (old_cs_value != g_cs_value || old_cs_valid != g_cs_valid)
        DIVMMC_LOG("[DIVMMC] SD-CS VALUE=%02X PC=%04X SELECTED=%d CARD=%u\n",
            g_cs_value, pc & 0xFFFF, g_cs_valid ? 1 : 0, g_card);
}
void divmmc_sd_write(unsigned char value, unsigned pc)
{
    if (!g_enabled) return;
    const unsigned long long now = (unsigned long long)comp.t_states + cpu.t;
    g_spi_pc = pc & 0xFFFF;
    const unsigned long long start = now ? now - 1 : 0;
    spi_advance(start);
    if (g_spi_io_trace_count < 512)
    {
        ++g_spi_io_trace_count;
        DIVMMC_LOG("[DIVMMC] SPI-IO n=%u DIR=OUT PC=%04X DATA=%02X T=%llu STATE=%u TSTATE=%u CS=%02X SELECTED=%u\n",
            g_spi_io_trace_count, pc & 0xFFFF, value, now, g_spi_state,
            g_tstate, g_cs_value, g_cs_valid ? 1 : 0);
    }
    spi_edge(true, true, value);
    spi_edge(true, true, value);
    g_last_time = now; g_time_valid = true;
}
unsigned char divmmc_sd_read(unsigned pc)
{
    if (!g_enabled) return 0xFF;
    const unsigned long long now = (unsigned long long)comp.t_states + cpu.t;
    g_spi_pc = pc & 0xFFFF;
    const unsigned long long start = now ? now - 1 : 0;
    spi_advance(start);
    spi_edge(true, false, 0xFF);
    spi_edge(true, false, 0xFF);
    g_last_time = now; g_time_valid = true;
    if (g_spi_io_trace_count < 512)
    {
        ++g_spi_io_trace_count;
        DIVMMC_LOG("[DIVMMC] SPI-IO n=%u DIR=IN PC=%04X DATA=%02X T=%llu STATE=%u TSTATE=%u CS=%02X SELECTED=%u\n",
            g_spi_io_trace_count, pc & 0xFFFF, g_spi_cpu, now, g_spi_state,
            g_tstate, g_cs_value, g_cs_valid ? 1 : 0);
    }
    return g_spi_cpu;
}
