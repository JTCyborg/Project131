#include <stdint.h>
#include <stdlib.h>

#include "ibm.h"
#include "device.h"
#include "io.h"
#include "mem.h"
#include "project131_bridge_runtime.h"

#define P131_APERTURE_SIZE  0x10000U
#define P131_REG_COUNT      16

typedef struct project131_zxbus_t {
    void *runtime;
    uint16_t io_base;
    uint32_t mem_base;
    mem_mapping_t mapping;
} project131_zxbus_t;

static uint8_t p131_io_read(uint16_t port, void *priv) {
    project131_zxbus_t *dev = (project131_zxbus_t *)priv;
    unsigned int reg = (unsigned int)(port - dev->io_base);
    if (reg >= P131_REG_COUNT)
        return 0xff;
    return p131_bridge_runtime_read_io(dev->runtime, (uint8_t)reg);
}

static void p131_io_write(uint16_t port, uint8_t value, void *priv) {
    project131_zxbus_t *dev = (project131_zxbus_t *)priv;
    unsigned int reg = (unsigned int)(port - dev->io_base);
    if (reg < P131_REG_COUNT)
        p131_bridge_runtime_write_io(dev->runtime, (uint8_t)reg, value);
}

static uint8_t p131_mem_read_b(uint32_t addr, void *priv) {
    project131_zxbus_t *dev = (project131_zxbus_t *)priv;
    return p131_bridge_runtime_read_memory8(dev->runtime, addr);
}

static uint16_t p131_mem_read_w(uint32_t addr, void *priv) {
    project131_zxbus_t *dev = (project131_zxbus_t *)priv;
    return p131_bridge_runtime_read_memory16(dev->runtime, addr);
}

static uint32_t p131_mem_read_l(uint32_t addr, void *priv) {
    project131_zxbus_t *dev = (project131_zxbus_t *)priv;
    return p131_bridge_runtime_read_memory32(dev->runtime, addr);
}

static void p131_mem_write_b(uint32_t addr, uint8_t value, void *priv) {
    project131_zxbus_t *dev = (project131_zxbus_t *)priv;
    p131_bridge_runtime_write_memory8(dev->runtime, addr, value);
}

static void p131_mem_write_w(uint32_t addr, uint16_t value, void *priv) {
    project131_zxbus_t *dev = (project131_zxbus_t *)priv;
    p131_bridge_runtime_write_memory16(dev->runtime, addr, value);
}

static void p131_mem_write_l(uint32_t addr, uint32_t value, void *priv) {
    project131_zxbus_t *dev = (project131_zxbus_t *)priv;
    p131_bridge_runtime_write_memory32(dev->runtime, addr, value);
}

static void *project131_zxbus_init(void) {
    project131_zxbus_t *dev;
    if (!device_get_config_int("enabled")) {
        pclog("Project131 ZXBus: disabled in configuration\n");
        return NULL;
    }

    dev = (project131_zxbus_t *)calloc(1, sizeof(*dev));
    if (!dev) {
        pclog("Project131 ZXBus: cannot allocate device state\n");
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

    dev->runtime = p131_bridge_runtime_create(dev->mem_base);
    if (!dev->runtime) {
        pclog("Project131 ZXBus: portable bridge runtime initialization failed\n");
        free(dev);
        return NULL;
    }

    pclog("Project131 ZXBus: configuration enabled, IO=%04X MEM=%08X\n",
          dev->io_base, dev->mem_base);

    io_sethandler(dev->io_base, P131_REG_COUNT, p131_io_read, NULL, NULL,
                  p131_io_write, NULL, NULL, dev);
    mem_mapping_add(&dev->mapping, dev->mem_base, P131_APERTURE_SIZE,
                    p131_mem_read_b, p131_mem_read_w, p131_mem_read_l,
                    p131_mem_write_b, p131_mem_write_w, p131_mem_write_l,
                    NULL, MEM_MAPPING_EXTERNAL, dev);
    pclog("Project131 ZXBus: ISA bridge active, IO=%04X MEM=%08X aperture=64K shared-model-RAM=1M\n",
          dev->io_base, dev->mem_base);
    return dev;
}

static void project131_zxbus_close(void *priv) {
    project131_zxbus_t *dev = (project131_zxbus_t *)priv;
    if (!dev) return;
    pclog("Project131 ZXBus: removing I/O and memory handlers; releasing portable bridge runtime\n");
    io_removehandler(dev->io_base, P131_REG_COUNT, p131_io_read, NULL, NULL,
                     p131_io_write, NULL, NULL, dev);
    mem_mapping_remove(&dev->mapping);
    p131_bridge_runtime_destroy(dev->runtime);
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
