# MyOS

A hobby operating system written from scratch in C and x86 assembly.

Right now it boots through GRUB and prints `hello world` in VGA text mode. The goal is a simple text-based, Unix-like OS with a shell, a file system and multiple users.

## Table of contents

- [Project layout](#project-layout)
- [Running on Windows](#running-on-windows)
- [Other commands](#other-commands)
- [Is it safe?](#is-it-safe)
- [Development guide](#development-guide)
  - [Phase 0: Debugging setup](#phase-0-debugging-setup)
  - [Phase 1: Better screen output](#phase-1-better-screen-output)
  - [Phase 2: GDT and interrupts](#phase-2-gdt-and-interrupts)
  - [Phase 3: Timer and keyboard input](#phase-3-timer-and-keyboard-input)
  - [Phase 4: A first command line](#phase-4-a-first-command-line)
  - [Phase 5: Memory management](#phase-5-memory-management)
  - [Phase 6: File management](#phase-6-file-management)
  - [After that](#after-that)
- [Resources](#resources)
- [Splitting the work](#splitting-the-work)
- [Roadmap](#roadmap)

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
git clone https://github.com/gonephone424-code/MyOS.git
cd MyOS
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

You can also install [QEMU for Windows](https://www.qemu.org/download/#windows) and open the ISO from Windows. The file is at `\\wsl$\Ubuntu\home\<your-linux-user>\MyOS\myos.iso`.

### Editing the code

Install [VS Code](https://code.visualstudio.com/) and its **WSL** extension, then run `code .` inside the `MyOS` folder. You edit the Linux files directly and get a terminal built in.

### Using a cross-compiler (recommended)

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

Be careful only when writing the ISO to a USB stick with `dd`: a wrong device name wipes that drive. Check with `lsblk` first, or use Rufus on Windows.

---

# Development guide

This is the plan for getting from `hello world` to **keyboard input** and **file management**. Each step lists what to build, what to search for, and how to know it's done. Do them in order, because each phase depends on the ones before it.

**Main reference:** the [OSDev Wiki](https://wiki.osdev.org). When a step says *Search*, type that page name into the wiki's search box (or search Google for `osdev <name>`).

**Second reference:** [xv6](https://github.com/mit-pdos/xv6-public), a small Unix-like teaching OS from MIT. When you're stuck on how something should be structured, look at how xv6 does it. File names are listed in each step.

**Golden rule:** commit to git after every step that works. When something breaks, `git diff` shows exactly what changed.

## Phase 0: Debugging setup

Do this first. Without it, a crash just looks like a reboot or a frozen screen.

**Build:**
1. A serial port driver (COM1, I/O port `0x3F8`) with `serial_putc` and `serial_write`. Serial output shows up in your terminal and survives screen bugs.
2. Helper functions `outb`, `inb` (and later `outw`, `inw`) using inline assembly. Put them in `io.h`, since every driver needs them.
3. A `run-debug` target in the Makefile that starts QEMU paused with a GDB server:
   `qemu-system-i386 -cdrom myos.iso -serial stdio -s -S`
4. Connect GDB from a second terminal: `gdb myos.bin`, then `target remote :1234`, `break kernel_main`, `continue`.

**Search:** `Serial Ports`, `Inline Assembly/Examples`, `Kernel Debugging`, `QEMU`

**Done when:** `kernel_main` prints a line to your WSL terminal through serial, and you can stop at a breakpoint in GDB.

**Tip:** add `-d int -no-reboot` to QEMU's options when debugging crashes. QEMU then logs every interrupt and stops instead of rebooting in a loop.

## Phase 1: Better screen output

**Build:**
1. Scrolling: when the cursor passes the last row, move every row up one and clear the bottom row.
2. A blinking hardware cursor that follows the text (VGA ports `0x3D4` and `0x3D5`).
3. Backspace (`'\b'`) that moves left and erases a character.
4. A `kprintf` supporting at least `%s`, `%c`, `%d`, `%u`, `%x` and `%%`, using `<stdarg.h>` (it works in freestanding mode). Make it write to both the screen and serial.
5. Move the screen code out of `kernel.c` into `vga.c` / `vga.h`, and add each new `.o` file to `OBJS` in the Makefile.

**Search:** `Printing To Screen`, `Text Mode Cursor`, `Text UI`

**Done when:** you can print 100 numbered lines with `kprintf("line %d\n", i)` and the screen scrolls cleanly.

## Phase 2: GDT and interrupts

Interrupts are how the keyboard tells the CPU a key was pressed, so input is impossible without this phase.

**Build:**
1. **GDT:** your own Global Descriptor Table with a null descriptor, kernel code, and kernel data segments. Load it with `lgdt`, then reload the segment registers. (GRUB sets up a GDT, but you can't rely on where it is.)
2. **IDT:** an Interrupt Descriptor Table with 256 entries, loaded with `lidt`.
3. **Exception handlers (ISRs 0–31):** assembly stubs that push the interrupt number, save all registers, and call one C function `isr_handler(struct regs *r)`. Print the exception name and registers, then halt. Watch out: some exceptions push an error code and some don't, so the stubs have to handle both.
4. **Remap the PIC:** by default the 8259 PIC sends hardware IRQs 0–15 to interrupts 8–15, which overlap CPU exceptions. Remap them to 32–47.
5. **IRQ handlers (32–47):** same stubs, but call `irq_handler`, which runs a registered driver function and then sends End-Of-Interrupt (EOI) to the PIC. Forgetting EOI is the classic bug: you get exactly one interrupt, then nothing.
6. Turn interrupts on with `sti`.

**Search:** `GDT Tutorial`, `Global Descriptor Table`, `Interrupt Descriptor Table`, `Interrupts Tutorial`, `Interrupt Service Routines`, `8259 PIC`, `Exceptions`

**xv6:** `vectors.pl`, `trapasm.S`, `trap.c`, `picirq.c`

**Done when:** dividing by zero on purpose prints `Exception: Divide Error` with a register dump instead of rebooting.

## Phase 3: Timer and keyboard input

**Build:**
1. **Timer:** program the PIT (channel 0, ports `0x40` and `0x43`) to fire IRQ 0 at around 100 Hz. Count the ticks in a global variable and add a `sleep_ms` function. You'll need the timer later for the scheduler.
2. **Keyboard driver:** on IRQ 1, read the scancode from port `0x60`.
   - QEMU and most PCs send **scancode set 1** by default. A byte below `0x80` is a key press; the same value plus `0x80` is the release.
   - Make a lookup table from scancode to ASCII, and a second table for shifted characters.
   - Track Shift, Ctrl and Caps Lock state from press and release events.
   - Handle special keys: Enter, Backspace, Tab, and arrow keys (these arrive as `0xE0` followed by a second byte).
3. **Input buffer:** the interrupt handler should be short, so it only puts characters into a **ring buffer** (a circular array with read and write positions). The rest of the kernel reads from the buffer with `getchar()`, which waits (`hlt` in a loop) until a character is available.
4. **`readline(char *buf, int max)`:** reads characters until Enter, echoes them to the screen, and handles Backspace (remove from the buffer and erase on screen). Don't let Backspace delete past the start of the line.

**Search:** `PS/2 Keyboard`, `PS/2 Controller`, `Programmable Interval Timer`, `Keyboard Input`, `IRQ`

**xv6:** `kbd.c`, `kbd.h`, `console.c` (see `consoleintr` and `consoleread`)

**Done when:** you can type on the QEMU window, see the letters (upper and lower case), use Backspace, and get the whole line back from `readline` when you press Enter.

## Phase 4: A first command line

A simple command loop inside the kernel, so you can test everything that follows. This is a **temporary kernel shell**: later, the real shell becomes a separate user-mode program (see [After that](#after-that)).

**Build:**
1. Basic string functions in a small `lib/` folder: `strlen`, `strcmp`, `strncmp`, `strcpy`, `memset`, `memcpy`, `memmove`. The compiler can call `memset` and `memcpy` on its own even if you never write them, so you need these anyway.
2. A prompt loop: print `myos> `, call `readline`, split the line into words (`argc`/`argv`), and look the first word up in a table of commands.
3. First commands: `help`, `clear`, `echo`, `ticks` (or `uptime`), and `reboot` (send `0xFE` to port `0x64`).
4. Print `unknown command: xyz` for anything else.

**Search:** `Creating A Shell`, `C Library`

**Done when:** `echo hello world` prints `hello world`, and `clear` clears the screen.

## Phase 5: Memory management

A file system needs memory to hold file tables, buffers and directory entries, so this comes before files.

**Build:**
1. **Read the memory map:** GRUB passes a pointer to the Multiboot info structure in `ebx`, which `boot.asm` already hands to `kernel_main` as `mb_info`. Turn on the `MEMINFO` flag (it's already set) and walk the `mmap` entries. Print them with a `meminfo` command.
2. **Physical page allocator:** a bitmap where each bit marks one 4 KB page as used or free. Mark the kernel itself, the first 1 MB, and anything not listed as "available" as used. Provide `alloc_page()` and `free_page()`. The linker can give you the address where the kernel ends: add `kernel_end = .;` at the end of `linker.ld`.
3. **Paging:** a page directory and page tables. Start with identity-mapping the first few MB (virtual address = physical address), turn paging on (`cr3`, then the PG bit in `cr0`), and handle page faults (exception 14, the faulting address is in `cr2`).
4. **Kernel heap:** `kmalloc(size)` and `kfree(ptr)`. A linked list of free blocks with a small header on each block is enough to start.

**Search:** `Detecting Memory (x86)`, `Multiboot`, `Page Frame Allocation`, `Paging`, `Setting Up Paging`, `Memory Allocation`, `Writing A Memory Manager`

**xv6:** `kalloc.c`, `vm.c`

**Done when:** you can `kmalloc` and `kfree` thousands of blocks of random sizes in a loop without crashing, and `meminfo` shows sensible totals.

## Phase 6: File management

Build this in layers, so you can test the file commands long before you have a disk driver.

### Step 1: An in-memory file system (ramfs)

**Build:**
1. Nodes stored in memory: each has a name, a type (file or directory), a size, data, a parent, and children (or a list of directory entries).
2. Functions: `fs_create`, `fs_mkdir`, `fs_lookup(path)`, `fs_read`, `fs_write`, `fs_remove`, `fs_list`.
3. Path handling: split `/home/user/notes.txt` into parts and walk the tree from `/`. Support `.` and `..`.
4. A current working directory, so relative paths like `notes.txt` and `../etc` work.

**Done when:** you can create, write, read, list and delete files and folders, but everything disappears on reboot. That's expected.

### Step 2: File commands in the shell

`ls`, `cd`, `pwd`, `mkdir`, `rmdir`, `touch`, `cat`, `rm`, `write <file> <text>` (or `echo text > file`), `cp`, `mv`.

### Step 3: A VFS layer

A Virtual File System is a table of function pointers (`open`, `read`, `write`, `readdir`, ...) that each file system fills in. The shell only talks to the VFS. That way the ramfs, your on-disk file system, and later special files like `/dev/tty` all plug in the same way. Add file descriptors: `open` returns a number, and `read`/`write`/`close` use it.

**Search:** `VFS`, `File Systems`, `Hierarchical VFS Theory`

**xv6:** `file.c`, `sysfile.c`

### Step 4: Loading files at boot (initrd)

GRUB can load extra files into memory along with the kernel. Add a `module /boot/initrd.tar` line to `grub.cfg`, put the file in `iso/boot/`, and read it from the Multiboot modules list. A **tar** archive is the easiest format to parse. Use this for files like `/etc/motd` and later `/etc/passwd`.

**Search:** `Initrd`, `USTAR`, `Tar`

### Step 5: A real disk

1. Create a disk image in WSL: `qemu-img create -f raw disk.img 32M`
2. Attach it in QEMU: add `-drive file=disk.img,format=raw,if=ide` to the run command.
3. Write an **ATA PIO** driver: read and write 512-byte sectors using I/O ports `0x1F0`–`0x1F7`. PIO is the slowest method but by far the simplest.
4. Put your file system on the disk: superblock, inode table, free-block bitmap, data blocks, directories. Write a `mkfs` tool that runs in WSL (a normal C program) to format `disk.img`, so you can also inspect it from Linux while debugging.
5. Add a **buffer cache**, so recently used sectors stay in memory instead of being read again each time.
6. Mount it as `/` through the VFS.

**Search:** `ATA PIO Mode`, `ATA read/write sectors`, `Ext2` (a good design to copy ideas from), `FAT` (if you'd rather read disks Windows can open too)

**xv6:** `ide.c`, `bio.c`, `fs.c`, `mkfs.c`. xv6's file system is small enough to read completely, and it's very close to what you'll build.

**Done when:** you create a file, reboot QEMU, and the file is still there.

## After that

Once input and files work, the next big steps toward a real multi-user system:

1. **Processes and scheduling:** a process struct, context switching on timer interrupts, round-robin scheduling. *Search:* `Kernel Multitasking`, `Context Switching`, `Scheduling Algorithms`
2. **User mode:** ring 3, a TSS, and system calls (`int 0x80`). *Search:* `Getting to Ring 3`, `Task State Segment`, `System Calls`
3. **Programs:** an ELF loader, `fork`/`exec`/`wait`/`exit`, and a small libc for user programs. *Search:* `ELF`, `ELF Tutorial`, `Creating a C Library`
4. **The real shell:** move the shell out of the kernel into a user program, with `ls`, `cat` and the others as separate programs on disk.
5. **Users:** uid/gid on processes, owner and permission bits on files, `/etc/passwd`, a password hash (SHA-256 is a good exercise), `login`, `su`, `whoami`, `chmod`, `chown`.

## Resources

- [OSDev Wiki](https://wiki.osdev.org): the main reference for everything above
- [OSDev Forums](https://forum.osdev.org): for questions (search first, since most questions have been asked before)
- [xv6 source](https://github.com/mit-pdos/xv6-public) and the [xv6 book](https://pdos.csail.mit.edu/6.828/2018/xv6/book-rev11.pdf)
- [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/): a free book for the theory
- [Intel Software Developer's Manual, Volume 3](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html): the official word on GDT, IDT, paging and exceptions

## Splitting the work

Two people can work in parallel once Phase 2 is done:

| Person A | Person B |
|----------|----------|
| Timer, scheduler, processes | Keyboard driver, `readline`, shell |
| Page allocator, paging, heap | ramfs, file commands, VFS |
| User mode, system calls, ELF loader | ATA driver, on-disk file system, `mkfs` |

Agree on header files (function names and arguments) before splitting, and use a git branch per feature, merging with pull requests.

## Roadmap

- [x] Boot with GRUB, print to the screen
- [ ] Serial logging, GDB debugging
- [ ] Scrolling, cursor, `kprintf`
- [ ] GDT, IDT, exception handlers, PIC remap
- [ ] Timer (PIT)
- [ ] Keyboard driver, input buffer, `readline`
- [ ] Kernel command line (`help`, `echo`, `clear`)
- [ ] Memory map, page allocator, paging, `kmalloc`
- [ ] In-memory file system and file commands
- [ ] VFS and file descriptors
- [ ] Initrd
- [ ] ATA driver and on-disk file system
- [ ] Processes, scheduler, user mode, system calls
- [ ] User-mode shell and utilities
- [ ] Users, permissions, login
