# 2. Kernel & drivers

[← Previous: OS & boot](01-what-is-an-os-and-boot.md) · [Home](README.md) · [Next: Users, sessions & permissions →](03-users-sessions-permissions.md)

## TL;DR

- The kernel is **invisible** to the user, but **every program depends on it**.
- It handles two kinds of events: **interrupts** (from hardware) and **system calls** (from software).
- Programs use **standard libraries** (POSIX, e.g. `printf`) which turn into system calls for them.
- Two kernel designs: **microkernel** (minimal) and **monolithic** (everything in the kernel). **Linux is monolithic.**
- **Drivers** teach the kernel how to talk to a device. In Linux they can be loaded at runtime as **modules** (`lsmod`, `modprobe`).

---

## 2.1 What the kernel does

The kernel:

- lets other programs **run**
- handles **interrupts**: events from the **hardware** (a key pressed, a network packet arriving, a disk finishing a read)
- handles **system calls**: requests from **software** ("open this file", "give me memory", "start a process")
- controls **access to resources** (CPU, memory, disks, devices)

```mermaid
flowchart TB
    subgraph RAM[User space — in RAM]
        A[Process A] 
        B[Process B]
    end
    A -- system calls --> K
    B -- system calls --> K
    K[🧠 KERNEL]
    K -- resource access --> HW
    HW[Hardware<br/>keyboard, mouse, GPU, network card,<br/>disks, USB, serial ports] -- interrupts --> K
```

### Analogy

The kernel is a **receptionist** in a building:

- Visitors (programs) can't wander into offices (hardware). They **ask the receptionist** (system call).
- When the phone rings (hardware **interrupt**), the receptionist drops what they're doing and handles it.

### See system calls happen

`strace` shows every system call a program makes:

```bash
$ strace -c ls > /dev/null        # count the system calls made by `ls`
% time     seconds  usecs/call     calls    errors syscall
------ ----------- ----------- --------- --------- ----------------
 25.00    0.000040           4        10           mmap
 15.00    0.000024           3         7           openat
 ...
$ strace -e trace=write echo hi   # only show "write" calls
write(1, "hi\n", 3)                     = 3
hi
```

> `write(1, ...)` means "write to file descriptor **1**", which is **stdout** (see [chapter 5](05-shell-and-utilities.md)).

---

## 2.2 From code to machine code

The kernel only understands **machine code**, raw bytes specific to the CPU family:

- **x86**: 32-bit PCs
- **x64** (x86-64 / AMD64): 64-bit PCs
- **ARM**: phones, Raspberry Pi, Apple M-series chips

Writing machine code by hand is impossible in practice, so we use layers:

| Level | Language | Notes |
|-------|----------|-------|
| Lowest | **Machine code** | Bytes like `48 31 c0 0f 05` |
| ↑ | **Assembly (ASM)** | Human-readable machine code (`mov rax, 60`). Verbose and tied to one CPU family |
| ↑ | **C / C++** | Compiled to assembly, then to machine code |
| Highest | Python, JavaScript… | Run by an interpreter, which is itself a compiled program |

### Example: "Hello, World!" all the way down

**1. C source**, using the standard library `stdio.h`:

```c
#include <stdio.h>

int main() {
    printf("Hello, World!\n");   // printf ends up making a "write" system call
    return 0;
}
```

**2. The compiler turns it into assembly** (simplified x86-64):

```nasm
section .data
    message db "Hello, World!", 0   ; the string, ending with a zero byte

section .text
    global _start
    extern printf

_start:
    mov rdi, message    ; 1st argument = address of the string
    xor rax, rax        ; rax = 0 (needed for printf)
    call printf

    mov rax, 60         ; system call number 60 = "exit"
    xor rdi, rdi        ; exit code 0
    syscall             ; ask the kernel to do it
```

**3. Assembled into machine code** (an *object file*): `48 bf 00 00 ... 0f 05`

**4. Linked** with the machine code of the POSIX library to make the final **executable**.

Try it:

```bash
$ gcc -o hello hello.c       # compile + assemble + link in one step
$ ./hello
Hello, World!
$ gcc -S hello.c             # stop after step 2: produces hello.s (assembly)
$ objdump -d hello | head    # show the machine code of the executable
```

---

## 2.3 Standard libraries and POSIX

- Programs written in C **don't write system calls in assembly themselves**. They call functions from **standard libraries** shipped with the OS (e.g. `printf`, `fopen`, `malloc`).
- When compiled, those library functions produce the exact machine code the kernel expects for a system call.
- On Unix-like systems these libraries follow **POSIX** (*Portable Operating System Interface*), a standard defined by the **IEEE** (reference **IEEE 1003**).
- POSIX also defines other parts of the OS, such as the **shell** and common commands (`ls`, `cp`…).

**Why it matters:** a POSIX-compliant C program written on Linux can be recompiled and run on macOS or FreeBSD with little or no change.

