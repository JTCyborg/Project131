#include "std.h"
#include "emul.h"
#include "vars.h"
#include "divmmc.h"

#include <stdio.h>
#include <string.h>
#ifndef _MSC_VER
#include <sys/types.h>
#endif

namespace
{
    static const unsigned DIVMMC_BANK_SIZE = 0x2000;
    // Project131 DivMMC hardware model: E3 bits 0-5 select 64 SRAM pages
    // of 8 KiB each (512 KiB total). MAPRAM always uses physical page 3.
    static const unsigned DIVMMC_BANK_COUNT = 64;
    static const unsigned DIVMMC_ROM_SIZE = 0x2000;

    static bool enabled = false;
    static bool conmem = false;
    static bool mapram = false;
    static bool automapped = false;
    // Sizif-512 RTL keeps the address class of the previous M1 cycle.
    // It gates the ROM hooks and the 3Dxx TR-DOS hook.
    static bool rom_m1_access = false;
    static bool map_after_fetch = false;
    // Preserve TR-DOS operand reads after the 3Dxx trigger instruction.
    static bool map_3dxx_on_next_m1 = false;
    static bool unmap_after_fetch = false;
    static unsigned map_trigger_address = 0;
    static unsigned unmap_trigger_address = 0;
    static unsigned automap_transition_log_count = 0;
    static bool history_dump_requested = false;
    static unsigned char bank = 0;
    static bool divmmc_mbr_post_inir_trace = false;
    static unsigned divmmc_mbr_post_inir_reads = 0;
static bool divmmc_mbr_field_trace_trigger = false;
    // Aggregate hot-path bus traffic instead of printing every byte.
    static unsigned long long rom_read_count = 0;
    static unsigned long long sram_write_count = 0;
    static unsigned long long rom_write_ignored_count = 0;
    static unsigned long long sram_write_blocked_count = 0;

    static void report_bus_trace(const char* reason)
    {
        if (rom_read_count || sram_write_count ||
            rom_write_ignored_count || sram_write_blocked_count)
        {
            printf("[DIVMMC] BUS-SUMMARY reason=%s ROM-READ=%llu SRAM-WRITE=%llu ROM-WRITE-IGNORED=%llu SRAM-WRITE-BLOCKED=%llu\n",
                reason, rom_read_count, sram_write_count,
                rom_write_ignored_count, sram_write_blocked_count);
            rom_read_count = sram_write_count = 0;
            rom_write_ignored_count = sram_write_blocked_count = 0;
        }
    }

    static unsigned char ram[DIVMMC_BANK_COUNT][DIVMMC_BANK_SIZE];
    static unsigned char rom[DIVMMC_ROM_SIZE];

    static FILE* card_image = nullptr;
    static unsigned long card_sectors = 0;
    // SDHC uses sector addresses; SDSC uses byte addresses.
    static bool card_high_capacity = false;
    static bool card_selected = false;
    static bool card_idle = true;
    static bool app_command = false;
    static unsigned acmd41_attempts = 0;
    static unsigned char command[6];
    static unsigned command_size = 0;
    static unsigned command_start_pc = 0;
    static unsigned last_sd_io_pc = 0;
    static unsigned response_first_read_pc = 0;
    static unsigned response_last_read_pc = 0;
    static unsigned char response[520];
    static unsigned response_size = 0;
    static unsigned response_pos = 0;
    static unsigned char sector_buffer[512];
    static unsigned char register_buffer[16];
    static unsigned sector_write_pos = 0;
    static unsigned write_crc_bytes = 0;
    static unsigned long write_sector = 0;
    static bool awaiting_write_token = false;
    static bool receiving_write_data = false;
    static bool multi_read_active = false;
    static bool multi_write_active = false;
    static unsigned long multi_read_sector = 0;

    static bool mapped()
    {
        return enabled && (conmem || automapped);
    }

    // DivMMC maps the 16 KiB ROMCS window as two 8 KiB halves:
    // 0000-1FFF = ROM (or MAPRAM page 3), 2000-3FFF = selected SRAM page.
    // E3 bits 0-5 select the upper-half page; MAPRAM's lower half is fixed
    // to physical SRAM page 3 regardless of the selected bank.
    static unsigned ram_bank(unsigned address)
    {
        return (address & 0x2000) ? (bank & 0x3FU) : 3U;
    }

    static bool load_rom(char* loaded_path, size_t loaded_path_size)
    {
        char path[MAX_PATH] = "esxdos.rom";
        GetPrivateProfileString("DIVMMC", "ROM", "esxdos.rom",
            path, sizeof(path), ininame);
        path[sizeof(path) - 1] = 0;
        if (loaded_path && loaded_path_size)
        {
            strncpy(loaded_path, path, loaded_path_size - 1);
            loaded_path[loaded_path_size - 1] = 0;
        }

        memset(rom, 0xFF, sizeof(rom));
        FILE* file = fopen(path, "rb");
        if (!file)
            return false;

        const size_t count = fread(rom, 1, sizeof(rom), file);
        const int extra = fgetc(file);
        fclose(file);

        if (count != sizeof(rom) || extra != EOF)
        {
            memset(rom, 0xFF, sizeof(rom));
            return false;
        }
        return true;
    }

