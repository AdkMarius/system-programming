# 5. The shell & utilities

[← Previous: The filesystem](04-filesystem.md) · [Home](README.md) · [Next: Memory & processes →](06-memory-and-processes.md)

## TL;DR

- The **shell** is the command-line interface (CLI) between you and the OS. On Linux it is usually **Bash**.
- Chain commands with `;` (always run the next), `&&` (run the next only if this one succeeded) and `||` (run the next only if this one failed).
- Every program has 3 streams: **stdin (0)**, **stdout (1)** and **stderr (2)**.
- Redirect with `>`, `>>`, `2>`, `2>&1`, `<`. Connect programs with the **pipe `|`**.
- **`man <command>`** is the most important command: it shows the manual of any other command.

---

## Part A: The shell

### 5.1 What is the shell?

- The Unix **CLI** (Command-Line Interface) is called the **shell**.
- The most common shell on Linux is **Bash** (*Bourne Again SHell*). macOS uses **zsh** by default.
- The shell reads what you type, finds the program, asks the kernel to run it, and shows the result.
- Using a shell requires being **authenticated**, so a **session** has started (see [chapter 3](03-users-sessions-permissions.md)).

```bash
$ echo $SHELL          # your default shell
/bin/bash
$ cat /etc/shells      # shells installed on this system
```

### 5.2 Running several commands

| Syntax | Runs the second command… | Example |
|--------|--------------------------|---------|
| `cmd1 ; cmd2` | **always**, whatever happens to `cmd1` | `whoami; who` |
| `cmd1 && cmd2` | **only if `cmd1` succeeded** | `mkdir build && cd build` |
| `cmd1 \|\| cmd2` | **only if `cmd1` failed** | `cd /data \|\| echo "no /data!"` |

How does the shell know whether a command "succeeded"? Every program returns an **exit code**: `0` = success, anything else = error. The last one is stored in `$?`:

```bash
$ ls /etc > /dev/null; echo $?
0
$ ls /nope; echo $?
ls: cannot access '/nope': No such file or directory
2
```

Real-life combination:

```bash
$ sudo apt update && sudo apt upgrade -y || echo "Update failed"
```

---

## Part B: Input, output and redirections

### 5.3 The three standard streams

When a program runs, the kernel gives it 3 channels, called **file descriptors**:

| Number | Name | Default | Used for |
|--------|------|---------|----------|
| **0** | **stdin** (standard input) | Keyboard | Data coming **in** |
| **1** | **stdout** (standard output) | Screen | Normal results |
| **2** | **stderr** (standard error) | Screen | Error messages |

```mermaid
flowchart LR
    K[⌨️ keyboard] -- 0 stdin --> P[program]
    P -- 1 stdout --> S[🖥️ screen]
    P -- 2 stderr --> S
```

stdout and stderr both go to the screen by default, so they *look* the same. But they are **separate**, and you can send them to different places.

### 5.4 Redirections

| Syntax | Meaning |
|--------|---------|
| `cmd > file` | stdout → file (**overwrite**). Same as `1>` |
| `cmd >> file` | stdout → file (**append** at the end) |
| `cmd 2> file` | stderr → file |
| `cmd 2>&1` | stderr → **wherever stdout currently goes** |
| `cmd > file 2>&1` | stdout **and** stderr → file |
| `cmd &> file` | Same as above (Bash shortcut) |
| `cmd < file` | file → stdin |
| `cmd > /dev/null` | Throw stdout away (`/dev/null` is a black hole) |

Examples:

```bash
$ who > users.txt                  # save the list of logged-in users
$ date >> log.txt                  # add a line at the end of log.txt
$ ls /etc /nope 2> errors.txt      # results on screen, errors in the file
$ ls /etc /nope > all.txt 2>&1     # everything in the file
$ find / -name "*.conf" 2>/dev/null   # hide "Permission denied" noise
$ wc -l < /etc/passwd              # count lines, reading from stdin
```

> ⚠️ **Order matters.** `cmd > file 2>&1` sends both to the file. `cmd 2>&1 > file` sends stderr to the **screen**, because when `2>&1` runs, stdout still points to the screen. Read redirections left to right.

### 5.5 Pipes `|`

A **pipe** makes the kernel send the **stdout of one program directly into the stdin of the next**, with no temporary file:

```mermaid
flowchart LR
    A[cmd1] -- stdout → stdin --> B[cmd2] -- stdout → stdin --> C[cmd3] --> S[🖥️]
```

```bash
$ ps aux | grep firefox            # list all processes, keep the firefox lines
$ cat /etc/passwd | wc -l          # how many user accounts?
$ ls -l /etc | less                # scroll through a long listing
$ history | tail -5                # your last 5 commands
$ cut -d: -f7 /etc/passwd | sort | uniq -c | sort -rn
     22 /usr/sbin/nologin
      3 /bin/bash
      1 /bin/sync
# → which shells are used, and how many accounts use each
```

> Only programs that **read stdin** are useful on the right of a pipe. `pwd | ls` does nothing useful, because `ls` ignores stdin. `grep`, `sort`, `wc`, `less`, `head`, `tail`, `cut` and `uniq` all read stdin.

