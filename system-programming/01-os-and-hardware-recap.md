# 1. OS & hardware recap

[← Home](README.md) · [Next: Linux commands essentials →](02-linux-commands-essentials.md)

## TL;DR

- An OS is the **interface between software and hardware**. It **hides** hardware details, **hides** hardware limits, and **protects** the hardware (and programs from each other).
- Different needs lead to different OSes: **HPC, servers, personal, real-time, embedded**.
- A computer follows the **von Neumann** architecture: **CPU (control unit + ALU) + memory + inputs/outputs**.
- Memory is a **hierarchy**: registers → caches → RAM → SSD → HDD. Each level is **slower but bigger** than the one before.
- The CPU talks to slow devices in 3 ways: **polling** (wasteful), **interrupts** (efficient) and **DMA** (the device copies to memory by itself).

> For the boot process, kernel types and system calls, see [Linux & OS Foundations, chapters 1–2](../linux-systems-foundations/01-what-is-an-os-and-boot.md).

---

## 1.1 What is an OS for?

An operating system is the **interface between software and hardware**. It has 3 missions:

| Mission | Meaning | Example |
|---------|---------|---------|
| **Separate** apps from hardware details | **Software abstraction** + **portability**: the same program works on different hardware | `fopen()` works the same on SSD, HDD or USB stick |
| **Hide** hardware limits | Hardware resources are **limited**; logical resources are, in theory, **infinite** | 8 GB of RAM, yet each process sees its own huge virtual address space |
| **Protect** | Protect the hardware **from** apps, and apps **from each other** | A bug in Firefox can't overwrite your editor's memory |

### Why not let each program handle the hardware itself?

- Technical details are **complex**. Should every programmer know how every device works?
- Resources must be **shared fairly**. Take a printer used by 2 programs at once:
  - their character streams must **not be mixed** (no half page of document A, half of B)
  - the program that asked to print **shouldn't wait for nothing**. The OS queues the job and the program continues.

### Why study OSes?

- **Users**: better control of their machine.
- **Programmers**: more efficient programs, and **no reinventing the wheel**. The same problems (concurrency, memory, I/O) appear again and again.

---

## 1.2 Different OSes for different uses

| Type | Main constraint | Examples |
|------|-----------------|----------|
| **HPC** (High-Performance Computing) | Manage huge amounts of compute and network resources on massively parallel machines | Linux on supercomputers |
| **Servers** | Many users, heavy network use | Linux (Debian, RHEL), Windows Server |
| **Personal** | Friendly, ergonomic interface; "basic" use | Windows, macOS, Ubuntu desktop |
| **Real-time** | **Meet time deadlines** | FreeRTOS, VxWorks, QNX |
| **Embedded** | Hardware constraints (little RAM/CPU/power); UI optional | Embedded Linux, Zephyr, Android |

**Hard vs soft real-time:**

- **Hard** real-time: missing a deadline is a **failure** (car airbag, pacemaker, flight control).
- **Soft** real-time: missing a deadline **degrades quality** but isn't fatal (video streaming dropping a frame).

---

## 1.3 Von Neumann architecture

Almost every computer follows this model (1945): **programs and data live in the same memory**.

```mermaid
flowchart LR
    IN[⌨️ Inputs] --> CPU
    subgraph CPU[Central Processing Unit]
        CU[Control Unit<br/>fetches & decodes instructions]
        ALU[Arithmetic & Logic Unit<br/>computes]
    end
    CPU <--> MEM[(Memory<br/>program + data)]
    CPU --> OUT[🖥️ Outputs]
```

- **Control unit**: reads the next instruction from memory, decodes it, and tells the other parts what to do.
- **ALU**: does the maths (`+`, `-`, comparisons, `AND`/`OR`…).
- **Memory**: holds **both** instructions and data.
- **Inputs/Outputs**: keyboard, screen, disk, network…

The CPU repeats the cycle **fetch → decode → execute** billions of times per second.

---

## 1.4 Memory hierarchy

The faster a memory is, the **smaller and more expensive** it is. So computers stack several levels:

| Level | Access time | Typical size | Managed by |
|-------|-------------|--------------|------------|
| **CPU registers** | < 1 ns | ~1 KiB | The **compiler** and hardware |
| **L1 cache** | ~1 ns | ~64 KiB | Hardware (CPU) |
| **L2 cache** | ~5 ns | ~1 MiB | Hardware (CPU) |
| **L3 cache** | ~20 ns | ~64 MiB | Hardware (CPU) |
| **Main memory (RAM)** | ~10–100 ns | ~GiBs | The **OS** (virtual memory) |
| **NVMe SSD** | ~10 µs | ~0.5–4 TiB | The OS **filesystem** |
| **HDD** | ~10 ms | ~10 TiB | The OS **filesystem** |

