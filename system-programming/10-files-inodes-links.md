# 10. Files, inodes and links

[← Previous: Lab 2 walkthrough](09-lab02-walkthrough.md) · [Home](README.md) · [Next: File system calls in C →](11-file-system-calls.md)

## TL;DR

- A file = an **inode** (metadata: type, rights, owner, size, times, block addresses) + **data blocks**. Its **name is not in the inode**: it lives in a **directory entry** (name → inode number).
- A **hard link** is one more name for the same inode (`ln`). The inode counts its names (**link count**). It's freed when that count is **0** and **no process has it open**.
- A **symbolic link** is a separate small file containing a **path** (`ln -s`). It can point anywhere, even to nothing.
- `stat file` shows the inode. There are **3 classic times**: `atime` (read), `mtime` (content changed), **`ctime` (inode changed, not "created")**. Linux can also show the **birth** time.
- New files get `0666 & ~umask`, new directories `0777 & ~umask`. The umask is a **bit mask**, not a subtraction.
- Special bits: **setuid** (`s` in the owner's x: run as the file's owner), **setgid**, **sticky** (`t` on `/tmp`: only the owner can delete their files).

The basics (blocks, inodes, `ln`, mounting, the directory tree, `chmod`) are in [Foundations ch. 4](../linux-systems-foundations/04-filesystem.md) and [ch. 3](../linux-systems-foundations/03-users-sessions-permissions.md). This chapter follows the course handout "Linux – Les systèmes de fichiers" and goes deeper. The C side is in [chapter 11](11-file-system-calls.md). Outputs come from Ubuntu on **ext4**.

---

## 10.1 From disk to filesystem

```
 physical disk /dev/sda
 ├── partition /dev/sda1  ──► mkfs -t vfat  ──► EFI filesystem
 ├── partition /dev/sda2  ──► mkfs -t ext4  ──► the root filesystem "/"
 └── partition /dev/sda3  ──► mkswap        ──► swap (no filesystem)
```

| Step | Command | Result |
|------|---------|--------|
| **Partition** the disk | `fdisk /dev/sda`, `parted`, `gparted` | Logical devices `sda1`, `sda2`… with no structure yet |
| **Create a filesystem** (often wrongly called "formatting") | `mkfs -t ext4 /dev/sda2` | Partition + FS = a **logical volume** usable by the OS |
| **Mount** it in the tree | `mount /dev/sda2 /mnt` | Its files appear under `/mnt` |
| Prepare **swap** | `mkswap`, `swapon`, `swapon -s` | Disk space used to extend RAM; no files on it |

### Inside a filesystem (classic UNIX layout)

```
┌────────────┬─────────────┬──────────────────────┬──────────────────────────────┐
│ boot block │ superblock  │ inode table          │ data blocks                  │
│ (block 0)  │ (block 1)   │ inode 1, 2, 3 ... n  │ file contents, directories   │
└────────────┴─────────────┴──────────────────────┴──────────────────────────────┘
```

| Part | Contains | See it with |
|------|----------|-------------|
| **Boot block** | Boot code (only used on the volume you boot from) | |
| **Superblock** | Describes the FS: type, size, block size, number of free blocks / free inodes, state | `sudo dumpe2fs -h /dev/sda2`, changed with `tune2fs` |
| **Inode table** | One **inode** per file. Its size is fixed at `mkfs`, which sets the **maximum number of files** | `df -i` |
| **Data blocks** | The content of files and directories, allocated block by block, not necessarily contiguous | `df -h` |

ext4 actually splits the disk into **block groups**, each with its own copy of this layout, but the ideas are the same.

**Consistency.** The kernel keeps the superblock and in-use inodes **in RAM** and writes them back regularly. After a power cut, the disk copy may be inconsistent. **`fsck`** checks and repairs an **unmounted** filesystem. ext4's **journal** makes this fast: it replays the last logged operations instead of scanning the whole disk.

### Which filesystem is a file on?

```bash
$ findmnt -T ~                  # -T: the filesystem CONTAINING this path
TARGET SOURCE    FSTYPE OPTIONS
/      /dev/sda2 ext4   rw,relatime
$ df -hT ~                      # same, with sizes
Filesystem     Type  Size  Used Avail Use% Mounted on
/dev/sda2      ext4  228G   40G  176G  19% /
$ stat -f ~                     # filesystem-level info (block size, free inodes...)
```

The answer has three parts: the **device** (`/dev/sda2`), the **type** (`ext4`), and the **mount point** (`/`). Your home is not always on its own partition: here it's on the root filesystem.

