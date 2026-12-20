# 13. Processes, signals and job control

[← Previous: Lab 3 walkthrough](12-lab03-walkthrough.md) · [Home](README.md) · [Next: Process system calls in C →](14-process-system-calls.md)

## TL;DR

- A **program** is a passive file. A **process** is a program being executed: memory (text, data, heap, stack) + an execution context (registers, program counter) + kernel data (PID, owner, open files…).
- Every process has a **PID** and a parent (**PPID**). They form a tree rooted at PID 1 (`systemd`/`init`).
- The **scheduler** shares the CPU between *ready* processes. A process is running, ready, sleeping, stopped, zombie or dead: read the **STAT** column of `ps`.
- A **zombie** is dead but not yet waited for by its parent. An **orphan** is alive but its parent is dead: it gets **adopted**.
- A **signal** is a small asynchronous notification. `kill` *sends* a signal, it doesn't necessarily kill. **SIGKILL (9) and SIGSTOP (19)** can't be caught, blocked or ignored.
- Job control: `&`, `Ctrl-Z`, `jobs`, `fg`, `bg`. To survive the terminal closing: `nohup cmd &`. To intercept a signal in a shell: `trap`.

The basics (memory layout, common signals, threads, `nice`) are in [Foundations ch. 6](../linux-systems-foundations/06-memory-and-processes.md). This chapter follows the INF4033 lecture 4 and the handout "Linux : la gestion des processus", and corrects a few points that don't hold on today's Linux. The C side is in [chapter 14](14-process-system-calls.md).

---

## 13.1 What a process is made of

```
 high addresses ┌──────────────────────┐
                │ stack      ↓ grows   │ local variables, parameters, return addresses
                ├──────────────────────┤
                │   shared libraries   │ libc.so...
                ├──────────────────────┤
                │ heap       ↑ grows   │ malloc()
                ├──────────────────────┤
                │ data + BSS           │ global and static variables (BSS = the zero-initialised ones)
                ├──────────────────────┤
                │ text (read-only)     │ machine code of the functions (constants sit next to it)
 low addresses  └──────────────────────┘
 + context: registers, stack pointer, program counter ($PC)  → saved and restored at each switch
```

Why use several processes? On **one** core, to get **pseudo-parallelism**: compute while waiting for I/O, serve several users, react to events. On **several** cores, to get **real parallelism**.

### Virtual memory in one page

Each process sees its own **virtual addresses**. Two processes can use the same virtual address for two different places in RAM, so they can't touch each other's memory.

- Memory is cut into fixed-size **pages** (typically 4 KiB). The **page table** of the process maps virtual pages to physical ones.
- A virtual address = **page number** + **offset** (12 bits for 4 KiB pages, because 2¹² = 4096). Only the page number is translated. On x86-64 it's cut into 4 pieces of 9 bits, one per level of page table.
- The **TLB** is a small cache of recent translations, inside the CPU.

```
virtual address ──► TLB ──hit──────────────────────────► physical address
                     └─miss─► page table ──page present──► (TLB updated) ──► physical address
                                   └─not present: PAGE FAULT ──► kernel loads it (disk, swap) and retries
```

> 🔍 The slide says "one TLB per process". The **page table** is per process; the **TLB** is hardware, one per **core**. When the CPU switches to another process, its entries are flushed or told apart by a tag.

---

## 13.2 Seeing processes

| Command | Shows |
|---------|-------|
| `ps` | Your processes attached to the current terminal |
| `ps -ef` / `ps aux` | All processes of the machine (two option styles: UNIX / BSD) |
| `ps -faxl` | All processes, long format, as a tree (used in the lab) |
| `ps -o pid,ppid,stat,ni,comm -p PID` | Just the columns you want, for one process |
| `pstree -p -s PID` | The **ancestors** and children of a process, with PIDs |
| `pgrep -a NAME` / `pidof NAME` | Find the PID from the name |
| `top` (`h` = help, `k` = kill, `q` = quit), `htop` | Live view |
| `/proc/PID/` | The kernel's raw data: `status`, `cmdline`, `fd/`, `maps` |

