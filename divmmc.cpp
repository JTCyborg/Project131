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
    static const unsigned DIVMMC_BANK_COUNT = 64;
    static const unsigned DIVMMC_ROM_SIZE = 0x2000;

    static bool enabled = false;
    static bool conmem = false;
    static bool mapram = false;
    static bool automapped = false;
    // Mirrors the EPM3256 mapcond/automap flip-flops.
    static bool mapcond = false;
    static bool pending_mapcond = false;
    static bool pending_automapped = false;
    static bool pending_m1_update = false;
    static unsigned char bank = 0;
    static unsigned divmmc_debug_reads = 0;
    static unsigned divmmc_debug_ram_reads = 0;
    static unsigned divmmc_debug_ram_writes = 0;
    static unsigned divmmc_debug_sd_bytes = 0;
    static unsigned divmmc_debug_sram_watch = 0;
    static unsigned divmmc_debug_bus_trace = 0;
    static bool divmmc_mbr_post_inir_trace = false;
    static unsigned divmmc_mbr_post_inir_reads = 0;

    static unsigned char ram[DIVMMC_BANK_COUNT][DIVMMC_BANK_SIZE];
    static unsigned char rom[DIVMMC_ROM_SIZE];

    static FILE* card_image = nullptr;
    static unsigned long card_sectors = 0;
    static bool card_selected = false;
    static bool card_idle = true;
    static bool app_command = false;
    static unsigned acmd41_attempts = 0;
    static unsigned char command[6];
    static unsigned command_size = 0;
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

    // Match the EPM3256 bankout equations exactly:
    // bankout[1:0] = bank[1:0] OR ~A13
    // bankout[5:2] = bank[5:2] AND A13
    // Thus the lower 8K window (A13=0, MAPRAM) is always SRAM bank 3,
    // while the upper 8K window (A13=1) selects the full 0..63 bank.
    static unsigned ram_bank(unsigned address)
    {
        const unsigned a13 = (address & 0x2000) ? 1U : 0U;
        const unsigned low = (bank & 0x03U) | (a13 ? 0U : 0x03U);
        const unsigned high = (bank & 0x3CU) & (a13 ? 0x3CU : 0U);
        return (high | low) & 0x3FU;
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
        queue_byte(0xFE);
        for (unsigned i = 0; i < sizeof(sector_buffer); ++i) queue_byte(sector_buffer[i]);
        queue_byte(0xFF); queue_byte(0xFF);
        return true;
    }

    static void execute_command()
    {
        const unsigned char cmd = command[0] & 0x3F;
        const unsigned long arg = ((unsigned long)command[1] << 24) |
            ((unsigned long)command[2] << 16) |
            ((unsigned long)command[3] << 8) | command[4];
        printf("[DIVMMC] SD CMD%u ARG=%08lX idle=%d selected=%d\n", (unsigned)cmd, arg, card_idle ? 1 : 0, card_selected ? 1 : 0);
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
        case 58: // CMD58: READ_OCR, SDHC/high-capacity
            queue_byte(card_idle ? 0x01 : 0x00);
            queue_byte(0x40); queue_byte(0xFF); queue_byte(0x80); queue_byte(0x00);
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
                const unsigned long c_size = card_sectors >= 1024 ?
                    ((card_sectors / 1024) - 1) : 0;
                register_buffer[0] = 0x40; // CSD structure v2 (SDHC)
                register_buffer[1] = 0x0E;
                register_buffer[2] = 0x00;
                register_buffer[3] = 0x32;
                register_buffer[4] = 0x5B;
                register_buffer[5] = 0x59;
                register_buffer[7] = (unsigned char)((c_size >> 16) & 0x3F);
                register_buffer[8] = (unsigned char)(c_size >> 8);
                register_buffer[9] = (unsigned char)c_size;
                register_buffer[10] = 0x7F;
                register_buffer[11] = 0x80;
                register_buffer[12] = 0x0A;
                register_buffer[13] = 0x40;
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
            if (card_idle || !seek_sector(arg) ||
                fread(sector_buffer, 1, sizeof(sector_buffer), card_image) != sizeof(sector_buffer))
            {
                queue_byte(card_idle ? 0x01 : 0x04);
                break;
            }
            queue_byte(0x00);
            queue_read_block(arg);
            break;
        case 18: // CMD18: READ_MULTIPLE_BLOCK
            if (card_idle || arg >= card_sectors || !seek_sector(arg))
            {
                queue_byte(card_idle ? 0x01 : 0x04);
                break;
            }
            queue_byte(0x00);
            multi_read_sector = arg;
            multi_read_active = queue_read_block(multi_read_sector++);
            break;
        case 25: // CMD25: WRITE_MULTIPLE_BLOCK
            if (card_idle || !card_image || arg >= card_sectors)
            {
                queue_byte(card_idle ? 0x01 : 0x04);
                break;
            }
            queue_byte(0x00);
            write_sector = arg;
            multi_write_active = true;
            awaiting_write_token = true;
            receiving_write_data = false;
            sector_write_pos = write_crc_bytes = 0;
            break;
        case 24: // CMD24: WRITE_BLOCK
            if (card_idle || !card_image || arg >= card_sectors)
            {
                queue_byte(card_idle ? 0x01 : 0x04);
                break;
            }
            queue_byte(0x00);
            write_sector = arg;
            multi_write_active = false;
            awaiting_write_token = true;
            receiving_write_data = false;
            sector_write_pos = write_crc_bytes = 0;
            break;
        default:
            queue_byte((unsigned char)((card_idle ? 0x01 : 0x00) | 0x04));
            break;
        }
    }

    static bool automap_on_address(unsigned address)
    {
        switch (address & 0xFFFF)
        {
        case 0x0000:
        case 0x0008:
        case 0x0038:
        case 0x0066:
        case 0x04C6:
        case 0x0562:
            return true;
        default:
            return (address & 0xFF00) == 0x3D00;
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
    mapcond = false;
    pending_mapcond = false;
    pending_automapped = false;
    pending_m1_update = false;
    bank = 0;
    divmmc_debug_reads = 0;
    divmmc_debug_ram_reads = 0;
    divmmc_debug_ram_writes = 0;
    divmmc_debug_sd_bytes = 0;
    divmmc_debug_sram_watch = 0;
    divmmc_debug_bus_trace = 0;
    divmmc_mbr_post_inir_trace = false;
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

    printf("[DIVMMC] RESET model=%d enabled=%d ROM=%s rom_loaded=%d Image=%s image_open=%d sectors=%lu\n",
        (int)conf.mem_model, enabled ? 1 : 0, rom_path, rom_loaded ? 1 : 0,
        image_path, card_image ? 1 : 0, card_sectors);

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

void divmmc_debug_mbr_post_inir_begin(unsigned pc, unsigned hl, unsigned bank_value)
{
    divmmc_mbr_post_inir_reads = 0;
    divmmc_mbr_post_inir_trace = true;
    printf("[DIVMMC] MBR-POST-INIR-BEGIN PC=%04X HL=%04X BANK=%u CONMEM=%d MAPRAM=%d AUTOMAP=%d MAPCOND=%d\\n",
        pc & 0xFFFF, hl & 0xFFFF, (unsigned)bank_value,
        conmem ? 1 : 0, mapram ? 1 : 0, automapped ? 1 : 0, mapcond ? 1 : 0);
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
    if (!mapped() || address >= 0x4000)
        return false;

    const bool rom_read = address < DIVMMC_ROM_SIZE && !mapram;
    if (rom_read)
        value = rom[address];
    else
    {
        const unsigned page = ram_bank(address);
        const unsigned offset = address & (DIVMMC_BANK_SIZE - 1);
        value = ram[page][offset];
        // MBR is staged by the ROM at 3E00-3FFF. Log its subsequent reads
        // with the actual SRAM page and DivMMC mapping state.
        if (divmmc_mbr_post_inir_trace &&
            address >= 0x3E00 && address <= 0x3FFF &&
            divmmc_mbr_post_inir_reads < 512)
        {
            printf("[DIVMMC] MBR-POST-INIR-READ n=%u ADDR=%04X PAGE=%u OFFSET=%04X VALUE=%02X BANK=%u CONMEM=%d MAPRAM=%d AUTOMAP=%d MAPCOND=%d\n",
                divmmc_mbr_post_inir_reads++, address & 0xFFFF,
                page, offset, value, (unsigned)bank,
                conmem ? 1 : 0, mapram ? 1 : 0,
                automapped ? 1 : 0, mapcond ? 1 : 0);
        }
        if (address >= 0x3415 && address <= 0x3417 && divmmc_debug_sram_watch < 256)
        {
            printf("[DIVMMC] SRAM-WATCH READ addr=%04X page=%u offset=%04X value=%02X BANK=%u CONMEM=%d MAPRAM=%d AUTOMAP=%d\n",
                address, page, offset, value, (unsigned)bank, conmem ? 1 : 0,
                mapram ? 1 : 0, automapped ? 1 : 0);
            ++divmmc_debug_sram_watch;
        }
        if (divmmc_debug_ram_reads < 64)
        {
            printf("[DIVMMC] SRAM READ addr=%04X page=%u offset=%04X value=%02X CONMEM=%d MAPRAM=%d BANK=%u\n",
                address & 0xFFFF, page, offset, value, conmem ? 1 : 0, mapram ? 1 : 0, (unsigned)bank);
            ++divmmc_debug_ram_reads;
        }
    }
    if (((address >= 0x0080 && address <= 0x0086) ||
         (address >= 0x3415 && address <= 0x3417)) &&
        divmmc_debug_bus_trace < 64)
    {
        printf("[DIVMMC] BUS-READ addr=%04X value=%02X src=%s page=%u bank=%u CONMEM=%d MAPRAM=%d AUTOMAP=%d\n",
            address & 0xFFFF, value, rom_read ? "ROM" : "RAM",
            rom_read ? 0U : (address < DIVMMC_ROM_SIZE ? 3U : ram_bank(address)),
            (unsigned)bank, conmem ? 1 : 0, mapram ? 1 : 0, automapped ? 1 : 0);
        ++divmmc_debug_bus_trace;
    }
    if (divmmc_debug_reads < 48)
    {
        printf("[DIVMMC] MEM R%02u %04X=%02X src=%s bank=%u\n",
            divmmc_debug_reads, address & 0xFFFF, value,
            rom_read ? "ROM" : "RAM", (unsigned)bank);
        ++divmmc_debug_reads;
    }
    return true;
}

bool divmmc_mem_write(unsigned address, unsigned char value)
{
    if (!mapped() || address >= 0x4000)
        return false;

    if (address < DIVMMC_ROM_SIZE)
    {
        // The ROM window is read-only. In MAPRAM mode page 3 replaces the
        // ROM, but remains write-protected by the DivMMC hardware.
        return true;
    }
    else
    {
        // MAPRAM also write-protects page 3 when selected in the upper window.
        const unsigned page = ram_bank(address);
        if (mapram && page == 3)
            return true;
        ram[page][address - DIVMMC_ROM_SIZE] = value;
        if (address >= 0x3E00 && address <= 0x3FFF)
        {
            static unsigned mbr_write_count = 0;
            if (mbr_write_count < 512)
            {
                printf("[DIVMMC] MBR-SRAM-WRITE n=%u ADDR=%04X PAGE=%u OFFSET=%04X VALUE=%02X BANK=%u CONMEM=%d MAPRAM=%d AUTOMAP=%d MAPCOND=%d\\n",
                    mbr_write_count++, address & 0xFFFF, page,
                    address - DIVMMC_ROM_SIZE, value, (unsigned)bank,
                    conmem ? 1 : 0, mapram ? 1 : 0,
                    automapped ? 1 : 0, mapcond ? 1 : 0);
            }
        }
        if (address >= 0x3415 && address <= 0x3417 && divmmc_debug_sram_watch < 256)
        {
            printf("[DIVMMC] SRAM-WATCH WRITE addr=%04X page=%u offset=%04X value=%02X BANK=%u CONMEM=%d MAPRAM=%d AUTOMAP=%d\n",
                address, page, address - DIVMMC_ROM_SIZE, value, (unsigned)bank,
                conmem ? 1 : 0, mapram ? 1 : 0, automapped ? 1 : 0);
            ++divmmc_debug_sram_watch;
        }
    }
    if (((address >= 0x0080 && address <= 0x0086) ||
         (address >= 0x3415 && address <= 0x3417)) &&
        divmmc_debug_bus_trace < 64)
    {
        printf("[DIVMMC] BUS-WRITE addr=%04X value=%02X page=%u bank=%u CONMEM=%d MAPRAM=%d AUTOMAP=%d\n",
            address & 0xFFFF, value, ram_bank(address), (unsigned)bank,
            conmem ? 1 : 0, mapram ? 1 : 0, automapped ? 1 : 0);
        ++divmmc_debug_bus_trace;
    }
    if (divmmc_debug_ram_writes < 64)
    {
        printf("[DIVMMC] SRAM WRITE addr=%04X value=%02X page=%u CONMEM=%d MAPRAM=%d BANK=%u\n",
            address & 0xFFFF, value, ram_bank(address),
            conmem ? 1 : 0, mapram ? 1 : 0, (unsigned)bank);
        ++divmmc_debug_ram_writes;
    }
    return true;
}

void divmmc_m1_pre_fetch(unsigned address)
{
    pending_m1_update = false;
    if (!enabled)
        return;

    address &= 0xFFFF;

    // EPM3256 reference logic (microdrv/DivMMC/3256/divmmc.vhd):
    //   mapcond <= mapterm or map3DXX or (mapcond and map1F00);
    //   automap <= mapcond or map3DXX;
    // Both assignments use OLD flip-flop values. Stage the next state here;
    // z80_main.inl commits it at the MREQ falling-edge point, before xm()
    // resolves the opcode read in this M1 cycle.
    const bool map3dxx = (address & 0xFF00) == 0x3D00;
    const bool mapterm = automap_on_address(address);
    const bool map1f00 = !(address >= 0x1FF8 && address <= 0x1FFF);

    pending_mapcond = mapterm || map3dxx || (mapcond && map1f00);
    pending_automapped = mapcond || map3dxx;
    pending_m1_update = true;

    if (address == 0x0000 && mapterm && !mapcond)
        printf("[DIVMMC] AUTOMAP trigger PC=0000 MAPCOND_NEXT=1 AUTOMAP_NEXT=%d\n",
            pending_automapped ? 1 : 0);
}

void divmmc_debug_trace_state(unsigned address)
{
    static unsigned trace_count = 0;
    address &= 0xFFFF;
    if (trace_count >= 256)
        return;
    if (!((address >= 0x0070 && address <= 0x0085) ||
          (address >= 0x3400 && address <= 0x3430) ||
          (address >= 0x3DF4 && address <= 0x3DFF)))
        return;
    printf("[DIVMMC] TRACE-STATE PC=%04X CONMEM=%d MAPRAM=%d AUTOMAPPED=%d BANK=%u MAPPED=%d\n",
        address, conmem ? 1 : 0, mapram ? 1 : 0, automapped ? 1 : 0,
        bank, mapped() ? 1 : 0);
    ++trace_count;
}

void divmmc_m1_post_fetch()
{
    if (!pending_m1_update)
        return;

    mapcond = pending_mapcond;
    automapped = pending_automapped;
    pending_m1_update = false;
}

void divmmc_sd_select(unsigned char value)
{
    const bool selected = (value & 0x03) == 0x02; // Card select is encoded as %10 in A1:A0.
    if (selected == card_selected)
        return;

    // Preserve SPI transaction state before deselecting the card. This is
    // especially useful for diagnosing an interrupted CMD17 data transfer:
    // response_pos/response_size show exactly how many queued bytes the host
    // consumed before raising CS.
    if (!selected)
    {
        printf("[DIVMMC] SD DESELECT value=%02X cmd_bytes=%u response_pos=%u response_size=%u remaining=%u multi_read=%d multi_sector=%lu write=%d\n",
            value, command_size, response_pos, response_size,
            response_size >= response_pos ? response_size - response_pos : 0,
            multi_read_active ? 1 : 0, multi_read_sector,
            receiving_write_data ? 1 : 0);
    }

    card_selected = selected;
    printf("[DIVMMC] SD CS=%d value=%02X idle=%d sectors=%lu\n",
        card_selected ? 1 : 0, value, card_idle ? 1 : 0, card_sectors);
    command_size = response_size = response_pos = 0;
    awaiting_write_token = receiving_write_data = false;
    multi_read_active = multi_write_active = false;
}

void divmmc_sd_write(unsigned char value)
{
    if (!enabled || !card_selected || !card_image)
        return;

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
            command[command_size++] = value;
        return;
    }

    command[command_size++] = value;
    if (command_size == sizeof(command))
    {
        execute_command();
        command_size = 0;
    }
}

unsigned char divmmc_sd_read()
{
    if (!enabled || !card_selected)
        return 0xFF;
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
    if (divmmc_debug_sd_bytes < 160)
    {
        printf("[DIVMMC] SD RX[%u]=%02X remaining=%u multi_read=%d\n",
            divmmc_debug_sd_bytes, value, response_size - response_pos, multi_read_active ? 1 : 0);
        ++divmmc_debug_sd_bytes;
    }
    return value;
}
