# 1. What is an Operating System & how a computer boots

[← Home](README.md) · [Next: Kernel & drivers →](02-kernel-and-drivers.md)

## TL;DR

- An **operating system (OS)** is the software layer between the **hardware** and **you / your applications**.
- The **kernel** is the core of the OS: it talks to the hardware and starts every other part of the OS.
- When you press the power button: **BIOS/UEFI → bootloader → kernel → init system → login screen / shell**.
- Linux, macOS and Android all descend from ideas introduced by **Unix (1969)**.

---

## 1.1 Key definitions

| Term | Simple definition | Real example |
|------|-------------------|--------------|
| **Operating System** | A set of software that provides an interface between the hardware and the users or applications | Linux, macOS, Windows |
| **Kernel** | The OS component that sits directly on the hardware, provides an interface to the other OS components and initialises them | Linux kernel, XNU (macOS), NT kernel (Windows) |
| **Bootloader** | A small program, independent of the OS, that **loads the kernel into RAM** | GRUB (Linux), Windows Boot Manager |
| **BIOS** | *Basic Input/Output System*. Firmware stored in a ROM chip on the motherboard. The **first program run** at power-on | AMIBIOS, Award BIOS |
| **UEFI** | *Unified Extensible Firmware Interface*. The **modern replacement for BIOS**. Same job, more features | Every PC sold since ~2012 |
| **RAM** | Fast **volatile** memory: its content is lost when power is off | Your 16 GB of memory |
| **ROM / disk** | **Non-volatile** storage: content survives power-off | Motherboard chip, SSD, HDD, USB stick |

### Analogy: a restaurant 🍽️

- **Hardware** = the kitchen (ovens, fridges, knives)
- **Applications** = the customers who want food
- **Kernel** = the head chef: the only one allowed to use the kitchen directly
- **OS** = the whole staff (chef + waiters + menu) that turns a customer's order into a meal

Customers never walk into the kitchen. They **ask** through a waiter. In the same way, programs never touch the hardware directly: they ask the kernel through **system calls** (see [chapter 2](02-kernel-and-drivers.md)).

### BIOS vs UEFI

| | BIOS (legacy) | UEFI (modern) |
|---|---|---|
| Stored in | ROM chip | ROM chip **+** `.efi` files on a special partition, the **ESP** (EFI System Partition) |
| Where it finds the bootloader | The **first 512 bytes** of the disk (the MBR) | A file on the **ESP** partition |
| Role | Initialise hardware, find the bootloader, start it | Same |

---

## 1.2 The boot sequence

```mermaid
flowchart LR
    A[⚡ Power on] --> B[BIOS / UEFI<br/>• init hardware<br/>• find bootloader]
    B --> C[Bootloader e.g. GRUB<br/>• temporary filesystem in RAM<br/>• load kernel into RAM]
    C --> D[Kernel<br/>• init drivers & memory<br/>• start init system PID 1]
    D --> E[Init system e.g. systemd<br/>• start services/daemons]
    E --> F[🖥️ Login: CLI or GUI<br/>OS ready to use]
```

Step by step:

1. **Power on.** The CPU starts executing the firmware (BIOS or UEFI) stored in non-volatile memory.
2. **BIOS/UEFI** initialises the hardware (RAM, CPU, disks, keyboard…), then looks for a bootloader:
   - BIOS: in the first 512 bytes of a storage device (the *Master Boot Record*)
   - UEFI: as an `.efi` file on the ESP partition
3. **The bootloader** (e.g. GRUB) sets up a temporary filesystem in RAM and loads the **kernel** into RAM.
4. **The kernel** initialises itself, then starts the very first process (PID 1), the **init system**. On modern Linux this is **systemd**.
5. **The init system** runs start-up scripts and services (network, logging, display…), then shows a **command line (CLI)** or **graphical interface (GUI)** login.

### See it on your machine

```bash
$ ls /sys/firmware/efi        # if this directory exists, you booted with UEFI
$ ls /boot                    # the kernel (vmlinuz-*) and initramfs live here
$ uname -r                    # version of the running kernel
6.8.0-45-generic
$ ps -p 1 -o comm=            # name of process number 1
systemd
$ systemd-analyze             # how long the boot took
Startup finished in 3.2s (firmware) + 2.1s (loader) + 1.8s (kernel) + 6.4s (userspace) = 13.5s
```

---

## 1.3 A short history

| Year | Event | Why it matters |
|------|-------|----------------|
| 1956 | **GM-NAA I/O** for the IBM 704 | First commercial OS. Ran programs one after another (*batch processing*) |
| 1969 | **Unix** created at Bell Labs (Ken Thompson, Dennis Ritchie) | Introduced the **hierarchical filesystem**, **inter-process communication** and **asynchronous processes**. Everything in this guide comes from here |
| 1981 | **MS-DOS** (Microsoft) | First Microsoft OS for IBM-compatible x86 PCs. Command line only |
| 1985 | **Windows 1.0** | First Microsoft OS with a **GUI**, built on top of MS-DOS |
| 1989 | **NeXTSTEP** (NeXT, Steve Jobs) | GUI + Unix-derived kernel. Bought by Apple and became the basis of **macOS** |
| 1991 | **Linux** (Linus Torvalds) | Free and open-source Unix-like kernel under the **GNU GPL** licence |

### Today

- **Windows**: no longer based on MS-DOS since Windows NT. Proprietary kernel.
- **macOS / iOS**: based on **XNU**, a free kernel derived from Unix. Most of the rest of the OS is proprietary.
- **Linux kernel**: used by many OSes (**distributions**): Debian, Ubuntu, Fedora, Arch, **Android**… They can be fully free or partly proprietary.

```mermaid
flowchart TD
    U[Unix 1969] --> BSD[BSD]
    U --> SYSV[System V]
    BSD --> NX[NeXTSTEP] --> MAC[macOS / iOS]
    BSD --> FBSD[FreeBSD / OpenBSD]
    U -. inspired .-> MINIX[Minix] -. inspired .-> LNX[Linux kernel 1991]
    LNX --> DEB[Debian] --> UBU[Ubuntu]
    LNX --> RH[Red Hat / Fedora]
    LNX --> AND[Android]
```

> **Unix-like** means "behaves like Unix" (same concepts, same commands), even without containing original Unix code. Linux is Unix-like.

---

## Common mistakes

- ❌ "Linux is an OS." Strictly, **Linux is the kernel**. Ubuntu, Debian etc. are OSes (*distributions*) built on the Linux kernel plus many other tools (often GNU).
- ❌ Mixing up **BIOS** and **bootloader**. BIOS/UEFI is firmware on the motherboard and doesn't depend on the OS. The bootloader is on the disk and loads one specific kernel.
- ❌ Thinking RAM keeps data after shutdown. RAM is **volatile**.

---

## Try it yourself

1. Did your machine boot with BIOS or UEFI?
2. What is the version of your running kernel?
3. Put these in order: kernel, UEFI, systemd, GRUB, login screen.

<details>
<summary>Answers</summary>

1. `ls /sys/firmware/efi`: if it exists → UEFI, otherwise → BIOS (legacy).
2. `uname -r`
3. UEFI → GRUB → kernel → systemd → login screen.

</details>

---

[← Home](README.md) · [Next: Kernel & drivers →](02-kernel-and-drivers.md)
