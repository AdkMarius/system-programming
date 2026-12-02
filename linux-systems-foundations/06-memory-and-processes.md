# 6. Memory & processes

[← Previous: The shell & utilities](05-shell-and-utilities.md) · [Home](README.md) · [Next: Environment variables →](07-environment-variables.md)

## TL;DR

- Programs never see real RAM. They see **virtual memory**, which the kernel maps onto physical RAM in **4 KB pages**.
- When RAM is full, pages move to **swap** on disk: it still works, but it is **much slower**.
- A **program** is a file on disk; a **process** is a program **running** in memory. Each process has a **PID**.
- Process memory has 4 segments: **code**, **data/bss**, **heap** (you free it yourself) and **stack** (freed automatically, limited to ~8 MB).
- Processes create **children** (`fork`), run **threads**, talk through **IPC** (signals, message queues, pipes, shared memory), and share the CPU through the **scheduler** (`nice`).

---

## Part A: Memory management

### 6.1 Virtual memory

The kernel provides an interface between **physical RAM** and **processes**, called **virtual memory**.

- Every process (user applications **and** OS components) uses **virtual addresses** only.
- The kernel **translates** virtual addresses into real physical addresses, automatically.
- Data can be scattered all over physical RAM, but in virtual memory it **looks contiguous** to the process.
- The kernel moves memory around in **pages** (also called *frames*), usually **4 KB** each. A program bigger than 4 KB is loaded as several pages.

```mermaid
flowchart LR
    subgraph VA["Process A (virtual, contiguous)"]
        A1[page 1]
        A2[page 2]
        A3[page 3]
    end
    subgraph K["Kernel translates"]
        T((page<br/>table))
    end
    subgraph PHY["Physical memory (scattered)"]
        R1[RAM frame 7]
        R2[RAM frame 2]
        S1[Swap on disk]
    end
    subgraph VB["Process B (virtual, contiguous)"]
        B1[page 1]
        B2[page 2]
    end
    A1 --> T
    A2 --> T
    A3 --> T
    B1 --> T
    B2 --> T
    T --> R1
    T --> R2
    T --> S1
```

Process A's pages 1–3 might really be in RAM frame 7, RAM frame 2 and swap. Process B has its own pages 1–2, mapped to *different* frames. Neither process knows, or can see the other's frames.

**Why it's useful:**

- **Isolation**: a process **cannot** read or write another process's memory.
- **Simplicity**: every program thinks it has one large continuous block of memory.
- **Flexibility**: the kernel can put pages anywhere, even on disk.

### 6.2 RAM vs swap

| | **RAM** (volatile) | **Swap** (on disk, non-volatile) |
|---|---|---|
| Speed | ⚡ Very fast | 🐢 Very slow (100× to 1000× slower) |
| After power-off | Data lost | Data kept (but useless after reboot) |
| Used when | Always first | Only when RAM is **full** |

- When RAM runs out, the kernel moves the least-used pages to a reserved area of the disk called **swap**.
- When RAM **and** swap are both full:
  - new programs **can't be loaded**
  - running programs can't get more memory and may **crash**. Linux's **OOM killer** (*Out Of Memory*) picks a process and kills it.

> 💡 If your computer suddenly becomes very slow and the disk is busy, it's probably **swapping**. Check with `free -h`.

### 6.3 Memory commands

```bash
$ free -h                       # RAM and swap usage, human-readable
               total        used        free      shared  buff/cache   available
Mem:            15Gi       4.2Gi       6.1Gi       512Mi       5.0Gi        10Gi
Swap:          2.0Gi          0B       2.0Gi
# "available" is what new programs can really use. buff/cache is freed when needed.

$ vmstat 1 5                    # virtual memory stats, every 1 s, 5 times
procs -----------memory---------- ---swap-- -----io---- -system-- ------cpu-----
 r  b   swpd   free   buff  cache   si   so    bi    bo   in   cs us sy id wa st
 1  0      0 6301204 210340 5012344   0    0    12    30  210  400  5  2 93  0  0
# si/so = swap in/out. If these stay above 0, the machine is short of RAM.

$ sudo dmidecode --type memory  # details of the physical RAM sticks (size, speed, slots)
$ swapon --show                 # which swap areas exist
```

