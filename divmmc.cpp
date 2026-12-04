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

    static bool enabled = false; // DivMMC SD interface
    static bool divide_active = false; // classic DivIDE ATA interface
    static bool memory_enabled() { return enabled || divide_active; }
    static bool conmem = false;
    static bool mapram = false;
    static bool eprom_enabled = false; // MicroDRV EPROM jumper input
    // MicroDRV Divide automapper: independent retained mapcond and ROMCS state.
    static bool automapped = false;
    static bool mapcond = false;
    // Last M1 /MREQ falling-edge transition, retained only for trace reporting.
    static bool m1_state_pending = false;
    // ZEsarUX-compatible delayed automap transitions around M1 opcode fetch.
    static bool m1_map_after_fetch = false;
    static bool m1_unmap_after_fetch = false;
    static bool m1_was_automapped = false;
    static bool m1_is_automapped = false;
    static unsigned map_trigger_address = 0;
    static unsigned unmap_trigger_address = 0;
    static unsigned automap_transition_log_count = 0;
    // DivIDE cold-boot trace: capture the ROM's decision path before it returns to the host ROM.
    static unsigned divide_boot_trace_count = 0;
    static unsigned divide_boot_marker_reads = 0;
    static bool history_dump_requested = false;
    static unsigned char bank = 0;
    static bool divmmc_mbr_post_inir_trace = false;
    // Trace CPU reads of the FAT32 BPB in the LBA-128 boot-sector buffer.
    static bool divmmc_bpb_trace_active = false;
    static unsigned divmmc_bpb_trace_reads = 0;
    // Trace CPU reads from the FAT32 root-directory cluster (LBA 8320).
    static bool divmmc_rootdir_trace_active = false;
    static unsigned divmmc_rootdir_trace_reads = 0;
    // Trace ROM-side filesystem initialization after the FAT32 root sector is loaded.
    static bool divmmc_fs_init_trace_active = false;
    static unsigned divmmc_fs_init_trace_reads = 0;
    // Trace actual DivMMC ROM fetches around filesystem-init return to caller.
    static unsigned divmmc_fs_rom_trace_reads = 0;
    // Trace post-ESXDOS execution at the Z80 M1 boundary, including RAM code
    // and the first instructions after the DivMMC automap exit.
    static bool divmmc_post_esx_m1_trace_active = false;
    static bool divmmc_post_esx_saw_automap_exit = false;
    static unsigned divmmc_post_esx_m1_trace_count = 0;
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

    // Keep DivMMC firmware and SRAM in one physical backing region.
    // ZX-Uno's ZEsarUX DiviFace reserves the first 64 KiB for firmware and
    // starts its RAM immediately afterwards. Project131 models the
    // MicroDRV 64 x 8 KiB SRAM geometry in that same contiguous layout.
    static const unsigned DIVMMC_FIRMWARE_ALLOCATED_SIZE = 64 * 1024;
    static const unsigned DIVMMC_SRAM_SIZE =
        DIVMMC_BANK_COUNT * DIVMMC_BANK_SIZE;
    // SRAM contents survive CPU RESET; initialize once per emulator process.
    static bool divmmc_memory_initialized = false;
    static unsigned char divmmc_memory[
        DIVMMC_FIRMWARE_ALLOCATED_SIZE + DIVMMC_SRAM_SIZE];

    static unsigned char* divmmc_rom()
    {
        return divmmc_memory;
    }

    static unsigned char* divmmc_ram()
    {
        return divmmc_memory + DIVMMC_FIRMWARE_ALLOCATED_SIZE;
    }

    struct SdCardState
    {
        FILE* image = nullptr;
        unsigned long sectors = 0;
        bool high_capacity = false; // SDHC uses sector addresses; SDSC uses byte addresses.
        bool idle = true;
        bool app_command = false;
        unsigned acmd41_attempts = 0;
        unsigned char command[6] = {};
        unsigned command_size = 0;
        unsigned command_start_pc = 0;
        unsigned last_sd_io_pc = 0;
        unsigned response_first_read_pc = 0;
        unsigned response_last_read_pc = 0;
        unsigned char response[520] = {};
        unsigned response_size = 0;
        unsigned response_pos = 0;
        unsigned response_read_count = 0;
        unsigned response_empty_read_count = 0;
        unsigned char response_prefix[8] = {};
        unsigned char response_tail[4] = {};
        unsigned char sector_buffer[512] = {};
        unsigned char register_buffer[16] = {};
        unsigned sector_write_pos = 0;
        unsigned write_crc_bytes = 0;
        unsigned long write_sector = 0;
        bool awaiting_write_token = false;
        bool receiving_write_data = false;
        bool multi_read_active = false;
        bool multi_write_active = false;
        unsigned long multi_read_sector = 0;
    };
    static SdCardState sd_cards[2];
    static unsigned active_card = 0;
    static bool card_selected = false;
    static bool cs0_selected = false;
    static bool cs1_selected = false;
    static bool invalid_cs_selected = false;

    // MicroDRV 3256/divmmc.vhd SPI shifter state.
    static unsigned char spi_to_sd_byte = 0xFF;
    static unsigned char spi_from_sd_byte = 0xFF;
    static unsigned char spi_to_cpu_byte = 0xFF;
    static unsigned char spi_tstate = 0;
    static unsigned char spi_miso_shift = 0xFF;
    static unsigned char spi_mosi_accum = 0;
    static unsigned spi_transfer_pc = 0;
    enum DivmmcSpiState { SPI_IDLE, SPI_SAMPLE, SPI_TRANSMIT };
    static DivmmcSpiState spi_state = SPI_IDLE;
    static unsigned long long spi_last_time = 0;
    static bool spi_time_initialized = false;



    // Reset one physical SD card before the active-card alias macros are
    // defined below. Keeping member access here avoids macro substitution in
    // expressions such as card.app_command.
    static void reset_sd_card_state(SdCardState& card)
    {
        if (card.image)
        {
            fclose(card.image);
            card.image = nullptr;
        }
        card.sectors = 0;
        card.high_capacity = false;
        card.idle = true;
        card.app_command = false;
        card.acmd41_attempts = 0;
        card.command_size = card.command_start_pc = card.last_sd_io_pc = 0;
        card.response_first_read_pc = card.response_last_read_pc = 0;
        card.response_size = card.response_pos = 0;
        card.response_read_count = card.response_empty_read_count = 0;
        memset(card.response_prefix, 0, sizeof(card.response_prefix));
        memset(card.response_tail, 0, sizeof(card.response_tail));
        card.sector_write_pos = card.write_crc_bytes = 0;
        card.write_sector = card.multi_read_sector = 0;
        card.awaiting_write_token = card.receiving_write_data = false;
        card.multi_read_active = card.multi_write_active = false;
    }

    // Reset only the in-flight SPI command/data transaction when a card
    // is selected. Preserve the mounted image and card initialization state.
    static void reset_sd_transaction_state(SdCardState& card, unsigned pc)
    {
        // APP_CMD is a card-level latch: CMD55 may be followed by
        // ACMD41 after CS is toggled, so it must survive deselect/reselect.
        card.command_size = 0;
        card.command_start_pc = 0;
        card.response_size = card.response_pos = 0;
        card.response_read_count = card.response_empty_read_count = 0;
        memset(card.response_prefix, 0, sizeof(card.response_prefix));
        memset(card.response_tail, 0, sizeof(card.response_tail));
        card.awaiting_write_token = false;
        card.receiving_write_data = false;
        card.sector_write_pos = card.write_crc_bytes = 0;
        card.multi_read_active = false;
        card.multi_write_active = false;
        card.last_sd_io_pc = pc;
    }

    // Keep the existing SD protocol engine byte-for-byte, but give each
    // physical E7 chip-select line its own independent card state.
    #define card_image (sd_cards[active_card].image)
    #define card_sectors (sd_cards[active_card].sectors)
    #define card_high_capacity (sd_cards[active_card].high_capacity)
    #define card_idle (sd_cards[active_card].idle)
    #define app_command (sd_cards[active_card].app_command)
    #define acmd41_attempts (sd_cards[active_card].acmd41_attempts)
    #define command (sd_cards[active_card].command)
    #define command_size (sd_cards[active_card].command_size)
    #define command_start_pc (sd_cards[active_card].command_start_pc)
    #define last_sd_io_pc (sd_cards[active_card].last_sd_io_pc)
    #define response_first_read_pc (sd_cards[active_card].response_first_read_pc)
    #define response_last_read_pc (sd_cards[active_card].response_last_read_pc)
    #define response (sd_cards[active_card].response)
    #define response_size (sd_cards[active_card].response_size)
    #define response_pos (sd_cards[active_card].response_pos)
    #define response_read_count (sd_cards[active_card].response_read_count)
    #define response_empty_read_count (sd_cards[active_card].response_empty_read_count)
    #define response_prefix (sd_cards[active_card].response_prefix)
    #define response_tail (sd_cards[active_card].response_tail)
    #define sector_buffer (sd_cards[active_card].sector_buffer)
    #define register_buffer (sd_cards[active_card].register_buffer)
    #define sector_write_pos (sd_cards[active_card].sector_write_pos)
    #define write_crc_bytes (sd_cards[active_card].write_crc_bytes)
    #define write_sector (sd_cards[active_card].write_sector)
    #define awaiting_write_token (sd_cards[active_card].awaiting_write_token)
    #define receiving_write_data (sd_cards[active_card].receiving_write_data)
    #define multi_read_active (sd_cards[active_card].multi_read_active)
    #define multi_write_active (sd_cards[active_card].multi_write_active)
    #define multi_read_sector (sd_cards[active_card].multi_read_sector)

    // DivMMC maps the 16 KiB window as two 8 KiB halves:
    // 0000-1FFF = ROM (or MAPRAM page 3), 2000-3FFF = selected SRAM page.
    // E3 bits 0-5 select the upper-half page; MAPRAM's lower half is fixed
    // to physical SRAM page 3 regardless of the selected bank.
    static unsigned ram_bank(unsigned address)
    {
        return (address & 0x2000) ? (bank & 0x3FU) : 3U;
    }

    // This is the state of the CPLD automap flip-flop after the latest
    // falling edge of /MREQ. It is updated before the corresponding memory
    // read, exactly as the VHDL signal is.
    static bool automap_active()
    {
        return automapped;
    }

    // MicroDRV ROMCS is independent of the individual memory output enables.
    static bool romcs_asserted()
    {
        return memory_enabled() && (conmem ||
            (automap_active() && (!eprom_enabled || mapram)));
    }

    // Active-low MicroDRV ROMOE equation, reduced for addresses 0000-1FFF.
    static bool rom_output_enabled(unsigned address)
    {
        return memory_enabled() && address < DIVMMC_ROM_SIZE &&
            (conmem || (automap_active() && !mapram && !eprom_enabled));
    }

    // Active-low MicroDRV RAMOE equation for both 8 KiB halves.
    static bool ram_output_enabled(unsigned address)
    {
        if (!memory_enabled() || address >= 0x4000)
            return false;

        if (address < DIVMMC_ROM_SIZE)
            return !conmem && mapram && automap_active();

        return conmem ||
            (automap_active() && (!eprom_enabled || mapram));
    }

    // Active-low MicroDRV ROMWR equation.
    static bool rom_write_enabled(unsigned address)
    {
        return memory_enabled() && address < DIVMMC_ROM_SIZE &&
            eprom_enabled && conmem;
    }

    // Active-low MicroDRV RAMWR equation, including MAPRAM page-3 protection.
    static bool ram_write_enabled(unsigned address)
    {
        if (!memory_enabled() || address < DIVMMC_ROM_SIZE || address >= 0x4000)
            return false;

        const unsigned page = ram_bank(address);
        // Direct translation of MicroDRV 3256/divmmc.vhd RAMWR:
        // with CONMEM=0, MAPRAM=0 and EPROM fitted, RAMWR is inhibited
        // even in the upper 8 KiB window.
        return !(!conmem && mapram && page == 3) &&
            !(!conmem && !automap_active()) &&
            !(!conmem && eprom_enabled && !mapram);
    }

    static bool load_rom(const char* section, const char* default_path,
        char* loaded_path, size_t loaded_path_size)
    {
        char path[MAX_PATH];
        strncpy(path, default_path, sizeof(path) - 1);
        path[sizeof(path) - 1] = 0;
        GetPrivateProfileString(section, "ROM", default_path,
            path, sizeof(path), ininame);
        path[sizeof(path) - 1] = 0;
        if (loaded_path && loaded_path_size)
        {
            strncpy(loaded_path, path, loaded_path_size - 1);
            loaded_path[loaded_path_size - 1] = 0;
        }

        memset(divmmc_rom(), 0xFF, DIVMMC_ROM_SIZE);
        FILE* file = fopen(path, "rb");
        if (!file)
            return false;

        const size_t count = fread(divmmc_rom(), 1, DIVMMC_ROM_SIZE, file);
        const int extra = fgetc(file);
        fclose(file);

        if (count != DIVMMC_ROM_SIZE || extra != EOF)
        {
            memset(divmmc_rom(), 0xFF, DIVMMC_ROM_SIZE);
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
        // NCR/R1 belong to the command response, not to the data packet.
        // Subsequent CMD18 blocks therefore start directly with FE.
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
        response_read_count = response_empty_read_count = 0;
        memset(response_prefix, 0, sizeof(response_prefix));
        memset(response_tail, 0, sizeof(response_tail));

        switch (cmd)
        {
        case 0: // CMD0: GO_IDLE_STATE
            // A reset command aborts every in-flight data operation. Keep the
            // mounted image and card geometry, but discard pending read/write
            // streams and any stale response from the previous card state.
            card_idle = true;
            app_command = false;
            acmd41_attempts = 0;
            command_size = 0;
            response_size = response_pos = 0;
            awaiting_write_token = false;
            receiving_write_data = false;
            sector_write_pos = write_crc_bytes = 0;
            multi_read_active = false;
            multi_write_active = false;
            multi_read_sector = write_sector = 0;
            queue_byte(0x01);
            break;
        case 8: // CMD8: SEND_IF_COND (SD v2)
            // R7: one NCR byte, R1, then the four-byte interface condition.
            queue_byte(0xFF);
            queue_byte(card_idle ? 0x01 : 0x00);
            queue_byte((unsigned char)(arg >> 24));
            queue_byte((unsigned char)(arg >> 16));
            queue_byte((unsigned char)(arg >> 8));
            queue_byte((unsigned char)arg);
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
        case 58: // CMD58: READ_OCR.
            // R3 response order is NCR, R1, then the four OCR bytes.
            // OCR[31] is set after initialization; OCR[30] is CCS.
            queue_byte(0xFF);
            queue_byte(card_idle ? 0x01 : 0x00);
            queue_byte((card_idle ? 0x00 : 0x80) |
                (card_high_capacity ? 0x40 : 0x00));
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
            // CSD/CID response order: NCR, R1, data token, 16-byte register.
            queue_byte(0xFF);
            queue_byte(0x00);
            queue_byte(0xFE);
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
            // The CPLD output latch supplies the CMD12 stuff byte.
            queue_byte(0x00);
            break;
        case 17: // CMD17: READ_SINGLE_BLOCK
            // SDHC uses sector addresses; SDSC uses byte addresses.
            // queue_read_block() also performs I/O and must not be called here
            // after a separate seek/fread.
            {
                const unsigned long sector = card_high_capacity ? arg : (arg / 512);
                divmmc_bpb_trace_active = (sector == 128);
                divmmc_bpb_trace_reads = 0;
                divmmc_rootdir_trace_active = (sector == 8320);
                divmmc_rootdir_trace_reads = 0;
                if (sector == 8320)
                {
                    divmmc_fs_init_trace_active = true;
                    divmmc_fs_init_trace_reads = 0;
                }
                if (card_idle || (!card_high_capacity && (arg & 511)) || !seek_sector(sector) ||
                    fread(sector_buffer, 1, sizeof(sector_buffer), card_image) != sizeof(sector_buffer))
                {
                    queue_byte(card_idle ? 0x01 : 0x04);
                    printf("[DIVMMC] SD CMD17-FAIL ARG=%08lX SECTOR=%lu MODE=%s PC=%04X sectors=%lu\n",
                        arg, sector, card_high_capacity ? "SDHC" : "SDSC", command_start_pc & 0xFFFF, card_sectors);
                    break;
                }
            // The first byte returned after the command is NCR, followed by
            // R1 and the FE data token. The SPI shifter has no hidden NCR byte.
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
            // CMD18 begins with NCR and R1; later blocks begin directly at FE.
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

static void divmmc_spi_advance_to(unsigned long long now);

void divmmc_reset()
{
    // DivMMC is an external ZX bus device; allow it on standard Spectrum
    // models (including Pentagon) as well as ATM. The memory/M1 overlay
    // handlers below are model-independent; ATM-specific diagnostics remain
    // guarded at their call sites.
    // HDD Scheme selects the ATA backend; it must not force the DivIDE
    // memory/ROM interface on. Keep legacy behavior when the key is absent,
    // but allow [DIVIDE] Enabled=0 to select DivMMC independently.
    divide_active = GetPrivateProfileInt("DIVIDE", "Enabled",
        conf.ide_scheme == IDE_DIVIDE ? 1 : 0, ininame) != 0;
    enabled = !divide_active && GetPrivateProfileInt("DIVMMC", "Enabled", 0, ininame) != 0;
    conmem = false;
    // MAPRAM is a physical latch: the DivIDE specification says RESET does
    // not clear it. Keep the latch across Z80 resets; static initialization
    // still starts it cleared on emulator power-on.
    eprom_enabled = GetPrivateProfileInt(divide_active ? "DIVIDE" : "DIVMMC", "EPROM", 0, ininame) != 0;
    automapped = false;
    mapcond = false;
    m1_state_pending = false;
    m1_map_after_fetch = false;
    m1_unmap_after_fetch = false;
    m1_was_automapped = false;
    m1_is_automapped = false;
    map_trigger_address = unmap_trigger_address = 0;
    automap_transition_log_count = 0;
    divide_boot_trace_count = 0;
    divide_boot_marker_reads = 0;
    bank = 0;
    divmmc_mbr_post_inir_trace = false;
    report_bus_trace("RESET");
    rom_read_count = sram_write_count = 0;
    rom_write_ignored_count = sram_write_blocked_count = 0;
    divmmc_mbr_post_inir_reads = 0;
    if (!divmmc_memory_initialized)
    {
        memset(divmmc_memory, 0, sizeof(divmmc_memory));
        divmmc_memory_initialized = true;
    }
    char rom_path[MAX_PATH] = "";
    const bool rom_loaded = divide_active
        ? load_rom("DIVIDE", "esxdos-0.9.0-divide.bin", rom_path, sizeof(rom_path))
        : load_rom("DIVMMC", "esxdos.rom", rom_path, sizeof(rom_path));

    char image_path0[MAX_PATH] = "";
    char image_path1[MAX_PATH] = "";
    GetPrivateProfileString("DIVMMC", "Image", "", image_path0,
        sizeof(image_path0), ininame);
    GetPrivateProfileString("DIVMMC", "Image2", "", image_path1,
        sizeof(image_path1), ininame);
    image_path0[sizeof(image_path0) - 1] = 0;
    image_path1[sizeof(image_path1) - 1] = 0;

    // Reset and open each physical card independently. The legacy Image key
    // remains CS0; Image2 configures the second E7 chip-select (CS1).
    for (unsigned i = 0; i < 2; ++i)
    {
        SdCardState& card = sd_cards[i];
        reset_sd_card_state(card);

        const char* image_path = (i == 0) ? image_path0 : image_path1;
        if (enabled && image_path[0])
            card.image = fopen(image_path, "r+b");
        if (card.image)
        {
#ifdef _MSC_VER
            if (_fseeki64(card.image, 0, SEEK_END) == 0)
            {
                const __int64 image_bytes = _ftelli64(card.image);
                if (image_bytes > 0)
                    card.sectors = (unsigned long)(image_bytes / 512);
                _fseeki64(card.image, 0, SEEK_SET);
            }
#else
            if (fseeko(card.image, 0, SEEK_END) == 0)
            {
                const off_t image_bytes = ftello(card.image);
                if (image_bytes > 0)
                    card.sectors = (unsigned long)(image_bytes / 512);
                fseeko(card.image, 0, SEEK_SET);
            }
#endif
        }
        card.high_capacity = card.sectors > 4194304UL;
    }

    active_card = 0;
    spi_to_sd_byte = spi_from_sd_byte = spi_to_cpu_byte = 0xFF;
    spi_tstate = 0;
    spi_miso_shift = 0xFF;
    spi_mosi_accum = 0;
    spi_transfer_pc = 0;
    spi_state = SPI_IDLE;
    spi_last_time = 0;
    spi_time_initialized = false;
    printf("[STORAGE-IF] RESET model=%d DIVMMC=%d DIVIDE=%d EPROM=%d ROM=%s rom_loaded=%d CS0_Image=%s open=%d sectors=%lu type=%s CS1_Image=%s open=%d sectors=%lu type=%s\n",
        (int)conf.mem_model, enabled ? 1 : 0, divide_active ? 1 : 0, eprom_enabled ? 1 : 0,
        rom_path, rom_loaded ? 1 : 0,
        image_path0, sd_cards[0].image ? 1 : 0, sd_cards[0].sectors,
        sd_cards[0].high_capacity ? "SDHC" : "SDSC",
        image_path1, sd_cards[1].image ? 1 : 0, sd_cards[1].sectors,
        sd_cards[1].high_capacity ? "SDHC" : "SDSC");

    card_selected = false;
    cs0_selected = false;
    cs1_selected = false;
    invalid_cs_selected = false;
    active_card = 0;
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

bool divide_enabled()
{
    return divide_active;
}

void divmmc_write_control(unsigned char value)
{
    if (!memory_enabled())
        return;

    const bool old_conmem = conmem;
    const bool old_mapram = mapram;
    const unsigned char old_bank = bank;
    conmem = (value & 0x80) != 0;
    // MAPRAM is a hardware latch: software may set it, but only reset clears it.
    mapram = mapram || ((value & 0x40) != 0);
    // Original DivIDE has four 8 KiB RAM banks (BANK1:0).
    // DivMMC uses the extended six-bit bank field.
    bank = value & (divide_active ? 0x03 : 0x3F);
    if (old_conmem != conmem || old_mapram != mapram || old_bank != bank)
        printf("[%s] CONTROL value=%02X CONMEM=%d MAPRAM=%d BANK=%u mapped=%d\n",
            divide_active ? "DIVIDE" : "DIVMMC",
            value, conmem ? 1 : 0, mapram ? 1 : 0, (unsigned)bank, romcs_asserted() ? 1 : 0);
}

bool divmmc_mem_read(unsigned address, unsigned char& value)
{
    if (!memory_enabled() || address >= 0x4000)
        return false;

    // ROMOE and RAMOE are separate active-low outputs in MicroDRV.
    // Do not infer either output from ROMCS: EPROM and MAPRAM affect them
    // differently, especially when a write must fall through to Spectrum RAM.
    const bool rom_read = rom_output_enabled(address);
    const bool ram_read = ram_output_enabled(address);
    if (!rom_read && !ram_read)
        return false;

    if (rom_read) {
        value = divmmc_rom()[address];
        // Record only bytes fetched by the Z80 instruction stream. The
        // previous ROM-READ trace also captured indirect data reads and
        // exhausted its cap before the post-init caller/exit path.
        // Z80 PC has already advanced by one when this memory callback runs.
        // The ESXDOS post-splash path contains a long delay loop at
        // 0107-010E. Logging every opcode there exhausts the trace budget
        // before execution reaches the code following the delay. Sample
        // that loop once per BC low-byte rollover, but keep full opcode
        // tracing everywhere else so the exit path remains visible.
        const bool fs_init_opcode_fetch =
            ((address + 1) & 0xFFFF) == (cpu.pc & 0xFFFF);
        const bool fs_init_delay_loop =
            address >= 0x0107 && address <= 0x010E;
        const bool fs_init_delay_sample =
            address == 0x0107 && ((cpu.bc & 0x00FF) == 0);
        // The first-run SRAM clear is a long LDDR loop at 0137-0138.
        // Do not let its repeated opcodes consume the cold-boot decision trace.
        const bool fs_init_sram_clear_loop =
            address == 0x0137 || address == 0x0138 ||
            address == 0x0147 || address == 0x0148;
        const bool divide_boot_opcode =
            divide_active && fs_init_opcode_fetch &&
            address >= 0x0100 && address <= 0x0280 &&
            (!fs_init_delay_loop || fs_init_delay_sample) &&
            !fs_init_sram_clear_loop;
        if (divide_boot_opcode && divide_boot_trace_count < 512)
        {
            printf("[DIVIDE-BOOT] FETCH PC=%04X OP=%02X A=%02X F=%02X BC=%04X DE=%04X HL=%04X IX=%04X IY=%04X SP=%04X\n",
                address & 0xFFFF, value, cpu.a, cpu.f,
                cpu.bc & 0xFFFF, cpu.de & 0xFFFF, cpu.hl & 0xFFFF,
                cpu.ix & 0xFFFF, cpu.iy & 0xFFFF, cpu.sp & 0xFFFF);
            ++divide_boot_trace_count;
        }
        if (divmmc_fs_init_trace_active && fs_init_opcode_fetch &&
            (!fs_init_delay_loop || fs_init_delay_sample) &&
            divmmc_fs_rom_trace_reads < 32768)
        {
            printf("[DIVMMC] FS-INIT-ROM-FETCH ADDR=%04X BYTE=%02X PC=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X IX=%04X IY=%04X SP=%04X BANK=%u CONMEM=%d AUTOMAP=%d MAPCOND=%d\n",
                address & 0xFFFF, value, cpu.pc & 0xFFFF,
                cpu.a, cpu.f, cpu.bc & 0xFFFF, cpu.de & 0xFFFF,
                cpu.hl & 0xFFFF, cpu.ix & 0xFFFF, cpu.iy & 0xFFFF,
                cpu.sp & 0xFFFF, (unsigned)bank, conmem ? 1 : 0,
                automapped ? 1 : 0, mapcond ? 1 : 0);
            ++divmmc_fs_rom_trace_reads;
        }
        // Keep the ROM's original BOOT_ERR -> KBD_SPACE -> JUMP2ZX path.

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
        value = divmmc_ram()[page * DIVMMC_BANK_SIZE + offset];
        if (divide_active && address == 0x2D42 && divide_boot_marker_reads < 16)
        {
            printf("[DIVIDE-BOOT] MARKER-READ ADDR=2D42 VALUE=%02X PAGE=%u BANK=%u PC=%04X A=%02X F=%02X SP=%04X\n",
                value, page, (unsigned)bank, cpu.pc & 0xFFFF,
                cpu.a, cpu.f, cpu.sp & 0xFFFF);
            ++divide_boot_marker_reads;
        }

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
        if (divmmc_bpb_trace_active && address >= 0x2D0B && address <= 0x2D59 &&
            divmmc_bpb_trace_reads < 96)
        {
            printf("[DIVMMC] BPB-FIELD-READ ADDR=%04X OFFSET=%02X PAGE=%u VALUE=%02X BANK=%u PC=%04X\n",
                address & 0xFFFF, (address - 0x2D00) & 0xFF, page, value,
                (unsigned)bank, cpu.pc & 0xFFFF);
            ++divmmc_bpb_trace_reads;
        }
        // The root-directory sector is mapped in SRAM page 1. Page 0
        // contains executable code at the same CPU addresses and must not
        // contaminate this data trace.
        if (divmmc_rootdir_trace_active && page == 1 &&
            address >= 0x2600 && address <= 0x27FF &&
            divmmc_rootdir_trace_reads < 512)
        {
            printf("[DIVMMC] ROOTDIR-DATA-READ ADDR=%04X OFFSET=%03X PAGE=%u VALUE=%02X BANK=%u PC=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X\n",
                address & 0xFFFF, address - 0x2600, page, value,
                (unsigned)bank, cpu.pc & 0xFFFF, cpu.a, cpu.f,
                cpu.bc & 0xFFFF, cpu.de & 0xFFFF, cpu.hl & 0xFFFF,
                cpu.sp & 0xFFFF);
            ++divmmc_rootdir_trace_reads;
        }
        // Follow ROM execution through FAT32 volume setup and the first
        // directory/path lookup. This is read-only instrumentation.
        if (divmmc_fs_init_trace_active &&
            cpu.pc >= 0x0E87 && cpu.pc <= 0x16FF &&
            divmmc_fs_init_trace_reads < 1024)
        {
            printf("[DIVMMC] FS-INIT-MEM-READ ADDR=%04X PAGE=%u OFFSET=%04X VALUE=%02X BANK=%u PC=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X IX=%04X IY=%04X SP=%04X\n",
                address & 0xFFFF, page, offset, value, (unsigned)bank,
                cpu.pc & 0xFFFF, cpu.a, cpu.f, cpu.bc & 0xFFFF,
                cpu.de & 0xFFFF, cpu.hl & 0xFFFF, cpu.ix & 0xFFFF,
                cpu.iy & 0xFFFF, cpu.sp & 0xFFFF);
            ++divmmc_fs_init_trace_reads;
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
    if (!memory_enabled() || address >= 0x4000)
        return false;

    // ROMWR only programs the DivMMC ROM with EPROM and CONMEM asserted.
    // Otherwise the CPLD does not consume the write; let the host memory
    // implementation handle the underlying Spectrum RAM.
    if (address < DIVMMC_ROM_SIZE)
    {
        if (!rom_write_enabled(address))
        {
            if (romcs_asserted())
                ++rom_write_ignored_count;
            return false;
        }

        divmmc_rom()[address] = value;
        return true;
    }

    const unsigned page = ram_bank(address);
    const unsigned offset = address & (DIVMMC_BANK_SIZE - 1);

    // A disabled RAMWR leaves the host RAM write visible on the bus.
    if (!ram_write_enabled(address))
    {
        if (romcs_asserted())
            ++sram_write_blocked_count;
        return false;
    }

    divmmc_ram()[page * DIVMMC_BANK_SIZE + offset] = value;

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

bool divmmc_debug_mem_write(unsigned address, unsigned char value)
{
    if (!memory_enabled() || address >= 0x4000)
        return false;

    const bool rom_read = rom_output_enabled(address);
    const bool ram_read = ram_output_enabled(address);
    if (!rom_read && !ram_read)
        return false;

    // Match divmmc_mem_read(): ROM has priority when both outputs are enabled.
    // MAPRAM exposes physical SRAM page 3 in the lower 8 KiB window.
    if (rom_read)
    {
        divmmc_rom()[address] = value;
    }
    else
    {
        const unsigned page = ram_bank(address);
        const unsigned offset = address & (DIVMMC_BANK_SIZE - 1);
        divmmc_ram()[page * DIVMMC_BANK_SIZE + offset] = value;
    }
    return true;
}

void divmmc_m1_pre_fetch(unsigned address)
{
    if (!memory_enabled())
        return;

    address &= 0xFFFF;
    m1_state_pending = false;
    m1_map_after_fetch = false;
    m1_unmap_after_fetch = false;

    const bool map_entry =
        address == 0x0000 || address == 0x0008 ||
        address == 0x0038 || address == 0x0066 ||
        address == 0x04C6 || address == 0x0562;
    const bool map_3dxx = address >= 0x3D00 && address <= 0x3DFF;
    const bool unmap_exit = address >= 0x1FF8 && address <= 0x1FFF;

    const bool old_automapped = automapped;

    // Match ZEsarUX diviface_pre_opcode_fetch()/post_opcode_fetch():
    // 3Dxx pages immediately before the opcode fetch; vector/tape entry
    // points and 1FF8-1FFF exits change mapping only after that opcode
    // has been fetched. Applying all transitions before xm() changes which
    // memory supplies the trigger instruction and breaks ESXDOS startup.
    // Classic DivIDE only automaps when an EPROM/EEPROM is fitted
    // (EPROM config input is active-low in this model) or MAPRAM is latched.
    // Without either condition, entry-point fetches must leave Spectrum ROM
    // visible and must not expose the interface RAM.
    const bool automap_permitted = !eprom_enabled || mapram;
    if (!automapped && automap_permitted)
    {
        if (map_3dxx)
        {
            automapped = true;
            mapcond = true;
        }
        else if (map_entry)
        {
            m1_map_after_fetch = true;
        }
    }

    if (automapped && unmap_exit)
        m1_unmap_after_fetch = true;

    m1_was_automapped = old_automapped;
    m1_is_automapped = m1_map_after_fetch ? true :
        (m1_unmap_after_fetch ? false : automapped);
    m1_state_pending = true;

    if (divmmc_post_esx_m1_trace_active &&
        divmmc_post_esx_m1_trace_count < 4096)
    {
        printf("[DIVMMC] POST-ESX-M1 n=%u ADDR=%04X PC=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X IX=%04X IY=%04X SP=%04X BANK=%u CONMEM=%d MAPRAM=%d AUTOMAP=%d MAPCOND=%d EXIT-SEEN=%d\n",
            ++divmmc_post_esx_m1_trace_count, address & 0xFFFF,
            cpu.pc & 0xFFFF, cpu.a, cpu.f, cpu.bc & 0xFFFF,
            cpu.de & 0xFFFF, cpu.hl & 0xFFFF, cpu.ix & 0xFFFF,
            cpu.iy & 0xFFFF, cpu.sp & 0xFFFF, (unsigned)bank,
            conmem ? 1 : 0, mapram ? 1 : 0, automapped ? 1 : 0,
            mapcond ? 1 : 0, divmmc_post_esx_saw_automap_exit ? 1 : 0);
    }

    if (map_3dxx || map_entry)
        map_trigger_address = address;
    if (unmap_exit)
        unmap_trigger_address = address;
}

void divmmc_m1_post_fetch()
{
    if (!memory_enabled() || !m1_state_pending)
        return;

    if (m1_map_after_fetch)
    {
        automapped = true;
        mapcond = true;
    }
    if (m1_unmap_after_fetch)
    {
        automapped = false;
        mapcond = false;
    }
    m1_is_automapped = automapped;

    if (!m1_was_automapped && m1_is_automapped)
    {
        if (automap_transition_log_count < 256)
        {
            printf("[DIVMMC] AUTOMAP-SET ZESARUX M1 TRIGGER=%04X PC=%04X MAPRAM=%d EPROM=%d\n",
                map_trigger_address & 0xFFFF, cpu.pc & 0xFFFF,
                mapram ? 1 : 0, eprom_enabled ? 1 : 0);
            ++automap_transition_log_count;
        }
    }
    else if (m1_was_automapped && !m1_is_automapped)
    {
        if (automap_transition_log_count < 256)
        {
            printf("[DIVMMC] AUTOMAP-CLEAR ZESARUX M1 EXIT=%04X PC=%04X\n",
                unmap_trigger_address & 0xFFFF, cpu.pc & 0xFFFF);
            ++automap_transition_log_count;
        }
        report_bus_trace("AUTOMAP-EXIT");
        if (divmmc_post_esx_m1_trace_active)
            divmmc_post_esx_saw_automap_exit = true;
        history_dump_requested = true;
    }

    m1_map_after_fetch = false;
    m1_unmap_after_fetch = false;
    m1_state_pending = false;
}

void divmmc_debug_trace_state(unsigned address)
{
    (void)address;
}

bool divmmc_take_history_dump_request()
{
    const bool requested = history_dump_requested;
    history_dump_requested = false;
    return requested;
}

void divmmc_sd_select(unsigned char value, unsigned pc)
{
    // E7 changes the physical CS pins at the end of its I/O cycle.
    divmmc_spi_advance_to((unsigned long long)comp.t_states + cpu.t);

    const unsigned selection = value & 0x03;
    const bool selected0 = selection == 0x02;
    const bool selected1 = selection == 0x01;
    const bool valid_selection = selected0 || selected1;

    // ZEsarUX mmc_cs() treats 00 (both asserted) and 11 (both released)
    // as invalid. Neither card may consume commands in either state.
    // It also resets the selected card's command/response transaction on
    // EVERY valid E7 write, not only when the CS value changes.
    invalid_cs_selected = !valid_selection;
    card_selected = valid_selection;
    cs0_selected = (value & 0x01) == 0;
    cs1_selected = (value & 0x02) == 0;

    if (valid_selection)
    {
        active_card = selected0 ? 0U : 1U;
        reset_sd_transaction_state(sd_cards[active_card], pc);
    }

    printf("[DIVMMC] SD CS value=%02X PC=%04X CS0=%d CS1=%d VALID=%d ACTIVE=%u IMAGE_OPEN=%d sectors=%lu\n",
        value, pc & 0xFFFF, cs0_selected ? 1 : 0, cs1_selected ? 1 : 0,
        valid_selection ? 1 : 0, active_card,
        card_image ? 1 : 0, card_sectors);
}

static void divmmc_sd_write_byte(unsigned char value, unsigned pc)
{
    if (!enabled || !card_selected || invalid_cs_selected)
        return;

    last_sd_io_pc = pc;
    if (!card_image)
    {
        // Preserve the SPI transmit stream for an asserted CS line without
        // a mounted image. This is essential for distinguishing a real
        // second-card probe (CMD0/CMD8/...) from a stuck polling loop.
        static unsigned no_image_tx_count[2] = {};
        if (no_image_tx_count[active_card] < 128)
        {
            printf("[DIVMMC] SD NO-IMAGE TX CS%u value=%02X PC=%04X count=%u\n",
                active_card, value, pc & 0xFFFF,
                ++no_image_tx_count[active_card]);
        }
        return;
    }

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

static unsigned char divmmc_sd_read_byte(unsigned pc)
{
    if (!enabled)
        return 0xFF;
    if (invalid_cs_selected)
        return 0x00;
    if (!card_selected)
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
    {
        ++response_empty_read_count;
        return 0xFF;
    }
    const unsigned char value = response[response_pos++];
    if (response_read_count < sizeof(response_prefix))
        response_prefix[response_read_count] = value;
    response_tail[0] = response_tail[1];
    response_tail[1] = response_tail[2];
    response_tail[2] = response_tail[3];
    response_tail[3] = value;
    ++response_read_count;
    return value;
}


// One falling edge of the inverted Z80 clock. This is a direct
// software model of the VHDL process, including the 16-bit TState counter,
// IDLE/SAMPLE setup, odd-TState shifts, final toCPUByte latch, and the
// special back-to-back OUT handling at TState=15.
static void divmmc_spi_clock_edge(bool io_active, bool io_write,
    unsigned char io_data, unsigned pc)
{
    switch (spi_state)
    {
    case SPI_IDLE:
        if (io_active)
        {
            spi_transfer_pc = pc;
            spi_state = SPI_SAMPLE;
        }
        break;

    case SPI_SAMPLE:
        if (io_write)
            spi_to_sd_byte = io_data;
        spi_state = SPI_TRANSMIT;
        break;

    case SPI_TRANSMIT:
    {
        const unsigned old_tstate = spi_tstate;
        spi_tstate = (unsigned char)((spi_tstate + 1) & 0x0F);

        if (old_tstate == 0)
        {
            // The card's next response byte is present before the first
            // rising SPI edge. It is shifted MSB-first over this byte time.
            spi_miso_shift = divmmc_sd_read_byte(spi_transfer_pc);
            spi_mosi_accum = 0;
        }

        if (old_tstate < 15)
        {
            if (old_tstate & 1)
            {
                // VHDL shifts on old TState=1,3,...,13 only.
                const unsigned char miso_bit = (card_selected || invalid_cs_selected)
                    ? (unsigned char)((spi_miso_shift >> 7) & 1) : 1;
                spi_from_sd_byte = (unsigned char)((spi_from_sd_byte << 1) |
                    miso_bit);
                spi_miso_shift = (unsigned char)((spi_miso_shift << 1) | 1);
                spi_to_sd_byte = (unsigned char)((spi_to_sd_byte << 1) | 1);
            }
            else
            {
                // SPI rising edge: the SD card samples MOSI.
                spi_mosi_accum = (unsigned char)((spi_mosi_accum << 1) |
                    ((spi_to_sd_byte >> 7) & 1));
            }
        }
        else
        {
            // TState=15 is deliberately not another shifter step in the
            // VHDL. It supplies the eighth MISO bit directly to toCPUByte.
            const unsigned char miso_bit = (card_selected || invalid_cs_selected)
                ? (unsigned char)((spi_miso_shift >> 7) & 1) : 1;
            spi_to_cpu_byte = (unsigned char)((spi_from_sd_byte << 1) | miso_bit);

            // The SD card has now received all eight MOSI bits.
            divmmc_sd_write_byte(spi_mosi_accum, spi_transfer_pc);

            // VHDL accepts a new OUT byte only if WR is still active on
            // this exact completion edge. Reads and all other cases return
            // to IDLE; a still-active read can be detected on the next edge.
            if (io_active && io_write)
            {
                spi_to_sd_byte = io_data;
                spi_transfer_pc = pc;
            }
            else
                spi_state = SPI_IDLE;
        }
        break;
    }
    }
}

static void divmmc_spi_advance_to(unsigned long long now)
{
    if (!enabled)
        return;

    if (!spi_time_initialized)
    {
        spi_last_time = now;
        spi_time_initialized = true;
        return;
    }

    // comp.t_states + cpu.t is continuous across frame rollover.
    // A backwards jump therefore means the CPU was reset/rebased.
    if (now < spi_last_time)
    {
        spi_last_time = now;
        return;
    }

    while (spi_last_time < now)
    {
        divmmc_spi_clock_edge(false, false, 0xFF, cpu.pc);
        ++spi_last_time;
    }
}

void divmmc_spi_reset_clock(unsigned long long now)
{
    spi_last_time = now;
    spi_time_initialized = true;
}

void divmmc_spi_advance_time(unsigned long long now)
{
    divmmc_spi_advance_to(now);
}

static void divmmc_spi_io_window(bool write, unsigned char data,
    unsigned pc, unsigned char* read_value)
{
    const unsigned long long now =
        (unsigned long long)comp.t_states + cpu.t;
    // The I/O callback is reached at the Z80 sample boundary. Model the
    // two active bus edges ending at that boundary (not the two edges
    // preceding the final T-state). The last edge must be included: a
    // back-to-back IN A,(n); NOP; IN A,(n) sequence is only 15 T-states
    // apart, and omitting this edge leaves the SPI shifter one T-state
    // short of its byte boundary.
    const unsigned long long start = now >= 1 ? now - 1 : 0;

    divmmc_spi_advance_to(start);
    divmmc_spi_clock_edge(true, write, data, pc);
    divmmc_spi_clock_edge(true, write, data, pc);

    if (read_value)
        *read_value = spi_to_cpu_byte;

    spi_last_time = now;
    spi_time_initialized = true;
}

void divmmc_sd_write(unsigned char value, unsigned pc)
{
    if (!enabled)
        return;
    divmmc_spi_io_window(true, value, pc, nullptr);
}

unsigned char divmmc_sd_read(unsigned pc)
{
    if (!enabled)
        return 0xFF;

    const bool trace_crc_read = pc >= 0x1F0A && pc <= 0x1F10;
    if (trace_crc_read)
    {
        printf("[DIVMMC] SPI-IN-CALL PC=%04X T=%llu STATE=%u TSTATE=%u RESPONSE=%u/%u\n",
            pc & 0xFFFF,
            (unsigned long long)comp.t_states + cpu.t,
            (unsigned)spi_state, (unsigned)spi_tstate,
            response_pos, response_size);
    }

    unsigned char value = 0xFF;
    divmmc_spi_io_window(false, 0xFF, pc, &value);

    if (trace_crc_read)
    {
        printf("[DIVMMC] SPI-IN-RETURN PC=%04X VALUE=%02X T=%llu STATE=%u TSTATE=%u RESPONSE=%u/%u\n",
            pc & 0xFFFF, value,
            (unsigned long long)comp.t_states + cpu.t,
            (unsigned)spi_state, (unsigned)spi_tstate,
            response_pos, response_size);
    }
    return value;
}