### The 13 columns of `ps -faxl`

```bash
$ ps -faxl | head -3
F   UID     PID    PPID PRI  NI    VSZ   RSS WCHAN  STAT TTY        TIME COMMAND
1     0       2       0  20   0      0     0 -      S    ?          0:00 [kthreadd]
1     0       3       2  20   0      0     0 -      S    ?          0:00  \_ [pool_workqueue_release]
```

| # | Column | Meaning |
|---|--------|---------|
| 1 | **F** | Flags, added together: **1** = forked but didn't `exec`, **4** = used superuser privileges |
| 2 | **UID** | Number of the user whose rights it uses |
| 3 | **PID** | Process number, unique at a given time |
| 4 | **PPID** | PID of the parent |
| 5 | **PRI** | Priority used by the kernel: **bigger number = lower priority** |
| 6 | **NI** | Nice value: −20 (most favoured) to 19 (least) |
| 7 | **VSZ** | Virtual memory size, in KiB (everything mapped, even if not in RAM) |
| 8 | **RSS** | Resident set size: RAM really occupied, in KiB (shared pages are counted in each process) |
| 9 | **WCHAN** | Kernel function in which it sleeps; `-` if running (or hidden) |
| 10 | **STAT** | State, see below |
| 11 | **TTY** | Controlling terminal; **`?` = none** (daemon, kernel thread) |
| 12 | **TIME** | CPU time consumed so far, not the elapsed time |
| 13 | **COMMAND** | Command line; `[name]` = kernel thread |

> 🔍 The handout reads F as *"1 = in memory, 0 = terminated"* and uses a state *"O = active"*. Those come from older UNIX systems. On Linux, `man ps` gives the meanings above, and an active process is **R**.

### User process vs daemon

A **daemon** (*démon*) runs in the background with **no terminal** (TTY = `?`), usually started at boot, and waits for requests: `cron`, `sshd`, `cupsd`. On modern Linux, they are managed with `systemctl status|start|stop|restart NAME`.

---

## 13.3 States and scheduling

```
                        chosen by the scheduler
        fork()        ┌──────────────────────────►┐
          │           │                           │
          ▼           │                           ▼
       ┌────────────────┐                  ┌──────────────┐  exit() or   ┌──────────┐ parent calls ┌──────┐
       │ READY       R  │◄─────────────────│ RUNNING   R  │─fatal signal─► ZOMBIE Z │───wait()─────► DEAD │
       │ (in RAM)       │ end of quantum / │ (on the CPU) │              └──────────┘              └──────┘
       └────────────────┘ preempted        └──────────────┘
             ▲    ▲                           │        │
      event  │    │ SIGCONT                   │        │ SIGSTOP, Ctrl-Z
      arrived│    └──────┐                    │        ▼
             │           └────────────────────┼──┌──────────────┐
       ┌────────────────┐   waits: read(),    │  │ STOPPED   T  │
       │ SLEEPING  S/D  │◄──sleep(), wait()───┘  └──────────────┘
       └────────────────┘
          │ ▲  RAM is short: pages swapped out; reloaded when needed
          ▼ │
        [ SWAP ]
```

| STAT | State | Note |
|------|-------|------|
| **R** | Running **or** ready | `ps` doesn't tell the two apart |
| **S** | Interruptible sleep | Waiting for an event; a signal wakes it up |
| **D** | Uninterruptible sleep | Usually disk I/O; a signal, even SIGKILL, is generally only handled once it ends |
| **T** / **t** | Stopped | By a signal / by a debugger |
| **Z** | Zombie | Dead, waiting for its parent's `wait()` |
| **I** | Idle kernel thread | |