### Mounting

```bash
sudo mount /dev/sdb1 /media/usb          # attach a filesystem to an (empty) directory
sudo mount -t nfs 192.168.1.10:/share /mnt/nfs    # a remote one (NFS)
sudo umount /media/usb                   # detach (by device or by mount point)
findmnt                                  # the tree of everything mounted (better than plain `mount`)
```

`/etc/fstab` lists filesystems to mount **at boot** (device or `UUID=`, mount point, type, options, dump, fsck order). An entry with the `user` option lets normal users mount it. Distributed filesystems (**NFS**, SMB) mount a directory **exported by a server** into your tree: `showmount -e server` lists what it offers.

---

## 10.2 File types

Everything is a file, with one of **7 types**, shown by the first character of `ls -l`:

| Letter | Type | Example | Created by |
|--------|------|---------|------------|
| `-` | Regular file | `/etc/passwd`, a program | `touch`, `>`, `open(O_CREAT)` |
| `d` | Directory | `/tmp` | `mkdir` |
| `l` | Symbolic link | `/bin -> usr/bin` | `ln -s` |
| `c` | Character device (byte stream, unbuffered) | `/dev/null`, `/dev/tty` | `mknod` (udev) |
| `b` | Block device (by blocks, through the buffer cache) | `/dev/sda`, `/dev/sda2` | `mknod` (udev) |
| `p` | Named pipe (FIFO) | | `mkfifo` |
| `s` | Socket | `/run/systemd/journal/stdout` | a program calling `bind()` |

```bash
$ ls -l /dev/null /dev/sda /dev/sda2
crw-rw-rw- 1 root root 1, 3 Dec 12 20:55 /dev/null
brw-rw---- 1 root disk 8, 0 Dec 12 20:55 /dev/sda
brw-rw---- 1 root disk 8, 2 Dec 12 20:01 /dev/sda2
```

For a device, `ls` shows **`major, minor`** instead of a size. The **major** number picks the **driver** (8 = SCSI/SATA disks, 1 = memory devices), and the **minor** number picks **which device** for that driver (0 = whole disk `sda`, 2 = its 2nd partition). A device file contains **no data**: it's an inode that points the kernel to a driver ([Foundations ch. 2](../linux-systems-foundations/02-kernel-and-drivers.md)).

Pipes and sockets are **communication files** (Lab 4 and Lab 6):

```bash
$ mkfifo pipe; ls -l pipe
prw-rw-r-- 1 me me 0 Dec 12 21:17 pipe
$ cat pipe &            # the reader waits...
$ echo hi > pipe        # ...until a writer comes: prints "hi"
```

---

## 10.3 Inodes and directory entries

An inode holds **everything about a file except its name and its content**:

| Inode field | `stat` shows | `struct stat` field |
|-------------|--------------|---------------------|
| Type + permission bits | `Access: (0644/-rw-r--r--)`, `regular file` | `st_mode` |
| Number of hard links | `Links: 1` | `st_nlink` |
| Owner, group (numbers) | `Uid: (1000/me)` `Gid:` | `st_uid`, `st_gid` |
| Size in bytes | `Size: 2934` | `st_size` |
| Blocks allocated | `Blocks: 8` (512-byte units) | `st_blocks` |
| Timestamps | `Access` / `Modify` / `Change` / `Birth` | `st_atim`, `st_mtim`, `st_ctim` (+ `statx`) |
| Data block addresses | (not shown) | (not exposed) |
| Device of the FS, inode number | `Device: 8,2  Inode: 11799322` | `st_dev`, `st_ino` |

A **directory** is a file whose content is a **table of entries** `name → inode number`. Opening `/home/me/notes.txt` means: read the inode of `/` (always **inode 2** on ext4) → find `home` in its entries → read that inode → find `me` → … → the inode of `notes.txt` → its blocks.

```bash
$ ls -i /etc/passwd             # -i: inode number
11799322 /etc/passwd
$ stat /etc/passwd
  File: /etc/passwd
  Size: 2934      	Blocks: 8          IO Block: 4096   regular file
Device: 8,2	Inode: 11799322    Links: 1
Access: (0644/-rw-r--r--)  Uid: (    0/    root)   Gid: (    0/    root)
Access: 2026-12-12 20:55:39.085359965 +0100
Modify: 2026-10-02 07:10:26.743190812 +0200
Change: 2026-10-02 07:10:26.755309837 +0200
 Birth: 2026-10-02 07:10:26.741309730 +0200
```