    static void queue_byte(unsigned char value)
    {
        if (response_size < sizeof(response))
            response[response_size++] = value;
    }

    // SD data blocks always carry CRC16, including when command CRC checking
    // is disabled. This matches the Sizif-512 SPI card model.
    static unsigned short sd_crc16(const unsigned char* data, unsigned size)
    {
        unsigned short crc = 0;
        while (size--)
        {
            crc ^= (unsigned short)(*data++) << 8;
            for (unsigned bit = 0; bit < 8; ++bit)
                crc = (unsigned short)((crc << 1) ^ ((crc & 0x8000) ? 0x1021 : 0));
        }
        return crc;
    }

    static void queue_data_packet(const unsigned char* data, unsigned size)
    {
        queue_byte(0xFF);
        queue_byte(0xFE);
        for (unsigned i = 0; i < size; ++i)
            queue_byte(data[i]);
        const unsigned short crc = sd_crc16(data, size);
        queue_byte((unsigned char)(crc >> 8));
        queue_byte((unsigned char)crc);
    }

    static void queue_r1(unsigned char value)
    {
        response_size = response_pos = 0;
        queue_byte(value);
    }

    static bool seek_sector(unsigned long sector)
    {
        if (!card_image || sector >= card_sectors)
            return false;
#ifdef _MSC_VER
        return _fseeki64(card_image, (__int64)sector * 512, SEEK_SET) == 0;
#else
        return fseeko(card_image, (off_t)sector * 512, SEEK_SET) == 0;
#endif
    }

    static bool queue_read_block(unsigned long sector)
    {
        if (!seek_sector(sector) || fread(sector_buffer, 1, sizeof(sector_buffer), card_image) != sizeof(sector_buffer))
            return false;
        queue_data_packet(sector_buffer, sizeof(sector_buffer));
        return true;
    }