Extra letters: `s` session leader, `+` in the foreground group, `<` high priority, `N` low priority (nice), `l` multi-threaded. So `Ss+` = a shell waiting at its prompt.

### The scheduler (*ordonnanceur*)

| Type | A process leaves the CPU when… |
|------|-------------------------------|
| **Non-preemptive** (cooperative) | it finishes, does I/O, or yields |
| **Preemptive** (Linux) | …or when its **quantum** ends, or a more urgent process becomes ready: the clock interrupt gives control back to the kernel |

| Algorithm | Idea | Weakness |
|-----------|------|----------|
| **FCFS** (first come, first served) | Queue order | A long job blocks all the others |
| **SJF** (shortest job first) | Shortest first: best average waiting time | Must guess durations; long jobs may starve |
| **RR** (round robin) | Each in turn for one quantum | Quantum too short = time lost switching; too long = FCFS |
| **Priorities** | Most urgent first (real time) | Starvation of low priorities |

Example: jobs of 8, 4 and 1 ms arriving together. FCFS waits: 0, 8, 12, average **6.7 ms**. SJF runs 1, 4, 8: waits 0, 1, 5, average **2 ms**.

Linux's default scheduler is fair and weighted by the nice value: CFS for years, **EEVDF** since kernel 6.6.

```bash
nice -n 10 ./compute          # start with a nice value raised by 10: lower priority
renice -n 15 -p PID           # change it later
sudo nice -n -5 ./urgent      # negative = more priority: normally root only
```

---

## 13.4 Life of a command

What the shell does when you type `ls`:

```
shell (PID 100) ──fork()──► shell (100) ──wait()────── sleeps ─────────► wakes up, reads $?, prompt
                     └────► copy  (110) ──exec("ls")─► ls runs ─► exit() ─┘ SIGCHLD
```

1. **`fork()`**: the shell duplicates itself. The copy has a new PID.
2. **`exec()`**: in the copy, the code of the shell is replaced by that of `ls`. **The PID doesn't change.**
3. **`wait()`**: meanwhile the parent sleeps, which is why you **don't have the prompt**. With `&`, the shell doesn't wait.
4. **`exit()`**: the child becomes a zombie, the parent reads its status (`$?`) and the entry disappears.

### Zombies and orphans

| | **Zombie** | **Orphan** |
|---|---|---|
| Who's dead? | The **child** | The **parent** |
| Alive? | No: only an entry in the process table (PID + exit status) | Yes, runs normally |
| PPID | Its real parent | That of its adopter |
| How it ends | Parent calls `wait()`, or the parent dies and the adopter does it | Normally; the adopter waits for it |
| Can you kill it? | **No**, it's already dead. Fix or kill the **parent** | Yes |

Real output of [`zombie_orphan.c`](code/lab04/zombie_orphan.c):

```bash
$ ./zombie_orphan zombie
child 59203 is dead, not waited for:
    PID    PPID STAT COMMAND
  59203   59202 Z    zombie_orphan
after waitpid():
    PID    PPID STAT COMMAND
$ ./zombie_orphan orphan
my parent is 59300
my parent is now 4349:
    PID    PPID STAT COMMAND
   4349       1 Ss   systemd
```

> 💡 Courses say "orphans are adopted by `init` (PID 1)". In a desktop session the adopter is often **your user's `systemd --user`**, a *subreaper*: an ancestor that asked the kernel to adopt orphaned descendants in place of PID 1. That's why you see a PPID such as 4349 instead of 1.

---

## 13.5 Signals

A signal is a number sent to a process by the **kernel** (illegal memory access, child finished, `Ctrl-C`) or by **another process** (`kill`). It's recorded as *pending* in the target, then handled when the target next returns to user mode. The process can:

| Reaction | Shell | C |
|----------|-------|---|
| **Default** action (often: terminate) | `trap - SIG` | `SIG_DFL` |
| **Ignore** | `trap '' SIG` | `SIG_IGN` |
| **Catch**: run some code | `trap 'commands' SIG` | a handler, `sigaction()` |