---

## Part C: System utilities

### 5.6 Where commands live

Commands are just **programs** stored on disk:

- `/bin` (and `/usr/bin`): programs for **all users**
- `/sbin` (and `/usr/sbin`): **system** programs for the **administrator**

```bash
$ which ls          # where is the program?
/usr/bin/ls
$ type cd           # some commands are built into the shell itself
cd is a shell builtin
```

### 5.7 `man`: the most important command

`man <command>` displays the **manual** of a command:

```bash
$ man ls
$ man cp
$ man 5 passwd      # section 5 = file formats (the /etc/passwd file, not the command)
$ man -k partition  # search manuals by keyword
```

**How to read a man page** (example: `man cp`):

```
NAME
       cp - copy files and directories                       ← what it does

SYNOPSIS
       cp [OPTION]... [-T] SOURCE DEST                        ← how to call it
       cp [OPTION]... SOURCE... DIRECTORY
          │          │      │
          │          │      └ "..." = can be repeated
          │          └ CAPITALS = replace with your value
          └ [brackets] = optional

DESCRIPTION
       -i, --interactive
              prompt before overwrite                         ← each option explained
       -r, -R, --recursive
              copy directories recursively
```

**Navigating `man`** (it uses `less`):

| Key | Action |
|-----|--------|
| `↑` `↓` / `Space` / `b` | Scroll / next page / previous page |
| `/word` then `n` | Search "word", next match |
| `q` | Quit |

Quicker alternatives: `ls --help`, or `tldr ls` (community examples; install the `tldr` package).

### 5.8 Everyday utilities

We'll use this sample file, `fruits.csv`:

```
name,color,price
banana,yellow,1.20
apple,red,0.80
kiwi,green,0.50
cherry,red,3.00
```

| Command | Purpose | Example |
|---------|---------|---------|
| `cat` | Print a file | `cat fruits.csv` |
| `head` | First lines (10 by default) | `head -n 2 fruits.csv` |
| `tail` | Last lines | `tail -n 2 fruits.csv` · `tail -f /var/log/syslog` (follow live) |
| `less` / `more` | Read page by page | `less /var/log/syslog` |
| `echo` | Print text | `echo "Hello $USER"` |
| `cut` | Extract columns | `cut -d, -f1 fruits.csv` |
| `sort` | Sort lines | `sort fruits.csv` · `sort -t, -k3 -n fruits.csv` |
| `uniq` | Remove adjacent duplicates | `sort file \| uniq -c` |
| `wc` | Count lines/words/bytes | `wc -l fruits.csv` |
| `grep` | Keep lines that match | `grep red fruits.csv` · `grep -i -r "error" /var/log` |
| `tee` | Write to a file **and** to the screen | `ls \| tee list.txt` |

```bash
$ grep red fruits.csv
apple,red,0.80
cherry,red,3.00

$ tail -n +2 fruits.csv | sort -t, -k3 -n | cut -d, -f1,3
kiwi,0.50
apple,0.80
banana,1.20
cherry,3.00
# skip the header → sort by price (column 3, numeric) → keep name and price

$ grep -c red fruits.csv     # count matching lines
2
```

### 5.9 Shell productivity tips

| Shortcut | Action |
|----------|--------|
| `Tab` | Auto-complete commands and paths (press twice to see options) |
| `↑` / `↓` | Previous / next command |
| `Ctrl+R` | Search your command history |
| `Ctrl+C` | Stop the running command |
| `Ctrl+L` or `clear` | Clear the screen |
| `Ctrl+A` / `Ctrl+E` | Jump to start / end of the line |
| `!!` | Repeat the last command (`sudo !!` = last command with sudo) |

---

## Common mistakes

- ❌ `> file` when you meant `>> file`: the file is **overwritten** without a warning.
- ❌ `sort file > file`: the shell empties `file` **before** `sort` reads it, so you get an empty file. Write to a new file, then `mv`.
- ❌ `cmd 2>&1 > file` instead of `cmd > file 2>&1` (order matters).
- ❌ Piping into a command that doesn't read stdin (`pwd | ls`).
- ❌ Guessing options instead of checking `man`.

---

## Try it yourself

1. Run `mkdir test && cd test`, then run it again. What happens the second time and why?
2. Save the list of files in `/etc` into `etc.txt`, and any errors into `err.txt`.
3. How many lines in `/etc/passwd` contain `bash`?
4. Show the 3 biggest files in `/var/log` (hint: `ls -S`, `head`).
5. In `man ls`, find the option that sorts by modification time.

<details>
<summary>Answers</summary>

1. The second `mkdir` fails ("File exists"), so `cd test` is **not** run because of `&&`.
2. `ls /etc > etc.txt 2> err.txt`
3. `grep -c bash /etc/passwd`
4. `ls -lS /var/log | head -n 4` (the first line is the "total")
5. `man ls`, type `/modification`, press `n` → `-t`

</details>

---

[← Previous: The filesystem](04-filesystem.md) · [Home](README.md) · [Next: Memory & processes →](06-memory-and-processes.md)
