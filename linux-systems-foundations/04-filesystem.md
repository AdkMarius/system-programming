# 4. The filesystem

[← Previous: Users, sessions & permissions](03-users-sessions-permissions.md) · [Home](README.md) · [Next: The shell & utilities →](05-shell-and-utilities.md)

## TL;DR

- A disk stores bytes in **blocks** (usually 4 KB). A file can be spread over several non-contiguous blocks.
- An **inode** stores a file's metadata and the list of its blocks. It does **not** store the file's name.
- A **directory is just a file** that maps **names → inode numbers**.
- **Superblock + inodes + data = a filesystem.** A disk can hold several of them, called **partitions**.
- Linux shows every filesystem in **one tree starting at `/`**. Attaching a partition to that tree is called **mounting**.

---

## Part A: How files are stored

### 4.1 Files = metadata + data

Non-volatile memory (HDD, SSD, USB stick) only stores **bytes**. Some bytes are **data** (text, image, sound…), and some are **metadata**: *data about the data* (size, owner, dates, type…).

**A file = metadata + data.**

### 4.2 Blocks

Storage space is divided into **blocks** (also called *allocation units* or *clusters*), usually **4096 bytes (4 KB)**. A file uses **one or more blocks**, and they **don't have to be next to each other**:

```
┌──────────┬──────────┬──────────┬────────────────┐
│ File A   │ File B   │ File C   │ File B (end)   │
│ 4 KB     │ 4 KB     │ 4 KB     │ 4 KB           │
└──────────┴──────────┴──────────┴────────────────┘
  A uses 1 block, C uses 1 block, B uses 2 non-contiguous blocks
```

> Even a 1-byte file uses a whole block on disk. Compare `ls -l` (real size) with `du -h` (space used on disk).

### 4.3 Inodes: the table of contents

To rebuild a file spread over scattered blocks, the system needs an index. Each file has an **index node**, or **inode**, which stores:

- the list of **blocks** holding the data
- metadata: size, owner, group, **permissions**, timestamps, number of links…

The inode does **not** store the file's **name**.

### 4.4 Directories are files

File names live in special files called **directories**. A directory is simply a table:

| Name | Inode number |
|------|--------------|
| `home` | 345 |
| `etc` | 672 |

**A DIRECTORY IS A FILE** whose content is a list of `name → inode`.

#### Example: how Linux opens `/home/image.jpeg`

```mermaid
flowchart LR
    R["Root inode (2)<br/>blocks 1, 5, 7"] --> RD["Directory / <br/>home → 345<br/>etc → 672"]
    RD --> H["Inode 345<br/>blocks 8, 120"]
    H --> HD["Directory /home<br/>image.jpeg → 56<br/>user → 89"]
    HD --> I["Inode 56<br/>blocks 4, 32, 26"]
    I --> D["📷 image data"]
```

1. Read the **root inode** → find the blocks of the `/` directory.
2. In `/`, look up `home` → inode **345**.
3. Read inode 345 → find the blocks of the `/home` directory.
4. In `/home`, look up `image.jpeg` → inode **56**.
5. Read inode 56 → read blocks 4, 32, 26 → you have the image.

```bash
$ ls -i /                 # show inode numbers of entries in /
      2 boot       12 etc      345 home ...
$ stat /etc/hostname      # show everything the inode contains
  File: /etc/hostname
  Size: 7          Blocks: 8          IO Block: 4096   regular file
Device: 259,2      Inode: 1310742     Links: 1
Access: (0644/-rw-r--r--)  Uid: (    0/    root)   Gid: (    0/    root)
Access: 2026-12-01 08:10:04
Modify: 2026-10-14 17:22:51
Change: 2026-10-14 17:22:51
```

### 4.5 Hard links vs symbolic links

