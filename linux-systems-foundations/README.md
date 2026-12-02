# Linux & Operating Systems Foundations

A beginner-friendly, example-driven guide to **how an operating system works** and **how to use Linux from the command line**.

It is built from a university course on Operating Systems (French engineering curriculum), rewritten in plain English, with extra examples, diagrams, pitfalls and exercises so anyone can learn from it.

---

## Who is this for?

- Students taking an OS / Linux course
- Developers who use a terminal but never learned *why* things work
- Anyone who wants a quick reference later in their career

No prior knowledge is needed. Each chapter builds on the previous one.

---

## Reading order

| # | Chapter | You will learn |
|---|---------|----------------|
| 1 | [What is an OS & how a computer boots](01-what-is-an-os-and-boot.md) | OS, kernel, BIOS/UEFI, bootloader, boot sequence, history |
| 2 | [Kernel & drivers](02-kernel-and-drivers.md) | System calls, interrupts, POSIX, kernel types, kernel modules |
| 3 | [Users, sessions & permissions](03-users-sessions-permissions.md) | root, UID/GID, `sudo`, `chmod`, `chown`, `rwx`, octal modes |
| 4 | [The filesystem](04-filesystem.md) | Blocks, inodes, links, partitions, mounting, the Linux directory tree |
| 5 | [The shell & utilities](05-shell-and-utilities.md) | `stdin`/`stdout`/`stderr`, redirections, pipes, `man`, everyday tools |
| 6 | [Memory & processes](06-memory-and-processes.md) | Virtual memory, swap, stack/heap, processes, threads, signals, jobs, IPC, scheduling |
| 7 | [Environment variables](07-environment-variables.md) | `export`, `PATH`, `.bashrc`, `/etc/environment` |
| 8 | [Shell scripting & compilation](08-shell-scripting-and-compilation.md) | Shebang, Bash syntax, example scripts, `gcc`, `make` |
| 9 | [Package management](09-package-management.md) | Package formats, `apt`, repositories |

Quick references:

- 📋 [CHEATSHEET.md](CHEATSHEET.md): every command on one page
- 📖 [GLOSSARY.md](GLOSSARY.md): definitions and **French ↔ English** terms

---

## How each chapter is organised

1. **TL;DR**: the 3–5 things to remember
2. **Concepts**: explanations, analogies and diagrams
3. **Commands**: with real examples and what they print
4. **Common mistakes**
5. **Try it yourself**: exercises, answers hidden in a clickable block

---

## How to practise safely

Learn by typing the commands. You don't need to install Linux on your main computer:

| Option | Best for |
|--------|----------|
| **Virtual machine** (VirtualBox, VMware, UTM on Mac) + Ubuntu/Debian | Closest to a real machine, safe to break |
| **WSL** (Windows Subsystem for Linux) | Windows users |
| **Docker**: `docker run -it --rm ubuntu bash` | A throwaway Linux shell in seconds |
| Online playgrounds (e.g. a cloud shell) | No installation at all |

> ⚠️ Commands prefixed with `sudo` change the system. Practise them in a VM or container first.

---

## Conventions used

```bash
$ command          # a command typed by a normal user
# command          # a command typed as root (administrator)
<something>        # replace with your own value, without the < >
```

Lines without `$` or `#` in code blocks are the **output** of the command.

---

## Contributing

Found a mistake or want to add an example? Pull requests are welcome. Keep the style: simple words, short sentences, a concrete example for every concept.
