# Native x86-64 target; independent of the i386 baseline.
CC64 ?= gcc
LD64 ?= ld
OBJCOPY64 ?= objcopy
NATIVE_DIR := build/native
# Do not inherit distro compiler CPU defaults: guest supports baseline x86-64.
NATIVE_FLAGS := -m64 -march=x86-64 -mtune=generic -fcf-protection=none -std=gnu11 -O2 -Wall -Wextra -Werror -ffreestanding -fno-builtin -fno-pie -fno-pic -fno-stack-protector -mno-red-zone -mgeneral-regs-only -fno-unwind-tables -fno-asynchronous-unwind-tables -Iinclude -Ivendor/freebsd/include
NATIVE_C := $(wildcard src/native/*.c src/arch/x86_64/*.c vendor/freebsd/libkern/*.c)
NATIVE_S := $(wildcard src/arch/x86_64/*.S) src/native/images.S
NATIVE_OBJS := $(addprefix $(NATIVE_DIR)/,$(NATIVE_C:.c=.o) $(NATIVE_S:.S=.o))
TASKS := $(addprefix $(NATIVE_DIR)/,task1.elf task2.elf task3.elf shell.elf ls.elf cat.elf echo.elf trap.elf orphan.elf quiet.elf selftest.elf uname.elf pid.elf wc.elf uptime.elf posixprobe.elf head.elf execprobe.elf mist.elf man.elf more.elf less.elf vi.elf)
USER_LINK := -nostdlib -no-pie -Wl,--build-id=none,-T,user/native/linker.ld
USER_LIBS := $(NATIVE_DIR)/vendor/freebsd/libkern/strcmp.o $(NATIVE_DIR)/vendor/freebsd/libkern/strlcpy.o
USER_DEPS := user/native/lib.h user/native/linker.ld include/osmosis/native/abi.h $(USER_LIBS)
QEMU64 ?= qemu-system-x86_64

native: $(NATIVE_DIR)/kernel.elf $(NATIVE_DIR)/boot.elf
$(NATIVE_DIR)/%.o: %.c
	@mkdir -p $(@D)
	$(CC64) $(NATIVE_FLAGS) -MMD -MP -c $< -o $@
$(NATIVE_DIR)/%.o: %.S
	@mkdir -p $(@D)
	$(CC64) $(NATIVE_FLAGS) -c $< -o $@
$(NATIVE_DIR)/src/native/images.o: $(NATIVE_DIR)/initramfs.bin
$(NATIVE_DIR)/initramfs.bin: $(TASKS) $(wildcard initramfs/man/man*/*) initramfs/hello.txt scripts/mknative_archive.py scripts/mkinitramfs.py
	$(PYTHON) scripts/mknative_archive.py $@ $(TASKS)
$(NATIVE_DIR)/task%.elf: user/native/demo.c $(USER_DEPS)
	@mkdir -p $(@D)
	$(CC64) $(NATIVE_FLAGS) -DTASK_ID=$* $(USER_LINK) $< $(USER_LIBS) -o $@
$(NATIVE_DIR)/shell.elf: user/native/shell.c $(USER_DEPS)
	@mkdir -p $(@D)
	$(CC64) $(NATIVE_FLAGS) $(USER_LINK) $< $(USER_LIBS) -o $@
$(NATIVE_DIR)/more.elf: BACKWARD := 0
$(NATIVE_DIR)/less.elf: BACKWARD := 1
$(NATIVE_DIR)/more.elf $(NATIVE_DIR)/less.elf: user/native/pager.c $(USER_DEPS)
	@mkdir -p $(@D)
	$(CC64) $(NATIVE_FLAGS) -DBACKWARD=$(BACKWARD) $(USER_LINK) $< $(USER_LIBS) -o $@
$(NATIVE_DIR)/vi.elf: user/native/vi.c $(USER_DEPS)
	@mkdir -p $(@D)
	$(CC64) $(NATIVE_FLAGS) $(USER_LINK) $< $(USER_LIBS) -o $@
$(NATIVE_DIR)/man.elf: user/native/man.c $(USER_DEPS)
	@mkdir -p $(@D)
	$(CC64) $(NATIVE_FLAGS) $(USER_LINK) $< $(USER_LIBS) -o $@
$(NATIVE_DIR)/mist.elf: user/native/mist.c $(USER_DEPS)
	@mkdir -p $(@D)
	$(CC64) $(NATIVE_FLAGS) $(USER_LINK) $< $(USER_LIBS) -o $@