| | **Hard link** | **Symbolic link (symlink)** |
|---|---|---|
| What it is | Another **name** for the **same inode** | A small file containing the **path** to another file |
| Command | `ln target name` | `ln -s target name` |
| Same inode number? | ✅ Yes | ❌ No, it has its own inode |
| If the original is deleted | Data still there (still one name left) | Link is **broken** (points to nothing) |
| Works on directories? | ❌ No | ✅ Yes |
| Works across partitions? | ❌ No | ✅ Yes |

```bash
$ echo "hello" > original.txt
$ ln original.txt hard.txt         # hard link
$ ln -s original.txt soft.txt      # symbolic link
$ ls -li
1310801 -rw-r--r-- 2 alice alice 6 ... hard.txt
1310801 -rw-r--r-- 2 alice alice 6 ... original.txt
1310802 lrwxrwxrwx 1 alice alice 12 ... soft.txt -> original.txt
#  ↑ same inode for hard/original    ↑ link count = 2

$ rm original.txt
$ cat hard.txt        # still works: the inode still has one name
hello
$ cat soft.txt        # broken: the path it points to no longer exists
cat: soft.txt: No such file or directory
```

> 💡 Analogy: a **hard link** is a second label stuck on the **same box**. A **symlink** is a sticky note that says "the box is on shelf 3".

---

## Part B: Partitions & formats

### 4.6 The superblock

The inodes sit on the disk next to the data. How does the OS find the **root inode** in the first place? Through the **superblock**, a block placed **before** all inodes and data. It holds:

- where the **root inode** is
- the **maximum number of inodes**
- the **block size**
- the max number of blocks one inode can point to
- …

**Superblock + inodes + data = a filesystem.**

```
┌────────────┬──────────┬──────────┬──────────┐
│ SuperBlock │ Inodes   │ Data     │ Data     │
└────────────┴──────────┴──────────┴──────────┘
                 one filesystem
```

### 4.7 Partitions and the boot block

One storage device can contain **several filesystems**. Each section is a **partition**.

The **first block** of the device is the **boot block**. It contains:

- the positions of the partitions (their superblocks)
- if this is the main boot disk, the **bootloader**. A boot block containing a bootloader is called the **MBR** (*Master Boot Record*).

```
┌────────────┬────────────┬─────────┬────────┬──────────────────────┐
│ Boot block │ SuperBlock │ Inodes  │ Data   │ Another filesystem…  │
│ (MBR)      │            │         │        │                      │
└────────────┴────────────┴─────────┴────────┴──────────────────────┘
             └────────── partition 1 ────────┘└──── partition 2 ────┘
```

> Modern disks usually use **GPT** instead of MBR for the partition table. The idea is the same.

### 4.8 Filesystem formats

Each partition can use a different **format** (type of filesystem):

| Format | From | Typical use |
|--------|------|-------------|
| **ext4** | Linux | Default on most Linux systems |
| ext3 | Linux | Older Linux |
| **NTFS** | Microsoft | Windows system disks |
| **FAT32** / exFAT | Microsoft | USB sticks, SD cards, the UEFI ESP partition |
| **APFS** | Apple | macOS, iOS |
| Btrfs, XFS | Linux | Servers, snapshots |

The format decides limits such as the **max file size**, the **max filesystem size** and the **max number of files** (= number of inodes). The format defines the superblock's structure, so the OS learns the format by reading the superblock.

### 4.9 Commands

```bash
$ lsblk                    # tree of disks and partitions
NAME        SIZE TYPE MOUNTPOINTS
nvme0n1     477G disk
├─nvme0n1p1 512M part /boot/efi
└─nvme0n1p2 476G part /

$ sudo fdisk -l            # detailed partition tables
$ sudo blkid               # format (TYPE) and UUID of each partition
/dev/nvme0n1p2: UUID="3f2c..." TYPE="ext4"

$ df -T                    # used/free space and format of mounted filesystems
$ df -h                    # same, human-readable sizes (G, M)
$ df -i                    # inodes used / free
Filesystem      Inodes  IUsed   IFree IUse% Mounted on
/dev/nvme0n1p2 31M     812K    30M     3% /
```