| N° | Name | Sent by | Default |
|----|------|---------|---------|
| 1 | SIGHUP | Terminal closed; by convention, "reload your config" for daemons | Terminate |
| 2 | SIGINT | **Ctrl-C** | Terminate |
| 3 | SIGQUIT | **Ctrl-\\** | Terminate + core |
| 9 | **SIGKILL** | `kill -9` | Terminate, **impossible to avoid** |
| 10, 12 | SIGUSR1, SIGUSR2 | Free for your programs | Terminate |
| 11 | SIGSEGV | Invalid memory access | Terminate + core |
| 13 | SIGPIPE | Writing to a pipe nobody reads | Terminate |
| 14 | SIGALRM | `alarm()` expired | Terminate |
| 15 | **SIGTERM** | `kill` with no option | Terminate |
| 17 | SIGCHLD | A child ended or stopped | Ignored |
| 18 | SIGCONT | `fg`, `bg` | Continue |
| 19 | **SIGSTOP** | `kill -STOP` | Stop, **impossible to avoid** |
| 20 | SIGTSTP | **Ctrl-Z** | Stop, can be caught |

Numbers above 15 vary between architectures (these are x86/ARM): prefer names.

```bash
kill -l                        # list the signals
kill PID                       # SIGTERM: ask politely, lets the program save and clean up
kill -INT PID ; kill -2 PID    # same thing by name or number
kill -KILL PID                 # last resort: no cleanup, unsaved data is lost
pkill -TERM -x gedit           # by exact name
kill -0 PID; echo $?           # sends nothing: 0 if it exists and you may signal it
stty -a                        # which keys send which signal: intr = ^C; quit = ^\; susp = ^Z
```

You can only signal **your own** processes (root: all of them).

> 🔍 **Handout errors to avoid.**
> - *"Ctrl-Z = kill -18"*: on Linux 18 is **SIGCONT**, the opposite. Ctrl-Z sends **SIGTSTP (20)**.
> - *"Ctrl-D = kill -15"*: Ctrl-D sends **no signal**. It makes the terminal's `read()` return 0, i.e. **end of file**, and the program decides to stop.

---

## 13.6 Job control and the terminal

```bash
gedit notes.txt 2> /dev/null &     # background, error messages thrown away
jobs -l                            # jobs of THIS shell, with PIDs
fg %1                              # job 1 to the foreground
# Ctrl-Z                           # suspend the foreground job: you get the prompt back
bg %1                              # let it continue in the background
cmd1 ; cmd2                        # one after the other
cmd1 && cmd2                       # cmd2 only if cmd1 succeeded
cmd1 || cmd2                       # cmd2 only if cmd1 failed
```

`%1` is a **job** number, `1234` is a **PID**: don't forget the `%`.

### What happens when the shell goes away?

There's no rule "children die with their parent". What kills them is **SIGHUP**. Tested with bash, one `sleep` each time:

| Situation | Result |
|-----------|--------|
| Background job, bash gets SIGHUP (terminal closed) | bash forwards SIGHUP to its jobs → **job dies** |
| Background job, bash killed with `kill -9` | bash can't forward anything → **job survives**, adopted by `systemd` |
| Foreground job, bash killed with `kill -9` | The kernel sends SIGHUP to the foreground group → **job dies** |
| Job started with `nohup`, bash gets SIGHUP | SIGHUP is ignored → **job survives**, adopted by `systemd` |

| To make a command survive | How |
|------------------|-----|
| `nohup cmd > out.log 2>&1 &` | Ignores SIGHUP (without redirection, output goes to `nohup.out`) |
| `disown -h %1` | For a job already started: bash won't send it SIGHUP |
| `setsid cmd` | New session, with no terminal |
| `tmux`, `screen` | A terminal you can detach from and come back to |

