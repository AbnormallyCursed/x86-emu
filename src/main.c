#include <stdio.h>

#include "core.h"
#include "memory_device.h"

int main()
{
    struct memory_device* ram = memory_device_create(2 * 1000); // 2 KB
    struct core64 core;
    core.ram = ram;

    memory_device_write8(ram, 0, 0x90); // Test NOP
    step(&core);
    printf("OK.\n");
}