    static void execute_command()
    {
        const unsigned char cmd = command[0] & 0x3F;
        const unsigned long arg = ((unsigned long)command[1] << 24) |
            ((unsigned long)command[2] << 16) |
            ((unsigned long)command[3] << 8) | command[4];
        printf("[DIVMMC] SD CMD%u ARG=%08lX PC=%04X idle=%d selected=%d\n", (unsigned)cmd, arg, command_start_pc & 0xFFFF, card_idle ? 1 : 0, card_selected ? 1 : 0);
        response_size = response_pos = 0;

        switch (cmd)
        {
        case 0: // CMD0: GO_IDLE_STATE
            card_idle = true;
            app_command = false;
            acmd41_attempts = 0;
            queue_byte(0x01);
            break;
        case 8: // CMD8: SEND_IF_COND (SD v2)
            queue_byte(card_idle ? 0x01 : 0x00);
            queue_byte(0x00); queue_byte(0x00); queue_byte(0x01); queue_byte(0xAA);
            break;
        case 55: // CMD55: APP_CMD prefix
            app_command = true;
            queue_byte(card_idle ? 0x01 : 0x00);
            break;
        case 41: // ACMD41: initialise SDHC card
            if (app_command)
            {
                // Keep the card idle for the first two polls so software which
                // follows the SD initialisation loop sees a realistic transition.
                if (++acmd41_attempts >= 2)
                    card_idle = false;
            }
            app_command = false;
            queue_byte(card_idle ? 0x01 : 0x00);
            break;
        case 58: // CMD58: READ_OCR; CCS is set only for SDHC/SDXC.
            queue_byte(card_idle ? 0x01 : 0x00);
            queue_byte(card_high_capacity ? 0x40 : 0x00);
            queue_byte(0xFF); queue_byte(0x80); queue_byte(0x00);
            break;
        case 16: // CMD16: SET_BLOCKLEN
            queue_byte(arg == 512 ? 0x00 : 0x04);
            break;
        case 9: // CMD9: SEND_CSD
        case 10: // CMD10: SEND_CID
            if (card_idle || !card_image)
            {
                queue_byte(card_idle ? 0x01 : 0x04);
                break;
            }
            memset(register_buffer, 0, sizeof(register_buffer));
            if (cmd == 9)
            {
                register_buffer[1] = 0x0E;
                register_buffer[2] = 0x00;
                register_buffer[3] = 0x32;
                register_buffer[4] = 0x5B;
                register_buffer[11] = 0x80;
                register_buffer[12] = 0x0A;
                register_buffer[13] = 0x40;
                if (card_high_capacity)
                {
                    const unsigned long c_size = card_sectors >= 1024 ? ((card_sectors / 1024) - 1) : 0;
                    register_buffer[0] = 0x40;
                    register_buffer[5] = 0x59;
                    register_buffer[7] = (unsigned char)((c_size >> 16) & 0x3F);
                    register_buffer[8] = (unsigned char)(c_size >> 8);
                    register_buffer[9] = (unsigned char)c_size;
                    register_buffer[10] = 0x7F;
                }
                else
                {
                    unsigned read_bl_len = 9, c_size_mult = 0;
                    unsigned long unit_sectors = 0, c_size = 0;
                    bool represented = false;
                    for (read_bl_len = 9; read_bl_len <= 10 && !represented; ++read_bl_len)
                    {
                        for (c_size_mult = 0; c_size_mult <= 7; ++c_size_mult)
                        {
                            unit_sectors = 1UL << (read_bl_len - 9 + c_size_mult + 2);
                            if (card_sectors && (card_sectors % unit_sectors) == 0 &&
                                (card_sectors / unit_sectors) <= 4096)
                            {
                                c_size = (card_sectors / unit_sectors) - 1;
                                represented = true;
                                break;
                            }
                        }
                    }
                    if (represented)
                        --read_bl_len; // the outer for-loop increments once after the match
                    if (!represented)
                    {
                        read_bl_len = 10; c_size_mult = 7;
                        unit_sectors = 1UL << 9;
                        c_size = card_sectors / unit_sectors;
                        if (c_size) --c_size;
                        if (c_size > 4095) c_size = 4095;
                    }
                    register_buffer[0] = 0x00;
                    register_buffer[5] = (unsigned char)(read_bl_len & 0x0F);
                    register_buffer[6] = (unsigned char)(0x80 | ((c_size >> 10) & 0x03));
                    register_buffer[7] = (unsigned char)(c_size >> 2);
                    register_buffer[8] = (unsigned char)((c_size & 0x03) << 6);
                    register_buffer[9] = (unsigned char)((c_size_mult >> 1) & 0x03);
                    register_buffer[10] = (unsigned char)(0x7F | ((c_size_mult & 1) << 7));
                }
            }
            else
            {
                register_buffer[0] = 0x03;
                register_buffer[1] = 'P';
                register_buffer[2] = '1';
                register_buffer[3] = '3';
                register_buffer[4] = '1';
                register_buffer[5] = 0x01;
                register_buffer[6] = 0x00;
                register_buffer[7] = 0x00;
                register_buffer[8] = 0x00;
                register_buffer[9] = 0x01;
                register_buffer[10] = 0x26;
            }
            queue_byte(0x00);
            queue_byte(0xFF); queue_byte(0xFE);
            for (unsigned i = 0; i < sizeof(register_buffer); ++i)
                queue_byte(register_buffer[i]);
            queue_byte(0xFF); queue_byte(0xFF);
            break;
        case 13: // CMD13: SEND_STATUS (R2)
            queue_byte(card_idle ? 0x01 : 0x00);
            queue_byte(0x00);
            break;
        case 12: // CMD12: STOP_TRANSMISSION
            multi_read_active = false;
            queue_byte(0xFF); // stuff byte
            queue_byte(0x00);
            break;
        case 17: // CMD17: READ_SINGLE_BLOCK
            // SDHC uses sector addresses; SDSC uses byte addresses.
            // queue_read_block() also performs I/O and must not be called here
            // after a separate seek/fread.
            {
                const unsigned long sector = card_high_capacity ? arg : (arg / 512);
                if (card_idle || (!card_high_capacity && (arg & 511)) || !seek_sector(sector) ||
                    fread(sector_buffer, 1, sizeof(sector_buffer), card_image) != sizeof(sector_buffer))
                {
                    queue_byte(card_idle ? 0x01 : 0x04);
                    printf("[DIVMMC] SD CMD17-FAIL ARG=%08lX SECTOR=%lu MODE=%s PC=%04X sectors=%lu\n",
                        arg, sector, card_high_capacity ? "SDHC" : "SDSC", command_start_pc & 0xFFFF, card_sectors);
                    break;
                }
            // ZEsarUX MMC SPI timing: one NCR/dummy byte precedes R1.
            // The host sees FF, then R1=00, data token FE, payload and CRC.
            queue_byte(0xFF);
            queue_byte(0x00);
            queue_data_packet(sector_buffer, sizeof(sector_buffer));
                printf("[DIVMMC] SD CMD17-DATA ARG=%08lX SECTOR=%lu MODE=%s PC=%04X bytes=512\n",
                    arg, sector, card_high_capacity ? "SDHC" : "SDSC", command_start_pc & 0xFFFF);
            }
            break;
        case 18: // CMD18: READ_MULTIPLE_BLOCK
            {
            const unsigned long sector = card_high_capacity ? arg : (arg / 512);
            if (card_idle || (!card_high_capacity && (arg & 511)) || sector >= card_sectors || !seek_sector(sector))
            {
                queue_byte(card_idle ? 0x01 : 0x04);
                break;
            }
            // Match the single-block SPI response timing: NCR before R1.
            queue_byte(0xFF);
            queue_byte(0x00);
            multi_read_sector = sector;
            multi_read_active = queue_read_block(multi_read_sector++);
            }
            break;
        case 25: // CMD25: WRITE_MULTIPLE_BLOCK
            {
            const unsigned long sector = card_high_capacity ? arg : (arg / 512);
            if (card_idle || !card_image || (!card_high_capacity && (arg & 511)) || sector >= card_sectors)
            {
                queue_byte(card_idle ? 0x01 : 0x04);
                break;
            }
            queue_byte(0x00);
            write_sector = sector;
            multi_write_active = true;
            awaiting_write_token = true;
            receiving_write_data = false;
            sector_write_pos = write_crc_bytes = 0;
            }
            break;
        case 24: // CMD24: WRITE_BLOCK
            {
            const unsigned long sector = card_high_capacity ? arg : (arg / 512);
            if (card_idle || !card_image || (!card_high_capacity && (arg & 511)) || sector >= card_sectors)
            {
                queue_byte(card_idle ? 0x01 : 0x04);
                break;
            }
            queue_byte(0x00);
            write_sector = sector;
            multi_write_active = false;
            awaiting_write_token = true;
            receiving_write_data = false;
            sector_write_pos = write_crc_bytes = 0;
            }
            break;
        default:
            queue_byte((unsigned char)((card_idle ? 0x01 : 0x00) | 0x04));
            break;
        }
    }

}