---

## Part B: Programs & processes

### 6.4 Program vs process

| **Program** | **Process** |
|-------------|-------------|
| A set of instructions **at rest** (a file on disk) | A program **loaded in memory and running** |
| `/usr/bin/firefox` | Firefox running, with PID 4242 |
| One file | Can have many processes from the same program (3 terminals = 3 `bash` processes) |

The **kernel** loads programs into (virtual) memory and runs them.

A process can **spawn** other processes:

- by asking the kernel to load and run **another program** → a **child process**
- by **duplicating itself** → this copy is called a **fork**

### 6.5 Memory layout of a process

```
 High addresses
 ┌─────────────────────────────┐
 │ STACK                       │  ← local variables of functions
 │ (dynamic, grows downward ↓, │    freed automatically when the function returns
 │  limited by the OS, ~8 MB)  │
 ├─────────────────────────────┤
 │        unused space         │
 ├─────────────────────────────┤
 │ HEAP                        │  ← memory requested at runtime (malloc/new)
 │ (dynamic, grows upward ↑,   │    visible to all functions
 │  limited by hardware)       │    must be FREED MANUALLY (free/delete)
 ├─────────────────────────────┤
 │ DATA / BSS                  │  ← global variables
 │ (fixed size)                │    data = initialised, bss = not initialised
 ├─────────────────────────────┤
 │ CODE (text)                 │  ← the program's machine code
 │ (fixed size, READ-ONLY)     │
 └─────────────────────────────┘
 Low addresses
```

| Segment | Size | Accessible from | Contains | Freed |
|---------|------|-----------------|----------|-------|
| **Code** | Fixed | — (read-only) | Instructions | At exit |
| **Data / BSS** | Fixed | Everywhere (global) | Global variables | At exit |
| **Heap** | Dynamic, limited by hardware | Everywhere (via pointers) | Data allocated at runtime | **By you** (`free`) |
| **Stack** | Dynamic, limited by the OS | Only the **current function** | Local variables, function calls | **Automatically** when the function returns |

#### In C

```c
#include <stdlib.h>

int counter = 0;          // DATA segment (initialised global)
int buffer[1024];         // BSS segment (uninitialised global)

void work() {
    int local = 42;                      // STACK: disappears when work() returns
    int *big = malloc(1000 * sizeof(int)); // pointer on STACK, the 1000 ints on HEAP
    big[0] = local;
    free(big);                           // HEAP must be released manually
}                                        // forgetting free() = memory leak

int main() {                             // the code of main/work is in CODE
    work();
    return 0;
}
```

### 6.6 Stack overflow

The stack size is limited (default on Linux: **8192 KB = 8 MB**):

```bash
$ ulimit -s
8192
```

When it is exceeded, you get a **stack overflow** and the OS kills the process (on Linux: `Segmentation fault`). The classic cause is a **recursive function with a broken exit condition**:

```c
int forever(int n) {
    return forever(n + 1);   // never stops → each call adds a frame → stack overflow
}
```

### 6.7 Listing processes

```bash
$ ps aux                      # all processes of all users
USER   PID %CPU %MEM    VSZ   RSS TTY   STAT START  TIME COMMAND
root     1  0.0  0.1 168000 12000 ?     Ss   08:00  0:02 /sbin/init
alice 4242 12.5  8.0 3.2G   650M  ?     Sl   09:10  5:31 /usr/lib/firefox/firefox
alice 5120  0.0  0.0  10000  3500 pts/0 R+   10:02  0:00 ps aux
```

