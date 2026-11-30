#include "std.h"
#include "emul.h"
#include "vars.h"
#include "divmmc.h"

#include <stdio.h>
#include <string.h>

namespace
{
    static const unsigned DIVMMC_BANK_SIZE = 0x2000;
    static const unsigned DIVMMC_BANK_COUNT = 16;
    static const unsigned DIVMMC_ROM_SIZE = 0x2000;

    static bool enabled = false;
    static bool conmem = false;
    static bool mapram = false;
    static bool automapped = false;
    static unsigned char pending_mapping = 0;
    static unsigned char bank = 0;

    static unsigned char ram[DIVMMC_BANK_COUNT][DIVMMC_BANK_SIZE];
    static unsigned char rom[DIVMMC_ROM_SIZE];

    static bool mapped()
    {
        return enabled && (conmem || automapped);
    }

    static void load_rom()
    {
        char path[MAX_PATH] = "esxdos.rom";
        GetPrivateProfileString("DIVMMC", "ROM", "esxdos.rom",
            path, sizeof(path), ininame);
        path[sizeof(path) - 1] = 0;

        memset(rom, 0xFF, sizeof(rom));
        FILE* file = fopen(path, "rb");
        if (!file)
            return;

        const size_t count = fread(rom, 1, sizeof(rom), file);
        const int extra = fgetc(file);
        fclose(file);

        if (count != sizeof(rom) || extra != EOF)
            memset(rom, 0xFF, sizeof(rom));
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
    enabled = conf.mem_model == MM_ATM710 &&
        GetPrivateProfileInt("DIVMMC", "Enabled", 0, ininame) != 0;
    conmem = false;
    mapram = false;
    automapped = false;
    pending_mapping = 0;
    bank = 0;
    memset(ram, 0, sizeof(ram));
    load_rom();
}

bool divmmc_enabled()
{
    return enabled;
}

unsigned char divmmc_read_control()
{
    return (unsigned char)((conmem ? 0x80 : 0) |
        (mapram ? 0x40 : 0) | (bank & 0x0F));
}

void divmmc_write_control(unsigned char value)
{
    if (!enabled)
        return;

    conmem = (value & 0x80) != 0;
    mapram = (value & 0x40) != 0;
    bank = value & 0x0F;
}

bool divmmc_mem_read(unsigned address, unsigned char& value)
{
    if (!mapped() || address >= 0x4000)
        return false;

    if (address < DIVMMC_ROM_SIZE && !mapram)
        value = rom[address];
    else
    {
        const unsigned page = address < DIVMMC_ROM_SIZE ? 3 : bank;
        const unsigned offset = address & (DIVMMC_BANK_SIZE - 1);
        value = ram[page][offset];
    }
    return true;
}

bool divmmc_mem_write(unsigned address, unsigned char value)
{
    if (!mapped() || address >= 0x4000)
        return false;

    if (address < DIVMMC_ROM_SIZE)
    {
        if (!mapram)
            return true; // esxDOS ROM is read-only unless MAPRAM is active
        ram[3][address] = value;
    }
    else
    {
        ram[bank][address - DIVMMC_ROM_SIZE] = value;
    }
    return true;
}

void divmmc_m1_pre_fetch(unsigned address)
{
    pending_mapping = 0;
    if (!enabled || conmem)
        return;

    address &= 0xFFFF;
    if (automapped)
    {
        if (address >= 0x1FF8 && address <= 0x1FFF)
            pending_mapping = 2;
        return;
    }

    if (automap_on_address(address))
        pending_mapping = 1;
}

void divmmc_m1_post_fetch()
{
    if (pending_mapping == 1)
        automapped = true;
    else if (pending_mapping == 2)
        automapped = false;
    pending_mapping = 0;
}
