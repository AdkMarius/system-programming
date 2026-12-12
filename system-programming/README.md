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
| 3 | File management | ⏳ |
| 4 | Processes and message-based communication | ⏳ |
| 5 | Threads and concurrent programming | ⏳ |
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

## Requirements

A Linux machine (or VM / WSL) with:

```bash
sudo apt update
sudo apt install build-essential gdb vim     # gcc, make, libc headers, debugger, editor
sudo apt install ddd                         # optional: graphical front-end for gdb
```

> `build-essential` is the Debian/Ubuntu **meta-package** for C development. On Mageia it's `task-c-devel` (`urpmi task-c-devel`); on Fedora use `sudo dnf group install "Development Tools"`.
