# 11. File system calls in C

[← Previous: Files, inodes and links](10-files-inodes-links.md) · [Home](README.md) · [Next: Lab 3 walkthrough →](12-lab03-walkthrough.md)

## TL;DR

- **`stat(path, &sb)`** fills a `struct stat` with the inode's metadata. `lstat` doesn't follow a final symlink; `fstat` works on an open descriptor. Test the type with `S_ISDIR(sb.st_mode)`…
- **`access(path, R_OK|W_OK|X_OK|F_OK)`** answers "may I?" for the **real** UID. Don't use it before `open()`: just try, and handle the error (**TOCTOU** race).
- **`chmod` / `chown`**, **`mkdir` / `rmdir`**, **`link` / `symlink` / `unlink` / `rename`**: return **0**, or **-1 + `errno`**.
- **`open()`** returns a **file descriptor** (small int: 0 = stdin, 1 = stdout, 2 = stderr, then 3, 4…). **`O_CREAT | O_EXCL`** = "create, fail if it exists", atomically.
- **`read` / `write`** may transfer **fewer bytes** than asked: loop. `read` returning **0** = end of file. **`lseek`** moves the offset. **`close`** when done.
- `fopen`/`fread`/`printf` (**stdio**) are a **buffered library layer** on top of these **system calls**.

All programs are in [`code/lab03/`](code/lab03/). The shell-side concepts are in [chapter 10](10-files-inodes-links.md). Outputs are real (Ubuntu, ext4, GCC 15).

---

## 11.1 Two layers: stdio vs system calls

