# 2. Linux commands essentials

[← Previous: OS & hardware recap](01-os-and-hardware-recap.md) · [Home](README.md) · [Next: The vi / Vim editor →](03-vi-vim-editor.md)

## TL;DR

- The shell is an **infinite loop**: show the prompt → read → split into words → expand special characters → run.
- Command syntax: `command [-options] [arguments]`. **Case matters**, and options can be combined (`ls -l -i` = `ls -li`).
- **Wildcards**: `*` (any characters), `?` (exactly one), `[abc]` / `[a-z]` (one of these).
- `man` has **sections**: `man 1 printf` is the shell command, `man 3 printf` is the C function.
- Know your machine: `uname`, `lscpu`, `free`, `lsblk`, `lshw`. Read the logs with `journalctl`.

> Basics (`ls`, `cd`, `cp`, `mv`, `rm`, permissions, redirections) are covered in detail in [Linux & OS Foundations](../linux-systems-foundations/README.md). This chapter adds what the system programming course expects on top.

---

## 2.1 The shell is a loop

```
loop forever:
    display the prompt ($)          ← waiting for the keyboard
    read a command                  ← until you press Enter
    parse it                        ← split into words
    substitute special characters   ← $VAR, *, ?, ~ …
    execute the command
end loop
```

Leave the loop (and close the session) with **`exit`**, **`Ctrl+D`** or **`logout`**.

> 💡 You'll write this exact loop in C in a later lab: a mini-shell with `fork()` and `exec()`.

---

## 2.2 Environment variables you'll meet

| Variable | Content |
|----------|---------|
| `$PWD` | Current directory |
| `$OLDPWD` | Previous directory (used by `cd -`) |
| `$HOME` | Your home directory |
| `$PATH` | Where the shell looks for commands |
| `$PS1` | The **look of your prompt** (`\u@\h:\w\$` = user@host:dir$) |
| `$LOGNAME` | Your login name |
| `$SHELL` | Your default shell |
| `$LANG` | Language (affects `date`, error messages…) |

```bash
$ printenv          # environment variables only
$ set | less        # ALL shell variables and functions (bigger list)
$ echo $PS1
\u@\h:\w\$
```

More in [Foundations, chapter 7](../linux-systems-foundations/07-environment-variables.md).

---

## 2.3 Wildcards (globbing)

The **shell** replaces wildcards with matching file names **before** running the command.

| Wildcard | Matches | Example | Matches in `/etc` |
|----------|---------|---------|-------------------|
| `*` | Any sequence of characters (even none) | `ls /etc/i*` | `init.d`, `issue`, `inputrc`… |
| `?` | Exactly **one** character | `ls -d /etc/?i*` | names whose **2nd** letter is `i`: `fish`, `vim`… |
| `[abc]` | One character from the list | `ls -d /etc/[ab]*` | names starting with `a` or `b` |
| `[x-z]` | One character in the range | `ls -d /etc/?[x-z]*` | 2nd letter is `x`, `y` or `z` |
| `[^a-z]` or `[!a-z]` | One character **not** in the range | `ls -d /etc/[^a-z]*` | names not starting with a lowercase letter |

```bash
$ echo /etc/h*          # see what the shell expands to, without running ls
/etc/hdparm.conf /etc/host.conf /etc/hostname /etc/hosts
$ ls *.c                # every C file here
$ rm photo_??.jpg       # photo_01.jpg … photo_99.jpg, but not photo_100.jpg
```

> ⚠️ Wildcards are expanded by the **shell**, not by the command. Test with `echo` before using them with `rm`.

---

## 2.4 Command syntax

```
command  [-options]  [arguments]
   │         │            └ what to act on (files, dirs, text…); 0, 1 or many
   │         └ change the behaviour; start with - (short) or -- (long)
   └ lowercase
```

- Linux is **case-sensitive**: `ls` ≠ `LS`, `file.txt` ≠ `File.txt`.
- `[brackets]` in documentation = **optional**.
- Spaces separate the name, the options and the arguments.
- Short options can be **combined**: `ls -l -i -a` = `ls -lia`.
- Some commands take no arguments (`pwd`); others take as many as you like (`rm a b c d`).

---

## 2.5 Getting help: `man`, `whatis`, `apropos`

**Reflex: when you're unsure of a syntax, open `man`.**

The manual is split into **sections**:

| Section | Contains | Example |
|---------|----------|---------|
| **1** | General (user) commands | `man 1 ls` |
| **2** | **System calls** (kernel functions) | `man 2 open`, `man 2 fork` |
| **3** | **C standard library** functions | `man 3 printf`, `man 3 malloc` |
| 4 | Special files (devices in `/dev`) | `man 4 null` |
| 5 | File formats | `man 5 passwd` |
| 6 | Games & screensavers | |
| 7 | Miscellaneous (overviews, conventions) | `man 7 signal` |
| 8 | System administration commands & daemons | `man 8 mount` |

**`printf` exists twice:** as a shell command **and** as a C function in `stdio.h`.

```bash
$ whatis printf              # which sections mention it?
printf (1)           - format and print data
printf (3)           - formatted output conversion
$ man printf                 # opens section 1 (the first found)
$ man 3 printf               # the C function ← the one you need in this course
$ apropos "directory"        # search descriptions for a keyword (= man -k)
```

> 💡 For system programming you'll live in **sections 2 and 3**. If `man 3 printf` says "No manual entry", install `sudo apt install manpages-dev`.

---

## 2.6 History

| Action | How |
|--------|-----|
| Previous / next command | `↑` / `↓` |
| List history | `history` (or `fc -l`) |
| Search history | `Ctrl+R` then type |
| Re-run command number 42 | `!42` |
| Re-run the last command | `!!` |

---

## 2.7 Your working environment

```bash
$ tty                    # which terminal am I on?
/dev/pts/0               # pts = pseudo-terminal (a terminal window in a GUI)
$ date                   # date and time (format depends on $LANG)
Mon Dec  1 08:43:51 CET 2026
$ date +%Y-%m-%d         # custom format
2026-12-01
$ clear                  # clear the screen (or Ctrl+L)
```

> Real text consoles (`tty1`…`tty6`) are still there: **`Ctrl+Alt+F3`** (F2–F6) switches to one; **`Ctrl+Alt+F1`** or **F2** (depending on the distro) returns to the GUI.

---

## 2.8 Identification

```bash
$ whoami                 # who am I?
alice
$ id                     # UID, GID, groups
uid=1000(alice) gid=1000(alice) groups=1000(alice),27(sudo)
$ who                    # who else is connected?
sysadmin pts/0   Feb 04 15:06 (160.192.12.135)    ← remote (ssh), from that IP
alice    :0      Feb 04 12:05                      ← graphical session
root     tty2    Feb 04 13:06                      ← 2nd text console
$ hostname               # machine name
mylaptop
$ sudo hostname newname  # change it temporarily (until reboot)
$ uname -n               # machine name too
$ uname -a               # everything: kernel, name, version, architecture
Linux mylaptop 6.8.0-45-generic #45-Ubuntu SMP PREEMPT_DYNAMIC ... x86_64 x86_64 x86_64 GNU/Linux
```

> To rename permanently on a systemd distro: `sudo hostnamectl set-hostname newname`.

---

## 2.9 Know your system (Lab 1, "system knowledge")

| Question | Command | What to read |
|----------|---------|--------------|
| **Distribution** name & version | `cat /etc/os-release` or `lsb_release -a` | `PRETTY_NAME` |
| **Kernel** version | `uname -srv` (or `uname -r`) | e.g. `Linux 6.8.0-45-generic #45-Ubuntu SMP …` |
| **CPU** model, cores, threads | `lscpu` | `Model name`, `Socket(s)`, `Core(s) per socket`, `Thread(s) per core` |
| Number of logical CPUs | `nproc` | |
| **RAM** size | `free -h` · `sudo lshw -short -C memory` | `total` / `System Memory` |
| RAM sticks (slots, speed) | `sudo dmidecode --type memory` | |
| **Motherboard** | `sudo lshw -C bus` · `sudo dmidecode -t baseboard` | `vendor`, `product` |
| **Disk** layout | `lsblk` · `sudo fdisk -l` | sizes, partitions, mount points |
| Disk usage | `df -h` | |
| Everything, summarised | `sudo lshw -short` · `inxi -F` (install `inxi`) | |

```bash
$ lscpu | grep -E "Architecture|Model name|Socket|Core|Thread"
Architecture:          x86_64
Model name:            Intel(R) Core(TM) i7-6820HQ CPU @ 2.70GHz
Thread(s) per core:    2
Core(s) per socket:    4
Socket(s):             1
```

**Reading it:** 1 socket × 4 **physical cores** × 2 threads per core (Hyper-Threading) = **8 logical CPUs** (`nproc` → `8`).

