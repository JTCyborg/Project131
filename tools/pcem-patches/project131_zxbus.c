#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "ibm.h"
#include "device.h"
#include "io.h"
#include "mem.h"

#define P131_RAM_SIZE       0x100000U
#define P131_APERTURE_SIZE  0x10000U
#define P131_REG_COUNT      16
#define P131_STATUS_READY   0x01
#define P131_STATUS_BUSY    0x02
#define P131_STATUS_RESP    0x04
#define P131_STATUS_ERROR   0x08
#define P131_CONTROL_RESET  0x01
#define P131_CONTROL_RELEASE 0x02
#define P131_CONTROL_ACK    0x04

typedef struct project131_zxbus_t {
    uint8_t regs[P131_REG_COUNT];
    uint8_t *ram;
    uint8_t bank;
    uint16_t io_base;
    uint32_t mem_base;
    mem_mapping_t mapping;
} project131_zxbus_t;

static uint8_t p131_io_read(uint16_t port, void *priv) {
    project131_zxbus_t *dev = (project131_zxbus_t *)priv;
    unsigned int reg = (unsigned int)(port - dev->io_base);
    if (reg == 9) return dev->bank;
    if (reg == 10) return 'Z';
    if (reg == 11) return 'X';
    if (reg == 12) return 'B';
    if (reg == 13) return 1;
    if (reg < P131_REG_COUNT) return dev->regs[reg];
    return 0xff;
}

static void p131_io_write(uint16_t port, uint8_t value, void *priv) {
    project131_zxbus_t *dev = (project131_zxbus_t *)priv;
    unsigned int reg = (unsigned int)(port - dev->io_base);
    if (reg == 9) {
        if (value < 16) dev->bank = value;
        return;
    }
    if (reg > 8) return;
    if (reg == 0) {
        if (value & P131_CONTROL_RESET) {
            memset(dev->regs, 0, sizeof(dev->regs));
            dev->regs[1] = 0;
        } else if (value & P131_CONTROL_RELEASE) {
            dev->regs[1] = P131_STATUS_READY;
        } else if (value & P131_CONTROL_ACK) {
            dev->regs[1] &= (uint8_t)~(P131_STATUS_RESP | P131_STATUS_ERROR);
        }
        dev->regs[0] = value;
        return;
    }
    if (reg == 1 || reg == 3) return;
    dev->regs[reg] = value;
}

static uint8_t p131_mem_read_b(uint32_t addr, void *priv) {
    project131_zxbus_t *dev = (project131_zxbus_t *)priv;
    uint32_t offset = addr - dev->mem_base;
    uint32_t physical = ((uint32_t)dev->bank * P131_APERTURE_SIZE) + offset;
    return offset < P131_APERTURE_SIZE && physical < P131_RAM_SIZE ? dev->ram[physical] : 0xff;
}

static uint16_t p131_mem_read_w(uint32_t addr, void *priv) {
    uint16_t lo = p131_mem_read_b(addr, priv);
    uint16_t hi = p131_mem_read_b(addr + 1, priv);
    return (uint16_t)(lo | (hi << 8));
}

static uint32_t p131_mem_read_l(uint32_t addr, void *priv) {
    uint32_t lo = p131_mem_read_w(addr, priv);
    uint32_t hi = p131_mem_read_w(addr + 2, priv);
    return lo | (hi << 16);
}

static void p131_mem_write_b(uint32_t addr, uint8_t value, void *priv) {
    project131_zxbus_t *dev = (project131_zxbus_t *)priv;
    uint32_t offset = addr - dev->mem_base;
    uint32_t physical = ((uint32_t)dev->bank * P131_APERTURE_SIZE) + offset;
    if (offset < P131_APERTURE_SIZE && physical < P131_RAM_SIZE) dev->ram[physical] = value;
}

static void p131_mem_write_w(uint32_t addr, uint16_t value, void *priv) {
    p131_mem_write_b(addr, (uint8_t)value, priv);
    p131_mem_write_b(addr + 1, (uint8_t)(value >> 8), priv);
}

static void p131_mem_write_l(uint32_t addr, uint32_t value, void *priv) {
    p131_mem_write_w(addr, (uint16_t)value, priv);
    p131_mem_write_w(addr + 2, (uint16_t)(value >> 16), priv);
}

static void *project131_zxbus_init(void) {
    project131_zxbus_t *dev;
    if (!device_get_config_int("enabled")) {
        pclog("Project131 ZXBus: disabled in configuration\n");
        return NULL;
    }

    dev = (project131_zxbus_t *)calloc(1, sizeof(*dev));
    if (!dev) {
        pclog("Project131 ZXBus: cannot allocate device state\\n");
        return NULL;
    }

    dev->io_base = (uint16_t)device_get_config_int("io_base");
    dev->mem_base = (uint32_t)device_get_config_int("memory_base");
    if (dev->io_base > 0xfff0 || (dev->mem_base & 0xffffU) != 0 ||
        dev->mem_base > 0xffff0000U) {
        pclog("Project131 ZXBus: invalid I/O or memory base; device disabled\n");
        free(dev);
        return NULL;
    }

    dev->ram = (uint8_t *)calloc(P131_RAM_SIZE, 1);
    if (!dev->ram) {
        pclog("Project131 ZXBus: cannot allocate 1 MiB bridge RAM; device disabled\\n");
        free(dev);
        return NULL;
    }
    pclog("Project131 ZXBus: configuration enabled, IO=%04X MEM=%08X\\n",
          dev->io_base, dev->mem_base);

    dev->regs[1] = P131_STATUS_READY;
    io_sethandler(dev->io_base, P131_REG_COUNT, p131_io_read, NULL, NULL,
                  p131_io_write, NULL, NULL, dev);
    mem_mapping_add(&dev->mapping, dev->mem_base, P131_APERTURE_SIZE,
                    p131_mem_read_b, p131_mem_read_w, p131_mem_read_l,
                    p131_mem_write_b, p131_mem_write_w, p131_mem_write_l,
                    NULL, MEM_MAPPING_EXTERNAL, dev);
    pclog("Project131 ZXBus: ISA bridge active, IO=%04X MEM=%08X aperture=64K RAM=1M\n",
          dev->io_base, dev->mem_base);
    return dev;
}

static void project131_zxbus_close(void *priv) {
    project131_zxbus_t *dev = (project131_zxbus_t *)priv;
    if (!dev) return;
    pclog("Project131 ZXBus: removing I/O and memory handlers; freeing local bridge RAM\\n");
    io_removehandler(dev->io_base, P131_REG_COUNT, p131_io_read, NULL, NULL,
                     p131_io_write, NULL, NULL, dev);
    mem_mapping_remove(&dev->mapping);
    free(dev->ram);
    free(dev);
}

static device_config_t project131_zxbus_config[] = {
    {.name = "enabled", .description = "Enable Project131 ZXBus bridge", .type = CONFIG_BINARY, .default_int = 1},
    {.name = "io_base", .description = "ISA I/O base (hex)", .type = CONFIG_INT, .default_int = 0x300},
    {.name = "memory_base", .description = "ISA memory aperture base (hex)", .type = CONFIG_INT, .default_int = 0xD0000},
    {.type = -1}
};

device_t project131_zxbus_device = {
    "Project131 ZXBus bridge", DEVICE_AT,
    project131_zxbus_init, project131_zxbus_close,
    NULL, NULL, NULL, NULL, project131_zxbus_config
};
