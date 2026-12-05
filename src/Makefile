# Makefile for kacchiOS
#
#   make            build kernel.elf
#   make run        run in QEMU, serial console only
#   make run-vga    run in QEMU with the VGA window (serial also on stdio)
#   make run-curses run in QEMU with the VGA screen drawn in the terminal
#   make debug      start QEMU paused, waiting for GDB on port 1234
#   make clean      remove build output

CC = gcc
LD = ld
AS = as

# 32-bit freestanding code: no C library, no host headers
CFLAGS = -m32 -ffreestanding -O2 -Wall -Wextra -nostdinc \
         -fno-builtin -fno-stack-protector -I.
ASFLAGS = --32
LDFLAGS = -m elf_i386

OBJS = boot.o kernel.o serial.o string.o context_switch.o scheduler.o timer.o memory.o process.o tests.o ipc.o ipc_test.o vga.o keyboard.o

all: kernel.elf

kernel.elf: $(OBJS)
	$(LD) $(LDFLAGS) -T link.ld -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.S
	$(AS) $(ASFLAGS) $< -o $@

run: kernel.elf
	qemu-system-i386 -kernel kernel.elf -m 64M -serial stdio -display none

run-vga: kernel.elf
	qemu-system-i386 -kernel kernel.elf -m 64M -serial mon:stdio
	
run-curses: kernel.elf
	qemu-system-i386 -kernel kernel.elf -m 64M -display curses
debug: kernel.elf
	qemu-system-i386 -kernel kernel.elf -m 64M -serial stdio -display none -s -S &
	@echo "Waiting for GDB connection on port 1234..."
	@echo "In another terminal run: gdb -ex 'target remote localhost:1234' -ex 'symbol-file kernel.elf'"

clean:
	rm -f *.o kernel.elf

.PHONY: all run run-vga debug clean