> 💡 An inode number is unique **within one filesystem** only. The real identity of a file is the pair **(device, inode)**. That's why hard links can't cross filesystems.

### The three (four) timestamps

| Name | Meaning | Updated by | `ls` option |
|------|---------|------------|-------------|
| **atime** (*access*) | Last **read** of the content | `cat`, `read()` (lazily: see `relatime`) | `ls -lu` |
| **mtime** (*modify*) | Last change of the **content** | `echo >> f`, `write()` | `ls -l` (default) |
| **ctime** (*change*) | Last change of the **inode** | `chmod`, `chown`, `ln`, `mv` (rename), **and** any content change | `ls -lc` |
| **btime** (*birth*) | **Creation** | Set once | `stat` (`Birth:`) |

```bash
$ stat -c 'mtime=%y  ctime=%z' f
mtime=2026-12-12 21:17:41.98  ctime=2026-12-12 21:17:41.98
$ chmod 600 f                     # changes the inode only
$ stat -c 'mtime=%y  ctime=%z' f
mtime=2026-12-12 21:17:41.98  ctime=2026-12-12 21:17:42.02    ← ctime moved, mtime didn't
```

> ⚠️ **`ctime` is NOT the creation time.** The "c" means *change* (of the inode). Traditional UNIX doesn't store a creation time at all. Linux ext4, btrfs and xfs do record a **birth time**, exposed by `statx()` and shown by recent `stat` as `Birth:`. `man 7 inode` describes all four.

`relatime` (the default mount option) only updates atime if it's older than mtime or more than 24 h old. That saves a disk write on every read.

---

## 10.4 Hard links and symbolic links in depth

```bash
$ date > new_file
$ mkdir new_rep
$ ln new_file new_rep/copy_new_file        # hard link
$ ln -s ../new_file new_rep/soft           # symbolic link (relative to the LINK's directory)
$ ls -li new_file new_rep/
10766780 -rw-rw-r-- 2 me me 33 Oct  6 15:44 new_file
new_rep/:
10766780 -rw-rw-r-- 2 me me 33 Oct  6 15:44 copy_new_file     ← same inode, link count 2
10766791 lrwxrwxrwx 1 me me 11 Oct  6 15:45 soft -> ../new_file   ← its own inode, size = 11 = length of "../new_file"
```

```
 directory "."                         inode 10766780            data blocks
 ┌──────────────┬──────────┐          ┌──────────────────┐      ┌────────────────────┐
 │ new_file     │ 10766780 ├────┐     │ type: regular    │      │ output of `date`   │
 └──────────────┴──────────┘    ├────►│ links: 2         ├─────►│  (33 bytes)        │
 directory "new_rep"            │     │ size: 33 ...     │      └────────────────────┘
 ┌──────────────┬──────────┐    │     └──────────────────┘
 │ copy_new_file│ 10766780 ├────┘
 │ soft         │ 10766791 ├────►  inode 10766791 (symlink) ──► content: "../new_file"
 └──────────────┴──────────┘
```

