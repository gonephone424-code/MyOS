# myos

A hobby operating system written from scratch in C and x86 assembly.

Right now it boots through GRUB and prints `hello world` in VGA text mode. The goal is a simple text-based, Unix-like OS with a shell, a file system and multiple users.

## Project layout

| File | What it does |
|------|--------------|
| `boot.asm` | Multiboot header, stack setup, jumps into C |
| `kernel.c` | VGA text driver and `kernel_main` |
| `linker.ld` | Loads the kernel at 2 MB, Multiboot header first |
| `iso/boot/grub/grub.cfg` | GRUB menu entry |
| `Makefile` | Builds `myos.bin` and a bootable `myos.iso` |

## Running on Windows

Everything runs inside WSL (Windows Subsystem for Linux).

### 1. Install WSL with Ubuntu

Open PowerShell **as administrator** and run:

```
wsl --install
```

Restart when asked, then open **Ubuntu** from the Start menu and create a Linux username and password.

### 2. Install the build tools

In the Ubuntu terminal:

```
sudo apt update
sudo apt install build-essential gcc-multilib nasm grub-pc-bin grub-common xorriso mtools qemu-system-x86 gdb git
```

### 3. Get the code

Clone into your Linux home folder (building from `/mnt/c/...` is much slower):

```
cd ~
git clone https://github.com/YOUR-USERNAME/myos.git
cd myos
```

### 4. Build and run

```
make run CC="gcc -m32" LDFLAGS="-m32 -T linker.ld -ffreestanding -O2 -nostdlib -no-pie -Wl,--build-id=none"
```

A QEMU window opens and shows `hello world`.

**No window appeared?** (common on Windows 10) Run it inside the terminal instead:

```
qemu-system-i386 -cdrom myos.iso -display curses
```

To quit curses mode, press `Alt+2`, type `quit` and press Enter.

You can also install [QEMU for Windows](https://www.qemu.org/download/#windows) and open the ISO from Windows. The file is at `\\wsl$\Ubuntu\home\<your-linux-user>\myos\myos.iso`.

## Using a cross-compiler (recommended)

The command above uses your system gcc in 32-bit mode, which is fine for getting started. For real kernel work, build an `i686-elf-gcc` cross-compiler by following the [OSDev Wiki guide](https://wiki.osdev.org/GCC_Cross-Compiler), then simply run:

```
make run
```

## Other commands

| Command | What it does |
|---------|--------------|
| `make` | Build `myos.iso` |
| `make run-kernel` | Boot the kernel directly in QEMU, skipping GRUB |
| `make clean` | Delete build outputs |

## Is it safe?

Yes. QEMU runs the OS inside a simulated PC, so it can't touch your real disks or hardware. If it crashes, just close the window.

## Roadmap

- [x] Boot with GRUB, print to the screen
- [ ] Serial port logging, `kprintf`, scrolling
- [ ] GDT, IDT, exception handlers
- [ ] Timer and keyboard drivers
- [ ] Physical memory allocator, paging, kernel heap
- [ ] Disk driver and file system
- [ ] Processes, scheduler, user mode, system calls
- [ ] Shell and basic utilities (`ls`, `cat`, `mkdir`, ...)
- [ ] Users, permissions, login
