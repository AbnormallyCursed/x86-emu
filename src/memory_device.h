#ifndef MEMORY_DEVICE_H
#define MEMORY_DEVICE_H

#include <stdint.h>
#include <string.h>
#include <stdlib.h>

struct memory_device {
    uint8_t* ram;
    uint64_t size;
};

struct memory_device* memory_device_create(uint64_t size);

void memory_device_destroy(struct memory_device* dev);

uint8_t memory_device_read_read8(struct memory_device* dev, uint64_t addr);
uint16_t memory_device_read_read16(struct memory_device* dev, uint64_t addr);
uint32_t memory_device_read_read32(struct memory_device* dev, uint64_t addr);
uint64_t memory_device_read_read64(struct memory_device* dev, uint64_t addr);

#endif