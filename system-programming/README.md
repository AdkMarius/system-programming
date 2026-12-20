# System Programming (C + Linux)

Notes, explanations and working code for a **system and parallel programming** course (INF4033, French engineering curriculum), rewritten in plain English with real, tested examples.

This folder follows the course **lab by lab**. Each lab adds chapters and a `code/labXX/` folder you can compile and run.

> 💡 New to Linux? Read [Linux & OS Foundations](../linux-systems-foundations/README.md) first. This folder assumes you know basic commands and permissions.

---

## Course map

| Session | Topic | Status |
|---------|-------|--------|
| 1 | Reminders on OSes and the Linux environment | ✅ [Lab 1](#lab-1-getting-started-with-the-environment) |
| 2 | Interacting with the OS in C and in Shell | ✅ [Lab 2](#lab-2-general-functions-shell-vs-c) |
| 3 | File management | ✅ [Lab 3](#lab-3-files) |
| 4 | Processes and message-based communication | ✅ [Lab 4](#lab-4-processes) |
| 5 | Threads and concurrent programming | ✅ [Lab 5](#lab-5-threads) |
| 6 | Communication, parallelism, architecture and performance | ⏳ |

---

## Lab 1: Getting started with the environment

Goal: master the **minimal toolbox** for system programming. That means a terminal, a text editor (**vi**), the compiler (**gcc**) and the debugger (**gdb**). **No IDE.**

| # | Chapter | You will learn |
|---|---------|----------------|
| 1 | [OS & hardware recap](01-os-and-hardware-recap.md) | Why an OS exists, OS families, von Neumann, memory hierarchy, polling vs interrupts vs DMA |
| 2 | [Linux commands essentials](02-linux-commands-essentials.md) | The shell loop, wildcards, `man` sections, `find`, `grep`, `file`, system information, logs with `journalctl` |
| 3 | [The vi / Vim editor](03-vi-vim-editor.md) | Modes, moving, editing, search & replace, copy/paste, saving, `.vimrc` |
| 4 | [From C source to executable](04-compilation-pipeline.md) | The 4 stages (preprocess, compile, assemble, link), reading assembly, ELF, `ldd` |
| 5 | [Debugging with GDB](05-debugging-gdb.md) | Breakpoints, stepping, printing, memory, call stack, crashes, core dumps |
| 6 | [Lab 1 walkthrough](06-lab01-walkthrough.md) | Every lab question answered and explained, including the permission experiments and the dynamic `sentence2words` |

📖 [GLOSSARY.md](GLOSSARY.md): English ↔ French terms for this module

### Code

All programs are in [`code/lab01/`](code/lab01/):

| File | What it is |
|------|------------|
| `welcome.c` | Hello-world used to study the compilation stages |
| `sentence2words.c` | Original lab program: fixed sentence, fixed-size array |
| `sentence2words_dynamic.c` | ✅ Improved version: user input, dynamic memory, freed properly |
| `crash_demo.c` | ⚠️ Deliberate heap corruption (`malloc` too small) to practise debugging |
| `segfault_demo.c` | ⚠️ Deliberate NULL-pointer crash to practise core-dump analysis |
| `Makefile` | `make`, `make stages`, `make clean` |

```bash
cd code/lab01
make                 # build everything with -Wall -Wextra -g
make stages          # show the 4 compilation stages of welcome.c
./sentence2words_dynamic
gdb ./sentence2words_dynamic
make clean
```

---

## Lab 2: General functions, shell vs C

Goal: put each **shell** notion next to its **C** equivalent: program parameters, environment variables, launching commands from C, exit statuses and error handling (`errno`, `perror`), with GDB to follow the execution.

| # | Chapter | You will learn |
|---|---------|----------------|
| 7 | [Shell scripting in depth](07-shell-scripting.md) | Shebang, debugging with `-x`/`-n`, variables and `${…}` expansion, `export`, `$(…)`, `$1`/`"$@"`/`shift`, quoting, `test`, `if`/`case`/loops, exit statuses, `pipefail`, functions, `cut`/`sed`/`tr`/`eval` |
| 8 | [A program's environment in C](08-program-environment-in-c.md) | `argc`/`argv`, exit status, `getenv`, `environ`, `setenv`, `system()` and the wait status, `popen()`, `errno`/`strerror`/`perror` |
| 9 | [Lab 2 walkthrough](09-lab02-walkthrough.md) | Every lab question answered, a full debug of the classmate's `sentence2words`, reviews of the handed-in files, the GDB session on `environ` |

### Code

All programs are in [`code/lab02/`](code/lab02/):

| File | What it is | Lab part |
|------|------------|----------|
| `sentence2words_fixed.c` | The classmate's buggy program, fully fixed (passes AddressSanitizer) | 3 |
| `filetype.sh` | Is the argument a directory or a regular file? | 4 |
| `args.c` | What `main` receives in `argc`/`argv` | 4 |
| `getenv_demo.c` | Read a variable with `getenv`, handle `NULL` | 4 |
| `print_environ.c` | Dump the whole environment through `environ` | 4 |
| `system_status.c` | Run a command with `system()` and decode its status | 5 |
| `popen_count.c` | Read a command's output into a C variable | 5 |
| `nb_users.sh` | Error in a pipeline: redirections, `-x`, `pipefail` | 6 |
| `errno_demo.c` | `errno`, `strerror()` and `perror()` | 6 |
| `env_lookup.c` | Count the variables and look one up in `environ` | 6 |
| `Makefile` | `make`, `make check` (ASan test), `make clean` | |

```bash
cd code/lab02
make                         # build everything with -Wall -Wextra -g
make check                   # run the fixed sentence2words under AddressSanitizer
./env_lookup HOME
./system_status "exit 3"
bash -o pipefail ./nb_users.sh
make clean
```

---

## Lab 3: Files

Goal: understand how UNIX manages files, from the **shell** and from **C**: filesystem layout, names vs inodes vs data, hard and symbolic links, metadata and rights, `umask`, owners and groups, file descriptors, and the `open`/`read`/`write`/`lseek`/`close` system calls.

| # | Chapter | You will learn |
|---|---------|----------------|
| 10 | [Files, inodes and links](10-files-inodes-links.md) | Partitions → filesystems → mounting, the 7 file types, inodes and `stat`, the 4 timestamps (`ctime` ≠ creation), hard vs symbolic links, `.`/`..` and link counts, `umask` as a mask, setuid/setgid/sticky, how access is checked |
| 11 | [File system calls in C](11-file-system-calls.md) | stdio vs system calls, `stat`/`lstat`/`fstat`/`statx`, `access()` and TOCTOU, `chmod`/`chown`/`umask`, `mkdir`/`link`/`symlink`/`unlink`/`rename`/`rmdir`, file descriptors, `open` flags, short reads/writes, `lseek` and holes |
| 12 | [Lab 3 walkthrough](12-lab03-walkthrough.md) | Every lab question answered, the GDB session on `struct stat`, reviews of the handed-in answers and programs |

### Code

All programs are in [`code/lab03/`](code/lab03/):

| File | What it is | Lab part |
|------|------------|----------|
| `stat_info.c` | A mini `stat`: type, rights, links, owner, size, all timestamps including birth | 3.2 |
| `access_check.c` | Which rights does this process have on a path? | 3.3 |
| `file_ops.c` | `mkdir`, `link`, `symlink`, `readlink`, `unlink`, `rmdir` in a sandbox | 3.3 |
| `new_user_xml.c` | Create a file only if new (`O_EXCL`, `0600`) and write XML with `write()` | 3.4 |
| `mycp.c` | A mini `cp` with `read`/`write` loops | 3.4 |
| `lseek_demo.c` | Moving the offset with `lseek`, creating a sparse file | 3.4 |
| `unlink_open.c` | A file with 0 names stays alive while it's open | 3.1 |
| `Makefile` | `make`, `make clean` | |

```bash
cd code/lab03
make                         # build everything with -Wall -Wextra -g
./stat_info /etc/passwd /dev/null /tmp
./access_check /etc/shadow
./new_user_xml me.xml && ls -l me.xml
./file_ops
make clean                   # also removes the files the demos created
```

---

## Lab 4: Processes

Goal: manage processes from the **shell** and from **C**: the process tree, states and scheduling, foreground and background, signals and `trap`, `fork`/`exec`/`waitpid`, and protecting a file shared by two processes.

| # | Chapter | You will learn |
|---|---------|----------------|
| 13 | [Processes, signals and job control](13-processes-and-job-control.md) | Virtual memory and TLB, the 13 columns of `ps -faxl`, states and scheduling algorithms, zombies vs orphans, signals, jobs, `nohup`, `trap`, pipes |
| 14 | [Process system calls in C](14-process-system-calls.md) | `fork`, the `exec` family, `waitpid`, `sigaction`, waiting for a signal without a race, `fcntl` locks, `pipe` and `dup2` |
| 15 | [Lab 4 walkthrough](15-lab04-walkthrough.md) | Every lab question answered, reviews of the handed-in report and program |

### Code

All programs are in [`code/lab04/`](code/lab04/):

| File | What it is | Lab part |
|------|------------|----------|
| `users.sh` | List the accounts (`-h`: humans only) | 1 |
| `trap_demo.sh` | Intercept signals and clean up on exit | 1 |
| `parent_child.c` | The parent stops its child with a signal, then waits for it | 2 |
| `shared_file.c` | Two processes write to one file: no protection / lock / atomic append | 2 (bonus) |
| `fork_basics.c` | `fork()` returns twice, memory is separate | 2 |
| `run_cmd.c` | `fork` + `execvp` + `waitpid`: the heart of a shell | 2 |
| `zombie_orphan.c` | Make a zombie or an orphan and look at it with `ps` | 1, 3 |
| `pipe_demo.c` | `ls \| wc -l` with `pipe` and `dup2` | |
| `Makefile` | `make`, `make clean` | |

```bash
cd code/lab04
make                         # build everything with -Wall -Wextra -g
./parent_child               # then type i, then p
./shared_file none; cat shared.txt
./shared_file lock; cat shared.txt
./zombie_orphan zombie
make clean
```

---

## Lab 5: Threads

Goal: run several flows of execution inside one process with **Pthreads**, protect the memory they share, and make producers and consumers cooperate without wasting CPU time.

| # | Chapter | You will learn |
|---|---------|----------------|
| 16 | [Threads with Pthreads](16-threads.md) | Process vs thread, what is shared, `pthread_create`/`join`/`detach`, passing arguments and results safely, error handling, thread-safe functions |
| 17 | [Synchronising threads](17-thread-synchronisation.md) | Data races, ThreadSanitizer, mutexes and their cost, atomics, deadlocks, condition variables, `signal` vs `broadcast`, producer/consumer |
| 18 | [Lab 5 walkthrough](18-lab05-walkthrough.md) | Every lab question answered, the 8 course examples explained, reviews of the handed-in programs |

### Code

All programs are in [`code/lab05/`](code/lab05/):

| File | What it is | Lab part |
|------|------------|----------|
| `check.h` | Error checking for pthread functions | all |
| `threads.c` | N threads, one structure each for arguments and results | 2.1 |
| `counter.c` | Shared counter: no protection / mutex / atomic / local sum, with timings | 2.2 |
| `prodcons.c` | Producers/consumers: busy waiting or condition variables | 3 |
| `deadlock.c` | Two locks: deadlock, and the fix by ordering | |
| `Makefile` | `make`, `make tsan` (race detection), `make clean` | |

```bash
cd code/lab05
make                         # build everything with -Wall -Wextra -g -pthread
./counter none; ./counter mutex
./prodcons spin 1 4 200 5000 # compare the CPU time...
./prodcons cond 1 4 200 5000 # ...with this one
make tsan                    # the race reported for "counter none" is deliberate
make clean
```

---

## Requirements

A Linux machine (or VM / WSL) with:

```bash
sudo apt update
sudo apt install build-essential gdb vim     # gcc, make, libc headers, debugger, editor
sudo apt install ddd                         # optional: graphical front-end for gdb
```

> `build-essential` is the Debian/Ubuntu **meta-package** for C development. On Mageia it's `task-c-devel` (`urpmi task-c-devel`); on Fedora use `sudo dnf group install "Development Tools"`.
