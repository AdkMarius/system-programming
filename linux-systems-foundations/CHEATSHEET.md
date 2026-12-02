# 📋 Linux command cheatsheet

[← Home](README.md) · [Glossary](GLOSSARY.md)

Every command from this guide on one page. `<x>` = replace with your value. 📖 = the chapter that explains it.

---

## Help

| Command | What it does |
|---------|--------------|
| `man ls` | Manual of `ls` (`/word` search, `n` next, `q` quit) |
| `man -k <word>` | Search all manuals |
| `ls --help` | Short help |
| `which <cmd>` / `type <cmd>` | Where a command is / what kind it is |

📖 [Chapter 5](05-shell-and-utilities.md)

## System & boot

| Command | What it does |
|---------|--------------|
| `uname -r` | Kernel version |
| `ls /sys/firmware/efi` | Exists → booted with UEFI |
| `systemd-analyze` | Boot time |
| `ps -p 1 -o comm=` | Name of PID 1 (`systemd`) |
| `sudo dmesg \| tail` | Last kernel messages |

📖 [Chapter 1](01-what-is-an-os-and-boot.md)

## Kernel modules & drivers

| Command | What it does |
|---------|--------------|
| `lsmod` | List loaded modules |
| `modinfo <module>` | Info on a module |
| `sudo modprobe <module>` | Load a module |
| `sudo modprobe -r <module>` | Unload a module |
| `lspci -k` | Devices and their drivers |
| `strace -c <cmd>` | Count the system calls of a command |

📖 [Chapter 2](02-kernel-and-drivers.md)

## Users & sessions

| Command | What it does |
|---------|--------------|
| `whoami` | My username |
| `id` | My UID, GID, groups |
| `who` / `users` | Who is logged in |
| `groups <user>` | Groups of a user |
| `sudo adduser <user>` | Create a user |
| `sudo deluser <user>` | Delete a user |
| `sudo addgroup <group>` | Create a group |
| `sudo delgroup <group>` | Delete a group |
| `sudo usermod -aG <group> <user>` | Add a user to a group (**`-a` is essential**) |
| `passwd` | Change my password |
| `su - <user>` | Shell as another user (their password) |
| `sudo <cmd>` | Run as root (my password) |
| `sudo -u <user> <cmd>` | Run as another user |
| `sudo -i` | Root shell |
| `exit` | Leave the shell / session |

📖 [Chapter 3](03-users-sessions-permissions.md)

## Permissions

| Command | What it does |
|---------|--------------|
| `ls -l` | Show permissions, owner, group |
| `chmod u+x f` | Owner can execute |
| `chmod go-w f` | Group and others can't write |
| `chmod 644 f` | `rw-r--r--` (normal file) |
| `chmod 755 f` | `rwxr-xr-x` (program / directory) |
| `chmod 600 f` | `rw-------` (private) |
| `chmod -R 755 dir` | Recursive |
| `sudo chown user:group f` | Change owner and group |
| `umask` | Default permission mask |

**r = 4 · w = 2 · x = 1** → `rwx`=7, `rw-`=6, `r-x`=5, `r--`=4

📖 [Chapter 3](03-users-sessions-permissions.md)

## Files & directories

| Command | What it does |
|---------|--------------|
| `pwd` | Current directory |
| `cd <dir>` · `cd ..` · `cd ~` · `cd -` | Move: into dir / up / home / back |
| `ls -la` | List everything, with details |
| `ls -i` | Show inode numbers |
| `mkdir -p a/b/c` | Create directories (and parents) |
| `rmdir <dir>` | Remove an **empty** directory |
| `touch <f>` | Create an empty file |
| `cp <src> <dst>` · `cp -r` | Copy file · directory |
| `mv <src> <dst>` | Move / rename |
| `rm <f>` · `rm -r <dir>` | Delete file · directory (**no trash!**) |
| `ln <target> <name>` | Hard link |
| `ln -s <target> <name>` | Symbolic link |
| `stat <f>` | Inode details |
| `find <dir> -name "*.txt"` | Find files |
| `du -sh <dir>` | Size of a directory |

📖 [Chapter 4](04-filesystem.md)

## Disks, partitions & mounting

| Command | What it does |
|---------|--------------|
| `lsblk` | Disks and partitions tree |
| `sudo fdisk -l` | Partition tables |
| `sudo blkid` | Partition formats and UUIDs |
| `df -h` · `df -T` · `df -i` | Free space · formats · inodes |
| `sudo mount /dev/sdb1 /mnt/usb` | Mount |
| `sudo umount /mnt/usb` | Unmount |
| `findmnt` | Mount points tree |
| `cat /etc/fstab` | Auto-mount config (test with `sudo mount -a`) |

📖 [Chapter 4](04-filesystem.md)

## Shell: chaining, redirections, pipes

| Syntax | Meaning |
|--------|---------|
| `a ; b` | Run b always |
| `a && b` | Run b if a **succeeded** |
| `a \|\| b` | Run b if a **failed** |
| `echo $?` | Exit code of the last command (0 = OK) |
| `cmd > f` | stdout → file (overwrite) |
| `cmd >> f` | stdout → file (append) |
| `cmd 2> f` | stderr → file |
| `cmd > f 2>&1` · `cmd &> f` | stdout + stderr → file |
| `cmd 2>/dev/null` | Hide errors |
| `cmd < f` | File → stdin |
| `a \| b` | stdout of a → stdin of b |
| `cmd \| tee f` | To the screen **and** a file |