void divmmc_reset()
{
    // DivMMC is an external ZX bus device; allow it on standard Spectrum
    // models (including Pentagon) as well as ATM. The memory/M1 overlay
    // handlers below are model-independent; ATM-specific diagnostics remain
    // guarded at their call sites.
    enabled = GetPrivateProfileInt("DIVMMC", "Enabled", 0, ininame) != 0;
    conmem = false;
    mapram = false;
    automapped = false;
    rom_m1_access = false;
    map_after_fetch = false;
    unmap_after_fetch = false;
    map_trigger_address = unmap_trigger_address = 0;
    automap_transition_log_count = 0;
    bank = 0;
    divmmc_mbr_post_inir_trace = false;
    report_bus_trace("RESET");
    rom_read_count = sram_write_count = 0;
    rom_write_ignored_count = sram_write_blocked_count = 0;
    divmmc_mbr_post_inir_reads = 0;
    memset(ram, 0, sizeof(ram));
    char rom_path[MAX_PATH] = "";
    const bool rom_loaded = load_rom(rom_path, sizeof(rom_path));

    if (card_image)
    {
        fclose(card_image);
        card_image = nullptr;
    }
    char image_path[MAX_PATH] = "";
    GetPrivateProfileString("DIVMMC", "Image", "", image_path,
        sizeof(image_path), ininame);
    image_path[sizeof(image_path) - 1] = 0;
    if (enabled && image_path[0])
        card_image = fopen(image_path, "r+b");
    card_sectors = 0;
    card_high_capacity = false;
    if (card_image)
    {
#ifdef _MSC_VER
        if (_fseeki64(card_image, 0, SEEK_END) == 0)
        {
            const __int64 image_bytes = _ftelli64(card_image);
            if (image_bytes > 0)
                card_sectors = (unsigned long)(image_bytes / 512);
            _fseeki64(card_image, 0, SEEK_SET);
        }
#else
        if (fseeko(card_image, 0, SEEK_END) == 0)
        {
            const off_t image_bytes = ftello(card_image);
            if (image_bytes > 0)
                card_sectors = (unsigned long)(image_bytes / 512);
            fseeko(card_image, 0, SEEK_SET);
        }
#endif
    }

    card_high_capacity = card_sectors > 4194304UL; // >2 GiB; smaller images are SDSC.
    printf("[DIVMMC] RESET model=%d enabled=%d ROM=%s rom_loaded=%d Image=%s image_open=%d sectors=%lu card_type=%s\n",
        (int)conf.mem_model, enabled ? 1 : 0, rom_path, rom_loaded ? 1 : 0,
        image_path, card_image ? 1 : 0, card_sectors, card_high_capacity ? "SDHC" : "SDSC");

    card_selected = false;
    card_idle = true;
    app_command = false;
    acmd41_attempts = 0;
    command_size = response_size = response_pos = 0;
    awaiting_write_token = receiving_write_data = false;
    multi_read_active = multi_write_active = false;
    multi_read_sector = 0;
    sector_write_pos = write_crc_bytes = 0;
}

void divmmc_debug_mbr_post_inir_begin(unsigned pc, unsigned hl)
{
    divmmc_mbr_post_inir_reads = 0;
    divmmc_mbr_post_inir_trace = true;
    printf("[DIVMMC] MBR-POST-INIR-BEGIN PC=%04X HL=%04X BANK=%u CONMEM=%d MAPRAM=%d AUTOMAP=%d\n",
        pc & 0xFFFF, hl & 0xFFFF, (unsigned)bank,
        conmem ? 1 : 0, mapram ? 1 : 0, automapped ? 1 : 0);
}

