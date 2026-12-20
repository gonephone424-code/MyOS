CC	?= i686-elf-gcc
AS	= nasm
CFLAGS	= -std=gnu11 -ffreestanding -O2 -Wall -Wextra -fno-pie -fno-stack-protector
LDFLAGS	= -T linker.ld -ffreestanding -O2 -nostdlib -no-pie -Wl,--build-id=none

OBJS	= boot.o kernel.o

all: myos.iso

boot.o: boot.asm
	$(AS) -f elf32 $< -o $@

kernel.o: kernel.c
	$(CC) $(CFLAGS) -c $< -o $@

myos.bin: $(OBJS) linker.ld
	$(CC) $(LDFLAGS) -o $@ $(OBJS) -lgcc
	grub-file --is-x86-multiboot $@

myos.iso: myos.bin iso/boot/grub/grub.cfg
	cp myos.bin iso/boot/myos.bin
	grub-mkrescue -o $@ iso

run: myos.iso
	qemu-system-i386 -cdrom myos.iso

run-kernel: myos.bin
	qemu-system-i386 -kernel myos.bin

clean:
	rm -f *.o myos.bin myos.iso iso/boot/myos.bin

.PHONY: all run run-kernel clean