| Column | Meaning |
|--------|---------|
| `USER` | User who started the process |
| `PID` | Unique **Process ID** |
| `%CPU` / `%MEM` | CPU and memory usage |
| `VSZ` | *Virtual Memory Size*: memory allocated in virtual memory |
| `RSS` | *Resident Set Size*: the part actually in **RAM** |
| `TTY` | Terminal it was started from (`?` = none, e.g. a background service) |
| `STAT` | State: `R` running, `S` sleeping, `T` stopped, `Z` zombie (+ extra flags) |
| `START` | Start time |
| `TIME` | CPU time consumed |
| `COMMAND` | Program that was launched |

Other useful tools:

```bash
$ top                 # live view, sorted by CPU (q to quit)
$ htop                # nicer live view (install the htop package)
$ pgrep firefox       # PIDs of processes named firefox
$ pstree -p           # tree of parent/child processes with PIDs
systemd(1)─┬─sshd(800)───sshd(4100)───bash(4105)───pstree(5200)
           └─...
```

---

## Part C: Signals

### 6.8 What is a signal?

- A **signal** is a small numeric message sent to a process **through a system call** to the kernel.
- Signals are one of the ways processes communicate (**IPC**, see Part F).
- When a signal arrives, the kernel checks whether the process has its **own handler** for it:
  - **yes** → the process's handler runs (e.g. save work, print a message, then exit cleanly)
  - **no** → the kernel applies the **default behaviour** (often: terminate, or pause)
- `SIGKILL` (9) and `SIGSTOP` (19) **cannot be caught**: they always work.

### 6.9 Common signals

| # | Name | Sent by | Default effect |
|---|------|---------|----------------|
| 1 | `SIGHUP` | Terminal closed | Terminate (daemons often reload config instead) |
| 2 | `SIGINT` | **Ctrl+C** | Terminate |
| 9 | `SIGKILL` | `kill -9` | **Kill immediately**, cannot be ignored |
| 15 | `SIGTERM` | `kill` (default) | Terminate **politely** (the process can clean up) |
| 19 | `SIGSTOP` | `kill -STOP` | Pause, cannot be ignored |
| 20 | `SIGTSTP` | **Ctrl+Z** | Pause |
| 18 | `SIGCONT` | `fg`, `bg`, `kill -CONT` | Resume |

```bash
$ kill -l                 # list all signals
$ kill 4242               # send SIGTERM (15): "please stop"
$ kill -15 4242           # same
$ kill -9 4242            # SIGKILL: "stop NOW" (always works)
$ kill -SIGSTOP 4242      # pause it
$ kill -SIGCONT 4242      # resume it
$ pkill firefox           # send SIGTERM to every process named firefox
```

> 💡 **Try `kill` (15) first, then `kill -9`.** `SIGKILL` gives the program no chance to save data or remove temporary files.

---

## Part D: Threads

### 6.10 What is a thread?

- The code running inside a process is the **main thread**.
- It can ask the kernel to create **secondary threads** that run "in parallel" **inside the same process**.
- The kernel's **dispatcher** gives CPU time to each thread. The number of **logical CPU cores** decides how many threads *really* run at the same time (check with `nproc`).

### 6.11 What threads share

```
      BEFORE                          AFTER creating a thread
 ┌──────────────┐               ┌──────────────┬──────────────┐
 │ Main stack   │               │ Main stack   │ Thread stack │ ← each thread has its OWN stack
 ├──────────────┤               ├──────────────┴──────────────┤
 │ (unused)     │               │ (unused)                    │
 ├──────────────┤               ├─────────────────────────────┤
 │ Heap         │               │ Heap           (SHARED)     │
 │ Data         │               │ Data           (SHARED)     │
 │ Code         │               │ Code           (SHARED)     │
 └──────────────┘               └─────────────────────────────┘
```

- Each thread has **its own stack**.
- The **heap**, **data** and **code** are **shared** by all threads of the process.
- Threads are **cheaper than processes** (no memory to copy), but sharing memory creates **concurrent-access problems**.
- Thread stacks are limited too (often 2–8 MB, depending on the threading library). The maximum number of threads on the system is in `/proc/sys/kernel/threads-max`.