bool divmmc_take_mbr_field_trace_trigger()
{
    const bool triggered = divmmc_mbr_field_trace_trigger;
    divmmc_mbr_field_trace_trigger = false;
    return triggered;
}

bool divmmc_enabled()
{
    return enabled;
}

void divmmc_write_control(unsigned char value)
{
    if (!enabled)
        return;

    const bool old_conmem = conmem;
    const bool old_mapram = mapram;
    const unsigned char old_bank = bank;
    conmem = (value & 0x80) != 0;
    // MAPRAM is a hardware latch: software may set it, but only reset clears it.
    mapram = mapram || ((value & 0x40) != 0);
    bank = value & 0x3F;
    if (old_conmem != conmem || old_mapram != mapram || old_bank != bank)
        printf("[DIVMMC] CONTROL value=%02X CONMEM=%d MAPRAM=%d BANK=%u mapped=%d\n",
            value, conmem ? 1 : 0, mapram ? 1 : 0, (unsigned)bank, mapped() ? 1 : 0);
}

bool divmmc_mem_read(unsigned address, unsigned char& value)
{
    if (address >= 0x4000)
        return false;

    // ROMCS is the external bus overlay: when DivMMC is mapped it has
    // priority over whichever motherboard ROM is selected (128 BASIC,
    // 48 BASIC, Service/SOS or TR-DOS). The 2000-3FFF half is DivMMC SRAM,
    // not the motherboard TR-DOS ROM.

    if (!mapped()) {
        return false;
    }
    // CONMEM has priority over MAPRAM: with CONMEM set the lower
    // 8 KiB remains the DivMMC ROM. MAPRAM substitutes RAM page 3 only
    // while automatic paging is active and CONMEM is clear.
    const bool mapram_window =
        address < DIVMMC_ROM_SIZE && !conmem && automapped && mapram;
    const bool rom_read = address < DIVMMC_ROM_SIZE && !mapram_window;
    if (rom_read) {
        value = rom[address];
        // Count hot-path reads; summarize at automap exit/reset.
        ++rom_read_count;
        static unsigned divmmc_trap_read_samples = 0;
        if (address >= 0x1FF8 && address <= 0x1FFF &&
            divmmc_trap_read_samples < 96)
        {
            printf("[DIVMMC] TRAP-READ ADDR=%04X VALUE=%02X SOURCE=ROM CONMEM=%d MAPRAM=%d AUTOMAP=%d BANK=%u PC=%04X\n",
                address & 0xFFFF, value, conmem ? 1 : 0, mapram ? 1 : 0,
                automapped ? 1 : 0, (unsigned)bank, cpu.pc & 0xFFFF);
            ++divmmc_trap_read_samples;
        }
    }
    else
    {
        const unsigned page = ram_bank(address);
        const unsigned offset = address & (DIVMMC_BANK_SIZE - 1);
        value = ram[page][offset];

        // Capture the first actual opcode/data fetch at the recurring 3D82
        // automap target. cpu.pc has already advanced during xm(cpu.pc++).
        if (address == 0x3D82)
        {
            static unsigned divmmc_3d82_fetch_count = 0;
            if (divmmc_3d82_fetch_count < 32)
            {
                printf("[DIVMMC] TARGET-3D82-FETCH n=%u VALUE=%02X PAGE=%u OFFSET=%04X BANK=%u PC_AFTER=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X CONMEM=%d MAPRAM=%d AUTOMAP=%d\n",
                    ++divmmc_3d82_fetch_count, value, page, offset,
                    (unsigned)bank, cpu.pc & 0xFFFF, cpu.a, cpu.f,
                    cpu.bc & 0xFFFF, cpu.de & 0xFFFF, cpu.hl & 0xFFFF,
                    cpu.sp & 0xFFFF, conmem ? 1 : 0, mapram ? 1 : 0,
                    automapped ? 1 : 0);
            }
        }

        // Separate M1/opcode-fetch trace for the automap entry area.
        // cpu.pc equals address during xm(cpu.pc++) opcode fetch, but not
        // during ordinary data reads performed by the instruction.
        static unsigned divmmc_entry_fetch_samples = 0;
        if (address >= 0x3D80 && address <= 0x3D90 &&
            cpu.pc == address && divmmc_entry_fetch_samples < 256)
        {
            printf("[DIVMMC] ENTRY-M1-FETCH PC=%04X VALUE=%02X PAGE=%u OFFSET=%04X BANK=%u CONMEM=%d MAPRAM=%d AUTOMAP=%d\n",
                address & 0xFFFF, value, page, offset, (unsigned)bank,
                conmem ? 1 : 0, mapram ? 1 : 0, automapped ? 1 : 0);
            ++divmmc_entry_fetch_samples;
        }

        static unsigned divmmc_trap_read_samples = 0;
        if (address >= 0x3D00 && address <= 0x3DFF &&
            divmmc_trap_read_samples < 96)
        {
            printf("[DIVMMC] TRAP-READ ADDR=%04X VALUE=%02X SOURCE=SRAM PAGE=%u OFFSET=%04X BANK=%u CONMEM=%d MAPRAM=%d AUTOMAP=%d PC=%04X\n",
                address & 0xFFFF, value, page, offset, (unsigned)bank,
                conmem ? 1 : 0, mapram ? 1 : 0, automapped ? 1 : 0,
                cpu.pc & 0xFFFF);
            ++divmmc_trap_read_samples;
        }
        static unsigned divmmc_trap_target_read_samples = 0;
        if (address >= 0x3D80 && address <= 0x3D90 &&
            divmmc_trap_target_read_samples < 128)
        {
            printf("[DIVMMC] TRAP-TARGET-READ ADDR=%04X VALUE=%02X PAGE=%u OFFSET=%04X BANK=%u PC=%04X  A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X\n",
                address & 0xFFFF, value, page, offset, (unsigned)bank,
                cpu.pc & 0xFFFF, cpu.a, cpu.f, cpu.bc & 0xFFFF,
                cpu.de & 0xFFFF, cpu.hl & 0xFFFF, cpu.sp & 0xFFFF);
            ++divmmc_trap_target_read_samples;
        }
        if (divmmc_mbr_post_inir_trace &&
            ((address >= 0x3FBE && address <= 0x3FCD) ||
             address == 0x3FFE || address == 0x3FFF) &&
            divmmc_mbr_post_inir_reads < 32)
        {
            printf("[DIVMMC] MBR-FIELD-READ ADDR=%04X PAGE=%u VALUE=%02X BANK=%u MAPRAM=%d AUTOMAP=%d\n",
                address & 0xFFFF, page, value, (unsigned)bank,
                mapram ? 1 : 0, automapped ? 1 : 0);
            ++divmmc_mbr_post_inir_reads;
            divmmc_mbr_field_trace_trigger = true;
        }
    }
    return true;
}

