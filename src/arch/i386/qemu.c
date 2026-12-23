#include "osmosis/arch/i386/qemu.h"
#include "osmosis/arch/i386/io.h"

#define QEMU_EXIT_PORT 0xF4

void qemu_exit(uint32_t code) {
    __asm__ __volatile__("outl %0, %1" : : "a"(code), "Nd"((uint16_t)QEMU_EXIT_PORT));
}