> 💡 A disk can be **full of inodes** before it is full of bytes, for example with millions of tiny files. Then `df -h` shows free space but you still get "No space left on device". Check `df -i`.

---

## Part C: One tree for everything

### 4.10 The Virtual File System (VFS)

Every command above works through the kernel's **VFS** (*Virtual Filesystem Switch*). It is an abstraction layer that:

- gives **one single interface** for every filesystem type (ext4, NTFS, FAT, USB, CD, network…)
- puts every filesystem into **one tree** of files and directories
- exposes an API to **mount** filesystems, **create** them, and **read/write** files

```
                 / (root)  ← partition 1 (sda1)
   ┌─────────┬──────┴──┬─────────┐
 /home      /tmp     /mnt       /etc
   │                   │
 /home/vivek        /mnt/cdrom
   ↑                   ↑
 partition 2         CD-ROM (sr0)
 (sda2)
```

Programs just read `/home/vivek/file`. They don't need to know it sits on a different partition.

### 4.11 Mounting

**Mounting** = attaching a filesystem (partition) into the VFS tree at a directory (the *mount point*).

```bash
$ sudo mkdir -p /mnt/usb
$ sudo mount /dev/sdb1 /mnt/usb     # attach the USB stick's partition
$ ls /mnt/usb                       # its files appear here
$ sudo umount /mnt/usb              # detach it (note: umount, not "unmount")
$ mount | grep sdb1                 # see what is mounted
$ findmnt                           # tree of all mount points
```

**Automatic mounting at boot** is configured in `/etc/fstab`:

```bash
$ cat /etc/fstab
# <device>                                 <mount point> <type> <options>        <dump> <pass>
UUID=3f2c...                               /             ext4   errors=remount-ro 0      1
UUID=A1B2-C3D4                             /boot/efi     vfat   umask=0077        0      1
```

> ⚠️ A mistake in `/etc/fstab` can stop the system from booting. After editing it, test with `sudo mount -a` **before** rebooting.

### 4.12 The standard Linux directory tree

| Directory | Contains |
|-----------|----------|
| `/` | The **root**: everything starts here |
| `/bin` | Essential **programs** for all users (`ls`, `cp`, `cat`) |
| `/sbin` | **System programs** for the administrator (`mount`, `fdisk`) |
| `/usr` | Most **user programs**, libraries and docs (`/usr/bin`, `/usr/lib`) |
| `/lib` | **Libraries** used by programs in `/bin` and `/sbin`; kernel modules |
| `/boot` | **Bootloader** files and the **kernel** |
| `/dev` | **Devices** as files (`/dev/sda` = a disk, `/dev/null` = a black hole) |
| `/etc` | **Configuration** files (system and programs) |
| `/home` | One personal directory per user (`/home/alice`) |
| `/root` | root's personal directory |
| `/tmp` | **Temporary** files (often cleared at reboot) |
| `/media` | Mount points for **removable media** (USB, CD) |
| `/mnt` | Manual/temporary mount points |
| `/proc` | Virtual files describing **running processes** and the kernel |
| `/sys` | Virtual files describing **devices** and kernel settings |
| `/var` | **Variable** data: logs (`/var/log`), caches, mail, databases |
| `/opt` | Optional third-party software |

> On modern distributions `/bin`, `/sbin` and `/lib` are often symlinks to `/usr/bin`, `/usr/sbin` and `/usr/lib`. Check with `ls -l /`.

> 💡 "**Everything is a file**" in Unix: disks (`/dev/sda`), processes (`/proc/1234`), kernel settings (`/proc/sys/...`). They all use the same tools: `cat`, `echo`, `ls`.

---

## Part D: Paths & everyday commands

### 4.13 Paths