```bash
$ lsblk /dev/sda
NAME   MAJ:MIN RM   SIZE RO TYPE MOUNTPOINTS
sda      8:0    0 232.9G  0 disk
├─sda1   8:1    0     1G  0 part /boot/efi       ← UEFI system partition (FAT32)
└─sda2   8:2    0 231.8G  0 part /               ← root filesystem (ext4)
```

---

## 2.10 System logs with `journalctl`

On systemd distributions, all logs (kernel, services, boot) go to the **journal**:

| Goal | Command |
|------|---------|
| Events of the **current boot** | `journalctl -b` |
| Events of the **previous boot** | `journalctl -b -1` |
| List the recorded boots | `journalctl --list-boots` |
| **Kernel** messages | `journalctl -k` (same as `dmesg`, with dates) |
| **Follow** new events live | `journalctl -f` (Ctrl+C to stop) |
| Only errors and worse | `journalctl -p err -b` |
| One service | `journalctl -u ssh` |
| Since a time | `journalctl --since "1 hour ago"` |
| Newest first | `journalctl -r` |

```bash
$ journalctl -k -b | grep -i usb       # what did the kernel say about USB this boot?
$ journalctl -f                        # plug in a USB stick and watch
```

> Reading other users' and system logs may need `sudo`, or membership of the `adm` / `systemd-journal` group.
> Older systems log to text files in `/var/log/` (`syslog`, `messages`, `kern.log`): use `tail -f /var/log/syslog`.

---

## 2.11 Finding things

### `find`: search the tree

```bash
find [where] [criteria] [action]
```

| Criterion | Example |
|-----------|---------|
| `-name` (case-sensitive) / `-iname` | `find /etc -name "ifcfg*"` |
| `-type f` (file) / `d` (directory) / `l` (link) | `find ~ -type d -name ".git"` |
| `-size` | `find / -size +100M 2>/dev/null` |
| `-user` / `-group` | `find /tmp -user alice` |
| `-perm` | `find ~ -perm 777` |
| `-mtime -1` (modified < 1 day ago) | `find ~/projects -mtime -1` |
| `-exec cmd {} \;` (run cmd on each result) | `find . -name "*.o" -exec rm {} \;` |

> ⚠️ **Quote the pattern**: `find /etc -name "ifcfg*"`. Without quotes, the shell may expand `ifcfg*` in the current directory **before** `find` sees it.

### `whereis` / `which`: locate a program

```bash
$ whereis find           # binary, source and man page locations
find: /usr/bin/find /usr/share/man/man1/find.1.gz
$ which gcc              # the one that runs, according to $PATH
/usr/bin/gcc
```

### `grep`: lines matching a pattern

```bash
$ grep root /etc/passwd              # lines containing "root"
$ grep -R "ifconfig" /etc/           # search recursively in a directory
$ grep -n "main" *.c                 # with line numbers
$ grep -i "error" log.txt            # ignore case
$ grep -v "^#" config.conf           # lines NOT starting with # (hide comments)
```

---

## 2.12 Looking at files

### `ls` options worth knowing

| Option | Shows |
|--------|-------|
| `-l` | Long format: type, permissions, links, owner, group, size, date |
| `-i` | **Inode** number |
| `-s` | Size in **blocks** |
| `-a` | **All**, including hidden files (`.name`) |
| `-d` | The **directory itself**, not its content |
| `-h` | Human sizes (with `-l`) |
| `-t` / `-r` | Sort by time / reverse |

```bash
$ ls -ld /home/alice          # info about the directory, not what's inside
drwxr-x--- 25 alice alice 4096 Dec  1 08:00 /home/alice
```

### `file`: what is this file really?

`ls -l` only shows the type the **filesystem** knows (file, directory, link…). **`file`** reads the content's **magic number** (signature bytes at the start) to identify the **data format**, whatever the name or extension:

```bash
$ file notes.txt photo welcome welcome.o setup.exe /etc
notes.txt: ASCII text
photo:     JPEG image data, JFIF standard 1.01        ← no extension, still detected
welcome:   ELF 64-bit LSB pie executable, x86-64, dynamically linked, ...
welcome.o: ELF 64-bit LSB relocatable, x86-64
setup.exe: PE32 executable for MS Windows (GUI), Intel i386
/etc:      directory
$ xxd photo | head -1          # the magic number itself
00000000: ffd8 ffe0 0010 4a46 4946 ...    ← FF D8 FF = JPEG
```

### Reading content

