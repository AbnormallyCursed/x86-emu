#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include "memory_device.h"
#include "x86_common.h"
#include "debug.h"

// TODO: need to test it (gotta go rn)
// TODO: ok so like there's zero error checking (e.g, calloc failure, OOB r/w, etc..) valve pls fix

struct memory_device* memory_device_create(uint64_t size)
{
    struct memory_device* new = calloc(1, sizeof(struct memory_device));
    new->ram = calloc(size, sizeof(uint8_t));
    new->size = size;
    return new;
}

void memory_device_destroy(struct memory_device* dev)
{
    free(dev->ram);
    free(dev);
}

/* READ */
uint8_t memory_device_read8(struct memory_device* dev, uint64_t addr)
{
    if (addr > dev->size) {
        dev->err = ERR_MEM_OOB;
        return 0;
    }

    return dev->ram[addr];
}

uint16_t memory_device_read16(struct memory_device* dev, uint64_t addr)
{
    if (addr > dev->size) {
        dev->err = ERR_MEM_OOB;
        return 0;
    }

    uint16_t value;
    memcpy(&value, dev->ram + addr, sizeof(uint16_t));
    return value;
}

uint32_t memory_device_read32(struct memory_device* dev, uint64_t addr)
{
    if (addr > dev->size) {
        dev->err = ERR_MEM_OOB;
        return 0;
    }

    uint32_t value;
    memcpy(&value, dev->ram + addr, sizeof(uint32_t));
    return value;
}

uint64_t memory_device_read64(struct memory_device* dev, uint64_t addr)
{
    if (addr > dev->size) {
        dev->err = ERR_MEM_OOB;
        return 0;
    }

    uint64_t value;
    memcpy(&value, dev->ram + addr, sizeof(uint64_t));
    return value;
}


/* WRITE */
void memory_device_write8(struct memory_device* dev, uint64_t addr, uint8_t value)
{
    if (addr > dev->size) {
        dev->err = ERR_MEM_OOB;
        return;
    }

    dev->ram[addr] = value;
}

void memory_device_write16(struct memory_device* dev, uint64_t addr, uint16_t value)
{
    if (addr > dev->size) {
        dev->err = ERR_MEM_OOB;
        return;
    }

    memcpy(dev->ram + addr, &value, sizeof(uint16_t));
}

void memory_device_write32(struct memory_device* dev, uint64_t addr, uint32_t value)
{
    if (addr > dev->size) {
        dev->err = ERR_MEM_OOB;
        return;
    }

    memcpy(dev->ram + addr, &value, sizeof(uint32_t));
}

void memory_device_write64(struct memory_device* dev, uint64_t addr, uint64_t value)
{
    if (addr > dev->size) {
        dev->err = ERR_MEM_OOB;
        return;
    }
    
    memcpy(dev->ram + addr, &value, sizeof(uint64_t));
}