bool divmmc_mem_write(unsigned address, unsigned char value)
{
    if (!mapped() || address >= 0x4000)
        return false;

    // Нижние 8 KiB: ROM либо MAPRAM.
    if (address < DIVMMC_ROM_SIZE)
    {
        ++rom_write_ignored_count;
        return true;
    }

    const unsigned page = ram_bank(address);
    const unsigned offset = address & (DIVMMC_BANK_SIZE - 1);

    // MAPRAM protects physical page 3 while automapped with CONMEM clear.
    if (!conmem && automapped && mapram && page == 3)
    {
        ++sram_write_blocked_count;
        return true;
    }

    ram[page][offset] = value;

    // Capture every write to the actual RST10 entry bytes and the adjacent
    // 3DF0-3DFF trampoline/stack area. Zero writes matter here too: they can
    // distinguish an uninitialised entry from one explicitly cleared later.
    if ((address >= 0x3D80 && address <= 0x3D90) ||
        (address >= 0x3DF0 && address <= 0x3DFF))
    {
        static unsigned entry_write_trace_samples = 0;
        if (entry_write_trace_samples < 512)
        {
            printf("[DIVMMC] ENTRY-SRAM-WRITE ADDR=%04X VALUE=%02X PAGE=%u OFFSET=%04X BANK=%u PC=%04X SP=%04X BC=%04X DE=%04X HL=%04X CONMEM=%d MAPRAM=%d AUTOMAP=%d\n",
                address & 0xFFFF, value, page, offset, (unsigned)bank,
                cpu.pc & 0xFFFF, cpu.sp & 0xFFFF, cpu.bc & 0xFFFF,
                cpu.de & 0xFFFF, cpu.hl & 0xFFFF,
                conmem ? 1 : 0, mapram ? 1 : 0, automapped ? 1 : 0);
            ++entry_write_trace_samples;
        }
    }

    // Record non-zero writes to the ESXDOS SRAM entry area separately from
    // its initial zero-fill, so we can see whether the handler is installed.
    if (address >= 0x3D80 && address <= 0x3DFF && value != 0)
    {
        static unsigned entry_nonzero_write_samples = 0;
        if (entry_nonzero_write_samples < 256)
        {
            printf("[DIVMMC] ENTRY-SRAM-NONZERO-WRITE ADDR=%04X VALUE=%02X PAGE=%u OFFSET=%04X BANK=%u PC=%04X BC=%04X DE=%04X HL=%04X\n",
                address & 0xFFFF, value, page, offset, (unsigned)bank,
                cpu.pc & 0xFFFF, cpu.bc & 0xFFFF, cpu.de & 0xFFFF,
                cpu.hl & 0xFFFF);
            ++entry_nonzero_write_samples;
        }
    }

    static unsigned divmmc_trap_write_samples = 0;
    if (address >= 0x3D00 && address <= 0x3DFF &&
        divmmc_trap_write_samples < 96)
    {
        printf("[DIVMMC] TRAP-WRITE ADDR=%04X VALUE=%02X PAGE=%u OFFSET=%04X BANK=%u CONMEM=%d MAPRAM=%d AUTOMAP=%d PC=%04X\n",
            address & 0xFFFF, value, page, offset, (unsigned)bank,
            conmem ? 1 : 0, mapram ? 1 : 0, automapped ? 1 : 0,
            cpu.pc & 0xFFFF);
        ++divmmc_trap_write_samples;
    }
    static unsigned divmmc_trap_target_write_samples = 0;
    if (address >= 0x3D80 && address <= 0x3D90 &&
        divmmc_trap_target_write_samples < 128)
    {
        printf("[DIVMMC] TRAP-TARGET-WRITE ADDR=%04X VALUE=%02X PAGE=%u OFFSET=%04X BANK=%u PC=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X\n",
            address & 0xFFFF, value, page, offset, (unsigned)bank,
            cpu.pc & 0xFFFF, cpu.a, cpu.f, cpu.bc & 0xFFFF,
            cpu.de & 0xFFFF, cpu.hl & 0xFFFF, cpu.sp & 0xFFFF);
        ++divmmc_trap_target_write_samples;
    }

    // SRAM writes remain functional; only per-byte logging is suppressed.
    ++sram_write_count;

    return true;
}