| Command | Use |
|---------|-----|
| `cat file` | Small files |
| `more file` | Page by page (`Enter` = line, `Space` = page) |
| `less file` | Better `more`: scroll both ways, search with `/` |
| `head -n 15 file` | First 15 lines (old syntax: `head -15`) |
| `tail -n 15 file` | Last 15 lines |
| `tail -f file` | Follow the end live (old `tailf` is deprecated) |

### `sort`

```bash
$ sort names.txt                     # sorted on screen only
$ sort names.txt -o names.txt        # sort IN PLACE (safe with -o)
$ sort -t: -k3 -n /etc/passwd        # by 3rd field (UID), numerically, ':' separator
```

> ⚠️ `sort f > f` empties `f` before reading it. `sort f -o f` is safe.

---

## 2.13 Creating and handling files

There's no dedicated "create file" command. We borrow other commands:

```bash
$ touch empty.txt                    # empty file (or update the date of an existing one)
$ echo "first line" > note.txt       # create/OVERWRITE with one line
$ echo "second line" >> note.txt     # append

$ cat > poem.txt                     # type lines, end with Ctrl+D
roses are red
^D

$ cat > config.txt <<EOF             # "here-document": ends at the line EOF
name=demo
port=8080
EOF
```

**Concatenate:**

```bash
$ cat part1 part2                    # print both, one after the other
$ cat part1 part2 > whole            # join them into a new file
```

**Copy, move, delete:**

```bash
$ cp file1 file2                     # duplicate (⚠️ overwrites file2 if it exists)
$ cp f1 f2 f3 dir/                   # several files into a directory
$ cp dir1/* dir2/                    # content of dir1 (not hidden files: add dir1/.*)
$ cp -R dir1 dir2                    # whole tree, recursively
$ mv old new                         # rename
$ mv f1 f2 /tmp                      # move several into a directory (last argument)
$ rm -i file                         # ask before deleting
$ rm -f file                         # never ask, ignore missing files
$ rm -r dir                          # delete a directory and everything inside
```

**Directories:**

```bash
$ mkdir mydir                        # in the current directory
$ mkdir ../rep1 ../../rep2           # relative paths work too
$ mkdir -p a/b/c                     # create missing parents
$ rmdir mydir                        # only if EMPTY
rmdir: failed to remove 'mydir': Directory not empty
$ rm -r mydir                        # non-empty directory
```

> ⚠️ **Deleting is final.** There's no recycle bin in the terminal and usually no confirmation. Avoid naming files or directories after commands (`test`, `ls`…).

---

## 2.14 Aliases

An **alias** is a shortcut for a longer command.

```bash
$ alias                              # list current aliases
$ alias c='clear'                    # temporary (this shell only)
$ alias ll='ls -lah'
$ unalias c
```

| Scope | Where to put `alias c='clear'` |
|-------|-------------------------------|
| This terminal only | Type it |
| **You**, permanently | `~/.bashrc`, then `source ~/.bashrc` |
| **All users** | `/etc/profile.d/alias.sh` (create it if needed) |

> ⚠️ **No spaces around `=`**: `alias c="clear"`, not `alias c = "clear"`.

---

## Common mistakes

- ❌ `man printf` and reading the **shell** command when you wanted the **C** function. Use `man 3 printf`.
- ❌ `find / -name *.c` without quotes.
- ❌ `journactl` / `Journalctl`: the command is **`journalctl`** (all lowercase, with an "l").
- ❌ `rmdir` on a non-empty directory. Use `rm -r` (carefully).
- ❌ Trusting a file's extension. Use `file`.

---

## Try it yourself

1. List the files in `/etc` whose name has exactly 5 characters.
2. Which `man` section documents `fork`? Open it.
3. Find every `.conf` file under `/etc` bigger than 10 KB.
4. Show only the kernel's error messages from the current boot.
5. Create `story.txt` from two files `part1` and `part2` in one command, then check its type with `file`.

<details>
<summary>Answers</summary>

1. `ls -d /etc/?????`
2. Section 2 (system call): `man 2 fork`
3. `find /etc -name "*.conf" -size +10k 2>/dev/null`
4. `journalctl -k -b -p err`
5. `cat part1 part2 > story.txt && file story.txt` → `ASCII text` (or `UTF-8 Unicode text`)

</details>

---

[← Previous: OS & hardware recap](01-os-and-hardware-recap.md) · [Home](README.md) · [Next: The vi / Vim editor →](03-vi-vim-editor.md)