---

## 13.7 `trap`: intercepting signals in the shell

```bash
trap 'ps' INT            # Ctrl-C now runs ps (INT, SIGINT and 2 are equivalent)
trap                     # list the traps in place
trap - INT               # back to the default
trap '' INT              # ignore it completely
trap 'rm -f "$tmp"' EXIT # bash: runs whenever the script ends: the best place to clean up
```

- **Single quotes**: the command is evaluated when the signal arrives, not when you type `trap`.
- `trap '' SIG` (ignore) is inherited by child commands; a trap with a command is reset in them.
- If a command is running in the foreground, bash runs the trap **after it ends**. [`trap_demo.sh`](code/lab04/trap_demo.sh) uses `sleep 1 & wait $!` to react at once.
- Traps on KILL and STOP have no effect.

> 🔍 The handout ignores signals with `trap " " 1 2 3`, with a space. That's a *command* made of a space, not an empty string: the signal is caught (and nothing is done), not ignored. Write **`trap '' 1 2 3`**.

An **interactive** bash protects itself: it ignores SIGTERM and SIGQUIT, and survives SIGINT. That's why `kill PID_OF_BASH` seems to do nothing, while `kill -HUP` closes it.

---

## 13.8 Communicating: pipes

| | **Anonymous pipe** | **Named pipe (FIFO)** |
|---|---|---|
| Create | `cmd1 \| cmd2`, `pipe()` | `mkfifo f`, `mkfifo()` |
| Who can use it | Related processes (inherited descriptors) | Any process with rights on the file |
| Visible in the filesystem | No | Yes, type `p` in `ls -l` |
| Data | Both: kept in kernel memory, read once, first in first out | |

```bash
mkfifo tube
cat < tube &             # waits for a writer
echo hello > tube        # cat prints hello, then both end
rm tube
```

The commands of a pipeline run **at the same time**, not one after the other. In bash they're all children of the shell.

---

## Common mistakes

| Mistake | Why it's wrong | Do this |
|---------|----------------|---------|
| `kill -9` first | No cleanup: lost data, temporary files left | `kill PID`, wait, then `-9` if needed |
| `kill -9` on a zombie | It's already dead | Make its parent `wait()`, or end the parent |
| "Ctrl-Z stops the program" | It's only suspended and keeps its memory | `bg`, `fg` or `kill %1` |
| "S means ready" | S = sleeping, waiting for an event | Ready = **R** |
| `nohup cmd` without `&` | It survives, but still holds your terminal | `nohup cmd > log 2>&1 &` |
| `trap ‘ps’ 2` with curly quotes | Copied from a word processor: not shell quotes | `trap 'ps' 2` |

## Try it yourself

1. Start `sleep 500`, suspend it, check its STAT, continue it in the background, then end it using its job number.
2. Which processes have no terminal? Count them.
3. Make a Ctrl-C-proof shell for a moment, then restore it.
4. Jobs of 6, 2 and 4 ms arrive together in this order. Average waiting time with FCFS? With SJF?
5. `sleep 100 | cat` then Ctrl-C: how many processes get the signal, and why?

<details>
<summary>Solutions</summary>

1. `sleep 500`, Ctrl-Z, `ps -o pid,stat,comm` (**T**), `bg %1` (**S**), `kill %1`.
2. `ps -eo tty= | grep -c '?'`.
3. `trap '' INT`, then `trap - INT`.
4. FCFS: (0 + 6 + 8) / 3 = **4.7 ms**. SJF (2, 4, 6): (0 + 2 + 6) / 3 = **2.7 ms**.
5. **Two** (`sleep` and `cat`): the terminal sends SIGINT to the whole **foreground process group**, i.e. the whole pipeline.

</details>

---

[← Previous: Lab 3 walkthrough](12-lab03-walkthrough.md) · [Home](README.md) · [Next: Process system calls in C →](14-process-system-calls.md)