```mermaid
flowchart TB
    P[Your program] -- calls API functions<br/>printf, fopen, fork --> L[POSIX standard library<br/>e.g. glibc on Linux]
    L -- system calls --> K[Kernel]
    K -- resource access --> H[Hardware]
    H -- interrupts --> K
```

---

## 2.4 Two kinds of kernel

### Microkernel

The kernel does **only the strict minimum**:

- **IPC** (Inter-Process Communication): passing messages between processes
- **Virtual memory**: gives each process the illusion of its own memory, hiding where data really lives in RAM
- **Scheduling**: deciding which process gets CPU time

Everything else (drivers, filesystems…) runs as **normal processes outside the kernel**.

### Monolithic kernel

Everything a microkernel does, **plus** inside the kernel itself:

- **Device drivers**, as kernel **modules**
- **Dispatcher**: gives CPU time to individual instruction streams (threads) inside processes
- **Virtual File System (VFS)**: one read/write interface for every kind of storage, organised as one file tree

```
        MICROKERNEL                               MONOLITHIC KERNEL
┌─────────────────────────────┐         ┌─────────────────────────────┐
│ User processes              │         │ User processes              │
├─────────────────────────────┤         │                             │
│ System processes:           │         ├──────── system calls ───────┤
│ drivers, file server,       │         │ VFS, IPC, File system       │
│ advanced IPC…               │         │ Scheduler, Virtual memory   │
├───────── kernel space ──────┤         │ Drivers, Dispatcher         │
│ IPC, Virtual memory         │         │        (kernel space)       │
├─────────────────────────────┤         ├─────────────────────────────┤
│ Hardware                    │         │ Hardware                    │
└─────────────────────────────┘         └─────────────────────────────┘
```

| | Microkernel | Monolithic |
|---|---|---|
| Size | Small | Large |
| A buggy driver… | crashes only its own process | can crash the whole system |
| Speed | Slower (more messages between parts) | Faster (everything in one place) |
| Examples | **Minix**, QNX, seL4 | **Linux**, the BSDs |

> To write a kernel from scratch you'd use **assembly** plus **C/C++**. [OSDev.org](https://wiki.osdev.org) is the classic starting point.

---

## 2.5 Drivers

A **device driver** is a piece of kernel code that knows how to talk to a specific device.

- It is either **built into** the kernel, or **inserted dynamically** into the running kernel as a **module** (a `.ko` file on Linux).
- It adds handling of:
  - **interrupts** between the device and the kernel
  - **system calls** between user applications and the kernel, for that device
- Drivers are written by the **hardware maker** or by the **open-source community**, under a **proprietary** or **open-source** licence (e.g. NVIDIA's proprietary driver vs the open-source `nouveau`).

### Commands

```bash
$ lsmod                          # list loaded modules
Module                  Size  Used by
snd_hda_intel          61440  3
bluetooth            1003520  41 btrtl,btintel,btbcm,bnep,btusb,rfcomm
...

$ modinfo bluetooth              # info about a module (name as shown by lsmod)
filename:       /lib/modules/6.8.0-45-generic/kernel/net/bluetooth/bluetooth.ko.zst
license:        GPL
description:    Bluetooth Core ver 2.22
...

$ sudo modprobe <module_name>    # load a module (and the modules it depends on)
$ sudo modprobe -r <module_name> # unload a module

$ lspci -k                       # PCI devices and the driver each one uses
$ sudo dmesg | tail              # recent kernel messages (driver loaded, USB plugged…)
```

> `modprobe` takes a **module name** and finds the file itself. To load a `.ko` file from a path, use `sudo insmod /path/to/file.ko`.

---

## Common mistakes

- ❌ "Programs talk to the hardware." They talk to the **kernel**, which talks to the hardware.
- ❌ Thinking a compiled binary runs everywhere. Machine code is **specific to the CPU family and the OS** (an x64 Linux binary won't run on an ARM Mac or on Windows).
- ❌ Unloading a module in use (`modprobe -r`) can make a device stop working. Check the `Used by` column of `lsmod` first.

---

## Try it yourself

1. Which modules are loaded for your Wi-Fi or sound card?
2. How many system calls does `echo hello` make?
3. Is Linux a microkernel or a monolithic kernel? Name one consequence.

<details>
<summary>Answers</summary>

1. `lspci -k` → look for "Kernel driver in use" under the device, or `lsmod | grep -i -E "wifi|iwl|snd"`.
2. `strace -c echo hello`: the total is on the last line (usually a few dozen).
3. Monolithic. Drivers run in kernel space: fast, but a bad driver can crash the whole system.

</details>

---

[← Previous: OS & boot](01-what-is-an-os-and-boot.md) · [Home](README.md) · [Next: Users, sessions & permissions →](03-users-sessions-permissions.md)