| | **Hard link** | **Symbolic link** |
|---|---|---|
| What it is | Another **directory entry** for the **same inode** | A **separate file** whose content is a **path** |
| Inode | Same number | Its own |
| Link count | Incremented | Target's count unchanged |
| Rights, owner, times, content | **Shared** (they're in the one inode) | Its own `lrwxrwxrwx`, ignored; access uses the target's rights |
| Target deleted | Nothing happens: the data is still reachable through the other names | **Dangling** link: "No such file or directory" |
| Across filesystems | ❌ (`Invalid cross-device link`) | ✅ |
| To a directory | ❌ (would allow loops in the tree) | ✅ |
| Command / C call | `ln` / `link()` | `ln -s` / `symlink()` |

### Deleting a name: what `rm` really does

`rm` calls **`unlink()`**: it removes **one directory entry** and decrements the link count. The **content is never touched**.

```bash
$ rm new_file
$ ls -li new_rep/copy_new_file
10766780 -rw-rw-r-- 1 me me 33 Oct  6 15:44 new_rep/copy_new_file    ← same inode, count 2 → 1
$ cat new_rep/copy_new_file
(the date written by `date` on Oct 6)                                ← content intact
$ cat new_rep/soft
cat: new_rep/soft: No such file or directory                          ← the symlink is broken
```

The kernel frees the inode and its blocks **only when both conditions hold**:

1. its **link count is 0** (no name left), **and**
2. **no process has it open** (no open file descriptor).

While a process has the file open, the data stays readable and writable through the descriptor, even with no name ([`unlink_open.c`](code/lab03/unlink_open.c), [chapter 11](11-file-system-calls.md#115-names-mkdir-link-symlink-unlink-rename-rmdir)). That's how a "deleted" log file can still fill your disk: `lsof +L1` lists such files.

### Directories: `.`, `..` and link counts

Every directory contains two entries: **`.`** (itself) and **`..`** (its parent). Both are **hard links**. So a directory's link count = **2 + number of subdirectories**: its name in the parent, its own `.`, and the `..` of each child.

```bash
$ mkdir -p a/b a/c
$ stat -c '%n links=%h' a a/b
a links=4          ← "a" in its parent + "a/." + "b/.." + "c/.."
a/b links=2        ← "b" in a + "b/."
```

```bash
$ ls -di . .. / /. /..
 869 .
 850 ..
   2 /
   2 /.
   2 /..
```

`.` and `..` are different directories (the current one and its parent). **`/`, `/.` and `/..` are all inode 2**: the root has no parent, so its `..` entry **points to itself**. `cd /..` leaves you in `/`.

> 💡 On ext4 the root is always inode **2** (inode 1 holds the list of bad blocks, and 11 is usually `lost+found`). Another filesystem mounted on a directory **hides** that directory's inode. `ls -di /home` then shows the **root** inode of the mounted filesystem (2 on ext4), not the one stored in `/`.

---

## 10.5 Permissions: going further

### `umask`: a mask, not a subtraction

A program that creates a file asks for a mode (usually **`0666`** for files, **`0777`** for directories). The kernel **removes** the bits set in the process's **umask**:

```
final mode = requested mode & ~umask
```

```bash
$ umask
0002
$ umask -S                     # symbolic form: what is KEPT
u=rwx,g=rwx,o=rx
```

| umask | New file (from 666) | New directory (from 777) | Typical use |
|-------|---------------------|--------------------------|-------------|
| `002` | `664` rw-rw-r-- | `775` | Ubuntu users (private group per user) |
| `022` | `644` rw-r--r-- | `755` | root, many distros |
| `027` | `640` rw-r----- | `750` | Servers: nothing for others |
| `077` | `600` rw------- | `700` | Maximum privacy |
| `007` | **`660`** rw-rw---- | `770` | Shared project group |

> ⚠️ **Don't subtract.** With umask `002`, `666 − 002 = 664` happens to be right, but with `007`, subtraction gives `666 − 007 = 657` (`rw-r-xrwx`), and the real result is **`660`**. A umask can only **remove** bits. It never adds x, and it never "borrows" across digits. Do it bit by bit: `110 110 110 & ~(000 000 111)` = `110 110 000` = 660.

The umask is **inherited** by child processes. Change it for the current shell with `umask 027`, permanently in `~/.bashrc`. In C: `umask(027)` ([chapter 11](11-file-system-calls.md)). Files you create with an explicit mode, like `open(…, 0600)` or `chmod`, are not affected by the umask beyond the `& ~umask` at creation.

### Special bits: setuid, setgid, sticky

The permission field has **12 bits**, not 9. The 3 extra bits come **before** the usual three octal digits:

| Bit | Octal | On a file | On a directory | Shown as |
|-----|-------|-----------|----------------|----------|
| **setuid** | `4000` | The program runs with the **owner's** UID (effective UID) | (ignored on Linux) | `s` in the owner's **x** (`S` if no x) |
| **setgid** | `2000` | The program runs with the **file's group** | New files **inherit the directory's group** | `s` in the group's **x** |
| **sticky** | `1000` | (obsolete) | Only a file's **owner** (or the directory's, or root) can **delete or rename** it | `t` in others' **x** (`T` if no x) |

```bash
$ ls -l /usr/bin/passwd /usr/bin/crontab
-rwsr-xr-x 1 root root    93640 /usr/bin/passwd      ← setuid root: lets you edit /etc/shadow
-rwxr-sr-x 1 root crontab 39744 /usr/bin/crontab     ← setgid crontab
$ ls -ld /tmp
drwxrwxrwt 23 root root 500 /tmp                     ← 1777: anyone writes, nobody deletes others' files

$ chmod 2775 shared_dir         # setgid on a directory: files created inside get its group
$ chmod u+s prog                # setuid (4xxx)
$ chmod +t dropbox              # sticky (1xxx)
$ find / -perm -4000 -type f 2>/dev/null     # audit: every setuid program on the system
```

> ⚠️ A setuid-root program runs **as root** whoever starts it. Any bug in it is a privilege escalation. Linux ignores setuid on **scripts** for this reason.

### Owners and groups are numbers

The kernel only stores the **UID** and **GID** in the inode. Names come from `/etc/passwd` and `/etc/group`. If the user is deleted, `ls -l` shows the bare number.

```bash
$ id
uid=1000(me) gid=1000(me) groups=1000(me),4(adm),24(cdrom),27(sudo),...
$ groups
me adm cdrom sudo dip plugdev users lpadmin lxd
$ touch new_file new_file2
$ chgrp adm new_file            # allowed: you own it AND you're in "adm"
$ ls -l new_file*
-rw-rw-r-- 1 me adm 0 Oct  6 17:14 new_file
-rw-rw-r-- 1 me me  0 Oct  6 17:14 new_file2
$ chown root new_file
chown: changing ownership of 'new_file': Operation not permitted   ← only root can give a file away
```

| Who can… | Rule |
|----------|------|
| `chmod` | The **owner** (or root) |
| `chgrp` to group G | The owner, if they're a **member of G** (or root) |
| `chown` to another user | **Only root**. Otherwise anyone could dodge disk quotas or plant files under another name |

---

## 10.6 How the kernel checks an access

When a process opens `/home/me/doc/notes.txt` for reading, the kernel:

1. **Resolves the path** component by component. For **each directory** on the way (`/`, `home`, `me`, `doc`) it needs the **`x` (search)** right. Otherwise: `EACCES`.
2. Follows **symbolic links** (up to 40 in a row, after which you get `ELOOP`).
3. Checks the **final** inode against the requested access (here `r`), using the process's **effective** UID and GID:
   - effective UID **0** (root) → allowed (except `x` on a file with no `x` bit at all);
   - effective UID = file **owner** → use the **owner** bits **only**;
   - else, one of the process's groups = file **group** → use the **group** bits **only**;
   - else → use the **others** bits.

> ⚠️ Only **one** class is used, the first that matches. A file `----r--r--` owned by you is **unreadable by you**, even though "others" can read it.

---

## Common mistakes

- ❌ "ctime = creation time". It's the inode **change** time. Creation is `Birth` (via `statx`).
- ❌ Computing modes with `666 − umask`. Use `666 & ~umask`.
- ❌ Thinking `rm` erases data. It removes a **name**. The data goes when the count is 0 and the file is closed, and even then the blocks aren't wiped.
- ❌ A relative symlink made from the wrong directory: `ln -s file dir/link` points to `dir/file`, not `./file`. The target is relative to the **link's** directory.
- ❌ Expecting `chmod` on a symlink to change the link: it changes the **target**.
- ❌ Giving the home directory as the answer to "which filesystem": give device, **type** and mount point (`findmnt -T`).

---

## Try it yourself

1. Create `f`, then `ln f g`. Change the rights of `g` with `chmod 600 g`. What are the rights of `f`? Why?
2. Your umask is `027`. What are the rights of a file created by `touch`, and of a directory created by `mkdir`?
3. How many links does `/` have on your machine (`stat -c %h /`)? Deduce how many subdirectories it has, and check with `ls -d /*/ | wc -l`.
4. Create a file, open it in `less`, delete it from another terminal, then run `ls -l /proc/$(pgrep less)/fd`. What do you see?
5. Why does `ln /etc/passwd ~/passwd` fail with "Invalid cross-device link" on some machines but work on others?

<details>
<summary>Answers</summary>

1. `f` is `600` too: `f` and `g` are two names for **one inode**, and the rights are stored in the inode.
2. File: `666 & ~027` = `640`. Directory: `777 & ~027` = `750`.
3. Links = 2 + number of subdirectories (with `/..` pointing to `/` itself, it's still 2 + subdirs). With 20 links, 18 subdirectories. `ls -d /*/` also lists **symlinks to directories** (`/bin`, `/lib`…), so the counts may differ: `find / -maxdepth 1 -mindepth 1 -type d | wc -l` counts only real ones.
4. A line like `4 -> /home/me/f (deleted)`: the inode still exists, held by the open descriptor.
5. Hard links only work **inside one filesystem**: it fails with "Invalid cross-device link" if `/home` is a separate partition from `/`. When both are on the same one (here `/dev/sda2`), it **still** fails, with "Permission denied": since Linux 3.6, `fs.protected_hardlinks = 1` forbids hard-linking a file you don't own and can't write. (Otherwise you could keep a copy of a setuid program alive after a security update.)

</details>

---

[← Previous: Lab 2 walkthrough](09-lab02-walkthrough.md) · [Home](README.md) · [Next: File system calls in C →](11-file-system-calls.md)