void divmmc_m1_pre_fetch(unsigned address)
{
    map_after_fetch = false;
    unmap_after_fetch = false;

    if (!enabled)
        return;

    address &= 0xFFFF;

    // The trigger instruction and its operand bytes must finish against
    // the motherboard TR-DOS ROM. Activate DivMMC before the next M1 fetch.
    if (map_3dxx_on_next_m1)
    {
        automapped = true;
        map_3dxx_on_next_m1 = false;
        if (automap_transition_log_count < 256)
        {
            printf("[DIVMMC] AUTOMAP-SET NEXT-M1 TRIGGER=%04X PC=%04X\\n",
                map_trigger_address & 0xFFFF, address);
            ++automap_transition_log_count;
        }
    }

    // Equivalent to Sizif-512 divmmc.sv:
    // basic48_paged is the 7FFD.4 ROM select in this machine model.
    // rom_m1_access describes the preceding M1 fetch in 0000-3FFF.
    const bool basic48_paged = (comp.p7FFD & 0x10) != 0;
    const bool rom_hook_allowed = basic48_paged || !rom_m1_access;

    // Exit vectors are decoded before the entry hooks in the CPLD.
    // automap_next is applied when M1 goes inactive, i.e. post-fetch here.
    if (automapped && address >= 0x1FF8 && address <= 0x1FFF)
    {
        unmap_after_fetch = true;
        unmap_trigger_address = address;
    }
    else if (!automapped)
    {
        // Reset/RST0 is unconditional. The other ROM hooks are suppressed
        // when the preceding M1 was already inside the lower 16 KiB ROM.
        const bool unconditional_hook = address == 0x0000 || address == 0x0066;
        const bool conditional_rom_hook =
            address == 0x0008 || address == 0x0038 ||
            address == 0x04C6 || address == 0x0562;

        if (unconditional_hook ||
            (conditional_rom_hook && rom_hook_allowed))
        {
            map_after_fetch = true;
            map_trigger_address = address;
        }
        // The 3Dxx M1 cycle is the motherboard TR-DOS activation cycle.
        // Let that cycle read the newly selected motherboard TR-DOS ROM;
        // expose DivMMC SRAM only after its opcode byte has been fetched.
        // This is the software-emulator equivalent of the CPLD's M1/MREQ
        // edge timing: the overlay state changes during the fetch cycle,
        // but must not replace the data already being returned by that cycle.
        else if (address >= 0x3D00 && address <= 0x3DFF &&
                 rom_hook_allowed)
        {
            map_3dxx_on_next_m1 = true;
            map_trigger_address = address;
            if (automap_transition_log_count < 256)
            {
                printf("[DIVMMC] AUTOMAP-ARMED 3DXX TRIGGER=%04X PC=%04X TIMING=AFTER-TRDOS-INSTRUCTION BASIC48=%d PREV_ROM_M1=%d\n",
                    address, cpu.pc & 0xFFFF, basic48_paged ? 1 : 0,
                    rom_m1_access ? 1 : 0);
                ++automap_transition_log_count;
            }
        }
    }

    // RTL samples this address during M1, then transfers it to
    // rom_m1_access during the following non-M1 phase. Updating here, after
    // all trigger decisions, gives the next M1 cycle the same old/new state.
    rom_m1_access = address < 0x4000;
}

void divmmc_debug_trace_state(unsigned address)
{
    (void)address;
}