$(NATIVE_DIR)/selftest.elf: user/native/selftest.c $(USER_DEPS)
	@mkdir -p $(@D)
	$(CC64) $(NATIVE_FLAGS) $(USER_LINK) $< $(USER_LIBS) -o $@
$(NATIVE_DIR)/ls.elf: UTIL := 1
$(NATIVE_DIR)/cat.elf: UTIL := 2
$(NATIVE_DIR)/echo.elf: UTIL := 3
$(NATIVE_DIR)/trap.elf: UTIL := 4
$(NATIVE_DIR)/orphan.elf: UTIL := 5
$(NATIVE_DIR)/quiet.elf: UTIL := 6
$(NATIVE_DIR)/uname.elf: UTIL := 7
$(NATIVE_DIR)/pid.elf: UTIL := 8
$(NATIVE_DIR)/wc.elf: UTIL := 9
$(NATIVE_DIR)/uptime.elf: UTIL := 10
$(addprefix $(NATIVE_DIR)/,ls.elf cat.elf echo.elf trap.elf orphan.elf quiet.elf uname.elf pid.elf wc.elf uptime.elf): user/native/utility.c $(USER_DEPS)
	@mkdir -p $(@D)
	$(CC64) $(NATIVE_FLAGS) -DUTIL=$(UTIL) $(USER_LINK) $< $(USER_LIBS) -o $@
POSIX_SOURCES := user/posix/runtime.c user/posix/allocator.c user/posix/strings.c user/posix/stdio.c user/posix/ctype.c user/posix/time.c
POSIX_OBJECTS := $(patsubst user/posix/%.c,$(NATIVE_DIR)/posix/%.o,$(POSIX_SOURCES))
POSIX_HEADERS := $(wildcard user/posix/include/*.h user/posix/include/sys/*.h)
AR64 ?= ar
$(POSIX_OBJECTS): $(NATIVE_DIR)/posix/%.o: user/posix/%.c $(POSIX_HEADERS) include/osmosis/native/abi.h
	@mkdir -p $(@D)
	$(CC64) -Iuser/posix/include $(NATIVE_FLAGS) -c $< -o $@
$(NATIVE_DIR)/posix/crt.o: user/posix/crt.c $(POSIX_HEADERS) include/osmosis/native/abi.h
	@mkdir -p $(@D)
	$(CC64) -Iuser/posix/include $(NATIVE_FLAGS) -c $< -o $@
$(NATIVE_DIR)/posix/libc.a: $(POSIX_OBJECTS) $(USER_LIBS)
	$(AR64) rcs $@ $^
$(NATIVE_DIR)/posixprobe.elf: user/posix/probe.c
$(NATIVE_DIR)/head.elf: user/posix/head.c
$(NATIVE_DIR)/execprobe.elf: user/posix/execprobe.c
$(NATIVE_DIR)/posixprobe.elf $(NATIVE_DIR)/head.elf $(NATIVE_DIR)/execprobe.elf: $(POSIX_HEADERS) $(NATIVE_DIR)/posix/crt.o $(NATIVE_DIR)/posix/libc.a user/native/linker.ld
	$(CC64) -Iuser/posix/include $(NATIVE_FLAGS) $(USER_LINK) $(filter %.c,$^) $(NATIVE_DIR)/posix/crt.o $(NATIVE_DIR)/posix/libc.a -o $@
$(NATIVE_DIR)/kernel.elf: $(NATIVE_OBJS) src/arch/x86_64/linker.ld
	$(LD64) -m elf_x86_64 -nostdlib -T src/arch/x86_64/linker.ld -o $@ $(NATIVE_OBJS)
# QEMU Multiboot 1 direct boot requires an ELF32 container; machine code is x86-64
# after the initial 32-bit trampoline. Keep the native ELF64 for symbols/debugging.
$(NATIVE_DIR)/boot.elf: $(NATIVE_DIR)/kernel.elf
	$(OBJCOPY64) -O elf32-i386 $< $@
qemu64: native
	$(PYTHON) scripts/verify_shell.py --qemu "$(QEMU64)" --kernel "$(NATIVE_DIR)/boot.elf" --log "$(NATIVE_DIR)/boot.log"
run64: native
	$(QEMU64) -kernel $(NATIVE_DIR)/boot.elf -m 128M -display none -serial stdio -monitor none -no-reboot -device isa-debug-exit,iobase=0xf4,iosize=0x04; status=$$?; test $$status -eq 33
native-clean:
	rm -rf $(NATIVE_DIR)
-include $(NATIVE_OBJS:.o=.d)
.PHONY: native qemu64 run64 native-clean
