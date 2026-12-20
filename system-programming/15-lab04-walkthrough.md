# 15. Lab 4 walkthrough: processes

[← Previous: Process system calls in C](14-process-system-calls.md) · [Home](README.md) · [Next: Threads with Pthreads →](16-threads.md)

Every question of Lab 4, answered and explained, with a review of the handed-in report and program. Commands were run on Ubuntu (kernel 7.0, GCC 15).

**Lab idea:** process management from the **shell** (`ps`, `pstree`, `kill`, `trap`, jobs) and from **C** (`fork`, signals, `waitpid`), then a diagram of a process's life.

| Part | Topic | Background | To hand in |
|------|-------|------------|------------|
| 1 | Shell: foreground/background, `ps`, signals, `trap` | [Ch. 13](13-processes-and-job-control.md) | Answers in the report |
| 2 | Creating a process in C, concurrent writing | [Ch. 14](14-process-system-calls.md) | `part-2_NAME.c` |
| 3 | Process management diagram | [Ch. 13 §13.3](13-processes-and-job-control.md#133-states-and-scheduling) | Diagram + text |

| Lab task | Solution here |
|----------|---------------|
| Script listing the users | [`users.sh`](code/lab04/users.sh) |
| `part-2_NAME.c` | [`parent_child.c`](code/lab04/parent_child.c) |
| Bonus: concurrent writing | [`shared_file.c`](code/lab04/shared_file.c) |
| Going further | [`fork_basics.c`](code/lab04/fork_basics.c), [`run_cmd.c`](code/lab04/run_cmd.c), [`zombie_orphan.c`](code/lab04/zombie_orphan.c), [`pipe_demo.c`](code/lab04/pipe_demo.c), [`trap_demo.sh`](code/lab04/trap_demo.sh) |

---

## Part 1: Shell

### Launching a graphical program

| Question | Answer |
|----------|--------|
| Hide the error messages | `firefox 2> /dev/null` |
| Why is the prompt gone? | The command runs in the **foreground**: the shell is blocked in `wait()` until its child ends. |
| Typing `id` blindly, then closing the editor: normal? | **Yes.** The terminal keeps what you type in its input buffer. When the shell gets control back, it reads `id` and runs it. |
| Asynchronous, without errors | `firefox 2> /dev/null &` |

> 🔍 The report's answers are correct. One nuance: what unblocks `wait()` is the **end of the child**. SIGCHLD is sent at the same moment, but `wait()` would return even with SIGCHLD at its default (ignored) action.

### The 13 fields of `ps -faxl`

F, UID, PID, PPID, PRI, NI, VSZ, RSS, WCHAN, STAT, TTY, TIME, COMMAND: see the [table in ch. 13](13-processes-and-job-control.md#the-13-columns-of-ps--faxl).

> 🔍 **Report review.** Most definitions are right, with a good explanation of STAT. To fix:
> - **F** isn't "1 = in memory, 0 = terminated". On Linux: **1** = forked but didn't exec, **4** = used root privileges. A terminated process is shown by `Z` in STAT.
> - The report adds a field **S** ("O = active"). It isn't in the output of `ps -faxl`, which has **STAT**, and Linux has no state `O`: active is `R`. Both errors come from the handout.
> - **WCHAN** = "wai**t** channel" (typo in the report).

### PID and PPID of the editor

```bash
$ pgrep -a vi                       # PID
$ ps -o pid,ppid,comm -p 18233      # its parent: the shell
$ ps -o ppid= -p 8530               # the parent's parent
```

In the report: editor **18233** → bash **8530** → **8454** (`ptyxis-agent`). ✔ It matches the `pstree` line given later.

### Sending SIGINT to the editor

`kill -INT 18233` (or `kill -2`). **Does it always end the process? No.** A process can catch, ignore or block SIGINT. `vi` catches it; a program that doesn't handle it would end.

### The shell's parent and the terminal

```bash
$ pstree -p -s 18233
systemd(1)───systemd(3620)───ptyxis(8380)───ptyxis-agent(8454)───bash(8530)───vi(18233)───{vi}(18238)
```

- Parent of the shell: the **terminal emulator** (here `ptyxis-agent`; elsewhere `gnome-terminal-`, `konsole`…). `{vi}` in braces is a **thread**.
- Terminal settings and keys: **`stty -a`** → `intr = ^C` (SIGINT), `quit = ^\` (SIGQUIT), `susp = ^Z` (SIGTSTP), `eof = ^D` (not a signal).

> 🔍 Correct in the report.

### Suspending and resuming

| Action | Two ways | Effect |
|--------|----------|--------|
| Suspend | `kill -STOP PID`, `kill -19 PID` | STAT = `T`: no more CPU time, the window is frozen |
| Resume | `kill -CONT PID`, `kill -18 PID` | Back to `S`/`R` |
| Resume a job known to the shell | `bg %1` (or `fg %1`) | Sends SIGCONT |

> 🔍 Correct. To add: the everyday way is **Ctrl-Z**, which sends **SIGTSTP (20)**, not SIGSTOP. A program can catch SIGTSTP (`vi` restores the screen first), but never SIGSTOP. So: Ctrl-Z, then `bg`.

### What happens to the editor when its parent ends?

**Closing the terminal:** bash receives SIGHUP, forwards it to its jobs, and the editor dies. **To keep it alive:**

```bash
nohup gedit --standalone > /dev/null 2>&1 &
```

After closing, its PPID becomes that of `systemd --user` (3620 in the report): it was **orphaned, then adopted**.

> 🔍 **Report review.** The experiments and the observed PPID are right, and `--standalone` is a good idea: without it, `gedit` may hand the file to an already running instance. But *"the editor dies with its father"* is too general. It dies because of **SIGHUP**, not because its parent died. Proof: `kill -9` the shell, and a **background** job survives and is adopted, since bash had no time to forward SIGHUP ([table in ch. 13](13-processes-and-job-control.md#what-happens-when-the-shell-goes-away)).

### Reprogramming signals with `trap`

```bash
trap 'ps' 2        # or: trap 'ps' INT.  Ctrl-C now runs ps
trap - 2           # back to the default
```

> 🔍 Correct, but the report shows curly quotes `‘ps’`, added by the word processor. Copied as is, the shell doesn't recognise them as quotes.

### Script launched by SIGQUIT

```bash
#!/bin/bash
cut -d: -f1 /etc/passwd          # field 1, separator ':'
```

| Terminal 1 | Terminal 2 |
|------------|------------|
| `echo $$` → its PID | |
| `trap './users.sh' QUIT` | |
| | `kill -3 PID_1` |
| The list is displayed | |
| `trap - QUIT` | |

> 🔍 The report's `users.sh` is correct. It lists **all** accounts, including system ones (`daemon`, `www-data`…). For people only, filter on UID ≥ 1000: `./users.sh -h`.

### SIGHUP, and the process that won't die

`kill -1 PID_1` closes the first terminal. In a new one, `trap 'echo no' HUP` (or `trap '' HUP`) makes the shell survive.

- Signal for a process that no longer responds: **SIGKILL**, `kill -9 PID`.
- Who handles it? **The kernel.** The process never sees it, which is why it can't refuse, and can't save anything either.

> 🔍 Correct. Two limits to know: `kill -9` has no effect on a **zombie** (already dead), and a process in state **D** generally only dies once its I/O ends.

---

## Part 2: Creating a process in C

[`parent_child.c`](code/lab04/parent_child.c):

```bash
$ ./parent_child
[parent] PID 59321, child 59323. Commands: p = stop the child, i = info
[child]  PID 59323, parent 59321, waiting for a signal
i
[parent] child: PID 59323, PPID 59321
zzz                                              ← ignored
p
[child]  SIGTERM received, bye
[parent] child 59323 exited with status 0
```

| Requirement | How |
|-------------|-----|
| Parent shows its PID and the child's | `getpid()`, return value of `fork()` |
| Child shows its PID and its parent's | `getpid()`, `getppid()` |
| Child waits for a signal | `sigaction(SIGTERM)` + `sigsuspend()` |
| `p` | `kill(pid, SIGTERM)` |
| `i` | The parent knows both: `pid`, and its own `getpid()` (the child's PPID) |
| Wait for the real end | `waitpid()`, which also avoids a zombie |
| Errors | Return value of every call tested, `perror` |

### 🔍 Review of `part-2_ADJAKOTAN.c`

Tested: it compiles without warnings and meets **all** the requirements, bonus included. Strong points: `sigaction` with a minimal handler and a `volatile sig_atomic_t` flag, `fflush` before `fork`, `EINTR` handled, the status decoded, Ctrl-D ends the child properly, and an unexpected death of the child is detected with `WNOHANG`.

| Point | Why | Fix |
|-------|-----|-----|
| `while (!signal_recu) pause();` | If SIGTERM arrives between the test and `pause()`, the child sleeps forever and the parent stays blocked in `waitpid()`. Very unlikely here, but real | Block the signal before `fork()`, then `sigsuspend()` ([ch. 14 §14.5](14-process-system-calls.md#waiting-for-a-signal-without-missing-it)) |
| No `fflush(stdout)` before `system("cat …")` | When the output is redirected, the file's content appears **before** "Le fils … s'est terminé", printed earlier. On a terminal it's fine | `fflush(stdout)` before `system()` |
| `fgets` into 64 bytes | A longer line is read in several pieces, and a last piece `p` would count as the command | `getline()` |
| `system("cat …")` | A whole shell to display a file | `fopen` + `fgets`, or `fork` + `execlp("cat", …)` |

### Bonus: writing to the same file

Parent and child want to write *"I am the … and my PID is …"* to the same file, but not at the same time. The report's solution is an **exclusive `fcntl` lock** around the writing:

1. The file is created and emptied **once, before** `fork()`.
2. Each process opens it itself with `O_APPEND`.
3. `F_SETLKW` + `F_WRLCK`: wait for the lock. Write. `F_UNLCK`.

Writing one character at a time with a pause makes the conflict visible: that's a good demonstration. [`shared_file.c`](code/lab04/shared_file.c) compares the three modes (`none`, `lock`, `append`), and [ch. 14 §14.6](14-process-system-calls.md#146-concurrent-access-and-locks) lists the alternatives.

> 💡 The lock guarantees that the lines don't mix. It doesn't decide **who writes first**.

---

## Part 3: Process management diagram

The expected elements (full diagram in [ch. 13 §13.3](13-processes-and-job-control.md#133-states-and-scheduling)):

| From → to | Triggered by |
|-----------|--------------|
| (created) → ready | `fork()`, usually followed by `exec()` |
| ready → running | Chosen by the **scheduler** |
| running → ready | End of the quantum, preemption |
| running → sleeping | Waits for an event: `read()`, `sleep()`, `wait()`, `pause()` |
| sleeping → **ready** (not running!) | Event arrived, signal received |
| RAM ↔ swap | RAM is short (swap out) / pages needed again (swap in) |
| running → zombie | `exit()`, end of `main`, fatal signal |
| zombie → dead | Parent's `wait()` / `waitpid()` |

> 🔍 **Report review.** The diagram has all the states, zones and transitions requested, with the `ps` letters, and the text is accurate. Two refinements:
> - The state **T** (stopped) isn't requested, but you use it in Part 1 with SIGSTOP/SIGCONT.
> - Linux swaps **pages**, not whole processes. So "sleeping, swapped" isn't a separate state: a process can have part of its pages in swap. The report's text says it correctly ("les pages d'un processus").

---

## What to remember from Lab 4

- 🧬 `fork()` returns **twice**: 0 in the child, the child's PID in the parent. Memory is separate, open files are shared.
- 🎭 `exec` replaces the program and keeps the PID. It returns only on failure.
- 🧟 **Zombie** = dead, not waited for. **Orphan** = parent dead, adopted by `systemd`. Always `waitpid()`.
- 🚦 Ready/running = **R**, sleeping = **S**/**D**, stopped = **T**, zombie = **Z**.
- 📨 `kill` sends a signal. TERM (15) first; KILL (9) as a last resort. KILL and STOP can't be caught.
- ⌨️ Ctrl-C = INT, Ctrl-\\ = QUIT, Ctrl-Z = **TSTP**, Ctrl-D = end of file, **no signal**.
- 🔌 Closing the terminal kills through **SIGHUP**: `nohup … &` to survive.
- 🔒 Shared resource = critical section = lock.

---

[← Previous: Process system calls in C](14-process-system-calls.md) · [Home](README.md) · [Next: Threads with Pthreads →](16-threads.md)
