#ifndef MEMORY_DEVICE_H
#define MEMORY_DEVICE_H

#include <stdint.h>
#include <string.h>
#include <stdlib.h>

struct memory_device {
    int err;
    uint64_t size;
    uint8_t* ram;
};

enum MEMDEV_OP_STATUS {
    OK = 0,
    ERR_MEM_OOB = 1,
};

struct memory_device* memory_device_create(uint64_t size);
void memory_device_destroy(struct memory_device* dev);

uint8_t memory_device_read8(struct memory_device* dev, uint64_t addr);
uint16_t memory_device_read16(struct memory_device* dev, uint64_t addr);
uint32_t memory_device_read32(struct memory_device* dev, uint64_t addr);
uint64_t memory_device_read64(struct memory_device* dev, uint64_t addr);

void memory_device_write8(struct memory_device* dev, uint64_t addr, uint8_t value);
void memory_device_write16(struct memory_device* dev, uint64_t addr, uint16_t value);
void memory_device_write32(struct memory_device* dev, uint64_t addr, uint32_t value);
void memory_device_write64(struct memory_device* dev, uint64_t addr, uint64_t value);


#endif