```bash
$ cat /proc/sys/kernel/threads-max
126544
$ ps -Tp <PID>             # list the threads of a process
    PID    SPID TTY          TIME CMD
   4242    4242 ?        00:03:10 firefox
   4242    4250 ?        00:00:12 Gecko_IOThread
# PID = process ID, SPID = thread ID
```

### 6.12 Race conditions and synchronisation

Two threads run `counter = counter + 1` at the same time:

```
Thread A reads counter (5)
                              Thread B reads counter (5)
Thread A writes 6
                              Thread B writes 6       ← expected 7! one update lost
```

This is a **race condition**. A piece of code that must not be run by two threads at once is a **critical section**, and it must be **synchronised**:

| Technique | Idea | Analogy |
|-----------|------|---------|
| **Mutex** (*MUTual EXclusion*) | A lock: only **one** thread at a time in the critical section. The others wait | One key to a bathroom 🔑 |
| **Semaphore** | A counter + **waiting queue**: up to N threads enter. When one leaves, it **signals** the next in line | A car park with N spaces and a display at the entrance 🅿️ |

```c
pthread_mutex_lock(&lock);     // enter critical section (wait if someone is inside)
counter = counter + 1;
pthread_mutex_unlock(&lock);   // leave, let the next thread in
```

---

## Part E: Child processes & jobs

### 6.13 Child processes and fork

- A process can ask the kernel to start another process:
  - a **new program** → a **child process**
  - a **copy of itself** → a **fork**. The child is a **clone** of the parent and continues running **from the point where `fork()` was called**.
- The parent knows the **PIDs of its children**.
- Processes **don't share memory**: after a fork, parent and child each have their own copy.

```c
#include <stdio.h>
#include <unistd.h>

int main() {
    int x = 10;
    pid_t pid = fork();          // from here on, TWO processes run this code

    if (pid == 0) {              // fork() returns 0 in the child
        x = 99;
        printf("child:  pid=%d x=%d\n", getpid(), x);
    } else {                     // and the child's PID in the parent
        printf("parent: pid=%d child=%d x=%d\n", getpid(), pid, x);
    }
    return 0;
}
```

```
parent: pid=7000 child=7001 x=10     ← the child's change didn't affect the parent
child:  pid=7001 x=99
```

> Every Linux process descends from **PID 1** (`systemd`). See it with `pstree`.

### 6.14 Jobs: foreground and background

Every command you start from the shell is a **child process of the shell**, called a **job**.

- **Foreground job** (default): the shell **waits** for it to finish before letting you type again (*synchronous*).
- **Background job**: the shell **doesn't wait**, so you can keep working (*asynchronous*).

| Action | Command |
|--------|---------|
| Start in the background | `command &` |
| List jobs | `jobs` |
| Pause the foreground job | **Ctrl+Z** |
| Continue a paused job in the background | `bg` (or `bg %1`) |
| Bring a job back to the foreground | `fg %<job id>` |
| Stop the foreground job | **Ctrl+C** |
| Keep running after you close the terminal | `nohup command &` |

```bash
$ sleep 300 &                 # starts in the background
[1] 8120                      # [job id] PID
$ ping google.com             # foreground... press Ctrl+Z
^Z
[2]+  Stopped                 ping google.com
$ jobs
[1]-  Running                 sleep 300 &
[2]+  Stopped                 ping google.com
$ bg %2                       # ping continues in the background
$ fg %1                       # sleep comes back to the foreground (Ctrl+C to stop it)
```

---

## Part F: Inter-Process Communication (IPC)

Processes don't share memory, so the kernel provides **4 mechanisms** to exchange data between them:

