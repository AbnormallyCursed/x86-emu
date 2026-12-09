#ifndef CORE_H
#define CORE_H

#include <stdint.h>

#include "memory_device.h"

struct core64 {
    struct memory_device* ram;

    uint64_t reg16[16];
    uint64_t rip;
    uint64_t rflags;
    
};

#endif