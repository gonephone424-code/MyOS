# MyOS

A hobby operating system written from scratch in C and x86 assembly.

**What it does today:** GRUB boots the kernel and it prints `hello world` on the screen.

**Where it's going:** a simple text-based, Unix-like OS with a command line, a file system, processes and multiple users, in the spirit of a Linux terminal.

**About this README.** It's also a learning guide, in three layers:
1. **Setup:** how to build and run MyOS on Windows.
2. **The current code, explained:** every file in the repo, line by line, including every "magic number" and why it's there.
3. **Guides for what comes next:** how to write C with no libraries, talk to hardware with `inb`/`outb`, add serial debug output, read the keyboard, get the current time, allocate memory and save data to a disk. Each guide explains the hardware, shows example code, explains every number in it, and says how to test that it works.

Every topic links to articles for going deeper.

> **About the example code:** all the code in the guides was tested in QEMU on top of the hello-world kernel in this repo. It's meant for learning: read it, understand it, then write your own version.

---

## Table of contents

**Part 1: Getting started**
1. [Running on Windows](#1-running-on-windows)
2. [What each tool does](#2-what-each-tool-does)

**Part 2: The big picture**

3. [How the computer boots MyOS](#3-how-the-computer-boots-myos)
4. [Background concepts](#4-background-concepts)

**Part 3: The current code, explained**

5. [Project layout](#5-project-layout)
6. [boot.asm](#6-bootasm)
7. [linker.ld](#7-linkerld)
8. [grub.cfg](#8-grubcfg)
9. [Makefile](#9-makefile)
10. [kernel.c and VGA text mode](#10-kernelc-and-vga-text-mode)

**Part 4: Guides**

11. [Guide: Writing C without libraries](#11-guide-writing-c-without-libraries)
12. [Guide: Talking to hardware with inb and outb](#12-guide-talking-to-hardware-with-inb-and-outb)
13. [Guide: Screen extras (cursor, scrolling, backspace)](#13-guide-screen-extras-cursor-scrolling-backspace)
14. [Guide: Serial port debug output](#14-guide-serial-port-debug-output)
15. [Guide: Keyboard input and a command line](#15-guide-keyboard-input-and-a-command-line)
16. [Guide: Getting the current time](#16-guide-getting-the-current-time)
17. [Guide: Memory without malloc](#17-guide-memory-without-malloc)
18. [Guide: Saving data to a disk](#18-guide-saving-data-to-a-disk)
19. [Guide: Testing and debugging](#19-guide-testing-and-debugging)

**Part 5: Planning and reference**

20. [Roadmap](#20-roadmap)
21. [Reading list](#21-reading-list)
22. [Glossary](#22-glossary)

---

# Part 1: Getting started

## 1. Running on Windows

Everything runs inside **WSL** (Windows Subsystem for Linux). WSL 2 runs a real Linux kernel in a lightweight virtual machine, so the Linux tools work normally. Learn more: [What is WSL?](https://learn.microsoft.com/en-us/windows/wsl/about)

### 1.1 Install WSL with Ubuntu

Open PowerShell **as administrator** and run:

```
wsl --install
```

Restart when asked, then open **Ubuntu** from the Start menu and create a Linux username and password.

### 1.2 Install the tools

In the Ubuntu terminal:

```
sudo apt update
sudo apt install build-essential gcc-multilib nasm grub-pc-bin grub-common xorriso mtools qemu-system-x86 gdb git
```

[Section 2](#2-what-each-tool-does) explains what each one is for.

### 1.3 Get the code

Clone into your Linux home folder. Building from `/mnt/c/...` (your Windows drive) works but is much slower, because every file access crosses from Linux to Windows.

```
cd ~
git clone https://github.com/gonephone424-code/MyOS.git
cd MyOS
```

### 1.4 Build and run

```
make run CC="gcc -m32" LDFLAGS="-m32 -T linker.ld -ffreestanding -O2 -nostdlib -no-pie -Wl,--build-id=none"
```

A QEMU window opens showing `hello world`.

**Why the long command?** The Makefile expects a cross-compiler called `i686-elf-gcc` (see [1.6](#16-using-a-cross-compiler-recommended)). Until you build one, the `CC=` and `LDFLAGS=` parts tell `make` to use Ubuntu's normal gcc in 32-bit mode (`-m32`).

**Tip:** to avoid typing that every time, put it in a small script. Create `build.sh` with:
```
#!/bin/sh
make "$@" CC="gcc -m32" LDFLAGS="-m32 -T linker.ld -ffreestanding -O2 -nostdlib -no-pie -Wl,--build-id=none"
```
Run `chmod +x build.sh` once. After that, `./build.sh run` builds and runs, and `./build.sh clean` cleans.

**No window appeared?** (common on Windows 10) Run QEMU inside the terminal instead:

```
qemu-system-i386 -cdrom myos.iso -display curses
```

To quit, press `Alt+2`, type `quit` and press Enter. You can also install [QEMU for Windows](https://www.qemu.org/download/#windows) and open the ISO from Windows. It's at `\\wsl$\Ubuntu\home\<your-linux-user>\MyOS\myos.iso`.

### 1.5 Editing the code

Install [VS Code](https://code.visualstudio.com/) and its [WSL extension](https://code.visualstudio.com/docs/remote/wsl), then run `code .` inside the `MyOS` folder. You edit the Linux files directly and get a Linux terminal built in.

### 1.6 Using a cross-compiler (recommended)

Ubuntu's gcc is built to make programs that run on Ubuntu. It quietly assumes things that aren't true inside a kernel: that there's a C library, that the stack protector works, that code should be position-independent, and more. We turn those off with flags, but a **cross-compiler** that targets "bare x86 with no OS" (`i686-elf`) avoids the problem completely.

- Why: [OSDev: Why do I need a Cross Compiler?](https://wiki.osdev.org/Why_do_I_need_a_Cross_Compiler%3F)
- How (about 20 minutes): [OSDev: GCC Cross-Compiler](https://wiki.osdev.org/GCC_Cross-Compiler)

With `i686-elf-gcc` installed, plain `make run` works.

### 1.7 Make commands

| Command | What it does |
|---------|--------------|
| `make` | Build `myos.iso` |
| `make run` | Build, then boot it in QEMU |
| `make run-kernel` | Boot `myos.bin` directly with QEMU's built-in Multiboot loader, skipping GRUB. Faster for quick tests |
| `make clean` | Delete build outputs |

### 1.8 Is it safe?

Yes. QEMU runs MyOS inside a **simulated** PC, so it can't touch your real disks or hardware. If it crashes or freezes, close the window. Even the disk guide ([section 18](#18-guide-saving-data-to-a-disk)) writes only to a file called `disk.img`, never to a real disk.

Be careful only when writing the ISO to a USB stick with `dd`: a wrong device name wipes that drive. Check with `lsblk` first, or use [Rufus](https://rufus.ie/) on Windows.

## 2. What each tool does

| Tool | Package | What it's for |
|------|---------|---------------|
| **gcc** | `build-essential` | Compiles C into machine code. [Manual](https://gcc.gnu.org/onlinedocs/gcc/) |
| **32-bit gcc support** | `gcc-multilib` | Lets Ubuntu's 64-bit gcc make 32-bit code with `-m32` |
| **make** | `build-essential` | Runs the build steps, rebuilding only what changed. [Manual](https://www.gnu.org/software/make/manual/make.html) |
| **NASM** | `nasm` | Assembles `boot.asm`. [Manual](https://www.nasm.us/doc/) |
| **ld** | `build-essential` | The linker: joins the compiled pieces into one kernel file, following `linker.ld`. [Manual](https://sourceware.org/binutils/docs/ld/) |
| **GRUB tools** | `grub-pc-bin`, `grub-common` | `grub-mkrescue` builds the bootable ISO, `grub-file` checks the kernel. `grub-pc-bin` is the BIOS version of GRUB that goes inside the ISO. [Manual](https://www.gnu.org/software/grub/manual/grub/grub.html) |
| **xorriso** | `xorriso` | Creates the ISO image (used by `grub-mkrescue`) |
| **mtools** | `mtools` | Creates FAT images (used by `grub-mkrescue` for the UEFI part of the ISO) |
| **QEMU** | `qemu-system-x86` | Emulates a whole PC so you can boot MyOS safely. [Docs](https://www.qemu.org/docs/master/system/invocation.html) |
| **gdb** | `gdb` | Debugger: pause the kernel, step through code, read memory. [Manual](https://sourceware.org/gdb/current/onlinedocs/gdb.html/) |
| **git** | `git` | Version control. [Pro Git book (free)](https://git-scm.com/book/en/v2) |

---

# Part 2: The big picture

## 3. How the computer boots MyOS

```
  Power on
     │
     ▼
  BIOS firmware        tests hardware, looks for something bootable
     │
     ▼
  El Torito boot       the ISO tells the BIOS where GRUB's boot code is
     │
     ▼
  GRUB                 reads grub.cfg, loads myos.bin at 2 MiB,
     │                 switches the CPU to 32-bit protected mode
     ▼
  _start (boot.asm)    sets up a stack, calls C
     │
     ▼
  kernel_main          clears the screen, checks GRUB's magic number,
                       prints "hello world"
```

1. **BIOS.** At power-on the CPU runs firmware called the BIOS. It tests the hardware (the POST) and looks for a bootable device. QEMU uses an open-source BIOS called [SeaBIOS](https://www.seabios.org/). Read more: [OSDev: Boot Sequence](https://wiki.osdev.org/Boot_Sequence)
2. **El Torito.** Bootable CDs follow the [El Torito standard](https://en.wikipedia.org/wiki/El_Torito_(CD-ROM_standard)): a "boot catalog" on the disc points to a boot image. `grub-mkrescue` puts GRUB's boot image there.
3. **GRUB** reads `/boot/grub/grub.cfg`, sees `multiboot /boot/myos.bin`, finds the Multiboot header in our kernel, copies the kernel to the addresses it asks for (2 MiB and up), switches the CPU into 32-bit protected mode, and jumps to `_start`.
4. **`_start`** (in `boot.asm`) is the first instruction of our own code. It creates a stack and calls `kernel_main`.
5. **`kernel_main`** (in `kernel.c`) does the rest.

The rules for the GRUB-to-kernel handoff come from the **Multiboot specification** ([section 6](#6-bootasm)).

## 4. Background concepts

### 4.1 Real mode and protected mode

x86 CPUs start in **real mode**: 16-bit, able to reach only about 1 MiB of memory, with no protection. This is for compatibility with the 1981 IBM PC. Modern systems switch to **protected mode** (32-bit, up to 4 GiB, memory protection, privilege levels) or **long mode** (64-bit). GRUB does the switch for us, so MyOS starts in 32-bit protected mode with interrupts **disabled** and paging **off**.

Read more: [OSDev: Real Mode](https://wiki.osdev.org/Real_Mode), [OSDev: Protected Mode](https://wiki.osdev.org/Protected_Mode)

### 4.2 The physical memory map

Not every address is free RAM. Some belong to firmware and hardware. The first 1 MiB of a PC:

| Address range | What's there |
|---------------|--------------|
| `0x00000`–`0x003FF` | Real-mode interrupt vector table |
| `0x00400`–`0x004FF` | BIOS Data Area |
| `0x00500`–`0x7FFFF` | Free memory (mostly) |
| `0x80000`–`0x9FFFF` | Extended BIOS Data Area, never overwrite |
| `0xA0000`–`0xBFFFF` | **Video memory**, including the text screen at `0xB8000` |
| `0xC0000`–`0xFFFFF` | Video BIOS, BIOS extensions, motherboard BIOS |

Above 1 MiB is mostly RAM, but there can be holes. [Section 17](#17-guide-memory-without-malloc) shows how to ask GRUB how much memory there is.

Read more: [OSDev: Memory Map (x86)](https://wiki.osdev.org/Memory_Map_(x86)), [OSDev: Detecting Memory (x86)](https://wiki.osdev.org/Detecting_Memory_(x86))

### 4.3 Two ways to talk to hardware

1. **Memory-mapped I/O (MMIO):** a device appears at normal memory addresses. The VGA text screen works this way: writing to address `0xB8000` puts a character on screen.
2. **Port I/O:** x86 also has a separate set of **65,536 I/O ports** (numbers `0x0000`–`0xFFFF`) reached only with the `in` and `out` instructions. The serial port, keyboard controller, clock chip and disk controller all work this way. [Section 12](#12-guide-talking-to-hardware-with-inb-and-outb) covers this in depth.

Read more: [OSDev: I/O Ports](https://wiki.osdev.org/I/O_Ports)

### 4.4 Polling and interrupts

How do you know when a device has something for you, like a key press?

- **Polling:** keep asking the device "anything new?" in a loop. Simple, and it works right now, but the CPU is 100% busy while waiting. **The guides in this README use polling.**
- **Interrupts:** the device signals the CPU, and the CPU jumps to a handler function. Efficient, but it needs a GDT, an IDT and handler code first. That's the next big step after the guides (see the [roadmap](#20-roadmap)).

Read more: [OSDev: Interrupts](https://wiki.osdev.org/Interrupts)

---

# Part 3: The current code, explained

## 5. Project layout

| File | What it does |
|------|--------------|
| `boot.asm` | The Multiboot header, stack setup, and the jump into C |
| `linker.ld` | Decides where each part of the kernel goes in memory |
| `iso/boot/grub/grub.cfg` | GRUB's boot menu entry |
| `Makefile` | Build rules for the kernel and the ISO |
| `kernel.c` | A small VGA text driver and `kernel_main` |

## 6. boot.asm

The first code of ours that runs. It has three jobs: prove to GRUB that it's a Multiboot kernel, set up a stack, and call `kernel_main`. It's written for [NASM](https://www.nasm.us/doc/), in Intel syntax (`mov destination, source`).

### 6.1 The Multiboot header

```nasm
MBALIGN		equ 1 << 0
MEMINFO		equ 1 << 1
FLAGS		equ MBALIGN | MEMINFO
MAGIC		equ 0x1BADB002
CHECKSUM	equ -(MAGIC + FLAGS)

section .multiboot
align 4
	dd MAGIC
	dd FLAGS
	dd CHECKSUM
```

**What is Multiboot?** An open standard for how a bootloader hands control to a kernel. Any Multiboot loader (GRUB, QEMU's `-kernel` option, and others) can boot any Multiboot kernel. The kernel identifies itself with a 12-byte **header**. GRUB searches for it in the **first 8 KiB (8192 bytes)** of the file, at an address that's a multiple of 4. That's why there's `align 4`, and why the linker script puts this section first.

`equ` defines a constant, like `#define` in C. `dd` ("define doubleword") emits 4 bytes containing the value.

| Name | Value | Why |
|------|-------|-----|
| `MAGIC` | `0x1BADB002` | Fixed by the spec. GRUB scans for exactly this value. Chosen to be unlikely to appear by accident (it reads like "1 BAD BOOT 2") |
| `MBALIGN` | `1 << 0` = `0x1` | Flag bit 0: load boot modules (extra files) at 4 KiB page boundaries |
| `MEMINFO` | `1 << 1` = `0x2` | Flag bit 1: give the kernel memory information. [Section 17](#17-guide-memory-without-malloc) uses it |
| `FLAGS` | `0x3` | Both flags, combined with bitwise OR (`\|`) |
| `CHECKSUM` | `-(MAGIC + FLAGS)` = `0xE4524FFB` | The spec requires `magic + flags + checksum = 0` in 32-bit arithmetic, so a random `0x1BADB002` in your code isn't mistaken for a header |

**Checking the math:** `0x1BADB002 + 0x3 = 0x1BADB005`, and `0x1BADB005 + 0xE4524FFB = 0x100000000`. That needs 33 bits, so in 32-bit arithmetic the top `1` is dropped and the result is `0`. ✓

Read more: [Multiboot Specification](https://www.gnu.org/software/grub/manual/multiboot/multiboot.html) (sections 3.1 and 3.2), [OSDev: Multiboot](https://wiki.osdev.org/Multiboot), [OSDev: Bare Bones](https://wiki.osdev.org/Bare_Bones)

### 6.2 The stack

```nasm
section .bss
align 16
stack_bottom:
	resb 16384
stack_top:
```

C needs a stack for local variables, arguments and return addresses. The Multiboot spec doesn't promise a valid stack pointer when GRUB jumps to us, so we make our own.

- **`.bss`** holds memory that starts as zeros. It takes no space in `myos.bin`. The file only records "reserve this much," and GRUB clears it.
- **`resb 16384`** reserves **16 KiB**. That's enough for now, but **large local arrays eat it fast**: `char buf[20000];` inside a function overflows it and silently corrupts other memory. See [section 11.9](#119-mind-the-stack).
- **`align 16`**: needed for the ABI rule in 6.3.
- **`stack_top` comes after `stack_bottom`** because the x86 stack **grows downward**: `push` first subtracts 4 from `esp`, then writes.

Read more: [OSDev: Stack](https://wiki.osdev.org/Stack)

### 6.3 _start

```nasm
section .text
global _start
extern kernel_main
_start:
	mov esp, stack_top
	sub esp, 8		; keep 16-byte alignment at call
	push ebx		; multiboot info pointer
	push eax		; multiboot magic
	call kernel_main
	cli
.hang:
	hlt
	jmp .hang
```

- **`global _start`** makes the label visible to the linker (`ENTRY(_start)` in `linker.ld`).
- **`extern kernel_main`** says "this is defined in another file." The linker connects it to `kernel.c`.
- **`mov esp, stack_top`** switches to our stack.

**What GRUB leaves in the registers:**
- **`eax` = `0x2BADB002`**: a *different* magic from the header's `0x1BADB002`. It means "you were loaded by a Multiboot bootloader."
- **`ebx`** = the physical address of the **Multiboot information structure** (memory sizes, memory map, command line, modules).

**Passing them to C:** on 32-bit x86, C functions (System V i386 calling convention, "cdecl") take their arguments **from the stack**, pushed **right to left**. `kernel_main(uint32_t magic, uint32_t mb_info)` has `magic` first, so we push `ebx` (the second argument) first, then `eax`.

**Why `sub esp, 8`?** The System V ABI requires `esp` to be a multiple of **16** right before a `call`, and GCC relies on it.

| Step | `esp` modulo 16 |
|------|-----------------|
| `mov esp, stack_top` | 0 |
| `sub esp, 8` | 8 |
| `push ebx` (−4) | 4 |
| `push eax` (−4) | **0** ✓ |

**`cli` / `hlt` / `jmp .hang`:** if `kernel_main` ever returns, we must not run into random memory. `cli` blocks normal interrupts, and `hlt` sleeps the CPU until an interrupt. Some interrupts (the NMI) can't be blocked and would wake it, so `jmp .hang` loops back to sleep. `.hang` with a dot is a NASM **local label**.

Read more: [OSDev: System V ABI](https://wiki.osdev.org/System_V_ABI), [OSDev: Calling Conventions](https://wiki.osdev.org/Calling_Conventions), [x86 instruction reference](https://www.felixcloutier.com/x86/)

### 6.4 The last line

```nasm
section .note.GNU-stack noalloc noexec nowrite progbits
```

This tells the Linux linker "this file doesn't need an executable stack." It only silences a linker warning and changes nothing in the kernel.

## 7. linker.ld

The compiler and assembler produce **object files** (`.o`) with no final addresses. The **linker** joins them and decides the address of everything, following the **linker script**.

```ld
ENTRY(_start)

SECTIONS
{
	. = 2M;

	.text BLOCK(4K) : ALIGN(4K)
	{
		*(.multiboot)
		*(.text)
	}

	.rodata BLOCK(4K) : ALIGN(4K)
	{
		*(.rodata*)
	}

	.data BLOCK(4K) : ALIGN(4K)
	{
		*(.data)
	}

	.bss BLOCK(4K) : ALIGN(4K)
	{
		*(COMMON)
		*(.bss)
	}
}
```

- **`ENTRY(_start)`**: GRUB jumps here.
- **`. = 2M;`**: `.` is the "current address." The kernel starts at **2 MiB** (`0x200000`). Below 1 MiB belongs to the BIOS and video hardware. 1 MiB was the traditional choice, but OSDev's Bare Bones tutorial moved to 2 MiB because UEFI systems made 1 MiB less reliable.
- **Sections:**

| Section | Contains | Example |
|---------|----------|---------|
| `.text` | Machine code | every function |
| `.rodata` | Read-only data | string literals like `"hello world\n"` |
| `.data` | Globals with a starting value | `static int x = 5;` |
| `.bss` | Globals that start at zero | `static size_t row;`, the stack |

- **`*(.multiboot)` first**: puts the header at the very start, inside GRUB's 8 KiB search area. `*` means "from every object file."
- **`BLOCK(4K) : ALIGN(4K)`**: each section starts on a **4 KiB** boundary, the x86 **page size**. Once you enable paging, permissions are set per page, so separating code from writable data lets you protect them separately.
- **`*(.rodata*)`**: the trailing `*` also catches variants like `.rodata.str1.1`.
- **`*(COMMON)`**: some compilers put uninitialized globals in a "COMMON" pseudo-section. This catches them.

[Section 17](#17-guide-memory-without-malloc) adds one line here to find where the kernel ends.

Read more: [OSDev: Linker Scripts](https://wiki.osdev.org/Linker_Scripts), [GNU ld: Linker Scripts](https://sourceware.org/binutils/docs/ld/Scripts.html), [OSDev: ELF](https://wiki.osdev.org/ELF)

## 8. grub.cfg

```
set timeout=0
set default=0

menuentry "myos" {
	multiboot /boot/myos.bin
	boot
}
```

- **`set timeout=0`**: skip the menu and boot immediately. Change it to `5` to see GRUB's menu for 5 seconds.
- **`set default=0`**: boot the first entry (counting from 0).
- **`multiboot /boot/myos.bin`**: load this file as a **Multiboot 1** kernel. The path is inside the ISO, where the Makefile copies the kernel.
- **`boot`**: start it.

Read more: [GRUB manual: multiboot](https://www.gnu.org/software/grub/manual/grub/html_node/multiboot.html), [OSDev: GRUB](https://wiki.osdev.org/GRUB)

## 9. Makefile

`make` reads rules like this:

```make
target: dependencies
	command
```

and runs `command` only when `target` is missing or older than a dependency. **Command lines must start with a Tab, not spaces.** That's the most common Makefile error ("missing separator").

### 9.1 Variables

```make
CC	?= i686-elf-gcc
AS	= nasm
CFLAGS	= -std=gnu11 -ffreestanding -O2 -Wall -Wextra -fno-pie -fno-stack-protector
LDFLAGS	= -T linker.ld -ffreestanding -O2 -nostdlib -no-pie -Wl,--build-id=none
OBJS	= boot.o kernel.o
```

`?=` sets a value only if it isn't already set, which is what lets `make CC="gcc -m32"` override the compiler. `OBJS` lists every piece of the kernel.

### 9.2 Compiler flags

| Flag | Meaning and reason |
|------|--------------------|
| `-std=gnu11` | C11 plus GNU extensions (inline assembly, attributes) |
| `-ffreestanding` | "There's no C library and no OS." GCC stops assuming `main`, `printf` and so on exist ([section 11](#11-guide-writing-c-without-libraries)) |
| `-O2` | Optimize. This is why `volatile` matters for hardware ([10.3](#103-the-code)) |
| `-Wall -Wextra` | Most warnings on. Warnings often point at real bugs |
| `-fno-pie` | Ubuntu's gcc makes position-independent code by default. Our kernel always loads at 2 MiB, and PIE needs runtime fix-ups we don't have |
| `-fno-stack-protector` | Ubuntu's gcc adds stack checks that read a secret through the `gs` register and call `__stack_chk_fail`. Neither exists in our kernel |

### 9.3 Linker flags

| Flag | Meaning and reason |
|------|--------------------|
| `-T linker.ld` | Use our linker script |
| `-nostdlib` | Don't link the C library or the startup code that normally runs before `main` |
| `-no-pie` | A normal fixed-address file (matches `-fno-pie`) |
| `-Wl,--build-id=none` | `-Wl,` passes an option to the linker. Ubuntu's linker otherwise adds a `.note.gnu.build-id` section, which can land *before* the Multiboot header and push it out of GRUB's 8 KiB search area |
| `-lgcc` | GCC's helper library. On 32-bit x86, 64-bit division (`uint64_t / uint64_t`) becomes a call to a helper like `__udivdi3` that lives there |

### 9.4 The rules

```make
boot.o: boot.asm
	$(AS) -f elf32 $< -o $@

kernel.o: kernel.c
	$(CC) $(CFLAGS) -c $< -o $@
```
`-f elf32` makes NASM produce the same 32-bit ELF object format as GCC, so the linker can join them. `-c` means "compile only, don't link." **Automatic variables:** `$<` is the first dependency and `$@` is the target.

```make
myos.bin: $(OBJS) linker.ld
	$(CC) $(LDFLAGS) -o $@ $(OBJS) -lgcc
	grub-file --is-x86-multiboot $@
```
Links the kernel, then `grub-file` checks the Multiboot header and fails the build if it's missing or wrong.

```make
myos.iso: myos.bin iso/boot/grub/grub.cfg
	cp myos.bin iso/boot/myos.bin
	grub-mkrescue -o $@ iso
```
Copies the kernel into the `iso/` folder tree, then turns the folder into a bootable ISO with GRUB inside.

### 9.5 Changes you'll make as the project grows

**1. A rule for every `.c` file.** Instead of writing a rule per file, replace the `kernel.o: kernel.c` rule with a **pattern rule**:
```make
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@
```
It means "any `X.o` is built from `X.c`." Then adding a file is just adding its `.o` to `OBJS`:
```make
OBJS	= boot.o kernel.o serial.o keyboard.o
```

**2. Rebuild when headers change.** Add `-MMD` to `CFLAGS` and this line at the end of the Makefile:
```make
-include $(OBJS:.o=.d)
```
`-MMD` writes a `.d` file listing the headers each `.c` file includes, and `-include` reads them, so editing a `.h` rebuilds every file that uses it. Add `*.d` to `make clean` and `.gitignore`.

**3. QEMU options**, once you follow the guides:
```make
run: myos.iso
	qemu-system-i386 -cdrom myos.iso -serial stdio -drive file=disk.img,format=raw,if=ide,index=0
```
`-serial stdio` is explained in [section 14](#14-guide-serial-port-debug-output) and `-drive` in [section 18](#18-guide-saving-data-to-a-disk).

Read more: [GNU make manual](https://www.gnu.org/software/make/manual/make.html), [OSDev: Makefile](https://wiki.osdev.org/Makefile), [GCC option index](https://gcc.gnu.org/onlinedocs/gcc/Option-Index.html)

## 10. kernel.c and VGA text mode

### 10.1 How VGA text mode works

At boot, the graphics card is in **VGA text mode 3**: **80 columns × 25 rows**, 16 colors. The card continuously reads the screen contents from memory at physical address **`0xB8000`** and redraws the screen many times a second. Writing to that memory changes the screen immediately. There's no "draw" function.

**Each character cell is 2 bytes:**

```
 Byte 0 (lower address)          Byte 1
┌──────────────────────────┐    ┌───┬───────────┬───────────────┐
│     character code       │    │ 7 │  6  5  4  │  3  2  1  0   │
│     (e.g. 'A' = 0x41)    │    │blk│background │  foreground   │
└──────────────────────────┘    └───┴───────────┴───────────────┘
```

80 × 25 = **2000 cells** = 4000 bytes. Cell number `row * 80 + col` is at address `0xB8000 + 2 * (row * 80 + col)`.

**The 16 colors:**

| # | Color | # | Color |
|---|-------|---|-------|
| 0 | Black | 8 | Dark gray |
| 1 | Blue | 9 | Light blue |
| 2 | Green | 10 | Light green |
| 3 | Cyan | 11 | Light cyan |
| 4 | Red | 12 | Light red |
| 5 | Magenta | 13 | Light magenta |
| 6 | Brown | 14 | Yellow |
| 7 | Light gray | 15 | White |

Colors 8–15 are the bright versions of 0–7 (bit 3 is the brightness bit).

**Attribute byte = `(background << 4) | foreground`:**
- **`0x07`**: background 0 (black), foreground 7 (light gray). The classic terminal look, used by our `color` variable.
- **`0x4F`**: background 4 (red), foreground 15 (white). Used for the error message.
- **`0x1E`**: yellow on blue. **`0x0A`**: light green on black.

**Bit 7** is "blink" by default (or a 4th background bit, depending on a VGA setting), so normally only backgrounds 0–7 are available.

**The character set** is IBM **Code Page 437**: codes 32–126 are ASCII, and the others include box-drawing lines (`┌─┐`), blocks (`░▒▓█`) and accented letters. Try printing `0xDB` (█).

Read more: [OSDev: Printing To Screen](https://wiki.osdev.org/Printing_To_Screen), [Wikipedia: VGA text mode](https://en.wikipedia.org/wiki/VGA_text_mode), [Wikipedia: Code page 437](https://en.wikipedia.org/wiki/Code_page_437), [OSDev: Text UI](https://wiki.osdev.org/Text_UI), [OSDev: VGA Hardware](https://wiki.osdev.org/VGA_Hardware)

### 10.2 The definitions

```c
#include <stdint.h>
#include <stddef.h>

#define VGA_WIDTH	80
#define VGA_HEIGHT	25
#define MB_MAGIC	0x2BADB002

static volatile uint16_t *const vga = (uint16_t *)0xB8000;
static size_t row;
static size_t col;
static uint8_t color = 0x07;	/* light grey on black */
```

- **`<stdint.h>`** gives exact-size types (`uint8_t`, `uint16_t`, `uint32_t`) and **`<stddef.h>`** gives `size_t` and `NULL`. They work in a kernel because they contain only type definitions, no code ([section 11.1](#111-what-you-have-and-what-you-dont)).
- **`uint16_t *`**: one cell is 16 bits, so `vga[i]` is cell `i` directly.
- **`volatile`**: this memory is hardware. With `-O2`, GCC could remove or merge writes that are never read back. `volatile` forces every access to really happen, in order.
- **`*const`**: the pointer never changes (the memory it points to does).
- **Using `0xB8000` directly works because paging is off**, so addresses are physical. Once paging is on, this address has to be mapped.
- **`row`, `col`** are the current position. `static` globals start at 0.
- **`static`** on these and on the functions means "private to this file." Other files can't see them. **If another file needs `term_putc`** (for example your `kprintf` or keyboard code), remove `static` from it and declare it in a header, as shown in [11.2](#112-splitting-code-into-files).

### 10.3 The code

```c
static void term_clear(void)
{
	for (size_t i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++)
		vga[i] = (uint16_t)' ' | (uint16_t)color << 8;
	row = 0;
	col = 0;
}
```
Fills all 2000 cells with a space in the current color, and resets the position.

**Building a cell:** `(uint16_t)c | (uint16_t)color << 8` puts the character in the **low** byte and the color in the **high** byte (`<< 8` shifts it up 8 bits). x86 is **little-endian**, which stores the low byte at the lower address, matching the cell layout: character first, then attribute.

```c
static void term_putc(char c)
{
	if (c == '\n') {
		col = 0;
		if (++row == VGA_HEIGHT)
			row = 0;
		return;
	}
	vga[row * VGA_WIDTH + col] = (uint16_t)c | (uint16_t)color << 8;
	if (++col == VGA_WIDTH) {
		col = 0;
		if (++row == VGA_HEIGHT)
			row = 0;
	}
}
```
- **Newline:** go to column 0 of the next row.
- **Other characters:** write at the current cell, move right, and wrap at column 80.
- **At the bottom** (row 25) it wraps back to row 0 and overwrites the top. [Section 13](#13-guide-screen-extras-cursor-scrolling-backspace) replaces this with scrolling.
- **A small bug to fix:** `(uint16_t)c` with a character above 127 (like `0xDB`) sign-extends, because `char` is signed on x86, and fills the high byte with 1s, overwriting the color. Use `(uint8_t)c` instead.

```c
void kernel_main(uint32_t magic, uint32_t mb_info)
{
	(void)mb_info;
	term_clear();
	if (magic != MB_MAGIC) {
		color = 0x4F;
		term_write("Not booted by a Multiboot loader!\n");
		return;
	}
	term_write("hello world\n");
}
```
- **`magic` and `mb_info`** come from `boot.asm`'s `push eax` / `push ebx`.
- **`MB_MAGIC` = `0x2BADB002`**: if it's missing, a Multiboot loader didn't start us, so `mb_info` is garbage and must not be used. The header says `0x1BADB002` ("I'm a Multiboot kernel") and the loader answers `0x2BADB002` ("I'm a Multiboot loader").
- **`(void)mb_info;`** tells the compiler the unused parameter is intentional, which silences a `-Wextra` warning. [Section 17](#17-guide-memory-without-malloc) uses it.
- **Returning** goes back to `_start`, which halts forever.

---

# Part 4: Guides

Each guide has the same structure:
- **Goal:** what you're building and why.
- **How it works:** the hardware or concept.
- **Code:** a tested example to learn from.
- **The numbers:** every magic number explained.
- **How to test it:** how to prove it works.
- **Read more:** articles for going deeper.

A suggested order: 11 → 12 → 14 (serial, because it makes debugging everything else easier) → 13 → 15 → 16 → 17 → 18. Section 19 is useful the whole way.

## 11. Guide: Writing C without libraries

**Goal:** understand what changes when you write C *for* an OS instead of *on top of* one, and how to replace the things you're used to.

### 11.1 What you have and what you don't

A normal C program calls the **C library** (`printf`, `malloc`, `fopen`, `time`), and the C library asks the OS to do the real work (draw text, give memory, read files, read the clock). **We are the OS**, so there's nothing underneath us. Code like this is called **freestanding**.

**Headers that still work**, because they contain only types and macros, no code:

| Header | Gives you |
|--------|-----------|
| `<stdint.h>` | `uint8_t`, `int32_t`, `uint64_t`, `uintptr_t`, `UINT32_MAX`, ... |
| `<stddef.h>` | `size_t`, `NULL`, `offsetof` |
| `<stdbool.h>` | `bool`, `true`, `false` |
| `<stdarg.h>` | `va_list`, `va_start`, `va_arg`, `va_end` for functions like `printf` ([11.5](#115-printing-numbers-kprintf)) |
| `<limits.h>` | `INT_MAX`, `CHAR_BIT`, ... |
| `<float.h>`, `<iso646.h>`, `<stdalign.h>`, `<stdnoreturn.h>` | Rarely needed |

**Everything else you build yourself.** Here's where each familiar thing comes from in a kernel:

| In normal C | In MyOS | Where |
|-------------|---------|-------|
| `printf` | Your own `kprintf` writing to VGA memory and the serial port | [11.5](#115-printing-numbers-kprintf), [14](#14-guide-serial-port-debug-output) |
| `scanf`, `getchar`, `fgets` | Read scancodes from the keyboard controller | [15](#15-guide-keyboard-input-and-a-command-line) |
| `strlen`, `strcmp`, `memcpy`, ... | Write them (short and simple) | [11.4](#114-the-functions-gcc-requires-and-string-functions) |
| `malloc` / `free` | Static arrays, then your own allocator | [17](#17-guide-memory-without-malloc) |
| `time`, `localtime` | Read the CMOS real-time clock chip | [16](#16-guide-getting-the-current-time) |
| `sleep` | Busy-wait now, timer interrupts later | [16.6](#166-measuring-time-and-waiting) |
| `rand` | Your own generator, seeded from the CPU's cycle counter | [11.7](#117-random-numbers) |
| `fopen`, `fwrite` | Your own disk driver and file system | [18](#18-guide-saving-data-to-a-disk) |
| `exit`, `abort` | Halt the CPU (`panic`) | [19.1](#191-panic-and-assert) |
| `assert` | Your own `ASSERT` macro | [19.1](#191-panic-and-assert) |

Read more: [GCC: Language Standards Supported by GCC](https://gcc.gnu.org/onlinedocs/gcc/Standards.html) (the freestanding part), [OSDev: C Library](https://wiki.osdev.org/C_Library)

### 11.2 Splitting code into files

As the kernel grows, put each part in its own file pair:

- **`serial.h`** declares what the module offers:
```c
#ifndef SERIAL_H
#define SERIAL_H

int serial_init(void);
void serial_putc(char c);
void serial_write(const char *s);

#endif
```
- **`serial.c`** contains the code. It does `#include "serial.h"` and defines the functions.
- **Any file that wants serial output** does `#include "serial.h"` and calls `serial_write`.
- **Add `serial.o` to `OBJS`** in the Makefile, with the pattern rule from [9.5](#95-changes-youll-make-as-the-project-grows).

**How the pieces connect:** each `.c` file is compiled alone into a `.o`. When `kernel.c` calls `serial_write`, the compiler only needs the **declaration** (from the header) to know its arguments, and leaves a note saying "fill in the address of `serial_write`." The **linker** then finds the function in `serial.o` and fills in the address. If you forget to add `serial.o` to `OBJS`, you get `undefined reference to 'serial_write'`.

- **`#ifndef` / `#define` / `#endif`** is an **include guard**: if a header gets included twice, the second copy is skipped.
- **`#include "file.h"`** (quotes) looks in your project folder first. **`#include <file.h>`** (angle brackets) looks in the compiler's folders. Use quotes for your own headers.
- **`static` functions** are private to their file. Use `static` for helpers, and leave it off functions other files need.
- **`extern int x;`** in a header declares a global variable defined in one `.c` file, so other files can use it.

Read more: [Wikipedia: Include guard](https://en.wikipedia.org/wiki/Include_guard), [Wikipedia: Linker](https://en.wikipedia.org/wiki/Linker_(computing))

### 11.3 Keywords that matter more in a kernel

| Keyword | Meaning | When you need it |
|---------|---------|------------------|
| `volatile` | Every read and write must really happen, in order | Pointers to hardware memory (`0xB8000`), and variables changed by interrupt handlers |
| `static` (on a global or function) | Private to this file | Helpers and module state |
| `static` (on a local variable) | Lives forever, not on the stack | Big buffers inside functions ([11.9](#119-mind-the-stack)) |
| `const` | Can't be changed | Tables, like the keyboard map. The data goes in `.rodata` |
| `inline` | Suggests pasting the code where it's called | Tiny functions like `inb`/`outb` |
| `__attribute__((packed))` | No padding bytes between struct fields | Structures whose exact byte layout is fixed by hardware or a disk format ([18.6](#186-saving-a-note-that-survives-a-reboot)) |
| `_Static_assert(cond, "msg")` | Compile-time check | Making sure a struct is exactly the size you expect |

### 11.4 The functions GCC requires, and string functions

**GCC's documentation says a freestanding program must provide `memcpy`, `memmove`, `memset` and `memcmp`**, because the compiler may insert calls to them on its own. For example, `char buf[256] = {0};` or copying a large struct can become a `memset` or `memcpy` call even though you never wrote one. Without them, you get `undefined reference to 'memset'` at link time.

```c
#include <stddef.h>

void *memset(void *dst, int val, size_t n)
{
	unsigned char *d = dst;
	while (n--)
		*d++ = (unsigned char)val;
	return dst;
}

void *memcpy(void *dst, const void *src, size_t n)
{
	unsigned char *d = dst;
	const unsigned char *s = src;
	while (n--)
		*d++ = *s++;
	return dst;
}

void *memmove(void *dst, const void *src, size_t n)
{
	unsigned char *d = dst;
	const unsigned char *s = src;
	if (d < s) {
		while (n--)
			*d++ = *s++;
	} else {
		while (n--)
			d[n] = s[n];
	}
	return dst;
}

int memcmp(const void *a, const void *b, size_t n)
{
	const unsigned char *x = a;
	const unsigned char *y = b;
	for (size_t i = 0; i < n; i++) {
		if (x[i] != y[i])
			return x[i] - y[i];
	}
	return 0;
}

size_t strlen(const char *s)
{
	size_t n = 0;
	while (s[n])
		n++;
	return n;
}

int strcmp(const char *a, const char *b)
{
	while (*a && *a == *b) {
		a++;
		b++;
	}
	return (unsigned char)*a - (unsigned char)*b;
}
```

- **`memmove` vs `memcpy`:** `memmove` works even when the source and destination **overlap**. If the destination is after the source, copying front-to-back would overwrite bytes before reading them, so it copies back-to-front instead. Screen scrolling is an overlapping copy.
- **`unsigned char`:** `char` is signed on x86, so bytes above 127 would be negative. The standard says comparisons treat bytes as unsigned.
- **Naming the header:** call it `kstring.h` rather than `string.h`, so it can't get mixed up with Linux's C library header.

**Test it:** print `strlen("hello")` (should be 5), and `strcmp("abc", "abd") < 0` (should be true).

### 11.5 Printing numbers: kprintf

You can't print a number until you turn it into characters yourself. The trick: `n % 10` gives the last digit and `n / 10` removes it, so the digits come out **backwards**. Store them in a buffer, then print the buffer in reverse.

```c
#include <stdarg.h>
#include <stdint.h>

void term_putc(char c);
void serial_putc(char c);

static void kputc(char c)
{
	term_putc(c);
	serial_putc(c);
}

static void print_uint(uint32_t n, uint32_t base)
{
	char buf[12];
	int i = 0;
	do {
		buf[i++] = "0123456789abcdef"[n % base];
		n /= base;
	} while (n);
	while (i--)
		kputc(buf[i]);
}

void kprintf(const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	for (; *fmt; fmt++) {
		if (*fmt != '%') {
			kputc(*fmt);
			continue;
		}
		fmt++;
		if (*fmt == 's') {
			const char *s = va_arg(ap, const char *);
			if (!s)
				s = "(null)";
			while (*s)
				kputc(*s++);
		} else if (*fmt == 'c') {
			kputc((char)va_arg(ap, int));
		} else if (*fmt == 'd') {
			int v = va_arg(ap, int);
			if (v < 0) {
				kputc('-');
				print_uint(-(uint32_t)v, 10);
			} else {
				print_uint(v, 10);
			}
		} else if (*fmt == 'u') {
			print_uint(va_arg(ap, uint32_t), 10);
		} else if (*fmt == 'x') {
			print_uint(va_arg(ap, uint32_t), 16);
		} else if (*fmt == '%') {
			kputc('%');
		} else if (*fmt == '\0') {
			break;
		} else {
			kputc('%');
			kputc(*fmt);
		}
	}
	va_end(ap);
}
```

**How it works:**
- **`...`** makes it a **variadic** function: it takes any number of extra arguments. `va_start` starts reading them, `va_arg(ap, type)` takes the next one as that type, and `va_end` finishes. The format string is the only way to know the types, which is why a wrong `%` code prints garbage.
- **`"0123456789abcdef"[n % base]`** indexes into a string literal. It turns a digit value (0–15) into its character, for both decimal and hex.
- **`buf[12]`**: the largest 32-bit number, 4294967295, has 10 digits. 12 leaves room to spare.
- **`do ... while`** instead of `while` so that `0` still prints one digit.
- **`-(uint32_t)v`** instead of `-v`: the smallest `int`, −2147483648, has no positive `int` equivalent, so negating it as an `int` overflows. Negating as unsigned works for every value.
- **`'c'` reads an `int`**, because C promotes `char` arguments to `int` when passing them to variadic functions.
- **Using it:** `kprintf("x = %d, addr = 0x%x\n", x, (uint32_t)ptr);`

**Test it:**
```c
kprintf("%s %c %d %u %x %%\n", "str", 'Z', -42, 42u, 0xBEEFu);
```
should print `str Z -42 42 beef %`.

**Ideas to extend it:** `%p` for pointers, padding like `%08x`, and `%llu` for 64-bit numbers (that needs `-lgcc`, already in the Makefile, because 64-bit division on 32-bit x86 calls a helper function).

Read more: [OSDev: Printing To Screen](https://wiki.osdev.org/Printing_To_Screen), [Wikipedia: Variadic function](https://en.wikipedia.org/wiki/Variadic_function)

### 11.6 Bit manipulation cheat sheet

Hardware registers pack many settings into one byte, so you'll use these constantly:

| Goal | Code | Example |
|------|------|---------|
| A value with only bit `n` set | `1 << n` | `1 << 5` = `0x20` |
| Is bit `n` set? | `x & (1 << n)` | `if (status & 0x20)` |
| Set bit `n` | `x \|= (1 << n)` | |
| Clear bit `n` | `x &= ~(1 << n)` | `sc &= ~0x80` |
| Flip bit `n` | `x ^= (1 << n)` | |
| Low byte of a 16-bit value | `x & 0xFF` | |
| High byte of a 16-bit value | `(x >> 8) & 0xFF` | |
| Join two bytes | `(hi << 8) \| lo` | |
| Round up to a multiple of 16 | `(x + 15) & ~15` | [section 17](#17-guide-memory-without-malloc) |

**Hex and binary:** each hex digit is exactly 4 bits, so `0xC7` is `1100 0111`. That's why datasheets use hex. Practice converting until you can read bits from hex at a glance.

### 11.7 Random numbers

There's no `rand()`, but a good simple generator is a few lines. **Xorshift32**, by George Marsaglia:

```c
static uint32_t rng_state;

uint32_t rand32(void)
{
	uint32_t x = rng_state;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	return rng_state = x;
}
```

- **13, 17, 5** are shift amounts Marsaglia found that make the generator go through all 2³² − 1 non-zero values before repeating.
- **The seed must not be 0**, because shifting and XORing zero always gives zero.
- **Seeding** with something that changes every boot: the CPU's **time stamp counter**, which counts clock cycles since power-on ([12.5](#125-more-port-and-cpu-helpers)):
```c
rng_state = (uint32_t)rdtsc() | 1;
```
  `| 1` guarantees the seed is non-zero. You could also mix in the clock from [section 16](#16-guide-getting-the-current-time).
- **A number from 0 to 99:** `rand32() % 100`.

This is fine for games and tests, **not** for passwords or security.

Read more: [Wikipedia: Xorshift](https://en.wikipedia.org/wiki/Xorshift), [OSDev: Random Number Generator](https://wiki.osdev.org/Random_Number_Generator)

### 11.8 Avoid floating point (for now)

`float` and `double` use the CPU's floating-point unit, whose state the kernel hasn't set up or saved. Once you have multiple processes, one process's float values would leak into another's. Most kernels (Linux included) avoid floats inside the kernel completely. Use integers: for example, store time in milliseconds, and money in cents.

Read more: [OSDev: FPU](https://wiki.osdev.org/FPU)

### 11.9 Mind the stack

Our stack is only **16 KiB** ([6.2](#62-the-stack)), and nothing warns you when you overflow it. It just overwrites whatever is below the stack, causing strange bugs.

- **Don't** put big arrays in local variables: `char buf[8192];` uses half the stack.
- **Do** make big buffers `static` (they go in `.bss`, not on the stack) or global.
- **Avoid deep recursion.**
- If you need more, increase `resb 16384` in `boot.asm`.

## 12. Guide: Talking to hardware with inb and outb

**Goal:** be able to read and write any I/O port from C. Every driver in the following guides is built on this.

### 12.1 What I/O ports are

x86 CPUs have two separate address spaces:
- **Memory addresses**, used by normal instructions like `mov`.
- **I/O port numbers** from `0x0000` to `0xFFFF`, used only by the instructions **`in`** (read from a port) and **`out`** (write to a port).

Each device listens on a fixed range of port numbers, set by PC standards decades ago. Writing to a port sends a value to the device, and reading asks the device for a value. **Some ports mean different things when read and when written.** For example, reading the keyboard controller's port `0x64` gives its status, while writing to it sends a command.

**Common PC ports:**

| Ports | Device | Guide |
|-------|--------|-------|
| `0x20`–`0x21`, `0xA0`–`0xA1` | Interrupt controllers (PIC) | roadmap |
| `0x40`–`0x43` | Timer (PIT) | [16.6](#166-measuring-time-and-waiting) |
| `0x60`, `0x64` | Keyboard controller (PS/2) | [15](#15-guide-keyboard-input-and-a-command-line) |
| `0x70`–`0x71` | CMOS and real-time clock | [16](#16-guide-getting-the-current-time) |
| `0x80` | POST code port, unused by devices | [12.5](#125-more-port-and-cpu-helpers) |
| `0x1F0`–`0x1F7`, `0x3F6` | Primary ATA disk controller | [18](#18-guide-saving-data-to-a-disk) |
| `0x3D4`–`0x3D5` | VGA CRT controller (cursor) | [13](#13-guide-screen-extras-cursor-scrolling-backspace) |
| `0x3F8`–`0x3FF` | Serial port COM1 | [14](#14-guide-serial-port-debug-output) |

Read more: [OSDev: I/O Ports](https://wiki.osdev.org/I/O_Ports) (full list)

### 12.2 Why C needs help

C has no syntax for `in` and `out`, so we use **GCC inline assembly**: assembly instructions embedded inside a C function, with the compiler moving values between your C variables and the registers the instruction needs.

Put these in `io.h`:

```c
#ifndef IO_H
#define IO_H

#include <stdint.h>

static inline void outb(uint16_t port, uint8_t val)
{
	__asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port) : "memory");
}

static inline uint8_t inb(uint16_t port)
{
	uint8_t val;
	__asm__ volatile ("inb %1, %0" : "=a"(val) : "Nd"(port) : "memory");
	return val;
}

#endif
```

### 12.3 Reading inline assembly piece by piece

The general shape:
```
__asm__ volatile ( "instruction" : outputs : inputs : clobbers );
```

**Taking `outb` apart:**

| Piece | Meaning |
|-------|---------|
| `__asm__` | "Assembly follows." (`asm` also works in GNU C, but `__asm__` works in every mode) |
| `volatile` | Never delete this, never move it, never merge it with another one. Without it, GCC could remove an `inb` whose result looks unused, or merge two identical reads, but with hardware each access matters |
| `"outb %0, %1"` | The instruction, in **AT&T syntax**, which puts the **source first**, the opposite of NASM. `%0` and `%1` are replaced by the operands, numbered in order: outputs first, then inputs |
| (empty output list) | `outb` produces no value |
| `"a"(val)` | Input `%0`: put `val` in the **`a` register** (`al` for a byte). The `out` instruction *requires* its data in `al`/`ax`/`eax` |
| `"Nd"(port)` | Input `%1`: either a **constant 0–255** built into the instruction (`N`), or the **`dx` register** (`d`). The `out` instruction accepts only these two forms for the port. So `outb(0x60, x)` becomes a single instruction with `0x60` built in, while `outb(0x3F8, x)` (above 255) loads `0x3F8` into `dx` first |
| `"memory"` | Clobber: "this may read or write memory." Prevents GCC from moving memory reads and writes across the port access, which matters when a device's behavior depends on the order of operations |

**In `inb`:** `"=a"(val)` is an **output** (`=` means "written by the asm") taken from the `a` register.

**`static inline`** in a header: every file that includes `io.h` gets a private copy, and GCC pastes the single instruction where it's called, so there's no function call overhead.

**What it compiles to:** `outb(0x3F8, 'A')` becomes roughly:
```nasm
mov al, 0x41
mov dx, 0x3F8
out dx, al
```

### 12.4 Bigger sizes: words and doublewords

Some devices move 16 or 32 bits at a time. The disk controller, for example, transfers data 16 bits at a time:

```c
static inline void outw(uint16_t port, uint16_t val)
{
	__asm__ volatile ("outw %0, %1" : : "a"(val), "Nd"(port) : "memory");
}

static inline uint16_t inw(uint16_t port)
{
	uint16_t val;
	__asm__ volatile ("inw %1, %0" : "=a"(val) : "Nd"(port) : "memory");
	return val;
}
```

The suffix gives the size: **b** = byte (8 bits), **w** = word (16), **l** = long (32). `outl`/`inl` follow the same pattern with `uint32_t`.

### 12.5 More port and CPU helpers

```c
/* tiny delay: port 0x80 is unused */
static inline void io_wait(void)
{
	outb(0x80, 0);
}

static inline uint64_t rdtsc(void)
{
	uint32_t lo, hi;
	__asm__ volatile ("rdtsc" : "=a"(lo), "=d"(hi));
	return ((uint64_t)hi << 32) | lo;
}
```

- **`io_wait`:** some old devices need a short pause between port accesses. Port `0x80` was used by the BIOS to show boot progress codes and no device responds to it, so writing to it is a harmless way to waste about 1 microsecond.
- **`rdtsc`** (Read Time-Stamp Counter): the CPU counts its clock cycles since power-on in a 64-bit counter. The instruction returns the low 32 bits in `eax` and the high 32 in `edx` (two outputs: `"=a"` and `"=d"`), and we join them. It's useful for measuring how long code takes and for random seeds. It's **not** a clock, because cycles-per-second differs between CPUs and can change with power saving.

### 12.6 How to test it

Port I/O is easiest to test with the serial port ([section 14](#14-guide-serial-port-debug-output)), which has a built-in self-test. A quicker check right now: read the CMOS clock's seconds register and print it twice, a few seconds apart:

```c
outb(0x70, 0x00);
uint8_t sec = inb(0x71);
```
The value should change between runs. (It's in BCD format, see [16.3](#163-bcd-format).)

Read more:
- [OSDev: Inline Assembly](https://wiki.osdev.org/Inline_Assembly)
- [OSDev: Inline Assembly/Examples](https://wiki.osdev.org/Inline_Assembly/Examples), where these functions come from
- [GCC: Extended Asm](https://gcc.gnu.org/onlinedocs/gcc/Extended-Asm.html)
- [GCC: Machine Constraints](https://gcc.gnu.org/onlinedocs/gcc/Machine-Constraints.html) (the x86 section explains `a`, `d`, `N`)
- [x86 reference: OUT](https://www.felixcloutier.com/x86/out), [IN](https://www.felixcloutier.com/x86/in), [RDTSC](https://www.felixcloutier.com/x86/rdtsc)

## 13. Guide: Screen extras (cursor, scrolling, backspace)

**Goal:** make the screen behave like a real terminal: a blinking cursor that follows the text, scrolling instead of wrapping to the top, and Backspace that erases. You need Backspace before keyboard input makes sense.

### 13.1 The hardware cursor

The blinking underscore isn't in screen memory. The VGA card draws it at a position stored in its **CRT Controller (CRTC)** registers. There are many CRTC registers but only two ports, so VGA uses an **index/data pair**: write the register number to **`0x3D4`**, then the value to **`0x3D5`**.

```c
static void move_cursor(void)
{
	uint16_t pos = row * VGA_WIDTH + col;
	outb(0x3D4, 0x0F);
	outb(0x3D5, pos & 0xFF);
	outb(0x3D4, 0x0E);
	outb(0x3D5, pos >> 8);
}
```

| Number | Meaning |
|--------|---------|
| `0x3D4` | CRTC **index** port: "which register?" |
| `0x3D5` | CRTC **data** port: "this value" |
| `0x0F` | Register: cursor location, **low** 8 bits |
| `0x0E` | Register: cursor location, **high** 8 bits |

The position is a cell number up to 1999, which doesn't fit in 8 bits, so it's split across two registers. Call `move_cursor()` at the end of `term_putc` and `term_clear`.

**Why `0x3D4`?** Monochrome adapters used `0x3B4`. Color VGA in color mode (which QEMU and every modern PC start in) uses `0x3D4`. Registers **`0x0A`** and **`0x0B`** set the cursor's shape. Writing `0x20` to `0x0A` hides it.

Read more: [OSDev: Text Mode Cursor](https://wiki.osdev.org/Text_Mode_Cursor), [FreeVGA: CRT Controller Registers](http://www.osdever.net/FreeVGA/vga/crtcreg.htm)

### 13.2 Scrolling

When the text reaches the bottom, move every row up by one and clear the last row:

```c
static void scroll(void)
{
	for (size_t i = 0; i < VGA_WIDTH * (VGA_HEIGHT - 1); i++)
		vga[i] = vga[i + VGA_WIDTH];
	for (size_t i = 0; i < VGA_WIDTH; i++)
		vga[(VGA_HEIGHT - 1) * VGA_WIDTH + i] = ' ' | (uint16_t)color << 8;
	row = VGA_HEIGHT - 1;
}
```

`vga[i + VGA_WIDTH]` is the same column one row down, so each cell copies from the cell below it. In `term_putc`, replace both `if (++row == VGA_HEIGHT) row = 0;` with `if (++row == VGA_HEIGHT) scroll();`.

**Test it:** print 50 numbered lines with a loop. The last 25 should be visible, ending at the bottom.

### 13.3 Backspace

Add this at the start of `term_putc`:

```c
if (c == '\b') {
	if (col > 0)
		col--;
	vga[row * VGA_WIDTH + col] = ' ' | (uint16_t)color << 8;
	return;
}
```

Move back one cell and write a space over the character there. `'\b'` is ASCII 8, the code for Backspace. (You can also make it move to the end of the previous row when `col` is 0.)

## 14. Guide: Serial port debug output

**Goal:** send text from your kernel to a terminal on your computer. This is the most useful debugging tool in OS development:
- It works even when the screen code is broken, or the screen is full of output.
- The output stays in your terminal or a log file after a crash, so you can scroll back.
- You can copy and search it.

### 14.1 How it works

A serial port sends bytes one bit at a time over a wire. It's driven by a chip called a **UART** (Universal Asynchronous Receiver-Transmitter). PCs use the **16550** model or compatibles. Hardly any modern PC has a serial port, but **every emulator does**, and QEMU can connect it to your terminal.

Each serial port has 8 registers at consecutive ports from a **base address**. **COM1 is at `0x3F8`** (COM2 is `0x2F8`).

| Offset | Register | Meaning |
|--------|----------|---------|
| +0 | Data | Write: send a byte. Read: receive a byte. **When DLAB = 1:** speed divisor, low byte |
| +1 | IER (Interrupt Enable) | Which events cause interrupts. **When DLAB = 1:** divisor, high byte |
| +2 | FCR (FIFO Control), write | Set up the FIFO buffers |
| +3 | LCR (Line Control) | Data format. Bit 7 is **DLAB** |
| +4 | MCR (Modem Control) | Control lines and loopback test mode |
| +5 | LSR (Line Status) | Can I send? Did something arrive? Errors? |
| +6 | MSR (Modem Status) | State of incoming control lines |
| +7 | Scratch | A spare byte |

**DLAB** (Divisor Latch Access Bit): the chip has more settings than ports, so setting bit 7 of the LCR temporarily turns offsets +0 and +1 into the speed setting.

### 14.2 The code

```c
#include <stdint.h>
#include "io.h"

#define COM1	0x3F8

int serial_init(void)
{
	outb(COM1 + 1, 0x00);	/* IER: no interrupts */
	outb(COM1 + 3, 0x80);	/* LCR: DLAB on */
	outb(COM1 + 0, 0x03);	/* divisor low: 38400 baud */
	outb(COM1 + 1, 0x00);	/* divisor high */
	outb(COM1 + 3, 0x03);	/* LCR: 8N1, DLAB off */
	outb(COM1 + 2, 0xC7);	/* FCR: enable + clear FIFOs */
	outb(COM1 + 4, 0x13);	/* MCR: loopback + DTR + RTS */
	outb(COM1 + 0, 0xAE);	/* send a test byte */
	if (inb(COM1 + 0) != 0xAE)
		return -1;	/* no working UART */
	outb(COM1 + 4, 0x03);	/* MCR: normal, DTR + RTS */
	return 0;
}

void serial_putc(char c)
{
	if (c == '\n')
		serial_putc('\r');
	while (!(inb(COM1 + 5) & 0x20))
		;
	outb(COM1, (uint8_t)c);
}

void serial_write(const char *s)
{
	while (*s)
		serial_putc(*s++);
}

int serial_received(void)
{
	return inb(COM1 + 5) & 0x01;
}

char serial_getc(void)
{
	while (!serial_received())
		;
	return (char)inb(COM1);
}
```

### 14.3 The numbers, step by step

**1. `IER ← 0x00`:** no interrupts. We poll, and there are no interrupt handlers yet, so an interrupt would crash the kernel.

**2. `LCR ← 0x80`:** `0x80` = `1000 0000`, only bit 7 (DLAB) set.

**3–4. Divisor = 3.** The speed (**baud rate**, roughly bits per second) is:
```
baud = 115200 / divisor
```
115200 is the chip's maximum, set by its clock crystal. Divisor **3** → **38400 baud**. (1 → 115200, 12 → 9600.) The divisor is 16 bits: low byte `0x03` at +0, high byte `0x00` at +1.

**5. `LCR ← 0x03`: format "8N1", DLAB off.** `0x03` = `0000 0011`:

| Bits | Value | Meaning |
|------|-------|---------|
| 1–0 | `11` | 8 data bits (`00`=5, `01`=6, `10`=7, `11`=8) |
| 2 | `0` | 1 stop bit |
| 5–3 | `000` | No parity |
| 6 | `0` | No break |
| 7 | `0` | DLAB off |

"8N1" is the format almost everything uses. Each byte goes on the wire as 10 bits (a start bit, 8 data bits, a stop bit), so 38400 baud ≈ 3840 bytes per second. QEMU doesn't really enforce the speed, but real hardware on both ends must match.

**6. `FCR ← 0xC7`:** the 16550 has 16-byte **FIFO** buffers (first in, first out queues) so bytes can wait while the CPU is busy. `0xC7` = `1100 0111`:

| Bits | Value | Meaning |
|------|-------|---------|
| 0 | `1` | Enable FIFOs |
| 1 | `1` | Clear the receive FIFO |
| 2 | `1` | Clear the transmit FIFO |
| 3 | `0` | No DMA |
| 7–6 | `11` | Interrupt when 14 bytes arrive (only matters with interrupts) |

**7. The loopback self-test.** The MCR (Modem Control Register) bits:

| Bit | Mask | Name | Meaning |
|-----|------|------|---------|
| 0 | `0x01` | DTR | "Ready" signal |
| 1 | `0x02` | RTS | "Request to send" signal |
| 2 | `0x04` | OUT1 | Unused on PCs |
| 3 | `0x08` | OUT2 | On PCs, connects the UART's interrupt line |
| 4 | `0x10` | LOOP | **Loopback**: whatever you send comes straight back |

`0x13` = LOOP + RTS + DTR. We send `0xAE` and read it back. If it doesn't match, there's no working serial port, and `serial_init` returns −1. (`0xAE` = `1010 1110` is just an arbitrary pattern with a mix of 0 and 1 bits.) Then `0x03` (DTR + RTS) returns to normal mode. **OUT2 stays off** because we poll. Once you use serial interrupts, use `0x0B` instead.

**Sending (`serial_putc`):** Line Status Register bit 5 (**`0x20`**, "THRE," Transmitter Holding Register Empty) is 1 when the chip can take another byte. We wait for it, then write. **Receiving:** LSR bit 0 (**`0x01`**, "Data Ready") is 1 when a byte has arrived.

**Why `'\n'` becomes `"\r\n"`:** terminals act like typewriters. `\r` (carriage return) goes back to the start of the line, and `\n` (line feed) goes down one line. Without `\r`, each line would start where the last one ended.

### 14.4 Connecting it in QEMU

Add `-serial stdio` to the QEMU command in the Makefile:
```make
run: myos.iso
	qemu-system-i386 -cdrom myos.iso -serial stdio
```

| QEMU option | Where serial goes |
|-------------|-------------------|
| `-serial stdio` | Your Ubuntu terminal. Typing in that terminal also sends characters *to* the OS (read them with `serial_getc`) |
| `-serial file:serial.log` | A file. Use this with `-display curses`, which needs the terminal for the screen |

### 14.5 How to test it

In `kernel_main`:
```c
if (serial_init() == 0)
	serial_write("serial works\n");
else
	term_write("no serial port\n");
```

Run `make run`. **`serial works` should appear in your Ubuntu terminal**, not in the QEMU window. To test receiving, add a loop that echoes characters: `for (;;) serial_putc(serial_getc());`, then type in the terminal.

**Making it your debug log:** once [kprintf](#115-printing-numbers-kprintf) writes to both screen and serial, everything you print is also logged. A habit worth building: print a line when each part of the kernel starts (`"serial: ok"`, `"keyboard: ok"`). When something crashes, the last line shows how far it got.

Read more:
- [OSDev: Serial Ports](https://wiki.osdev.org/Serial_Ports), the main reference for this guide
- [Lammert Bies: Serial UART, an in-depth tutorial](https://www.lammertbies.nl/comm/info/serial-uart)
- [Wikipedia: 16550 UART](https://en.wikipedia.org/wiki/16550_UART), [8-N-1](https://en.wikipedia.org/wiki/8-N-1)

## 15. Guide: Keyboard input and a command line

**Goal:** read key presses, turn them into characters, read whole lines with Backspace support, and run commands from a table. This is the start of your shell.

### 15.1 The PS/2 controller

The keyboard connects to the **PS/2 controller**, also called the **8042** after the original Intel chip. USB keyboards usually work too, because firmware emulates a PS/2 controller ("USB legacy support"). QEMU emulates one.

| Port | Read | Write |
|------|------|-------|
| **`0x60`** | **Data:** the next byte from the keyboard | Data to the keyboard |
| **`0x64`** | **Status register** | Commands to the controller |

**Status register bits:**

| Bit | Mask | Meaning |
|-----|------|---------|
| 0 | `0x01` | **Output buffer full:** a byte is waiting at `0x60`. Check before reading |
| 1 | `0x02` | **Input buffer full:** controller busy. Wait for 0 before *writing* to `0x60` or `0x64` |
| 5 | `0x20` | On many controllers, the byte came from the mouse, not the keyboard |

Read more: [OSDev: "8042" PS/2 Controller](https://wiki.osdev.org/%228042%22_PS/2_Controller)

### 15.2 Scancodes

The keyboard doesn't send letters. It sends **scancodes**: numbers identifying the **physical key**. Turning them into characters is our job, which is also how keyboard layouts work (US, Hebrew, French: same scancodes, different tables).

Keyboards send **scancode set 2**, but the controller **translates** it to **set 1** by default for compatibility with the original IBM PC, so **we receive set 1**:

- **Press ("make code"):** e.g. `0x1E` = A, `0x1C` = Enter.
- **Release ("break code"):** the same code **+ `0x80`** (bit 7 set). `0x9E` = A released.
- **Extended keys** (arrows, right Ctrl, Delete, ...) send **`0xE0`** first, then a code. Up arrow = `0xE0 0x48`, Down = `0xE0 0x50`, Left = `0xE0 0x4B`, Right = `0xE0 0x4D`.
- **Holding a key** repeats the make code, which is why holding a letter types it many times.

| Key | Press | Release |
|-----|-------|---------|
| Left Shift | `0x2A` | `0xAA` |
| Right Shift | `0x36` | `0xB6` |
| Caps Lock | `0x3A` | `0xBA` |
| Left Ctrl | `0x1D` | `0x9D` |
| Enter | `0x1C` | `0x9C` |
| Backspace | `0x0E` | `0x8E` |

Read more: [OSDev: PS/2 Keyboard](https://wiki.osdev.org/PS/2_Keyboard) (full tables), [Andries Brouwer: Keyboard scancodes](https://aeb.win.tue.nl/linux/kbd/scancodes.html), [Wikipedia: Scancode](https://en.wikipedia.org/wiki/Scancode)

### 15.3 Step 1: see the raw scancodes

Before converting anything, look at what the keyboard really sends. This is the best way to learn how it behaves:

```c
uint8_t kbd_read_scancode(void)
{
	while (!(inb(0x64) & 0x01))
		;
	return inb(0x60);
}
```

**Polling:** wait until status bit 0 says a byte is waiting, then read port `0x60`. Reading it also tells the controller the byte was taken. This works now because GRUB leaves interrupts disabled, so no interrupt handler grabs the byte first.

**Test it** in `kernel_main`:
```c
for (;;)
	kprintf("%x ", kbd_read_scancode());
```
Press and release `a`: you should see `1e 9e`. Press an arrow: `e0 48 e0 c8`. Hold Shift and press `a`: `2a 1e 9e aa`.

### 15.4 Step 2: scancodes to characters

```c
static const char keymap[] = {
	0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
	'\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
	0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
	0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
	'*', 0, ' '
};

static const char keymap_shift[] = {
	0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
	'\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
	0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
	0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
	'*', 0, ' '
};
```

The **index is the scancode** and the **value is the character**: `keymap[0x1E]` = `'a'`. Each line of the table is one row of a real keyboard:

| Line | Scancodes | Keys |
|------|-----------|------|
| 1 | `0x00`–`0x0E` | (none), Esc, `1`–`0`, `-`, `=`, Backspace |
| 2 | `0x0F`–`0x1C` | Tab, `q`–`p`, `[`, `]`, Enter |
| 3 | `0x1D`–`0x29` | Left Ctrl, `a`–`l`, `;`, `'`, `` ` `` |
| 4 | `0x2A`–`0x36` | Left Shift, `\`, `z`–`m`, `,`, `.`, `/`, Right Shift |
| 5 | `0x37`–`0x39` | keypad `*`, Left Alt, Space |

- **`0`** = a key with no character (Ctrl, Shift, Alt).
- **`27`** = ASCII **Escape**. **`'\b'`** (8) = Backspace, **`'\t'`** (9) = Tab, **`'\n'`** (10) = Enter.
- **`'\''`** and **`'\\'`** are how C writes a single quote and a backslash.
- This is the **US QWERTY** layout. Another layout is another pair of tables.

```c
static int shift;

char kbd_getchar(void)
{
	for (;;) {
		uint8_t sc = kbd_read_scancode();
		if (sc == 0xE0) {
			kbd_read_scancode();	/* skip extended key */
			continue;
		}
		if (sc & 0x80) {
			sc &= 0x7F;
			if (sc == 0x2A || sc == 0x36)
				shift = 0;
			continue;
		}
		if (sc == 0x2A || sc == 0x36) {
			shift = 1;
			continue;
		}
		if (sc >= sizeof(keymap))
			continue;
		char c = shift ? keymap_shift[sc] : keymap[sc];
		if (c)
			return c;
	}
}
```

1. **`0xE0`:** read and throw away the next byte (extended keys aren't supported yet).
2. **`sc & 0x80`:** a release. `sc &= 0x7F` removes the release bit (`0x7F` = `0111 1111`). If Shift was released, turn it off. Ignore all other releases, because we type on press.
3. **Shift pressed:** turn it on.
4. **`sc >= sizeof(keymap)`:** the key is past the end of our table (F1–F12, keypad). **Without this check, F-keys would read memory past the array.**
5. **Look up** the character in the right table. Skip keys that map to `0`.

**Adding Caps Lock** (scancode `0x3A`): keep a `caps` variable, flip it on press (`caps = !caps;`), and for letters flip the case: `c ^= 0x20`. That works because in ASCII every lowercase letter is exactly 32 (`0x20`) above its uppercase version (`'a'` = `0x61`, `'A'` = `0x41`).

**Test it:**
```c
for (;;)
	term_putc(kbd_getchar());
```
You should be able to type text, with Shift, on the QEMU screen. (Click inside the QEMU window first so it gets the keyboard.)

### 15.5 Step 3: reading a line

```c
size_t readline(char *buf, size_t max)
{
	size_t len = 0;
	for (;;) {
		char c = kbd_getchar();
		if (c == '\n') {
			term_putc('\n');
			buf[len] = '\0';
			return len;
		}
		if (c == '\b') {
			if (len > 0) {
				len--;
				term_putc('\b');
			}
			continue;
		}
		if (c < ' ' || len + 1 >= max)
			continue;
		buf[len++] = c;
		term_putc(c);
	}
}
```

- **Enter:** finish the string with `'\0'` and return its length.
- **Backspace:** only if something was typed (`len > 0`), so you can't erase the prompt. It needs the `'\b'` support from [13.3](#133-backspace).
- **`c < ' '`:** ignore other control characters (Tab = 9, Esc = 27; space is 32).
- **`len + 1 >= max`:** stop accepting characters when full, keeping one byte for `'\0'`. **This prevents a buffer overflow**: without it, a long line would write past the end of the array and corrupt the stack.
- **Echo:** the keyboard doesn't display anything by itself, so we print each accepted character.

### 15.6 Step 4: a command line

A command table maps names to functions, so adding a command is one line:

```c
struct command {
	const char *name;
	const char *help;
	void (*fn)(int argc, char **argv);
};

static void cmd_help(int argc, char **argv);
static void cmd_echo(int argc, char **argv);

static const struct command commands[] = {
	{ "help",	"list commands",	cmd_help },
	{ "echo",	"print arguments",	cmd_echo },
};

#define NCOMMANDS	(sizeof(commands) / sizeof(commands[0]))
```

- **`void (*fn)(int argc, char **argv)`** is a **function pointer**, a variable holding a function's address. `commands[i].fn(argc, argv)` calls it.
- **`sizeof(commands) / sizeof(commands[0])`** = the array's total size divided by one element's size = the number of commands. It updates by itself.

**Splitting a line into words, in place:**
```c
static int parse(char *line, char **argv, int max_args)
{
	int argc = 0;
	while (*line && argc < max_args) {
		while (*line == ' ')
			*line++ = '\0';
		if (!*line)
			break;
		argv[argc++] = line;
		while (*line && *line != ' ')
			line++;
	}
	return argc;
}
```
It writes `'\0'` over the spaces and points `argv[i]` at the start of each word:
```
Before:  "echo  hi there\0"
After:   "echo\0\0hi\0there\0"
          ^      ^   ^
       argv[0] argv[1] argv[2]       argc = 3
```
This is the same `argc`/`argv` format `main` receives in normal C programs.

**The main loop:**
```c
void shell_run(void)
{
	static char line[256];
	char *argv[16];
	for (;;) {
		kprintf("myos> ");
		readline(line, sizeof(line));
		int argc = parse(line, argv, 16);
		if (argc == 0)
			continue;
		size_t i;
		for (i = 0; i < NCOMMANDS; i++) {
			if (strcmp(argv[0], commands[i].name) == 0) {
				commands[i].fn(argc, argv);
				break;
			}
		}
		if (i == NCOMMANDS)
			kprintf("unknown command: %s\n", argv[0]);
	}
}

static void cmd_echo(int argc, char **argv)
{
	for (int i = 1; i < argc; i++)
		kprintf("%s%s", argv[i], i < argc - 1 ? " " : "");
	kprintf("\n");
}
```

**Test it:** `echo hello   world` should print `hello world`. An unknown word should print `unknown command: ...`. Typing past 255 characters should simply stop accepting keys.

**More command ideas:** `clear`, `time` ([section 16](#16-guide-getting-the-current-time)), `mem` ([section 17](#17-guide-memory-without-malloc)), `save` and `load` ([section 18](#18-guide-saving-data-to-a-disk)), and `reboot`:
```c
while (inb(0x64) & 0x02)
	;
outb(0x64, 0xFE);
```
Wait until the controller can accept a command (status bit 1 clear), then send **`0xFE`**. Commands `0xF0`–`0xFF` briefly pulse the controller's output lines, and bit 0 of those lines is wired to the **CPU reset line**. `0xFE` = `1111 1110` pulses only bit 0, so the PC restarts. It's a quirk from the 1984 IBM PC AT that every PC still supports. Read more: [OSDev: Reboot](https://wiki.osdev.org/Reboot)

### 15.7 Limitations and the next step

- **Polling** keeps the CPU at 100% while waiting, and keys can be lost if the kernel is busy. The real solution is **IRQ 1**: the keyboard controller raises an interrupt for every byte, a handler puts characters into a **ring buffer**, and `kbd_getchar` reads from the buffer. That needs the GDT, IDT and PIC ([roadmap](#20-roadmap)). The scancode logic stays almost the same.
- **Arrow keys** need the extended-key branch to return special codes (for example values above 127), which enables command history.
- **Ctrl** can be tracked the same way as Shift, using `0x1D` / `0x9D`.

## 16. Guide: Getting the current time

**Goal:** show the date and time (for a `time` command, file timestamps and logs), and learn how to measure time and wait.

### 16.1 Where the time comes from

The PC has a battery-powered chip that keeps time even when the computer is off: the **RTC** (Real-Time Clock), part of the **CMOS** chip (named after the old chip technology). It also has a little battery-backed memory where the BIOS keeps settings. Like VGA's cursor registers, it uses an **index/data port pair**:

| Port | Use |
|------|-----|
| `0x70` | Select a register. **Bit 7** of the value also controls NMI interrupts: 1 = disabled. We leave it 0 |
| `0x71` | Read or write the selected register |

**RTC registers:**

| Register | Contains |
|----------|----------|
| `0x00` | Seconds (0–59) |
| `0x02` | Minutes (0–59) |
| `0x04` | Hours (0–23, or 1–12 with bit 7 = PM) |
| `0x06` | Day of the week (1–7, unreliable, better to calculate it) |
| `0x07` | Day of the month (1–31) |
| `0x08` | Month (1–12) |
| `0x09` | Year, **two digits only** (0–99) |
| `0x0A` | **Status A:** bit 7 (`0x80`) = an update is in progress |
| `0x0B` | **Status B:** bit 1 (`0x02`) = 24-hour mode, bit 2 (`0x04`) = binary mode (otherwise BCD) |

### 16.2 The update problem

The RTC updates its registers once a second, and reading during the update can give mixed values. If you read `09:59:59` while it turns into `10:00:00`, you might get `09:00:00`. Two protections:
1. Wait until Status A bit 7 ("update in progress") is 0 before reading.
2. Read everything **twice** and repeat until both reads match.

### 16.3 BCD format

By default, the RTC stores numbers in **BCD** (Binary-Coded Decimal): each **hex digit** holds one **decimal digit**. So 59 seconds is stored as `0x59`, not as 59 (`0x3B`). It made displaying numbers easy on old hardware. Converting:

```
0x59 → high digit (0x59 >> 4) = 5, low digit (0x59 & 0x0F) = 9 → 5 * 10 + 9 = 59
```

### 16.4 The code

```c
#include <stdint.h>
#include "io.h"

#define CMOS_ADDR	0x70
#define CMOS_DATA	0x71

struct rtc_time {
	int sec, min, hour;
	int day, month, year;
};

static uint8_t cmos_read(uint8_t reg)
{
	outb(CMOS_ADDR, reg);
	return inb(CMOS_DATA);
}

static int bcd_to_bin(int v)
{
	return (v & 0x0F) + (v >> 4) * 10;
}

static void rtc_raw(uint8_t *r)
{
	static const uint8_t regs[6] = { 0x00, 0x02, 0x04, 0x07, 0x08, 0x09 };
	while (cmos_read(0x0A) & 0x80)
		;	/* update in progress */
	for (int i = 0; i < 6; i++)
		r[i] = cmos_read(regs[i]);
}

void rtc_read(struct rtc_time *t)
{
	uint8_t a[6], b[6];
	int same;
	rtc_raw(b);
	do {
		for (int i = 0; i < 6; i++)
			a[i] = b[i];
		rtc_raw(b);
		same = 1;
		for (int i = 0; i < 6; i++)
			if (a[i] != b[i])
				same = 0;
	} while (!same);
	uint8_t status_b = cmos_read(0x0B);
	int pm = b[2] & 0x80;
	b[2] &= 0x7F;
	if (!(status_b & 0x04)) {
		for (int i = 0; i < 6; i++)
			b[i] = bcd_to_bin(b[i]);
	}
	if (!(status_b & 0x02))
		b[2] = (b[2] % 12) + (pm ? 12 : 0);
	t->sec = b[0];
	t->min = b[1];
	t->hour = b[2];
	t->day = b[3];
	t->month = b[4];
	t->year = 2000 + b[5];
}
```

**Step by step:**
- **`rtc_raw`** waits for no update in progress, then reads the six registers into an array.
- **The `do ... while`** keeps reading until two reads in a row are identical.
- **The PM bit:** in 12-hour mode, bit 7 of the hour means PM. It's removed before the BCD conversion, which would otherwise mangle it.
- **`status_b & 0x04`:** if binary mode is **off**, convert every value from BCD.
- **12-hour to 24-hour:** `12 AM` → 0, `1 AM`–`11 AM` → 1–11, `12 PM` → 12, `1 PM`–`11 PM` → 13–23. `% 12` turns 12 into 0, and PM adds 12.
- **`2000 +`:** the register only has two digits. Some PCs have a century register, but its number varies, so assuming 20xx is simpler.
- **Copying with a loop** instead of `a = b` for arrays: C can't assign arrays, and copying with a loop avoids needing `memcpy` (though you'll have it after [11.4](#114-the-functions-gcc-requires-and-string-functions)).

**Using it:**
```c
struct rtc_time t;
rtc_read(&t);
kprintf("%d-%d-%d %d:%d:%d\n", t.year, t.month, t.day, t.hour, t.min, t.sec);
```

### 16.5 Time zones and how to test it

**QEMU sets the RTC to UTC by default**, not to your local time. In Israel that's 2 hours behind in winter and 3 in summer. Two fixes:
- Start QEMU with **`-rtc base=localtime`** so the RTC shows your computer's local time.
- Or keep the RTC in UTC (what Linux does) and add your time zone offset when displaying. That's the better long-term design, because file timestamps then don't depend on the time zone.

**Test it:** print the time, compare it with your computer's clock, then print it again a few seconds later. Minutes and seconds should match exactly, and hours should match or be off by your time zone offset.

**Ideas:** print `09:05` instead of `9:5` by adding zero-padding to `kprintf`. Calculate the day of the week yourself (search "Zeller's congruence" or "Sakamoto's algorithm"). Convert to "seconds since 1970" (Unix time), which makes comparing and subtracting times easy.

### 16.6 Measuring time and waiting

The RTC only counts whole seconds, which isn't enough to wait 100 milliseconds or measure how long something takes. There are three tools, each for a different job:

**1. Coarse waiting, available now: poll the RTC seconds.**
```c
void sleep_seconds(int n)
{
	struct rtc_time t;
	rtc_read(&t);
	int last = t.sec;
	while (n > 0) {
		rtc_read(&t);
		if (t.sec != last) {
			last = t.sec;
			n--;
		}
	}
}
```
Waits for the seconds value to change `n` times. It's imprecise (the first second can be anywhere from 0 to 1 s), but simple.

**2. Measuring code speed, available now: `rdtsc`** ([12.5](#125-more-port-and-cpu-helpers)) counts CPU cycles:
```c
uint64_t start = rdtsc();
do_something();
uint64_t cycles = rdtsc() - start;
```
Good for comparing two versions of the same code. Converting cycles to seconds needs the CPU's speed, which varies.

**3. The real solution, after interrupts: the PIT.** The **PIT** (Programmable Interval Timer, Intel 8253/8254) has a clock running at **1,193,182 Hz** (a fraction of an old TV crystal frequency: 14.31818 MHz ÷ 12). You give it a **divisor**, and it raises **IRQ 0** every `divisor` ticks:

```c
#define PIT_HZ		1193182
#define TICKS_PER_SEC	100

void pit_init(void)
{
	uint16_t divisor = PIT_HZ / TICKS_PER_SEC;
	outb(0x43, 0x36);
	outb(0x40, divisor & 0xFF);
	outb(0x40, divisor >> 8);
}
```

| Number | Meaning |
|--------|---------|
| `0x43` | PIT command port |
| `0x40` | Channel 0 data port (channel 0 is wired to IRQ 0) |
| `0x36` = `00 11 011 0` | Bits 7–6 `00`: channel 0. Bits 5–4 `11`: send the divisor low byte, then high byte. Bits 3–1 `011`: mode 3 (square wave, repeats forever). Bit 0 `0`: binary counting |
| `1193182 / 100` = 11931 | Divisor for 100 interrupts per second (one every 10 ms) |

An IRQ 0 handler then does `ticks++`, and you get `uptime` and an accurate `sleep_ms` that lets the CPU rest with `hlt` while it waits. **This needs the IDT and PIC from the [roadmap](#20-roadmap) first.** Calling `pit_init` before then is harmless (interrupts are off), but nothing will count.

Read more:
- [OSDev: CMOS](https://wiki.osdev.org/CMOS) (RTC registers, the update flag, BCD)
- [OSDev: RTC](https://wiki.osdev.org/RTC) (using the RTC's own interrupts)
- [OSDev: Programmable Interval Timer](https://wiki.osdev.org/Programmable_Interval_Timer)
- [Wikipedia: Binary-coded decimal](https://en.wikipedia.org/wiki/Binary-coded_decimal)
- [Wikipedia: Unix time](https://en.wikipedia.org/wiki/Unix_time)

## 17. Guide: Memory without malloc

**Goal:** get memory for data whose size you don't know in advance (file contents, lists of users), without a C library.

### 17.1 Option 1: static arrays (use these first)

The simplest and safest approach: decide a maximum and reserve it up front.

```c
#define MAX_USERS	16

struct user {
	char name[32];
	int uid;
};

static struct user users[MAX_USERS];
static int user_count;
```

Static arrays go in `.bss`: they're zeroed at boot and use no stack. Many small kernels use nothing else for a long time.

### 17.2 How much memory is there?

GRUB tells us, because `boot.asm` sets the `MEMINFO` flag. `mb_info` (from `kernel_main`) points to the **Multiboot information structure**. Its first three fields:

```c
struct multiboot_info {
	uint32_t flags;
	uint32_t mem_lower;
	uint32_t mem_upper;
};

void print_memory(uint32_t mb_info)
{
	struct multiboot_info *mb = (struct multiboot_info *)mb_info;
	if (mb->flags & 0x01)
		kprintf("memory: lower %u KiB, upper %u KiB\n", mb->mem_lower, mb->mem_upper);
}
```

- **`flags` bit 0** (`0x01`) says `mem_lower` and `mem_upper` are valid.
- **`mem_lower`**: KiB of memory starting at address 0 (usually 639 or 640).
- **`mem_upper`**: KiB of memory starting at **1 MiB**, up to the first hole.
- With QEMU's default of 128 MiB of RAM, you'll see about `lower 639 KiB, upper 129920 KiB`. Start QEMU with `-m 256` to give it 256 MiB and watch the number change.
- **Casting a number to a struct pointer** works because paging is off, so `mb_info` is a usable address. The real structure has many more fields after these (including a detailed memory map), defined in section 3.3 of the [Multiboot spec](https://www.gnu.org/software/grub/manual/multiboot/multiboot.html).

### 17.3 Option 2: a bump allocator

The simplest real allocator: keep a pointer to free memory, and move it forward on each allocation.

**First, find where the kernel ends.** Add one line at the end of `SECTIONS` in `linker.ld`, after the `.bss` block:
```ld
	kernel_end = .;
```
This defines a **symbol** at the first address after the kernel (after its code, data and stack). It's not a variable, just an address, so C declares it as an array and uses its address:

```c
extern char kernel_end[];
static uintptr_t heap_next;

void *kmalloc(size_t size)
{
	if (!heap_next)
		heap_next = (uintptr_t)kernel_end;
	heap_next = (heap_next + 15) & ~(uintptr_t)15;
	void *p = (void *)heap_next;
	heap_next += size;
	return p;
}
```

- **`uintptr_t`** (from `<stdint.h>`) is an integer exactly the size of a pointer, so you can do math on addresses.
- **`(x + 15) & ~15`** rounds up to a multiple of 16. `~15` is `...11110000`, which clears the low 4 bits. Adding 15 first makes it round **up** instead of down. Alignment matters because some data types are slow or even crash when stored at odd addresses.
- **Limits:** there's no `kfree`, memory is never given back, and there's no check for running out. Add one: return `NULL` if `heap_next` passes `0x100000 + mem_upper * 1024`.

**Test it:** print `kernel_end` and two allocations:
```c
kprintf("kernel_end: %x\n", (uint32_t)(uintptr_t)kernel_end);
char *a = kmalloc(10);
char *b = kmalloc(100);
kprintf("%x %x\n", (uint32_t)(uintptr_t)a, (uint32_t)(uintptr_t)b);
```
`kernel_end` should be a bit above `0x200000`. `a` should be at or just after it, rounded to a multiple of 16 (ending in `0` in hex), and `b` should be 16 bytes after `a` (10 rounded up to 16).

### 17.4 The real thing (later)

A full memory manager has three layers: a **physical page allocator** (a bitmap with one bit per 4 KiB page, built from the Multiboot memory map), **paging** (virtual addresses, so each process gets its own memory) and a **heap** (`kmalloc` / `kfree` with a free list). See the [roadmap](#20-roadmap).

Read more: [OSDev: Detecting Memory (x86)](https://wiki.osdev.org/Detecting_Memory_(x86)), [OSDev: Memory Allocation](https://wiki.osdev.org/Memory_Allocation), [OSDev: Page Frame Allocation](https://wiki.osdev.org/Page_Frame_Allocation), [Wikipedia: Region-based memory management](https://en.wikipedia.org/wiki/Region-based_memory_management)

## 18. Guide: Saving data to a disk

**Goal:** make data survive a reboot. Everything in RAM disappears when the power goes off (or QEMU closes), so saving data means writing it to a **disk**. This guide writes a raw sector to a virtual disk and reads it back after a reboot. It's the foundation for a file system.

### 18.1 Disks are arrays of sectors

To the computer, a disk is a huge array of **sectors**, each **512 bytes**, numbered from 0. The number is called the **LBA** (Logical Block Address). You can only read or write whole sectors. Files, folders and names don't exist at this level. A **file system** is a set of rules you invent for organizing data in those sectors ([18.8](#188-from-sectors-to-a-file-system)).

### 18.2 A virtual disk for QEMU

Create an empty 32 MiB disk image file in WSL (in the MyOS folder):
```
qemu-img create -f raw disk.img 32M
```
Then attach it in the Makefile's `run` rule:
```make
run: myos.iso
	qemu-system-i386 -cdrom myos.iso -serial stdio -drive file=disk.img,format=raw,if=ide,index=0
```

| Option | Meaning |
|--------|---------|
| `file=disk.img` | The file that acts as the disk. Writes go into this file and stay there |
| `format=raw` | The file is a plain byte-for-byte image: sector N is at byte N × 512 |
| `if=ide` | Connect it as an IDE/ATA disk, the type our driver supports |
| `index=0` | First position: **primary bus, master drive**, the one at ports `0x1F0`–`0x1F7`. (`-cdrom` uses index 2, the secondary bus, so they don't collide) |

Add `disk.img` to `.gitignore`. It's data, not code.

### 18.3 The ATA controller

IDE/ATA disks are controlled through ports. **PIO mode** (Programmed I/O) is the simplest way: the CPU copies every word itself through a port. It's slow, but easy to understand, and perfect for learning. The **primary ATA bus** uses:

| Port | Read | Write |
|------|------|-------|
| `0x1F0` | Data (16 bits at a time) | Data |
| `0x1F1` | Error details | Features |
| `0x1F2` | | **Sector count**: how many sectors |
| `0x1F3` | | **LBA bits 0–7** |
| `0x1F4` | | **LBA bits 8–15** |
| `0x1F5` | | **LBA bits 16–23** |
| `0x1F6` | | **Drive / head**: which drive, LBA mode, LBA bits 24–27 |
| `0x1F7` | **Status** | **Command** |
| `0x3F6` | Alternate status (reading it doesn't change anything) | Device control |

**Status bits (`0x1F7`):**

| Bit | Mask | Name | Meaning |
|-----|------|------|---------|
| 7 | `0x80` | BSY | Busy. **No other bit is valid while this is 1** |
| 6 | `0x40` | DRDY | Drive ready |
| 5 | `0x20` | DF | Drive fault |
| 3 | `0x08` | DRQ | Data request: ready to send or receive data |
| 0 | `0x01` | ERR | Error. Details in port `0x1F1` |

**Commands:**

| Command | Value |
|---------|-------|
| READ SECTORS | `0x20` |
| WRITE SECTORS | `0x30` |
| CACHE FLUSH | `0xE7` |
| IDENTIFY (asks the drive about itself) | `0xEC` |

**The drive/head byte, `0xE0`** = `1110 0000`:

| Bits | Value | Meaning |
|------|-------|---------|
| 7, 5 | `1`, `1` | Obsolete bits that must be 1 |
| 6 | `1` | **LBA mode** (sector numbers instead of the old cylinder/head/sector addressing) |
| 4 | `0` | **Master** drive (1 = slave, so `0xF0`) |
| 3–0 | | LBA bits 24–27 |

The four address pieces together make a **28-bit LBA**: up to 2²⁸ sectors × 512 bytes = **128 GiB**. Larger disks need the 48-bit commands.

### 18.4 The code

```c
#include <stdint.h>
#include "io.h"

#define ATA_DATA	0x1F0
#define ATA_SECCOUNT	0x1F2
#define ATA_LBA_LO	0x1F3
#define ATA_LBA_MID	0x1F4
#define ATA_LBA_HI	0x1F5
#define ATA_DRIVE	0x1F6
#define ATA_STATUS	0x1F7	/* read */
#define ATA_COMMAND	0x1F7	/* write */
#define ATA_ALTSTATUS	0x3F6

#define ST_ERR		0x01
#define ST_DRQ		0x08
#define ST_DF		0x20
#define ST_BSY		0x80

#define CMD_READ	0x20
#define CMD_WRITE	0x30
#define CMD_FLUSH	0xE7

static void ata_delay(void)
{
	for (int i = 0; i < 4; i++)
		inb(ATA_ALTSTATUS);	/* ~400ns */
}

static int ata_wait(int need_drq)
{
	uint8_t st;
	ata_delay();
	while ((st = inb(ATA_STATUS)) & ST_BSY)
		;
	if (st & (ST_ERR | ST_DF))
		return -1;
	if (need_drq && !(st & ST_DRQ))
		return -1;
	return 0;
}

static void ata_setup(uint32_t lba)
{
	outb(ATA_DRIVE, 0xE0 | ((lba >> 24) & 0x0F));
	outb(ATA_SECCOUNT, 1);
	outb(ATA_LBA_LO, lba & 0xFF);
	outb(ATA_LBA_MID, (lba >> 8) & 0xFF);
	outb(ATA_LBA_HI, (lba >> 16) & 0xFF);
}

int ata_read_sector(uint32_t lba, void *buf)
{
	uint16_t *p = buf;
	ata_setup(lba);
	outb(ATA_COMMAND, CMD_READ);
	if (ata_wait(1) < 0)
		return -1;
	for (int i = 0; i < 256; i++)
		p[i] = inw(ATA_DATA);
	return 0;
}

int ata_write_sector(uint32_t lba, const void *buf)
{
	const uint16_t *p = buf;
	ata_setup(lba);
	outb(ATA_COMMAND, CMD_WRITE);
	if (ata_wait(1) < 0)
		return -1;
	for (int i = 0; i < 256; i++)
		outw(ATA_DATA, p[i]);
	outb(ATA_COMMAND, CMD_FLUSH);
	return ata_wait(0);
}
```

**How a read works:**
1. **`ata_setup`:** select the master drive in LBA mode (with the top 4 LBA bits), ask for 1 sector, and send the other 24 address bits, one byte per port. `lba >> 8` and `& 0xFF` cut the number into bytes ([11.6](#116-bit-manipulation-cheat-sheet)).
2. **Send `0x20`** (READ SECTORS).
3. **`ata_wait(1)`:**
   - **`ata_delay`:** the drive needs about **400 nanoseconds** after a command before its status is reliable. Each port read takes roughly 100 ns, so reading the *alternate* status port 4 times waits long enough without side effects.
   - **Wait while BSY** is set.
   - **Check ERR and DF.** If either is set, the command failed.
   - **Check DRQ:** the data must be ready.
4. **Read 256 words** from the data port: 256 × 2 bytes = **512 bytes**, one sector. The port is 16 bits wide, which is why we need `inw`.

**A write** is the same, but sends `0x30`, then writes 256 words with `outw`. Then **CACHE FLUSH (`0xE7`)** makes the drive actually store the data from its internal cache, so it isn't lost if the power goes off. Without the flush, a real disk might lose the last writes.

**`void *buf`** means the functions take a pointer to any type. Inside, it's treated as an array of 16-bit words. **The buffer must be at least 512 bytes**, or the read writes past its end.

### 18.5 Test 1: read and write a sector

```c
static uint8_t sector[512];
sector[0] = 'H';
sector[1] = 'i';
kprintf("write: %d\n", ata_write_sector(5, sector));
sector[0] = 0;
kprintf("read: %d\n", ata_read_sector(5, sector));
kprintf("got: %c%c\n", sector[0], sector[1]);
```
Both should return `0`, and it should print `got: Hi`. If they return `-1`, check that QEMU has the `-drive` option.

**Look at the disk from Linux.** Close QEMU, then in WSL:
```
od -A d -t x1z -j 2560 -N 16 disk.img
```
`-j 2560` skips to sector 5 (5 × 512 = 2560 bytes), `-N 16` shows 16 bytes, `-t x1z` shows hex bytes plus their characters, and `-A d` numbers the bytes in decimal. You should see `48 69` and `>Hi`. **Your OS wrote to a file on your computer, and Linux can read it.** This is a great debugging tool for everything disk-related.

### 18.6 Saving a note that survives a reboot

A sector is just 512 bytes, so give it a structure. Here's a "note" that fills exactly one sector:

```c
#define NOTE_MAGIC	0x4E4F5445	/* "NOTE" */

struct note_sector {
	uint32_t magic;
	uint32_t length;
	char text[504];
} __attribute__((packed));

_Static_assert(sizeof(struct note_sector) == 512, "must be one sector");

static struct note_sector note;

void note_load(void)
{
	if (ata_read_sector(1, &note) < 0)
		kprintf("disk read failed\n");
	else if (note.magic == NOTE_MAGIC)
		kprintf("saved note: %s\n", note.text);
	else
		kprintf("no saved note\n");
}

void note_save(const char *text)
{
	memset(&note, 0, sizeof(note));
	note.magic = NOTE_MAGIC;
	while (text[note.length] && note.length < sizeof(note.text) - 1) {
		note.text[note.length] = text[note.length];
		note.length++;
	}
	kprintf("save: %d\n", ata_write_sector(1, &note));
}
```

- **The magic number** marks the sector as "a note we wrote." A fresh disk is all zeros, so without a magic number you couldn't tell "no note yet" from "an empty note." `0x4E4F5445` is the ASCII codes of `N`, `O`, `T`, `E`. Every file format uses this trick: PNG files start with `\x89PNG`, ELF files with `\x7FELF`.
- **`4 + 4 + 504 = 512`**: two 4-byte numbers plus the text fill exactly one sector.
- **`__attribute__((packed))`**: by default the compiler may insert invisible **padding** bytes between fields for alignment. For anything stored on disk, the layout must be exact, so `packed` forbids padding.
- **`_Static_assert`** stops the build if the struct isn't exactly 512 bytes, for example if someone changes the text size. A mistake caught at compile time instead of as corrupted data.
- **`memset(&note, 0, sizeof(note))`** clears old content first. Without it, saving "ok" over "Hi there!" leaves `ok\0there!` on the disk: the bytes after the new text are still the old ones. `%s` stops at the `\0` so it *looks* right, but the old data is still on disk.
- **`static`** for the struct: 512 bytes is fine on the stack, but `static` builds the habit ([11.9](#119-mind-the-stack)).
- **`note.length < sizeof(note.text) - 1`** leaves room for the final `'\0'`.

**Test it, the real test of persistence:**
1. At boot, call `note_load()`. The first time it prints `no saved note`.
2. Use [`readline`](#155-step-3-reading-a-line) to type a line, then `note_save(line)`.
3. **Close QEMU completely** and run `make run` again.
4. It should print `saved note: ...` with what you typed. **The data survived a "power off."**

**Look at it from Linux:**
```
od -A d -t x1z -j 512 -N 32 disk.img
```
You'll see something like:
```
0000512 45 54 4f 4e 09 00 00 00 48 69 20 74 68 65 72 65  >ETON....Hi there<
```
**Notice `ETON`, not `NOTE`.** x86 is **little-endian**: a 32-bit number is stored lowest byte first. `0x4E4F5445` is stored as `45 54 4F 4E`, which spells `ETON`. The length `9` is stored as `09 00 00 00`. Remember this whenever you read binary data from Linux.

**Make them commands:** `save <text>` and `load` in your [command table](#156-step-4-a-command-line).

### 18.7 Safety notes

- **Only ever write to `disk.img`.** On real hardware, the same code writes to your real disk and can destroy data. Don't run disk-writing code on a real computer with a disk you care about.
- **Sector 0** is where a real disk keeps its partition table (the MBR). On `disk.img` it doesn't matter, but leaving sector 0 alone is a good habit.
- **To reset the disk**, delete `disk.img` and create it again.

### 18.8 From sectors to a file system

Saving one note in sector 1 is the core idea. A **file system** extends it into a full design:

| Part | Typical location | Purpose |
|------|------------------|---------|
| **Superblock** | A fixed sector (e.g. 1) | Magic number, version, disk size, and where the other parts start. Read first at boot |
| **Free-block bitmap** | A few sectors | One bit per block: used or free. Find free space by scanning for a 0 bit |
| **Inode table** | Many sectors | One entry per file: size, type (file/folder), owner, permissions, timestamps, and **which blocks hold the data** |
| **Data blocks** | The rest | File contents and directory contents |
| **Directories** | Data blocks | Special files that are lists of (name, inode number) pairs. The root directory `/` has a known inode number |

**Reading `/home/notes.txt`** then means: read the superblock → find the root directory's inode → read its data → find `home` → read its inode and data → find `notes.txt` → read its inode → read its data blocks.

**Suggested path:**
1. Build a file system **in memory** first (no disk), to get the logic right with fast tests.
2. Write a **`mkfs` program that runs in Linux**, a normal C program that formats `disk.img`. You can also write a small Linux tool to *list* the files in `disk.img`, which is a huge help for debugging.
3. Then make the kernel read and write the same format.
4. Add a **buffer cache** that keeps recently used sectors in memory, to avoid reading the same sector again and again.

The xv6 teaching OS's file system ([fs.c](https://github.com/mit-pdos/xv6-public/blob/master/fs.c), [mkfs.c](https://github.com/mit-pdos/xv6-public/blob/master/mkfs.c)) is small enough to read completely, and is close to this design. Chapter 8 of the [xv6 book](https://pdos.csail.mit.edu/6.828/2018/xv6/book-rev11.pdf) explains it.

Read more:
- [OSDev: ATA PIO Mode](https://wiki.osdev.org/ATA_PIO_Mode), the main reference for this guide
- [OSDev: ATA read/write sectors](https://wiki.osdev.org/ATA_read/write_sectors)
- [OSDev: File Systems](https://wiki.osdev.org/File_Systems), [OSDev: Ext2](https://wiki.osdev.org/Ext2), [OSDev: FAT](https://wiki.osdev.org/FAT)
- [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/), the chapters "File System Implementation" and "Crash Consistency"
- [Wikipedia: Endianness](https://en.wikipedia.org/wiki/Endianness), [Wikipedia: Logical block addressing](https://en.wikipedia.org/wiki/Logical_block_addressing)

## 19. Guide: Testing and debugging

**Goal:** know what to do when something doesn't work, which will happen a lot. OS bugs often show up as "nothing happens" or "it rebooted," so you need tools that show what's going on.

### 19.1 panic and ASSERT

When the kernel finds something impossible, it should stop loudly instead of continuing with broken data:

```c
void panic(const char *msg, const char *file, int line)
{
	__asm__ volatile ("cli");
	kprintf("\nKERNEL PANIC: %s\n  at %s:%d\n", msg, file, line);
	for (;;)
		__asm__ volatile ("hlt");
}

#define PANIC(msg)	panic(msg, __FILE__, __LINE__)
#define ASSERT(x)	do { if (!(x)) panic("assert failed: " #x, __FILE__, __LINE__); } while (0)
```

- **`__FILE__` and `__LINE__`** are filled in by the compiler with the current file name and line number, so the message says exactly where it failed.
- **`#x`** turns the condition into a string, so `ASSERT(len < 512)` prints `assert failed: len < 512`.
- **`do { ... } while (0)`** makes the macro act like one statement, so it works correctly after an `if` without braces.
- **`cli` then `hlt` in a loop:** stop everything, permanently.

**Use them for things that must never happen:** `ASSERT(lba < disk_size);`, `ASSERT(buf != NULL);`.

### 19.2 Test in small steps

- **Change one thing at a time**, then build and test. When something breaks, you know what caused it.
- **Commit to git** after every step that works. `git diff` shows exactly what changed since the last working version, and `git stash` lets you set changes aside and test the old version.
- **Print progress messages to serial** at each step of initialization. When it crashes, the last message tells you where.
- **Write a "goal" and a "test" before each feature**, as in the guides above. "It compiles" is not the test.

### 19.3 The QEMU monitor

QEMU has a built-in console for inspecting the virtual machine. In the QEMU window, press **Ctrl+Alt+2** to open it and **Ctrl+Alt+1** to go back. (In curses mode: **Alt+2** / **Alt+1**.)

| Command | Shows |
|---------|-------|
| `info registers` | All CPU registers |
| `xp /16xb 0x200000` | 16 bytes of memory at 2 MiB, in hex (`b` = bytes, `h` = 16-bit, `w` = 32-bit) |
| `xp /80xh 0xb8000` | The first screen row, as 16-bit cells |
| `x /10i $eip` | The next 10 instructions (disassembled) |
| `sendkey ctrl-alt-delete` | Simulate keys |
| `system_reset` | Reboot the VM |
| `quit` | Exit QEMU |

Read more: [QEMU Monitor](https://www.qemu.org/docs/master/system/monitor.html)

### 19.4 Crashes and reboot loops

```
qemu-system-i386 -cdrom myos.iso -serial stdio -d int,cpu_reset -no-reboot -D qemu.log
```

| Option | Meaning |
|--------|---------|
| `-d int,cpu_reset` | Log every interrupt and CPU reset, with registers |
| `-no-reboot` | Stop instead of rebooting, so a crash doesn't loop |
| `-D qemu.log` | Write the log to a file |

A **triple fault** happens when the CPU hits an error (an "exception"), can't run the error handler, and then can't handle *that* error either. The CPU gives up and resets the machine. **Until you have an IDT, almost any CPU exception becomes a triple fault** and looks like a sudden reboot. In `qemu.log`, `v=` shows which exception started it:

| `v=` | Exception | Common cause |
|------|-----------|--------------|
| `00` | Divide error | Division by zero |
| `06` | Invalid opcode | Jumped into data, or corrupted the stack |
| `0d` | General protection fault | Bad segment, or a privileged instruction where it isn't allowed |
| `0e` | Page fault | Bad pointer (once paging is on) |

Read more: [OSDev: Exceptions](https://wiki.osdev.org/Exceptions), [OSDev: Triple Fault](https://wiki.osdev.org/Triple_Fault)

### 19.5 GDB

1. Add **`-g`** to `CFLAGS` in the Makefile. The kernel then contains debug information (line numbers, variable names).
2. Start QEMU paused, waiting for GDB on port 1234:
```
qemu-system-i386 -cdrom myos.iso -serial stdio -s -S
```
   `-s` opens the GDB server and `-S` freezes the CPU at startup.
3. In a second Ubuntu terminal:
```
gdb myos.bin
(gdb) target remote :1234
(gdb) break kernel_main
(gdb) continue
```

| GDB command | Does |
|-------------|------|
| `next` / `step` | Run one line / go into a function |
| `print row` | Show a variable |
| `x/16xb &note` | Show 16 bytes of memory at an address |
| `bt` | Backtrace: which functions called which |
| `info registers` | CPU registers |
| `layout src` | Show the source code while stepping |
| `break ata.c:40` | Stop at a line |

Read more: [OSDev: Kernel Debugging](https://wiki.osdev.org/Kernel_Debugging), [OSDev: QEMU and GDB in long mode](https://wiki.osdev.org/QEMU_and_GDB_in_long_mode) (the setup part applies to 32-bit too), [GDB manual](https://sourceware.org/gdb/current/onlinedocs/gdb.html/)

### 19.6 Common problems

| Symptom | Likely cause | Fix |
|---------|--------------|-----|
| `Makefile: *** missing separator` | Spaces instead of a Tab | Start command lines with a **Tab** |
| GRUB: "no multiboot header found" | Header outside the first 8 KiB | `*(.multiboot)` first in `linker.ld`, `--build-id=none` in `LDFLAGS`. Check with `readelf -S myos.bin` |
| `undefined reference to 'serial_write'` | File not linked | Add its `.o` to `OBJS` |
| `undefined reference to 'memset'` / `memcpy` | GCC inserted a call | Write them ([11.4](#114-the-functions-gcc-requires-and-string-functions)) and link them |
| `undefined reference to '__stack_chk_fail'` | Stack protector | `-fno-stack-protector` |
| `undefined reference to '__udivdi3'` | 64-bit division | Link with `-lgcc` (already there) |
| `implicit declaration of function` | Function used before it's declared | Include its header, or declare it above |
| QEMU keeps rebooting | Triple fault | `-d int -no-reboot` ([19.4](#194-crashes-and-reboot-loops)) |
| Typing does nothing | QEMU window doesn't have focus | Click inside the window |
| Some keys type the wrong character | Keyboard layout | The tables are US QWERTY. Switch Windows to English while testing |
| No serial output | No `-serial` option | Add `-serial stdio` ([14.4](#144-connecting-it-in-qemu)) |
| Disk read returns -1 | No disk attached | Add the `-drive` option ([18.2](#182-a-virtual-disk-for-qemu)) |
| Time is 2–3 hours off | QEMU's RTC is UTC | `-rtc base=localtime` ([16.5](#165-time-zones-and-how-to-test-it)) |
| Random crashes after adding a big local array | Stack overflow | Make the array `static` ([11.9](#119-mind-the-stack)) |
| Text color corrupted after special characters | `char` sign extension | Cast to `(uint8_t)` ([10.3](#103-the-code)) |

---

# Part 5: Planning and reference

## 20. Roadmap

Each step depends on the ones before. **Search** terms are OSDev Wiki page names. **xv6** files are from MIT's small teaching OS: [source](https://github.com/mit-pdos/xv6-public), [book](https://pdos.csail.mit.edu/6.828/2018/xv6/book-rev11.pdf).

**Golden rule:** commit to git after every step that works.

| # | Step | Search | xv6 |
|---|------|--------|-----|
| 1 | **The guides above:** serial, `kprintf`, screen extras, keyboard and commands, time, bump allocator, disk sector | (see each guide) | `uart.c`, `console.c`, `kbd.c`, `ide.c` |
| 2 | **GDT:** your own segment table (the Multiboot spec warns GRUB's may not be valid) | `GDT Tutorial`, `Global Descriptor Table` | `vm.c` (`seginit`) |
| 3 | **IDT and exception handlers:** errors print a message instead of rebooting | `Interrupt Descriptor Table`, `Interrupts Tutorial`, `Exceptions` | `trapasm.S`, `trap.c`, `vectors.pl` |
| 4 | **PIC remap and IRQs:** hardware interrupts as 32–47. Send EOI after each one | `8259 PIC`, `IRQ` | `picirq.c` |
| 5 | **PIT timer on IRQ 0:** ticks, `uptime`, `sleep_ms` | `Programmable Interval Timer` | `lapic.c` (xv6 uses the APIC timer instead of the PIT) |
| 6 | **Keyboard on IRQ 1** with a ring buffer. Arrows, history, Ctrl+C | `PS/2 Keyboard`, `Keyboard Input` | `kbd.c`, `console.c` |
| 7 | **Memory:** memory map, page allocator, paging, `kmalloc`/`kfree` | `Detecting Memory (x86)`, `Page Frame Allocation`, `Paging`, `Memory Allocation` | `kalloc.c`, `vm.c` |
| 8 | **Files:** in-memory file system, then commands (`ls`, `cd`, `mkdir`, `cat`, `rm`), then a VFS layer and file descriptors | `VFS`, `File Systems` | `file.c`, `sysfile.c` |
| 9 | **Disk file system:** superblock, bitmap, inodes, directories, `mkfs`, buffer cache | `ATA PIO Mode`, `Ext2`, `FAT` | `fs.c`, `bio.c`, `mkfs.c` |
| 10 | **Processes:** process structs, context switching, scheduler | `Kernel Multitasking`, `Context Switching`, `Scheduling Algorithms` | `proc.c`, `swtch.S` |
| 11 | **User mode:** ring 3, TSS, system calls | `Getting to Ring 3`, `Task State Segment`, `System Calls` | `syscall.c` |
| 12 | **Programs:** ELF loader, `fork`/`exec`/`wait`/`exit`, a small libc, the shell as a user program | `ELF`, `ELF Tutorial`, `Creating a C Library` | `exec.c`, `sh.c`, `ulib.c` |
| 13 | **Users:** uid/gid, file permissions, `/etc/passwd`, password hashing, `login`, `su`, `chmod` | | |

**For step 13, read:** [Wikipedia: passwd](https://en.wikipedia.org/wiki/Passwd), [Wikipedia: File-system permissions](https://en.wikipedia.org/wiki/File-system_permissions), [SHA-256 specification (FIPS 180-4)](https://csrc.nist.gov/pubs/fips/180-4/upd1/final)

**Splitting the work between two people:** do steps 1–4 together, since everything depends on them. Then one person can take time, memory and processes (5, 7, 10, 11) while the other takes keyboard, files and the shell (6, 8, 9, 12). Agree on header files (function names and arguments) before splitting, use a git branch per feature, and keep `main` always building.

## 21. Reading list

### Start here
- [OSDev Wiki](https://wiki.osdev.org), the central resource for hobby OS development
- [OSDev: Required Knowledge](https://wiki.osdev.org/Required_Knowledge) and [Beginner Mistakes](https://wiki.osdev.org/Beginner_Mistakes)
- [OSDev: Bare Bones](https://wiki.osdev.org/Bare_Bones), the tutorial this kernel's boot code follows
- [OSDev Forums](https://forum.osdev.org): search before asking, most questions have been answered

### Books
- [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/), free and very readable OS theory
- [xv6 book](https://pdos.csail.mit.edu/6.828/2018/xv6/book-rev11.pdf) with [xv6 source](https://github.com/mit-pdos/xv6-public): a complete small Unix, explained

### Specifications and manuals
- [Multiboot Specification](https://www.gnu.org/software/grub/manual/multiboot/multiboot.html)
- [Intel 64 and IA-32 Software Developer's Manuals](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html) (Volume 3: system programming)
- [x86 instruction reference](https://www.felixcloutier.com/x86/)
- [NASM manual](https://www.nasm.us/doc/), [GCC manual](https://gcc.gnu.org/onlinedocs/gcc/), [GNU ld manual](https://sourceware.org/binutils/docs/ld/), [GNU make manual](https://www.gnu.org/software/make/manual/make.html), [GRUB manual](https://www.gnu.org/software/grub/manual/grub/grub.html), [QEMU docs](https://www.qemu.org/docs/master/)

### By topic
| Topic | Articles |
|-------|----------|
| Booting | [Boot Sequence](https://wiki.osdev.org/Boot_Sequence), [Multiboot](https://wiki.osdev.org/Multiboot), [GRUB](https://wiki.osdev.org/GRUB), [El Torito](https://en.wikipedia.org/wiki/El_Torito_(CD-ROM_standard)) |
| CPU modes | [Real Mode](https://wiki.osdev.org/Real_Mode), [Protected Mode](https://wiki.osdev.org/Protected_Mode) |
| Toolchain | [Cross-Compiler](https://wiki.osdev.org/GCC_Cross-Compiler), [Linker Scripts](https://wiki.osdev.org/Linker_Scripts), [ELF](https://wiki.osdev.org/ELF), [Makefile](https://wiki.osdev.org/Makefile) |
| Freestanding C | [C Library](https://wiki.osdev.org/C_Library), [GCC standards](https://gcc.gnu.org/onlinedocs/gcc/Standards.html), [System V ABI](https://wiki.osdev.org/System_V_ABI), [Calling Conventions](https://wiki.osdev.org/Calling_Conventions), [Stack](https://wiki.osdev.org/Stack) |
| Port I/O | [I/O Ports](https://wiki.osdev.org/I/O_Ports), [Inline Assembly](https://wiki.osdev.org/Inline_Assembly), [Inline Assembly/Examples](https://wiki.osdev.org/Inline_Assembly/Examples), [GCC Extended Asm](https://gcc.gnu.org/onlinedocs/gcc/Extended-Asm.html) |
| Screen | [Printing To Screen](https://wiki.osdev.org/Printing_To_Screen), [Text Mode Cursor](https://wiki.osdev.org/Text_Mode_Cursor), [Text UI](https://wiki.osdev.org/Text_UI), [VGA Hardware](https://wiki.osdev.org/VGA_Hardware), [VGA text mode](https://en.wikipedia.org/wiki/VGA_text_mode), [Code page 437](https://en.wikipedia.org/wiki/Code_page_437), [FreeVGA](http://www.osdever.net/FreeVGA/home.htm) |
| Serial | [Serial Ports](https://wiki.osdev.org/Serial_Ports), [Serial UART tutorial](https://www.lammertbies.nl/comm/info/serial-uart), [16550 UART](https://en.wikipedia.org/wiki/16550_UART) |
| Keyboard | [PS/2 Keyboard](https://wiki.osdev.org/PS/2_Keyboard), ["8042" PS/2 Controller](https://wiki.osdev.org/%228042%22_PS/2_Controller), [Keyboard scancodes](https://aeb.win.tue.nl/linux/kbd/scancodes.html), [Reboot](https://wiki.osdev.org/Reboot) |
| Time | [CMOS](https://wiki.osdev.org/CMOS), [RTC](https://wiki.osdev.org/RTC), [PIT](https://wiki.osdev.org/Programmable_Interval_Timer), [BCD](https://en.wikipedia.org/wiki/Binary-coded_decimal) |
| Memory | [Memory Map (x86)](https://wiki.osdev.org/Memory_Map_(x86)), [Detecting Memory](https://wiki.osdev.org/Detecting_Memory_(x86)), [Memory Allocation](https://wiki.osdev.org/Memory_Allocation), [Page Frame Allocation](https://wiki.osdev.org/Page_Frame_Allocation), [Paging](https://wiki.osdev.org/Paging) |
| Disks and files | [ATA PIO Mode](https://wiki.osdev.org/ATA_PIO_Mode), [File Systems](https://wiki.osdev.org/File_Systems), [Ext2](https://wiki.osdev.org/Ext2), [FAT](https://wiki.osdev.org/FAT), [Endianness](https://en.wikipedia.org/wiki/Endianness) |
| Debugging | [Kernel Debugging](https://wiki.osdev.org/Kernel_Debugging), [Exceptions](https://wiki.osdev.org/Exceptions), [Triple Fault](https://wiki.osdev.org/Triple_Fault), [QEMU Monitor](https://www.qemu.org/docs/master/system/monitor.html) |

## 22. Glossary

| Term | Meaning |
|------|---------|
| **ABI** | Application Binary Interface: the rules for calling functions, passing arguments and using the stack |
| **ATA / IDE** | The classic hard disk interface. **PIO** mode moves data through I/O ports |
| **Attribute byte** | The VGA cell byte with the foreground and background colors |
| **Baud** | Signal changes per second on a serial line. For basic serial, bits per second |
| **BCD** | Binary-Coded Decimal: one decimal digit per hex digit (`0x59` = 59) |
| **BIOS** | Firmware that starts the PC and finds something to boot. UEFI is its newer replacement |
| **.bss** | Section for variables that start as zero. Takes no space in the file |
| **CMOS / RTC** | Battery-backed chip with the real-time clock and a little settings memory |
| **Cross-compiler** | A compiler that builds code for a different system than the one it runs on |
| **CRTC** | VGA's CRT Controller, which holds settings such as the cursor position |
| **DLAB** | Divisor Latch Access Bit: switches two UART registers to the speed setting |
| **ELF** | Executable and Linkable Format, the format of `myos.bin` and `.o` files |
| **Endianness** | Byte order of numbers in memory. x86 is **little-endian** (lowest byte first) |
| **FIFO** | First In, First Out: a queue. The UART has FIFO buffers |
| **File system** | Rules for organizing data in disk sectors as files and folders |
| **Freestanding** | Code running with no OS or C library under it |
| **GDT** | Global Descriptor Table: defines memory segments and privilege levels |
| **IDT** | Interrupt Descriptor Table: which handler runs for each interrupt |
| **Inline assembly** | Assembly instructions embedded inside C code |
| **Inode** | A file system record describing one file (size, owner, which blocks hold its data) |
| **I/O port** | One of 65,536 x86 addresses reached with `in`/`out`, used by devices |
| **IRQ** | Interrupt Request: a hardware interrupt line. Timer = IRQ 0, keyboard = IRQ 1 |
| **LBA** | Logical Block Address: a sector's number on the disk |
| **Linker script** | Instructions telling the linker where each section goes in memory |
| **Magic number** | A fixed value identifying a format, like `0x1BADB002` or `NOTE` |
| **Make code / break code** | The scancode sent when a key is pressed / released |
| **MMIO** | Memory-Mapped I/O: devices reached through normal memory addresses |
| **Multiboot** | A standard for how bootloaders load kernels |
| **Packed struct** | A struct with no padding bytes, for exact layouts |
| **Page** | A 4 KiB block of memory, the unit of paging |
| **PIC** | Programmable Interrupt Controller: routes hardware IRQs to the CPU |
| **PIT** | Programmable Interval Timer: produces regular timer interrupts |
| **Polling** | Repeatedly checking a device's status in a loop |
| **Protected mode** | 32-bit x86 mode with memory protection |
| **PS/2** | The classic keyboard and mouse interface, still emulated everywhere |
| **Real mode** | The 16-bit x86 mode the CPU starts in |
| **Ring buffer** | A fixed-size array used as a circular queue |
| **Scancode** | A number identifying a physical key |
| **Sector** | The smallest unit a disk reads or writes, 512 bytes |
| **Triple fault** | An unhandled error inside an error handler, which resets the CPU |
| **UART** | The chip that runs a serial port |
| **Variadic function** | A function taking any number of arguments, like `printf` |
| **volatile** | C keyword: every access must really happen, never optimized away |
