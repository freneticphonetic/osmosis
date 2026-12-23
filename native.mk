# Native x86-64 target; independent of the i386 baseline.
CC64 ?= gcc
LD64 ?= ld
OBJCOPY64 ?= objcopy
NATIVE_DIR := build/native
NATIVE_FLAGS := -m64 -std=gnu11 -O2 -Wall -Wextra -Werror -ffreestanding -fno-builtin -fno-pie -fno-pic -fno-stack-protector -mno-red-zone -mgeneral-regs-only -fno-unwind-tables -fno-asynchronous-unwind-tables -Iinclude -Ivendor/freebsd/include
NATIVE_C := $(wildcard src/native/*.c src/arch/x86_64/*.c vendor/freebsd/libkern/*.c)
NATIVE_S := $(wildcard src/arch/x86_64/*.S) src/native/images.S
NATIVE_OBJS := $(addprefix $(NATIVE_DIR)/,$(NATIVE_C:.c=.o) $(NATIVE_S:.S=.o))
TASKS := $(addprefix $(NATIVE_DIR)/task,1.elf 2.elf 3.elf)
QEMU64 ?= qemu-system-x86_64

native: $(NATIVE_DIR)/kernel.elf $(NATIVE_DIR)/boot.elf
$(NATIVE_DIR)/%.o: %.c
	@mkdir -p $(@D)
	$(CC64) $(NATIVE_FLAGS) -MMD -MP -c $< -o $@
$(NATIVE_DIR)/%.o: %.S
	@mkdir -p $(@D)
	$(CC64) $(NATIVE_FLAGS) -c $< -o $@
$(NATIVE_DIR)/src/native/images.o: $(NATIVE_DIR)/initramfs.bin
$(NATIVE_DIR)/initramfs.bin: $(TASKS) initramfs/hello.txt scripts/mknative_archive.py scripts/mkinitramfs.py
	$(PYTHON) scripts/mknative_archive.py $@ $(TASKS)
$(NATIVE_DIR)/task%.elf: user/native/demo.c user/native/linker.ld include/osmosis/native/abi.h
	@mkdir -p $(@D)
	$(CC64) $(NATIVE_FLAGS) -DTASK_ID=$* -nostdlib -no-pie -Wl,--build-id=none,-T,user/native/linker.ld $< -o $@
$(NATIVE_DIR)/kernel.elf: $(NATIVE_OBJS) src/arch/x86_64/linker.ld
	$(LD64) -m elf_x86_64 -nostdlib -T src/arch/x86_64/linker.ld -o $@ $(NATIVE_OBJS)
# QEMU Multiboot 1 direct boot requires an ELF32 container; machine code is x86-64
# after the initial 32-bit trampoline. Keep the native ELF64 for symbols/debugging.
$(NATIVE_DIR)/boot.elf: $(NATIVE_DIR)/kernel.elf
	$(OBJCOPY64) -O elf32-i386 $< $@
qemu64: native
	$(PYTHON) scripts/verify_boot.py --qemu "$(QEMU64)" --kernel "$(NATIVE_DIR)/boot.elf" --log "$(NATIVE_DIR)/boot.log" --marker "OSMOSIS64 PASS"
native-clean:
	rm -rf $(NATIVE_DIR)
-include $(NATIVE_OBJS:.o=.d)
.PHONY: native qemu64 native-clean