| | **C standard library (stdio)** | **POSIX system calls** |
|---|---|---|
| Functions | `fopen`, `fread`, `fwrite`, `fprintf`, `fgets`, `fclose` | `open`, `read`, `write`, `lseek`, `close` |
| Handle | `FILE *` (a struct in your process) | `int` **file descriptor** (an index into the kernel's table) |
| Buffering | ✅ In your process: few, large system calls | ❌ Each call = a switch into the kernel |
| Portability | Any C system (Windows too) | POSIX (Linux, macOS, BSD) |
| Control | Text-oriented, formatted I/O | Every flag: `O_EXCL`, `O_APPEND`, permissions, non-blocking, pipes, sockets… |
| Header | `<stdio.h>` | `<fcntl.h>` (open, `O_*`), `<unistd.h>` (read, write, close, lseek) |

`fopen` calls `open`, and `fwrite` eventually calls `write`. The `FILE *` just adds a buffer. `fileno(fp)` gives the descriptor behind a `FILE *`.

`strace` shows the system calls a program makes. Here is the copy program from §11.6:

```bash
$ strace -e trace=openat,read,write,close ./mycp /etc/hostname h.copy
openat(AT_FDCWD, "/etc/hostname", O_RDONLY) = 3
openat(AT_FDCWD, "h.copy", O_WRONLY|O_CREAT|O_TRUNC, 0644) = 4
read(3, "myhost\n", 4096)               = 7
write(4, "myhost\n", 7)                 = 7
read(3, "", 4096)                       = 0        ← 0 = end of file
close(3)                                = 0
close(4)                                = 0
write(1, "7 bytes copied\n", 15)        = 15       ← printf, flushed at exit
```

`open()` is implemented with the `openat` system call on modern Linux: `AT_FDCWD` means "relative to the current directory".

---

## 11.2 Reading the inode: `stat()`, `lstat()`, `fstat()`

```c
#include <sys/stat.h>
int stat (const char *path, struct stat *sb);    /* follows symlinks */
int lstat(const char *path, struct stat *sb);    /* describes the link itself */
int fstat(int fd,           struct stat *sb);    /* an already-open file */
/* 0 on success, -1 + errno on error (ENOENT, EACCES, ENOTDIR...) */
```

You provide the `struct stat` (usually a local variable) and pass its **address**. The kernel fills it in.

| Field | Type | Content |
|-------|------|---------|
| `st_dev` | `dev_t` | Device of the filesystem holding the file (`major(st_dev)`, `minor(st_dev)`) |
| `st_ino` | `ino_t` | **Inode number** |
| `st_mode` | `mode_t` | **Type + permissions** (16 bits, see below) |
| `st_nlink` | `nlink_t` | Number of **hard links** |
| `st_uid`, `st_gid` | `uid_t`, `gid_t` | Owner and group (numbers) |
| `st_rdev` | `dev_t` | For a device file: the device it represents |
| `st_size` | `off_t` | Size in bytes (for a symlink: length of the target path) |
| `st_blksize` | `blksize_t` | Preferred I/O size |
| `st_blocks` | `blkcnt_t` | Allocated space, in **512-byte** units |
| `st_atim`, `st_mtim`, `st_ctim` | `struct timespec` | Access, modification, **change** times (`.tv_sec` + `.tv_nsec`). `st_atime` = `st_atim.tv_sec` |

There is **no name** field (names are in directories) and **no creation time** (use `statx()`, §11.2.3).

### Decoding `st_mode`

```
st_mode (octal)   0 1 0 0 6 4 4
                  └─┬─┘ │ └┬┘└┬┘└┬┘
          type ─────┘   │  │  │  └── others  r--  (S_IROTH...)
   setuid/setgid/sticky─┘  │  └───── group   r--  (S_IRGRP...)
                           └──────── owner   rw-  (S_IRUSR, S_IWUSR, S_IXUSR)
```

| Type macro (true if…) | Mask constant | Permission constants | Octal |
|-----------------------|---------------|----------------------|-------|
| `S_ISREG(m)` regular file | `S_IFREG` 0100000 | `S_IRUSR` `S_IWUSR` `S_IXUSR` | 0400 0200 0100 |
| `S_ISDIR(m)` directory | `S_IFDIR` 0040000 | `S_IRGRP` `S_IWGRP` `S_IXGRP` | 0040 0020 0010 |
| `S_ISLNK(m)` symlink | `S_IFLNK` 0120000 | `S_IROTH` `S_IWOTH` `S_IXOTH` | 0004 0002 0001 |
| `S_ISCHR(m)` / `S_ISBLK(m)` devices | | `S_ISUID` `S_ISGID` `S_ISVTX` | 4000 2000 1000 |
| `S_ISFIFO(m)` / `S_ISSOCK(m)` | | `S_IRWXU` = 0700, `S_IRWXG`, `S_IRWXO` | |

```c
if (S_ISDIR(sb.st_mode)) ...                 /* type: use the macro, never == on the whole mode */
if (sb.st_mode & S_IWOTH) ...                /* permission bit: test with & */
printf("%04o\n", sb.st_mode & 07777);        /* permissions only, in octal: 0644 */
```

### The Lab program

[`stat_info.c`](code/lab03/stat_info.c) prints what `stat` prints:

```c
struct stat sb;
if (lstat(path, &sb) == -1) {
    perror(path);
    return -1;
}
printf(" Inode: %lu   Links: %lu\n", (unsigned long) sb.st_ino, (unsigned long) sb.st_nlink);
printf("  Size: %lld bytes\n", (long long) sb.st_size);
printTime("Change", &sb.st_ctim);            /* strftime on localtime_r(&ts->tv_sec) */
```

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

> 💡 Casting to print: `ino_t`, `off_t`, `nlink_t` have different sizes on different systems. Cast to a known type (`(unsigned long)`, `(long long)`) and use the matching format (`%lu`, `%lld`). `-Wformat` warns otherwise.

### Readable dates

| Function | Gives | Note |
|----------|-------|------|
| `ctime(&t)` | `"Fri Oct  2 07:10:26 2026\n"` | Ends with **`\n`**. Static buffer: not thread-safe |
| `localtime_r(&t, &tm)` + `strftime(buf, size, "%Y-%m-%d %H:%M:%S", &tm)` | `"2026-10-02 07:10:26"` | ✅ Your format, your buffer |

### Birth time: `statx()`

`struct stat` has no creation time. Linux's `statx()` (glibc 2.28+) returns one if the filesystem stores it:

```c
#define _GNU_SOURCE
#include <fcntl.h>
#include <sys/stat.h>

struct statx sx;
if (statx(AT_FDCWD, path, AT_SYMLINK_NOFOLLOW, STATX_BTIME, &sx) == 0
    && (sx.stx_mask & STATX_BTIME))          /* the FS really filled it in */
    printf("born at %lld\n", (long long) sx.stx_btime.tv_sec);
```

---

## 11.3 Checking rights: `access()`

```c
#include <unistd.h>
int access(const char *path, int mode);   /* 0 = allowed, -1 + errno = not (or doesn't exist) */
```

| `mode` | Tests |
|--------|-------|
| `F_OK` | The file **exists** (every directory on the path is traversable) |
| `R_OK` | Read allowed |
| `W_OK` | Write allowed |
| `X_OK` | Execute allowed (for a directory: traverse) |

Combine with `|`: `access(p, R_OK | W_OK)` = both. Typical `errno`: `ENOENT` (doesn't exist), `EACCES` (denied, or a directory on the path can't be traversed), `EROFS` (`W_OK` on a read-only filesystem).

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
```

### Why not call `access()` before `open()`?

```c
if (access(path, W_OK) == 0) {      /* ← check  */
    fd = open(path, O_WRONLY);      /* ← use: the file may have CHANGED in between */
}
```

1. **Race condition (TOCTOU, *time of check to time of use*).** Between the two calls, another process can delete, replace or `chmod` the file. In a privileged program this is a classic security hole: an attacker swaps the checked file for a **symlink to `/etc/shadow`** in that gap.
2. **It's redundant.** `open()` performs **the same check itself**, atomically, and reports the same `errno`. Just call `open()` and handle `-1`. This "ask forgiveness, not permission" pattern is shorter **and** correct.
3. **Different identity.** `access()` checks with the **real** UID/GID (who launched the program), while `open()` uses the **effective** UID/GID. In a **setuid** program they differ, so `access()` can say "no" when `open()` would succeed, and the other way round. (That was its original purpose: letting a setuid program ask "would the *user* be allowed?".) `faccessat(…, AT_EACCESS)` checks with the effective IDs instead.

Use `access()` only to **report** or **display** rights, as in this lab.

---

## 11.4 Changing attributes: `chmod`, `chown`, `umask`

```c
#include <sys/stat.h>
int chmod (const char *path, mode_t mode);
int fchmod(int fd,           mode_t mode);
mode_t umask(mode_t mask);                  /* sets the mask, returns the OLD one; never fails */

#include <unistd.h>
int chown (const char *path, uid_t owner, gid_t group);
int fchown(int fd,           uid_t owner, gid_t group);
int lchown(const char *path, uid_t owner, gid_t group);   /* the symlink itself */
```

```c
chmod("script.sh", 0755);                            /* rwxr-xr-x; octal: don't forget the leading 0! */
chmod("secret", S_IRUSR | S_IWUSR);                  /* 0600 with constants */

chown("report.txt", (uid_t) -1, 4);                  /* only the group → adm (GID 4); -1 = "don't change" */

mode_t old = umask(077);                             /* files created from now on: private */
```

The `f…` versions work on an **open descriptor**: no path lookup, and no race with someone renaming the file. Rules (from [chapter 10 §10.5](10-files-inodes-links.md#owners-and-groups-are-numbers)): only the owner can `chmod`; only root can give a file to another user (`EPERM`).

> ⚠️ `chmod(path, 755)` without the leading `0` is **decimal** 755 = octal 1363 = `--wxrw--wt` plus the sticky bit. Always write `0755`.

---

## 11.5 Names: `mkdir`, `link`, `symlink`, `unlink`, `rename`, `rmdir`

All return **0** on success and **-1** with `errno` on error.

| Function | Prototype | Does | Main errors |
|----------|-----------|------|-------------|
| **`mkdir`** | `int mkdir(const char *path, mode_t mode);` | Creates a directory with `mode & ~umask` (with `.` and `..`) | `EEXIST`, `ENOENT` (parent missing), `EACCES` |
| **`link`** | `int link(const char *oldpath, const char *newpath);` | New **hard link** `newpath` to `oldpath`'s inode | `EEXIST`, `EXDEV` (other FS), `EPERM` (directory) |
| **`symlink`** | `int symlink(const char *target, const char *linkpath);` | Creates **symlink** `linkpath` containing `target` (which **needn't exist**) | `EEXIST` |
| **`readlink`** | `ssize_t readlink(const char *path, char *buf, size_t size);` | Reads a symlink's content. Returns its length; **doesn't add `'\0'`** | `EINVAL` (not a link) |
| **`unlink`** | `int unlink(const char *path);` | Removes **one name**. If it was the last one and no one has the file open → inode freed | `EISDIR`, `ENOENT` |
| **`rename`** | `int rename(const char *old, const char *new);` | Moves/renames, **atomically replacing** `new` if it exists (same FS only) | `EXDEV` |
| **`rmdir`** | `int rmdir(const char *path);` | Removes an **empty** directory | `ENOTEMPTY`, `EBUSY` |
| `remove` (stdio) | `int remove(const char *path);` | `unlink` for files, `rmdir` for directories | |

[`file_ops.c`](code/lab03/file_ops.c) runs them all in a `sandbox` directory:

```bash
$ ./file_ops
After mkdir + open + link + symlink:
  sandbox                inode 10894107  links 2
  sandbox/original       inode 10894108  links 2         ← two names...
  sandbox/hard           inode 10894108  links 2         ← ...one inode
  sandbox/soft           inode 10894109  links 1  (symlink)
readlink(sandbox/soft) = "original"

After unlink(original):
  sandbox/original       -> (gone: no such name)
  sandbox/hard           inode 10894108  links 1         ← data still here
  sandbox/soft           inode 10894109  links 1  (symlink)
  open(soft) -> fails: dangling symlink
rmdir(sandbox) while not empty: Directory not empty

sandbox removed
```

**`unlink` on an open file** ([`unlink_open.c`](code/lab03/unlink_open.c)): the name disappears, but the inode lives on until `close()`:

```bash
$ ./unlink_open
unlink done; access("ghost.txt") -> no such file
fstat(fd): inode 10894107, links = 0, size = 11        ← 0 names, still alive
read(fd) -> "still here"
closed: the inode is freed now
```

(Inode 10894107 is reused here: the `sandbox` directory freed it just before.) Programs use this trick for **temporary files** that vanish automatically, even if the program crashes. `tmpfile()` and `open(dir, O_TMPFILE)` do it for you.

---

## 11.6 File descriptors and `open()`

### What a file descriptor is

```
  your process                     kernel (shared by all processes)
  descriptor table                 open file table                   inode table
  ┌───┬──────────┐                 ┌──────────────────────┐
  │ 0 │ ─────────┼──► /dev/pts/0   │                      │
  │ 1 │ ─────────┼──► /dev/pts/0   │                      │
  │ 2 │ ─────────┼──► /dev/pts/0   │                      │
  │ 3 │ ─────────┼───────────────► │ flags: O_RDONLY      │         ┌──────────────┐
  │ 4 │ ─────────┼──┐              │ offset: 4096         ├───────► │ inode 117993 │
  └───┴──────────┘  │              ├──────────────────────┤         └──────────────┘
                    └────────────► │ flags: O_WRONLY|...  │         ┌──────────────┐
                                   │ offset: 0            ├───────► │ inode 108941 │
                                   └──────────────────────┘         └──────────────┘
```

- A **file descriptor** is an **index** into your process's table. `open()` returns the **lowest free** number, so usually **3** for the first file you open.
- Each `open()` creates an entry in the kernel's **open file table**, holding the **access mode** and the **current offset** (where the next `read`/`write` happens).
- 0, 1, 2 are already open at startup: **stdin, stdout, stderr** (`STDIN_FILENO`…). Shell redirections like `2>err.log` just make fd 2 point elsewhere before your program starts.
- `ls -l /proc/<pid>/fd` shows a process's descriptors. `ulimit -n` shows how many it may have (often 1024).

### `open()`

```c
#include <fcntl.h>
int open(const char *path, int flags);
int open(const char *path, int flags, mode_t mode);    /* mode REQUIRED with O_CREAT */
/* returns a descriptor >= 0, or -1 + errno */
```

**Access mode, exactly one of:**

| Flag | Meaning |
|------|---------|
| `O_RDONLY` | Read only |
| `O_WRONLY` | Write only |
| `O_RDWR` | Read and write |

**Plus any of (`|`):**

| Flag | Meaning |
|------|---------|
| `O_CREAT` | Create the file if it doesn't exist (permissions: `mode & ~umask`) |
| `O_EXCL` | With `O_CREAT`: **fail with `EEXIST`** if it already exists. The check and the creation are **one atomic step** |
| `O_TRUNC` | If it exists and is opened for writing, **empty it** (size 0) |
| `O_APPEND` | Every `write` goes **at the end**, atomically (logs written by several processes) |
| `O_CLOEXEC` | Close automatically on `exec()` (Lab 4) |
| `O_NOFOLLOW` | Fail if the last component is a symlink |
| `O_DIRECTORY` | Fail if it's not a directory |

| Shell redirection | Equivalent `open()` |
|-------------------|---------------------|
| `< f` | `open(f, O_RDONLY)` |
| `> f` | `open(f, O_WRONLY \| O_CREAT \| O_TRUNC, 0666)` |
| `>> f` | `open(f, O_WRONLY \| O_CREAT \| O_APPEND, 0666)` |
| `set -o noclobber; > f` | `open(f, O_WRONLY \| O_CREAT \| O_EXCL, 0666)` |

`creat(path, mode)` is an old shortcut for `open(path, O_WRONLY | O_CREAT | O_TRUNC, mode)`.

> ⚠️ **Forgetting `mode` with `O_CREAT`** compiles fine at `-O0`, but the file gets whatever garbage was in that register as its permissions. With optimisation (`-O1` and above), Ubuntu's default `_FORTIFY_SOURCE` turns it into a compile **error** ("open with O_CREAT … needs 3 arguments").

> 💡 **"Create only if it doesn't exist" = `O_CREAT | O_EXCL`.** Never do `if (access(f, F_OK) != 0) open(f, O_CREAT…)`: another process can create the file in between (TOCTOU, §11.3).

### `close()`

```c
int close(int fd);       /* 0, or -1 + errno */
```

It frees the descriptor number for reuse. Always close what you open (a process has a limited number). Check its result when **writing**: on some filesystems (NFS) a delayed write error shows up only here. Never retry `close` after an error: the descriptor is already gone.

---

## 11.7 `read()`, `write()`, `lseek()`

```c
#include <unistd.h>
ssize_t read (int fd, void *buf, size_t count);         /* bytes read: > 0, 0 = END OF FILE, -1 = error */
ssize_t write(int fd, const void *buf, size_t count);   /* bytes written (may be < count), -1 = error */
off_t   lseek(int fd, off_t offset, int whence);        /* new offset from the start, -1 = error */
```

- They work on **bytes**, not strings: no `'\0'` is added or expected. Pass `strlen(s)` to `write` a string. If you want to print what `read` returned as a string, add the `'\0'` yourself.
- Each call **advances the offset** by the number of bytes transferred.

### Short reads and writes: always loop

`read` may return **fewer** bytes than asked: near the end of the file, from a pipe, a terminal or a socket (whatever is available now), or when interrupted by a signal. `write` may also write fewer (disk full, pipe, signal). Robust code **loops**:

```c
/* mycp.c: copy with a 4 KiB buffer */
char buf[4096];
ssize_t n;
while ((n = read(in, buf, sizeof buf)) > 0) {         /* until 0 (EOF) or -1 */
    char *p = buf;
    while (n > 0) {                                   /* write ALL n bytes */
        ssize_t w = write(out, p, (size_t) n);
        if (w == -1) {
            if (errno == EINTR) continue;             /* interrupted before writing anything */
            perror("write"); return 1;
        }
        p += w;
        n -= w;
    }
}
if (n == -1) { perror("read"); return 1; }
```

```bash
$ ./mycp /etc/passwd p.copy && cmp /etc/passwd p.copy && echo identical
2934 bytes copied
identical
```

### `lseek()`: moving the offset

| `whence` | New offset = |
|----------|--------------|
| `SEEK_SET` | `offset` (from the start) |
| `SEEK_CUR` | current + `offset` (can be negative) |
| `SEEK_END` | size + `offset` |

```c
lseek(fd, 0, SEEK_CUR);     /* "where am I?" without moving */
lseek(fd, 0, SEEK_END);     /* jump to the end; the return value = file size */
lseek(fd, 0, SEEK_SET);     /* rewind */
```

[`lseek_demo.c`](code/lab03/lseek_demo.c) writes `ABCDEFGHIJ` then moves around:

```bash
$ ./lseek_demo
after write          : offset = 10
SEEK_SET 3, read     : 'D', offset now 4
SEEK_CUR +2, read    : 'G'
SEEK_END -1, read    : 'J'
file size (SEEK_END) : 10 bytes
with a 1 MiB hole    : st_size = 1048589 bytes, really allocated = 8192 bytes
```

Seeking **past the end** and writing creates a **hole**: the gap reads as zeros but takes **no disk space** (a *sparse file*). `ls -l` shows the size, `du` the space really used. VM disk images and databases rely on this.

Pipes, sockets and terminals **can't seek**: `lseek` fails with `ESPIPE`.

---

## 11.8 A complete pattern

The Lab's XML writer, [`new_user_xml.c`](code/lab03/new_user_xml.c), puts everything together:

```c
int fd = open(argv[1], O_WRONLY | O_CREAT | O_EXCL, 0600);   /* new file only, rw for the owner */
if (fd == -1) {
    if (errno == EEXIST) fprintf(stderr, "%s: already exists, not overwritten\n", argv[1]);
    else                 perror(argv[1]);
    return 1;
}

char buf[512];
int len = snprintf(buf, sizeof buf, "<AB_nouvel_usager>\n  <AB_date>%s</AB_date>\n ...", ...);
if (len < 0 || (size_t) len >= sizeof buf          /* truncated? */
    || writeAll(fd, buf, (size_t) len) == -1) {     /* the write loop above */
    perror("write");
    close(fd);
    unlink(argv[1]);                                /* don't leave a half-written file */
    return 1;
}
if (close(fd) == -1) { perror("close"); return 1; }
```

```bash
$ ./new_user_xml u.xml
u.xml created (174 bytes)
$ ls -l u.xml
-rw------- 1 me me 174 Dec 12 21:17 u.xml
$ cat u.xml
<AB_nouvel_usager>
  <AB_date>2026-12-12T21:17:30</AB_date>
  <AB_nom>me</AB_nom>
  <AB_uid>1000</AB_uid>
  <AB_password>ra1WvDUQsp</AB_password>
</AB_nouvel_usager>
$ ./new_user_xml u.xml; echo $?
u.xml: already exists, not overwritten
1
```

Random password: `rand()` is a predictable pseudo-random generator. Seeded with the time, anyone who knows roughly when the file was made can regenerate it. For anything secret, use the kernel's generator: **`getrandom(buf, n, 0)`** (`<sys/random.h>`) or read `/dev/urandom`.

---

## Common mistakes

- ❌ Not checking for `-1`. Every call in this chapter can fail. Use `perror("what")` and stop or recover.
- ❌ `open(path, O_CREAT | O_WRONLY)` **without** a mode: random permissions.
- ❌ `chmod(path, 644)`: decimal! Write `0644`.
- ❌ `access()` then `open()`: race condition. Just `open()` and check `errno`.
- ❌ Treating one `read()` as "the whole file": loop until it returns 0.
- ❌ `write(fd, s, sizeof s)` with `char *s`: `sizeof` of a **pointer** is 8. Use `strlen(s)`.
- ❌ Printing the buffer from `read` with `%s`: there's no `'\0'`.
- ❌ Mixing `printf` and `write(1, …)` without `fflush(stdout)`: the output comes out of order.
- ❌ Forgetting `close()`: the descriptor table fills up (`EMFILE: Too many open files`).

---

## Try it yourself

1. Write `mytouch FILE`: create the file with `0644` if it doesn't exist, otherwise leave its content alone. Which flags?
2. Write `filesize FILE` in two ways: with `stat` and with `lseek`. Which one works on a file you can't read?
3. Open the same file twice in one program (`fd1`, `fd2`), write `"AAAA"` via `fd1` and `"BB"` via `fd2`. What does the file contain? Why? And with `O_APPEND` on both?
4. What happens if you `read()` from fd 0 in a program started with `< /dev/null`? And with no redirection?
5. In `mycp`, what if `SOURCE` and `DEST` are the same file? (Try it with a copy!) How would you detect it with `stat`?

<details>
<summary>Answers</summary>

1. `open(f, O_WRONLY | O_CREAT, 0644)`, with **no** `O_TRUNC` and no `O_EXCL`, then `close`. (The real `touch` also updates the times with `utimensat`.)
2. `stat(f, &sb)` → `sb.st_size`: it only needs `x` on the directories. `lseek(fd, 0, SEEK_END)` needs `open()` to succeed, so it needs `r` on the file.
3. `"BBAA"`: each `open()` has **its own offset**, both starting at 0, so `fd2` overwrites the first 2 bytes. With `O_APPEND` each write goes to the current end: `"AAAABB"`.
4. With `< /dev/null`: `read` returns **0** at once (end of file). Without redirection: it **waits** for you to type a line, and Ctrl-D gives 0.
5. `O_TRUNC` empties DEST, which is SOURCE, before anything is read: you get an **empty file** (0 bytes copied) and lose the data. Detect it: `stat` both, and refuse if `st_dev` **and** `st_ino` are equal (`cp` does exactly this: "are the same file").

</details>

---

[← Previous: Files, inodes and links](10-files-inodes-links.md) · [Home](README.md) · [Next: Lab 3 walkthrough →](12-lab03-walkthrough.md)