| Mechanism | How it works | Limit | Example |
|-----------|--------------|-------|---------|
| **Signals** | A numeric code sent to a process. The kernel runs the process's handler **asynchronously** | Only a number, no data | `kill -15 PID` |
| **Message queues** | The sender gives a message to the kernel. The kernel **queues** it, and the receiver picks it up later | ~8 KB per message (default) | Producer/consumer programs |
| **Pipes** | A **one-way** channel: one process writes, another reads | 64 KB buffer (65 536 bytes) | `ls \| grep txt` |
| **Shared memory (SHM)** | A memory segment that several processes can map | Needs **semaphores** to avoid races, and **permissions** to block other processes | Databases, video processing |

All of these are used from programs through **POSIX** API functions (`kill()`, `mq_send()`, `pipe()`, `shm_open()`…).

```bash
$ ipcs              # show message queues, shared memory segments and semaphores
------ Message Queues --------
key        msqid      owner      perms      used-bytes   messages
------ Shared Memory Segments --------
key        shmid      owner      perms      bytes      nattch
0x00000000 32768      alice      600        524288     2
------ Semaphore Arrays --------
```

---

## Part G: Scheduling

### 6.15 The scheduler

**Scheduling** is how the kernel shares **CPU time** between all processes. The component doing it is the **scheduler**.

- Linux's scheduler (historically **CFS**, *Completely Fair Scheduler*) is based on **Round Robin**: each process gets a time slice in turn.
- A **priority** system gives some processes more or less CPU time.

```
Round Robin:  A │ B │ C │ A │ B │ C │ A │ ...   (each gets a fair slice)
With priority: A │ A │ B │ A │ A │ C │ ...      (A has a higher priority)
```

### 6.16 `nice` and `renice`

Priority on Linux is the **niceness**, from **-20** (highest priority, "not nice to others") to **19** (lowest priority, "very nice"). Default: **0**.

```bash
$ nice -n 10 ./backup.sh          # start with lower priority (nicer)
$ renice -n 5 -p 4242             # change the priority of a running process
$ sudo renice -n -5 -p 4242       # only root can INCREASE priority (negative values)
$ ps -o pid,ni,comm -p 4242       # check: NI column = niceness
```

> 💡 Use `nice -n 19` for heavy background jobs (backups, compression) so your machine stays responsive.

---

## Common mistakes

- ❌ Using `kill -9` first. Try `kill` (SIGTERM) so the program can clean up.
- ❌ Forgetting `free()` on heap memory. This causes a **memory leak**: the process keeps growing.
- ❌ Thinking `used` in `free -h` means "RAM is full". Look at **available**: Linux uses free RAM as a cache and releases it when needed.
- ❌ Deep or infinite recursion, which leads to a stack overflow (`Segmentation fault`).
- ❌ Sharing variables between threads without a mutex: random bugs that are hard to reproduce.
- ❌ Closing the terminal kills its jobs (SIGHUP). Use `nohup`, `tmux` or a service.

---

## Try it yourself

1. How much RAM is **available** right now? Is swap being used?
2. Find the PID of your shell (hint: `echo $$`) and display its parent chain with `pstree -s -p $$`.
3. Start `sleep 1000` in the background, list it with `jobs`, then kill it politely.
4. What's the difference between the heap and the stack? Which one must you free yourself?
5. Run `yes > /dev/null &`, watch it in `top`, lower its priority to 19 with `renice`, then kill it.

<details>
<summary>Answers</summary>

1. `free -h`, columns `available` and `Swap: used`.
2. `echo $$` then `pstree -s -p $$` → `systemd(1)───...───bash(PID)`.
3. `sleep 1000 &` → `jobs` → `kill %1` (or `kill <PID>`).
4. Stack: local variables, freed automatically, small (~8 MB). Heap: allocated at runtime, shared across functions, **must be freed manually**.
5. `yes > /dev/null &` → note the PID → `top` → `renice -n 19 -p <PID>` → `kill <PID>`.

</details>

---

[← Previous: The shell & utilities](05-shell-and-utilities.md) · [Home](README.md) · [Next: Environment variables →](07-environment-variables.md)