void divmmc_m1_post_fetch()
{
    if (map_after_fetch)
    {
        automapped = true;
        if (automap_transition_log_count < 256)
        {
            printf("[DIVMMC] AUTOMAP-SET POST-FETCH TRIGGER=%04X PC=%04X\n",
                map_trigger_address & 0xFFFF, cpu.pc & 0xFFFF);
            ++automap_transition_log_count;
        }
    }
    if (unmap_after_fetch)
    {
        automapped = false;
        if (automap_transition_log_count < 256)
        {
            printf("[DIVMMC] AUTOMAP-CLEAR POST-FETCH TRIGGER=%04X PC=%04X\n",
                unmap_trigger_address & 0xFFFF, cpu.pc & 0xFFFF);
            ++automap_transition_log_count;
        }
        report_bus_trace("AUTOMAP-EXIT");
        // Dump the bounded CPU history after the instruction at the
        // off-area address has completed in step().
        history_dump_requested = true;
    }
    map_after_fetch = false;
    unmap_after_fetch = false;
}

bool divmmc_take_history_dump_request()
{
    const bool requested = history_dump_requested;
    history_dump_requested = false;
    return requested;
}

void divmmc_sd_select(unsigned char value, unsigned pc)
{
    // Sizif-512 RTL: sd_cs <= bus.d[0]. SD CS is active-low.
    const bool selected = (value & 0x01) == 0;
    if (selected == card_selected)
        return;

    // Preserve SPI transaction state before deselecting the card. This is
    // especially useful for diagnosing an interrupted CMD17 data transfer:
    // response_pos/response_size show exactly how many queued bytes the host
    // consumed before raising CS.
    if (!selected)
    {
        printf("[DIVMMC] SD DESELECT value=%02X PC=%04X last_io_pc=%04X response_pc=%04X-%04X cmd_bytes=%u response_pos=%u response_size=%u remaining=%u multi_read=%d multi_sector=%lu write=%d\n",
            value, pc & 0xFFFF, last_sd_io_pc & 0xFFFF, response_first_read_pc & 0xFFFF, response_last_read_pc & 0xFFFF, command_size, response_pos, response_size,
            response_size >= response_pos ? response_size - response_pos : 0,
            multi_read_active ? 1 : 0, multi_read_sector,
            receiving_write_data ? 1 : 0);
    }

    card_selected = selected;
    last_sd_io_pc = pc;
    response_first_read_pc = response_last_read_pc = 0;
    printf("[DIVMMC] SD CS=%d value=%02X PC=%04X idle=%d sectors=%lu\n",
        card_selected ? 1 : 0, value, pc & 0xFFFF, card_idle ? 1 : 0, card_sectors);
    command_size = response_size = response_pos = 0;
    awaiting_write_token = receiving_write_data = false;
    multi_read_active = multi_write_active = false;
}

void divmmc_sd_write(unsigned char value, unsigned pc)
{
    if (!enabled || !card_selected || !card_image)
        return;
    last_sd_io_pc = pc;

    if (receiving_write_data)
    {
        if (sector_write_pos < sizeof(sector_buffer))
            sector_buffer[sector_write_pos++] = value;
        else if (++write_crc_bytes >= 2)
        {
            if (seek_sector(write_sector) &&
                fwrite(sector_buffer, 1, sizeof(sector_buffer), card_image) == sizeof(sector_buffer))
                fflush(card_image);
            response_size = response_pos = 0;
            queue_byte(0x05); // data accepted
            queue_byte(0x00); // busy
            queue_byte(0xFF); // ready
            receiving_write_data = false;
            if (multi_write_active)
            {
                ++write_sector;
                awaiting_write_token = write_sector < card_sectors;
                if (!awaiting_write_token) multi_write_active = false;
            }
            else awaiting_write_token = false;
        }
        return;
    }

    if (awaiting_write_token)
    {
        if (multi_write_active && value == 0xFD)
        {
            multi_write_active = false;
            awaiting_write_token = false;
            response_size = response_pos = 0;
            queue_byte(0xFF);
            return;
        }
        if (value == 0xFE || (multi_write_active && value == 0xFC))
        {
            awaiting_write_token = false;
            receiving_write_data = true;
            sector_write_pos = write_crc_bytes = 0;
        }
        return;
    }

    if (command_size == 0)
    {
        if ((value & 0xC0) == 0x40)
        {
            command_start_pc = pc;
            command[command_size++] = value;
        }
        return;
    }

    command[command_size++] = value;
    if (command_size == sizeof(command))
    {
        execute_command();
        command_size = 0;
    }
}

unsigned char divmmc_sd_read(unsigned pc)
{
    if (!enabled || !card_selected)
        return 0xFF;
    last_sd_io_pc = pc;
    if (response_pos == 0 && response_size) response_first_read_pc = pc;
    if (response_size) response_last_read_pc = pc;
    if (response_pos >= response_size)
    {
        response_size = response_pos = 0;
        if (multi_read_active)
        {
            if (multi_read_sector < card_sectors && queue_read_block(multi_read_sector++))
                ;
            else
                multi_read_active = false;
        }
    }
    if (response_pos >= response_size)
        return 0xFF;
    const unsigned char value = response[response_pos++];
    return value;
}