- `/` separates directories: `/home/alice/docs`.
- The root directory has no name; it's written `/`.
- **Absolute path**: starts from `/`, e.g. `/home/alice/docs/cv.pdf`. It works from anywhere.
- **Relative path**: starts from the **current directory**, e.g. `docs/cv.pdf`.

Special shortcuts:

| Symbol | Means |
|--------|-------|
| `.` | The current directory |
| `..` | The parent directory |
| `~` | Your home directory (`/home/<you>`) |
| `-` | (with `cd`) the previous directory |

```bash
$ pwd                     # print working directory
/home/alice
$ cd docs                 # relative
$ cd /etc                 # absolute
$ cd ..                   # up one level → /
$ cd ~                    # home (or just: cd)
$ cd -                    # back to the previous directory
```

### 4.14 File and directory commands

| Goal | Command | Example |
|------|---------|---------|
| List | `ls` | `ls -la /etc` (`-l` details, `-a` hidden files, `-h` human sizes) |
| Where am I | `pwd` | `pwd` |
| Change dir | `cd` | `cd ~/projects` |
| Create dir | `mkdir` | `mkdir -p a/b/c` (`-p` creates parents) |
| Remove **empty** dir | `rmdir` | `rmdir old` |
| Create empty file / update date | `touch` | `touch notes.txt` |
| Remove file | `rm` | `rm notes.txt` |
| Remove dir and everything in it | `rm -r` | `rm -r old_project` |
| Copy file | `cp` | `cp a.txt b.txt` |
| Copy dir | `cp -r` | `cp -r src/ backup/` |
| Move / rename | `mv` | `mv a.txt docs/` · `mv old.txt new.txt` |
| Inode details | `stat` | `stat a.txt` |
| Hard / symbolic link | `ln` / `ln -s` | `ln -s /opt/app/bin/app ~/bin/app` |
| Find files | `find` | `find ~ -name "*.pdf"` |
| Disk usage of a dir | `du` | `du -sh ~/Downloads` |

```bash
$ mkdir -p ~/lab/{src,docs}
$ touch ~/lab/src/main.c
$ cp ~/lab/src/main.c ~/lab/src/main.c.bak
$ mv ~/lab/docs ~/lab/documentation
$ ls -R ~/lab
/home/alice/lab:
documentation  src
/home/alice/lab/documentation:
/home/alice/lab/src:
main.c  main.c.bak
```

---

## Common mistakes

- ❌ `rm -rf` with a typo or an empty variable (`rm -rf $DIR/` when `$DIR` is empty becomes `rm -rf /`). There is **no recycle bin** in the terminal.
- ❌ Hidden files: files starting with `.` (e.g. `.bashrc`) don't show with `ls`. Use `ls -a`.
- ❌ Removing the original of a symlink and wondering why the link "disappeared". The link is still there but broken.
- ❌ Pulling out a USB stick without `umount`. Data still in cache may be lost.
- ❌ Spaces in file names: `rm my file.txt` tries to delete `my` and `file.txt`. Use quotes: `rm "my file.txt"`.

---

## Try it yourself

1. What is the inode number of your home directory?
2. Create `a.txt`, a hard link `b.txt` and a symlink `c.txt`. Delete `a.txt`. Which one still works?
3. Which partition is mounted on `/`, and what is its format?
4. How many free inodes does `/` have?
5. From `/home/alice/projects`, write the relative path to `/home/alice/docs/cv.pdf`.

<details>
<summary>Answers</summary>

1. `ls -id ~` or `stat ~`
2. `b.txt` (hard link) still works; `c.txt` (symlink) is broken.
3. `df -T /` or `findmnt /`
4. `df -i /`, column `IFree`
5. `../docs/cv.pdf`

</details>

---

[← Previous: Users, sessions & permissions](03-users-sessions-permissions.md) · [Home](README.md) · [Next: The shell & utilities →](05-shell-and-utilities.md)