```
        ▲ faster, smaller, more expensive
        │   ┌───────────┐
        │   │ registers │
        │   ├───────────┤
        │   │ L1/L2/L3  │
        │   ├───────────┴──┐
        │   │     RAM      │
        │   ├──────────────┴───┐
        │   │       SSD        │
        │   ├──────────────────┴───┐
        │   │         HDD          │
        ▼   └──────────────────────┘ slower, bigger, cheaper
```

**Feel the scale:** if one register access took **1 second**, a RAM access would take ~1.5 minutes, an SSD access ~3 hours, and an HDD access ~4 months.

**Why it matters to programmers:** code that reads memory **sequentially** (arrays) is much faster than code that jumps around (linked lists), because caches load neighbouring data in advance.

```bash
$ lscpu | grep -i cache       # see your CPU caches
L1d cache:   128 KiB (4 instances)
L2 cache:    1 MiB (4 instances)
L3 cache:    8 MiB (1 instance)
```

---

## 1.5 How the OS talks to devices

Devices are **much slower than the CPU** and can be **asynchronous** (a key press can happen any time). There are 3 ways to handle input/output (I/O):

### 1. Polling (busy waiting)

The CPU **asks the device again and again**: "Done yet? Done yet? Done yet?"

```c
while (!device_ready()) {
    /* do nothing, just keep checking */
}
read_data();
```

- **Efficiency: poor.** The CPU does **nothing else** while waiting.
- Acceptable only for very short waits or very simple systems.

### 2. Interrupts

The device **signals** the CPU when it needs attention. Meanwhile the CPU **works on something else**.

What happens when an interrupt arrives:

1. **Save the context** (registers, instruction pointer) of the running program
2. **Identify** the interrupt and find the code that handles it (the *interrupt handler*)
3. **Run** the interrupt handler
4. **Restore** the context of the interrupted program
5. **Resume** its execution

- **Efficiency: good.** The CPU is free while it waits.
- ⚠️ **Don't abuse interrupts.** Each one costs a save and restore of the context. A network card flooding the CPU with an interrupt per packet can freeze a machine. Modern drivers group them.

```bash
$ cat /proc/interrupts | head -5     # interrupt counters per CPU and per device
$ watch -n1 "grep -i -E 'i8042|keyboard' /proc/interrupts"   # type on the keyboard and watch the count rise
```

### 3. DMA (Direct Memory Access)

A **DMA controller** copies data **directly between the device and RAM**, without the CPU moving each byte.

- The CPU only **starts** the transfer and gets **one interrupt at the end**.
- The program on the CPU **keeps running** during the transfer.
- Used for disks, network cards, GPUs and sound cards: anything that moves lots of data.

### Comparison

| | Polling | Interrupts | DMA |
|---|---|---|---|
| Who waits | CPU (busy) | Nobody | Nobody |
| Who moves the data | CPU | CPU (in the handler) | DMA controller |
| CPU free during I/O? | ❌ | ✅ | ✅✅ |
| Best for | Tiny/simple systems | Keyboard, mouse, timers | Disks, network, GPU |

> 💡 Analogy, waiting for a parcel: **polling** = checking the door every 10 seconds; **interrupt** = the doorbell rings; **DMA** = the courier has a key and puts the parcel in your cupboard, then texts you.

---

## 1.6 Roles and subsystems of an OS

**Roles:**

- Interface between **applications and hardware**
- **Manage processes** (applications)
- **Manage resources** on behalf of processes: CPU, memory, files…
- **Protection**: protect hardware from processes, and processes from each other

**Subsystems** (each one is a lab of this course):

| Subsystem | Concerns | Lab |
|-----------|----------|-----|
| **File management** | Robustness, security | 3 |
| **Memory management** | Allocation, protection | 1–6 |
| **Process management** | Creation, scheduling, destruction | 4 |
| **Thread management** (lightweight processes) | Creation, scheduling, destruction | 5 |
| **Communication** | Between processes and between machines | 4, 6 |
| **I/O management** | Device control, unified interfaces | 2–3 |

---

## Try it yourself

1. How many CPU cores and threads does your machine have, and how big is its L3 cache?
2. Which device has generated the most interrupts on your machine since boot?
3. A pacemaker and Netflix both have timing constraints. Which one is hard real-time?
4. Why is the CPU free during a DMA transfer but not during polling?

<details>
<summary>Answers</summary>

1. `lscpu`: look at `Core(s) per socket`, `Thread(s) per core`, `L3 cache`. Or `nproc` for the logical CPUs.
2. `cat /proc/interrupts`: look for the line with the biggest numbers (often a timer, the network card or the NVMe disk).
3. The pacemaker (a missed deadline can kill). Netflix is soft real-time.
4. With DMA, a dedicated controller moves the data and raises one interrupt at the end. With polling, the CPU itself loops asking the device.

</details>

---

[← Home](README.md) · [Next: Linux commands essentials →](02-linux-commands-essentials.md)
