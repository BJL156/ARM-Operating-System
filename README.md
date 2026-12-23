# ARM Operating System
[![Language](https://img.shields.io/badge/language-C-blue.svg)](https://en.wikipedia.org/wiki/C_(programming_language))
[![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20WSL-lightgrey.svg)](https://www.linux.org/)
[![Architecture](https://img.shields.io/badge/target-AArch64-red.svg)](https://developer.arm.com/Architectures/AArch64)

An operating system written from scratch for the AArch64 architecture. This project aims to explore low-level system programming, operating system development, and the AArch64 architecture.

The goal of this project is to be able to run user programs that can run using precompiled binaries that my own compiler and assembler produces.

AArch64 was chosen as the target ISA to continue from the [ARM tool chain](https://github.com/BJL156#aarch64-toolchain-roadmap) that I have been developing.

## Supported OS Features
The operating system currently supports:
- Bootloader and exception vector setup.
- Drivers for the PL011 UART, GICv2 interrupt controller, and ARM generic timer.
- Physical Memory Manager (PMM) and kernel heap allocator.
- Three-level page tables (L1–L3) with `ASpace` process isolation.
- Preemptive round-robin task scheduler with 10ms timer preemption, sleeping, blocking/waking, and task reaping.
- ELF64 loader and process creation.
- System calls (`write`, `read`, `sleep`, `exit`, `getpid`, `spawn`, `wait`).
- Host-side filesystem image builder (`tools/mkfs.c`).
- User-mode (`EL0`) shell and utilities (`sh`, `echo`, `hello`, `fail`, `crash`) with `./user/ulib.h` and `./user/usys.h`.

## Build
> [!NOTE]
> **Needs to be built on Linux. For Windows, use WSL. Additionally, the build process requires a GNU AArch64 cross toolchain along with QEMU for virtualization.**

Clone the repository and change into its directory:
```bash
git clone https://github.com/BJL156/ARM-Operating-System
cd ./ARM-Operating-System
```
Then build using the `Makefile`:
```bash
make run
```
This will build the operating system including host-side tool utilities `./tools` then it will automatically execute the tools and boot the OS using QEMU for virtualization.

## Usage
Once QEMU boots into the shell, you can spawn user programs directly:
```bash
<command>
  sh               Interactive shell.
  hello            Prints a hello world message.
  echo <text...>   Echoes text output.
  ls               Prints all files in the image file.
  cat <file>       Prints out file.
```

## Example
### Build and Run
```bash
$ make run
```
### Execute Inside the OS
```bash
> hello
hello from pid 2
hello from pid 2
hello from pid 2
hello: exit(0)
Task hello exited.
> fail
Failing test processing, failing on exit code 7.
fail: exit(7)
Task fail exited.
Exit status 7.
> crash
Going to crash by modifying 0x1000.
User fault in crash: class 0x24, ESR 0x92000046
  ELR 0x100000040, FAR 0x1000
Task crash exited.
Exit status 139.
```
> [!TIP]
> Press CTRL and A then press X to exit QEMU.

## Current Limitations
- Currently supports only QEMU's `virt` machine.
- Must use precompiled binaries for user programs.
- Limited system calls for kernel.