📖 [Chapter 5](05-shell-and-utilities.md)

## Text utilities

| Command | What it does |
|---------|--------------|
| `cat f` | Print a file |
| `less f` / `more f` | Read page by page |
| `head -n 5 f` · `tail -n 5 f` | First / last 5 lines |
| `tail -f f` | Follow a file live (logs) |
| `echo "text"` | Print text |
| `grep <word> f` | Lines containing word (`-i` ignore case, `-r` recursive, `-c` count, `-v` invert) |
| `cut -d, -f1 f` | Column 1 of a CSV |
| `sort f` · `sort -n` · `sort -r` | Sort · numeric · reverse |
| `uniq -c` | Count adjacent duplicates (after `sort`) |
| `wc -l f` | Count lines |
| `tr ':' '\n'` | Replace characters |

📖 [Chapter 5](05-shell-and-utilities.md)

## Memory

| Command | What it does |
|---------|--------------|
| `free -h` | RAM and swap usage (look at **available**) |
| `vmstat 1` | Virtual memory stats every second |
| `swapon --show` | Swap areas |
| `sudo dmidecode --type memory` | Physical RAM sticks |
| `ulimit -s` | Max stack size (KB) |

📖 [Chapter 6](06-memory-and-processes.md)

## Processes, threads & signals

| Command | What it does |
|---------|--------------|
| `ps aux` | All processes |
| `ps -Tp <PID>` | Threads of a process |
| `top` / `htop` | Live view |
| `pgrep <name>` | PID(s) by name |
| `pstree -p` | Process tree |
| `kill <PID>` | SIGTERM (polite stop) |
| `kill -9 <PID>` | SIGKILL (force) |
| `kill -l` | List signals |
| `pkill <name>` | Signal processes by name |
| `nice -n 10 <cmd>` | Start with lower priority |
| `renice -n 5 -p <PID>` | Change priority (-20 high … 19 low) |
| `ipcs` | Message queues, shared memory, semaphores |
| `cat /proc/sys/kernel/threads-max` | Max threads |

📖 [Chapter 6](06-memory-and-processes.md)

## Jobs

| Command / key | What it does |
|---------------|--------------|
| `cmd &` | Start in the background |
| `jobs` | List jobs |
| `Ctrl+Z` | Pause the foreground job |
| `bg` / `bg %1` | Resume in the background |
| `fg %1` | Bring to the foreground |
| `Ctrl+C` | Stop the foreground job |
| `nohup cmd &` | Survive closing the terminal |

📖 [Chapter 6](06-memory-and-processes.md)

## Environment variables

| Command | What it does |
|---------|--------------|
| `printenv` / `env` | All variables |
| `echo $HOME` | One variable |
| `export NAME="value"` | Set (for this shell + children) |
| `unset NAME` | Remove |
| `env NAME=value <cmd>` | Set for one command only |
| `source ~/.bashrc` | Reload config |
| `export PATH="$HOME/bin:$PATH"` | Add a directory to PATH |
| `cat /proc/<PID>/environ \| tr '\0' '\n'` | Environment of a process |

**Files:** `/etc/environment` · `/etc/profile` · `/etc/profile.d/` · `~/.profile` · `~/.bash_profile` · `~/.bashrc`

📖 [Chapter 7](07-environment-variables.md)

## Scripts & compilation

| Command | What it does |
|---------|--------------|
| `bash script.sh` | Run with the interpreter |
| `chmod +x script.sh && ./script.sh` | Run directly (needs a shebang `#!/bin/bash`) |
| `bash -x script.sh` | Debug: print each command |
| `gcc -Wall -o app app.c` | Compile C |
| `gcc -c file.c` | Compile to an object file only |
| `make` · `make clean` | Build / clean with a Makefile |

```bash
#!/bin/bash
set -euo pipefail
name="${1:-World}"                  # argument or default
if [ -f "$name" ]; then echo "file"; fi
for i in {1..3}; do echo "$i"; done
greet() { echo "Hello $1"; }
greet "$name"
```

📖 [Chapter 8](08-shell-scripting-and-compilation.md)

## Packages (APT, Debian/Ubuntu)

| Command | What it does |
|---------|--------------|
| `sudo apt update` | Refresh the package list (**do it first**) |
| `sudo apt upgrade` | Upgrade everything |
| `sudo apt install <pkg>` | Install |
| `sudo apt install ./file.deb` | Install a local .deb with dependencies |
| `sudo apt remove <pkg>` | Remove (keep config) |
| `sudo apt purge <pkg>` | Remove + config |
| `sudo apt autoremove` | Remove unused dependencies |
| `apt search <word>` | Search |
| `apt show <pkg>` | Details |
| `apt list --installed` | Installed packages |
| `dpkg -L <pkg>` | Files installed by a package |

**Repos:** `/etc/apt/sources.list` · `/etc/apt/sources.list.d/`

📖 [Chapter 9](09-package-management.md)

## Keyboard shortcuts

| Key | Action |
|-----|--------|
| `Tab` (×2) | Auto-complete |
| `↑` `↓` | History |
| `Ctrl+R` | Search history |
| `Ctrl+C` | Stop |
| `Ctrl+Z` | Pause |
| `Ctrl+D` | End of input / log out |
| `Ctrl+L` | Clear the screen |
| `Ctrl+A` / `Ctrl+E` | Start / end of line |
| `!!` | Last command (`sudo !!`) |

---

[← Home](README.md) · [Glossary](GLOSSARY.md)
