# 12. Lab 3 walkthrough: files

[← Previous: File system calls in C](11-file-system-calls.md) · [Home](README.md) · [Next: Processes, signals and job control →](13-processes-and-job-control.md)

Every question of Lab 3, answered and explained. Commands and outputs were run on Ubuntu (ext4, GCC 15, GDB 17).

**Lab idea:** how UNIX manages files, seen from the **shell** and from **C**: filesystem layout, names vs inodes vs data, hard and symbolic links, metadata and rights, owners and groups, file descriptors, and `open`/`read`/`write`/`close`.

| Part | Topic | Background chapter | File to hand in |
|------|-------|--------------------|-----------------|
| 2 | Preparatory work: `ls`, `ln`, `stat`, `chmod`, `chown`, `umask`… | [Ch. 10](10-files-inodes-links.md), [Foundations ch. 3–4](../linux-systems-foundations/04-filesystem.md) | |
| 3.1 | Filesystems, umask, hard links | [Ch. 10 §10.1–10.5](10-files-inodes-links.md) | |
| 3.2 | Inode metadata: `stat` and `struct stat`, GDB | [Ch. 10 §10.3](10-files-inodes-links.md#103-inodes-and-directory-entries), [Ch. 11 §11.2](11-file-system-calls.md#112-reading-the-inode-stat-lstat-fstat) | `part-3-2_NAME.c` |
| 3.3 | Groups, `access()`, `chmod`/`chown`, create/delete functions | [Ch. 11 §11.3–11.5](11-file-system-calls.md#113-checking-rights-access) | `part-3-3_NAME.c` |
| 3.4 | Descriptors, `open`/`read`/`write`/`lseek`/`close`, XML writer | [Ch. 11 §11.6–11.8](11-file-system-calls.md#116-file-descriptors-and-open) | `part-3-4_NAME.c` |

| Lab file | Solution here |
|----------|---------------|
| `part-3-2_NAME.c` | [`stat_info.c`](code/lab03/stat_info.c) |
| `part-3-3_NAME.c` | [`access_check.c`](code/lab03/access_check.c) |
| `part-3-4_NAME.c` | [`new_user_xml.c`](code/lab03/new_user_xml.c) |
| Going further | [`file_ops.c`](code/lab03/file_ops.c), [`mycp.c`](code/lab03/mycp.c), [`lseek_demo.c`](code/lab03/lseek_demo.c), [`unlink_open.c`](code/lab03/unlink_open.c) |

---

## Part 2: Preparatory work

You should be able to do each of these without looking them up:

| Task | Command |
|------|---------|
| Create / delete a file | `touch f` / `rm f` |
| Create / delete a directory | `mkdir d` / `rmdir d` (empty) or `rm -r d` |
| Rights, owner, group, inode number | `ls -li f` or `stat f` |
| Hard link | `ln f g` (symbolic: `ln -s f g`) |
| Change rights | `chmod 640 f`, `chmod g+w,o-r f` |
| Change owner / group | `sudo chown user f`, `chgrp group f`, `chown user:group f` |
| Show / interpret the umask | `umask` (octal), `umask -S` (what's kept) |

---

## Part 3.1: Introduction

### Which filesystem holds your home directory?

```bash
$ findmnt -T ~
TARGET SOURCE    FSTYPE OPTIONS
/      /dev/sda2 ext4   rw,relatime
$ df -hT ~
Filesystem     Type  Size  Used Avail Use% Mounted on
/dev/sda2      ext4  228G   40G  176G  19% /
```

The home directory is on the **ext4** filesystem of partition **`/dev/sda2`**, mounted on **`/`** (no separate `/home` partition). Commands: **`findmnt -T ~`** or **`df -T ~`**.

> 🔍 The report answers "/dev/sda2". That's the **device**. A complete answer also gives the **type** (ext4) and the **mount point** (`/`). `findmnt` shows all three.

### `new_file`: rights, inode, umask

```bash
$ date > new_file
$ ls -li new_file
10766780 -rw-rw-r-- 1 me me 33 Oct  6 15:44 new_file
$ umask
0002
```

Rights **`664`** (`rw-rw-r--`), inode **10766780**, link count **1**.

**Do they match the umask?** Yes. The shell creates the file with `open(…, O_CREAT, 0666)`, and the kernel applies `0666 & ~umask` = `0666 & ~0002` = **`0664`**: the umask removed `w` for others.

> 🔍 **Report review.** The result is right, but the method isn't. The report says *"666 − 002 = 664"*. The umask is a **bit mask**, not a subtraction. It only gives the same result when no digit "borrows". With umask `007`, subtraction gives `657` (`rw-r-xrwx`, with x for others, which is absurd), whereas the real result is **`660`**. Write **`666 & ~002`**. See [Ch. 10 §10.5](10-files-inodes-links.md#umask-a-mask-not-a-subtraction).
>
> Also, the `ls -li` line pasted in the report shows a link count of **2**. A brand-new file has **1**: that line was clearly captured after the hard link of the next question was made.

### Hard link: same inode

```bash
$ mkdir new_rep
$ ln new_file new_rep/copy_new_file
$ ls -lisa new_file new_rep/copy_new_file
10766780 4 -rw-rw-r-- 2 me me 33 Oct  6 15:44 new_file
10766780 4 -rw-rw-r-- 2 me me 33 Oct  6 15:44 new_rep/copy_new_file
```

**Why the same inode number?** A hard link **doesn't create a file**: it adds a **second directory entry** (`copy_new_file` in `new_rep`) pointing to the **existing inode**. There is one inode, so one set of rights, one owner, one size, one content, and two names. The **link count** (3rd column) went from 1 to **2**.

(`-s` in `ls -lisa` adds the 2nd column: blocks allocated, in KiB. `4` = one 4 KiB block.)

### Deleting `new_file`

```bash
$ rm new_file
$ ls -li new_rep/copy_new_file
10766780 -rw-rw-r-- 1 me me 33 Oct  6 15:44 new_rep/copy_new_file
```

| Question | Answer |
|----------|--------|
| What happens to `copy_new_file`? | **Nothing**: still there, same content. `rm` removed **one name** (`unlink()`), not the file. |
| Its inode number? | Still **10766780**. |
| Its link count now? | **1**. |
| When can the inode be freed? | When its link count reaches **0** (no name left) **and no process has the file open**. |
| What happens to the content while a hard link exists? | It **stays intact and accessible** through the remaining name(s). The data blocks belong to the inode, not to a name. |

> 🔍 The report's answers are correct, but the freeing condition is **incomplete**: it only mentions the links. An **open descriptor** also keeps the inode alive ([`unlink_open.c`](code/lab03/unlink_open.c) shows a file with `links = 0` still being read). That's why deleting a log file that a process still writes to doesn't free any space.

---

## Part 3.2: Inode information

**In shell:** `stat file` shows the inode's metadata ([Ch. 10 §10.3](10-files-inodes-links.md#103-inodes-and-directory-entries)).

**In C:** `stat()` fills a `struct stat`. [`stat_info.c`](code/lab03/stat_info.c) uses `lstat()`, decodes the type and rights, converts UID/GID to names, prints all the times, and also the birth time via `statx()`.

### GDB: look inside `struct stat`

```bash
$ gcc -Wall -Wextra -g -o stat_info stat_info.c
$ gdb -q --args ./stat_info /etc/passwd
(gdb) break describe
Breakpoint 1 at 0x157a: file stat_info.c, line 57.
(gdb) run
Breakpoint 1, describe (path=0x7fffffffd73e "/etc/passwd") at stat_info.c:57
(gdb) next
60	    if (lstat(path, &sb) == -1) {
(gdb) next                                   ← lstat() has now filled sb
66	    permString(sb.st_mode, perms);
(gdb) up                                     ← argv lives in main's frame
#1  main (argc=2, argv=0x7fffffffd218) at stat_info.c:105
(gdb) print argv[1]
$1 = 0x7fffffffd73e "/etc/passwd"
(gdb) down
(gdb) print sb
$2 = {st_dev = 2050, st_ino = 11799322, st_nlink = 1, st_mode = 33188, st_uid = 0, st_gid = 0,
      __pad0 = 0, st_rdev = 0, st_size = 2934, st_blksize = 4096, st_blocks = 8,
      st_atim = {tv_sec = 1797105339, tv_nsec = 85359965},
      st_mtim = {tv_sec = 1790917826, tv_nsec = 743190812},
      st_ctim = {tv_sec = 1790917826, tv_nsec = 755309837}, __glibc_reserved = {0, 0, 0}}
(gdb) print sb.st_ino
$3 = 11799322
(gdb) print/o sb.st_mode
$4 = 0100644
(gdb) print sb.st_size
$5 = 2934
```

How to read it:

- **`st_mode = 33188`** in decimal = **`0100644`** in octal (`print/o`): `0100000` = **regular file** (`S_IFREG`) + `0644` = `rw-r--r--`.
- **`st_dev = 2050`** = 8 × 256 + 2 → **major 8, minor 2** = `/dev/sda2`.
- **`st_blocks = 8`**: 8 × 512 B = 4 KiB, one ext4 block for a 2934-byte file.
- The times are **seconds since 1970-01-01 UTC** (`tv_sec`) + nanoseconds (`tv_nsec`).
- `argv[1]` and `path` hold the **same address**: `describe()` received the pointer, not a copy of the string.

### Inode number and a readable time

```bash
$ ./stat_info new_file
  File: new_file
  Type: -   Mode: -rw-rw-r-- (0664)
 Inode: 10894105   Links: 1   Device: 8,2
 Owner: 1000 (me)   Group: 1000 (me)
  Size: 32 bytes   Blocks: 8 (x 512 B)   IO block: 4096
Access: 2026-12-12 21:17:41.977880426
Modify: 2026-12-12 21:17:41.981880443
Change: 2026-12-12 21:17:41.981880443
 Birth: 2026-12-12 21:17:41.977880426
```

### Is `ctime` the creation date?

**No.** `man 7 inode`: *"st_ctime: This is the file's last status change timestamp. It is changed by writing or by setting inode information (i.e., owner, group, link count, mode, etc.)."* The "c" stands for **change**. It moves on `chmod`, `chown`, `ln`, `rm` of another hard link, rename, and on every content change too. So it is **at least** as recent as `mtime`.

POSIX `struct stat` has **no** creation time. Linux exposes one as **`stx_btime`** through **`statx()`** when the filesystem stores it (ext4, btrfs, xfs do). Recent `stat` prints it as **`Birth:`**.

> 🔍 The report's answer is correct.

### Inodes of `.`, `..`, `/`, `/.`, `/..`

```bash
$ ls -di . .. / /. /..
10747906 .
10747905 ..
       2 /
       2 /.
       2 /..
```

- `.` and `..` differ: the current directory and its parent are two different directories.
- `/`, `/.` and `/..` are all **inode 2**. Every directory has a `..` entry, and the root's `..` **points to itself** because there is no parent. `/.` is the root's own `.` entry. On ext4, the root directory is always inode **2**.

> 🔍 The report's answer is correct. You can add *why 2*: ext4 reserves the first inodes, and the root is inode 2.

---

## Part 3.3: Manipulation functions

### In shell: groups and ownership

```bash
$ groups
me adm cdrom sudo dip plugdev users lpadmin lxd
$ touch new_file new_file2
$ chgrp adm new_file
$ ls -l new_*
-rw-rw-r-- 1 me adm 0 Oct  6 17:14 new_file       ← group changed
-rw-rw-r-- 1 me me  0 Oct  6 17:14 new_file2
```

`chgrp` works without `sudo` because you **own** the file **and** belong to `adm`. Changing the **owner** (`chown root new_file`) needs root: *Operation not permitted*. In the inode, only the numbers are stored (GID 4 = `adm`, in `/etc/group`).

### Access authorisation: `access()`

**Constants** (`man 2 access`): **`F_OK`** (exists), **`R_OK`** (read), **`W_OK`** (write), **`X_OK`** (execute / traverse). Combine them with `|`.

> 🔍 **Report review.** The report lists *AT_EACCESS* and *AT_EMPTY_PATH*. Those are **flags of `faccessat()`** (check with the effective IDs / operate on the fd itself), not the access modes. The four constants the question asks for are **`F_OK`, `R_OK`, `W_OK`, `X_OK`**.

**Why shouldn't a program necessarily call `access()` before the operation it wants?**

1. **Race condition (TOCTOU).** Between `access()` and `open()`, the file can be replaced (by a symlink to a sensitive file, for example). The check no longer applies to what you open. In a privileged program this is an exploitable security hole.
2. **It's redundant.** `open()`, `unlink()`, `execve()`… perform the **same permission check themselves**, atomically, and fail with `EACCES`/`ENOENT`. So just **try the operation and handle `errno`**: less code, and always correct.
3. **Not the same identity.** `access()` checks with the **real** UID/GID, but the operations use the **effective** UID/GID. In a setuid program, the answer from `access()` doesn't predict what `open()` will do.

> 🔍 The report gives point 2 ("the system already checks the rights and will return the error"). Points **1** (TOCTOU, the main reason) and **3** are missing. Details in [Ch. 11 §11.3](11-file-system-calls.md#why-not-call-access-before-open).

### Program: the rights of the process on a path

[`access_check.c`](code/lab03/access_check.c):

```bash
$ ./access_check /etc/shadow
Rights of this process (uid 1000) on '/etc/shadow':
  read                             no (Permission denied)
  write                            no (Permission denied)
  execute                          no (Permission denied)
$ ./access_check /tmp
Rights of this process (uid 1000) on '/tmp' (directory):
  read    (list it)                yes
  write   (create/delete entries)  yes
  execute (traverse it)            yes
$ ./access_check /nope; echo $?
/nope: No such file or directory
1
$ ./access_check /root/x
/root/x: Permission denied                ← /root can't be traversed: we can't even know if x exists
```

#### 🔍 Review of `part-3-3_ADJAKOTAN.c`

It works and meets the requirements: it tests `F_OK` first and handles `ENOENT` and `EACCES` separately, which is good. Small improvements:

- When the file doesn't exist, the program prints the message on **stdout** and **exits with 0**. A script can't detect the failure: print to stderr and `return 1`.
- For a **directory**, `R`/`W`/`X` mean list / create-delete / traverse. Saying so makes the output clearer.
- `strerror(errno)` gives the exact reason in every case, instead of the generic "Erreur!".

### Create / delete functions

All return **0** on success and **-1** on error, with `errno` set. Details and a demo ([`file_ops.c`](code/lab03/file_ops.c)) are in [Ch. 11 §11.5](11-file-system-calls.md#115-names-mkdir-link-symlink-unlink-rename-rmdir).

| Action | Prototype | Main parameters |
|--------|-----------|-----------------|
| Create a directory | `int mkdir(const char *path, mode_t mode);` | `mode`: rights, then `& ~umask` |
| Create a hard link | `int link(const char *oldpath, const char *newpath);` | Existing name → new name. Same filesystem only (`EXDEV`) |
| Create a symbolic link | `int symlink(const char *target, const char *linkpath);` | `target`: the text stored in the link (needn't exist) |
| Remove a file name | `int unlink(const char *path);` | The inode is freed when the count is 0 **and** it's no longer open |
| Remove an empty directory | `int rmdir(const char *path);` | `ENOTEMPTY` if not empty |

> 🔍 The report's table is correct. For `unlink`, add the "no longer open" condition.

---

## Part 3.4: Accessing the content

### File descriptors and the 5 functions

| Function | Prototype | Success | Error | Parameters |
|----------|-----------|---------|-------|------------|
| **open** | `int open(const char *path, int flags, ... /* mode_t mode */);` | Descriptor **≥ 0** (the lowest free one) | -1 | `flags`: `O_RDONLY`/`O_WRONLY`/`O_RDWR` \| `O_CREAT`, `O_EXCL`, `O_TRUNC`, `O_APPEND`…; `mode`: rights if created (`& ~umask`) |
| **close** | `int close(int fd);` | 0 | -1 | The descriptor to release |
| **read** | `ssize_t read(int fd, void *buf, size_t count);` | Bytes read, **can be < count**, **0 = end of file** | -1 | Where to store, max bytes |
| **write** | `ssize_t write(int fd, const void *buf, size_t count);` | Bytes written, **can be < count** | -1 | What to write, how many bytes |
| **lseek** | `off_t lseek(int fd, off_t offset, int whence);` | New offset from the start | `(off_t) -1` | `whence`: `SEEK_SET`, `SEEK_CUR`, `SEEK_END` |

> 🔍 The report's answers are correct. One point worth stressing: `read` and `write` can transfer **fewer bytes than requested** (a *short count*), so robust code loops ([Ch. 11 §11.7](11-file-system-calls.md#short-reads-and-writes-always-loop)).

### Program: create a file only if it doesn't exist, write XML

Requirements: create the file **only if it doesn't exist**, **rw for the owner only**, and use `write()` to put the date, user name, UID and a random 10-character password into it, with tags prefixed by your initials.

The key line:

```c
int fd = open(argv[1], O_WRONLY | O_CREAT | O_EXCL, 0600);
```

- `O_CREAT | O_EXCL`: create, and **fail with `EEXIST`** if it exists. Existence check and creation are **one atomic operation**, so there's no race.
- `0600` = `rw-------`. The umask can only remove bits, so the result stays `0600`.

```bash
$ ./new_user_xml u.xml
u.xml created (174 bytes)
$ ls -l u.xml; stat -c '%A %a %U(%u) %s bytes' u.xml
-rw------- 1 me me 174 Dec 12 21:17 u.xml
-rw------- 600 me(1000) 174 bytes
$ cat u.xml
<AB_nouvel_usager>
  <AB_date>2026-12-12T21:17:30</AB_date>
  <AB_nom>me</AB_nom>
  <AB_uid>1000</AB_uid>
  <AB_password>ra1WvDUQsp</AB_password>
</AB_nouvel_usager>
$ ./new_user_xml u.xml; echo $?             # the file already exists
u.xml: already exists, not overwritten
1
```

#### 🔍 Review of `part-3-4_ADJAKOTAN.c`

This is the strongest of the three. It has `O_CREAT | O_EXCL` with `0600`, a specific message for `EEXIST`, `getpwuid` with a fallback, `snprintf` with a truncation check, and checks on the return values of `write` and `close`. Tested: it produces a correct `-rw-------` file and refuses to overwrite. Possible improvements:

| Point | Why | Fix |
|-------|-----|-----|
| `rand()` seeded with `time ^ pid` | Predictable: anyone who knows roughly when the file was made can regenerate the "password" | `getrandom()` (`<sys/random.h>`) or `/dev/urandom` |
| `write(fd, buf, len) != len` → error | A **short write** isn't an error. Treating it as one is safe, but a loop is more correct | A `writeAll()` loop that retries on `EINTR` |
| On error, the file stays behind, empty | The next run then says "already exists" | `unlink(argv[1])` before exiting on error |
| `localtime()` | Returns `NULL` on failure (not checked), static buffer | `localtime_r()` + check |

[`new_user_xml.c`](code/lab03/new_user_xml.c) applies all four.

### 🔍 Review of `part-3-2_ADJAKOTAN.c`

Correct and clean: it checks `argc`, checks `stat`'s return value with `perror`, and uses `exit(EXIT_FAILURE)`. Small points:

- `ctime()` returns a string **ending in `'\n'`**, and the format adds another, so a blank line is printed. Use `strftime` for your own format.
- The printed time is `st_ctim`, but the label just says *"horodatage"*. Say **which** time ("last status change"), since that's exactly the point of the next question.
- A local variable named `time` hides the `time()` function. Legal, but confusing.
- `%ld` for `st_ino` works on x86-64 because `ino_t` is `unsigned long`. A cast `(unsigned long) sb.st_ino` with `%lu` is portable.

---

## What to remember from Lab 3

- 🗂️ Name (in a **directory**) → **inode** (metadata) → **data blocks**. The inode has no name and no creation time (except `Birth` via `statx`).
- 🔗 **Hard link** = another name for the same inode. **Symlink** = a file containing a path. An inode is freed when **links = 0 and nobody has it open**.
- 🕒 **`ctime` = inode change**, not creation. `mtime` = content, `atime` = read.
- 🎭 New mode = `requested & ~umask`. **Not** a subtraction.
- 🧾 `stat`/`lstat`/`fstat` → `struct stat`. Type with `S_ISDIR()`…, rights with `& 0777`.
- ⚠️ `access()` is for **reporting**. To act, just `open()` and handle `errno` (no TOCTOU).
- 🔢 **File descriptor** = small int. `open` (with `O_CREAT|O_EXCL` for "new only"), `read` (0 = EOF), `write` (may be partial → loop), `lseek`, `close`.
- ✅ Every call returns `-1`/`NULL` on failure: check it, `perror` it.

---

[← Previous: File system calls in C](11-file-system-calls.md) · [Home](README.md) · [Next: Processes, signals and job control →](13-processes-and-job-control.md)
