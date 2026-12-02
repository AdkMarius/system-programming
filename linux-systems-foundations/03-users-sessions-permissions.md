# 3. Users, sessions & permissions

[← Previous: Kernel & drivers](02-kernel-and-drivers.md) · [Home](README.md) · [Next: The filesystem →](04-filesystem.md)

## TL;DR

- Linux is **multi-user**. Every user has a **UID**, and every group has a **GID**. The admin is **root** (UID 0).
- A **session** is the time between **login** and **logout**. During it, your permissions decide what you can do.
- Every file has an **owner (u)**, a **group (g)** and **others (o)**, each with **read (r)**, **write (w)** and **execute (x)** rights.
- `chmod 740 file` = owner `rwx`, group `r--`, others `---`. Each digit is 3 bits: r=4, w=2, x=1.
- On a **directory**, `r` = list its contents, `w` = create/delete files in it, `x` = enter it (`cd`).

---

## Part A: Users

### 3.1 Key facts

- Unix-like OSes are **multi-user**: many people (and programs) share one machine.
- A user is **not necessarily a human**. Many users exist only to run a service, e.g. `www-data` for a web server or `mysql` for a database. This keeps services isolated from each other.
- At installation, a **superuser** (administrator) account called **`root`** is created. It has unlimited rights.
- Each user has a unique **UID** (*User IDentifier*). root is always **UID 0**.
- Each user belongs to **at least one group**. Each group has a unique **GID** (*Group IDentifier*).

### Where this is stored

```bash
$ grep alice /etc/passwd
alice:x:1001:1001:Alice,,,:/home/alice:/bin/bash
#  │   │  │    │     │         │          └ default shell
#  │   │  │    │     │         └ home directory
#  │   │  │    │     └ full name / comment
#  │   │  │    └ primary GID
#  │   │  └ UID
#  │   └ password placeholder (real hashes are in /etc/shadow, root-only)
#  └ username

$ grep developers /etc/group
developers:x:1005:alice,bob
```

### 3.2 Managing users and groups

These commands need admin rights, hence `sudo` (explained below).

| Goal | Command |
|------|---------|
| Create a user | `sudo adduser <username>` |
| Create a group | `sudo addgroup <groupname>` |
| Add a user to an existing group | `sudo usermod -aG <groupname> <username>` |
| Delete a user | `sudo deluser <username>` |
| Delete a group | `sudo delgroup <groupname>` |
| Change a password | `passwd` (yours) or `sudo passwd <username>` |
| See a user's groups | `groups <username>` |

Example:

```bash
$ sudo addgroup developers
$ sudo adduser bob                    # asks for a password and some details
$ sudo usermod -aG developers bob
$ groups bob
bob : bob developers
```

> ⚠️ **Always use `-aG` together.** `usermod -G developers bob` without `-a` (*append*) **removes bob from all his other groups**.

> `adduser`/`deluser` are friendly Debian/Ubuntu scripts. On other distributions use the lower-level `useradd`/`userdel`/`groupadd`.

---

## Part B: Sessions

### 3.3 What is a session?

- A session **starts** when the OS authenticates you: **login**.
- A session **ends** when you are no longer authenticated: **logout**.
- During the session, your **permissions** allow or forbid:
  - certain **system calls**
  - **reading, writing or executing** files and directories

The OS's session management system handles **user accounts**, **groups**, and **permissions** on the filesystem.

### 3.4 Session commands

```bash
# Log in: enter your login (username) and password

$ whoami              # which user am I?
alice

$ id                  # my UID, GID and all my groups
uid=1001(alice) gid=1001(alice) groups=1001(alice),27(sudo),1005(developers)

$ users               # who is logged in (short)
alice bob

$ who                 # who is logged in (detailed)
alice    tty2         2026-12-01 08:12
bob      pts/0        2026-12-01 09:30 (192.168.1.20)

$ exit                # log out of this session / close this shell
```

### 3.5 Becoming another user: `su` and `sudo`

| Command | What it does |
|---------|--------------|
| `su - <username>` | Opens a **new shell as `<username>`** (asks for **their** password) |
| `su -` or `su` | Opens a **new shell as root** (asks for **root's** password) |
| `sudo <command>` | Runs **one command** as root (asks for **your** password) |
| `sudo -u <user> <command>` | Runs one command as another user |
| `sudo su` or `sudo -i` | Opens a root shell using **your** password |

```bash
$ sudo -u john whoami
john
$ sudo apt update        # run one admin command
$ sudo -i                # root shell; the prompt changes from $ to #
# whoami
root
# exit
```

**Who can use `sudo`?** Only users in the **sudoers** list, usually through the group `sudo` (Debian/Ubuntu) or `wheel` (Fedora/Arch). On many distributions the root password is disabled, so `sudo` is the only way to get admin rights.

```bash
$ sudo usermod -aG sudo bob   # give bob sudo rights (he must log out and in again)
```

> 💡 Prefer `sudo <command>` over staying in a root shell. You only use full power when you need it, and every `sudo` use is logged.

---

## Part C: Permissions & rights

### 3.6 Owner, group, others

Every file **and** directory has:

- an **owner** (`u` for *user*): by default, the user who created it
- a **group** (`g`): by default, the creator's main group
- everyone else, called **others** (`o`)

Only the **owner** or **root** can change a file's owner or group. In practice, changing the owner requires root.

### 3.7 Read, write, execute

| Right | On a **file** | On a **directory** |
|-------|---------------|--------------------|
| **r** read | Read its content (`cat file`) | **List** the names inside (`ls dir`) |
| **w** write | Modify its content (edit, empty, overwrite) | **Create, delete, rename** entries inside |
| **x** execute | Run it as a program or script | **Enter** it and reach things inside (`cd dir`, `cat dir/file`) |

> 🔑 **Deleting a file is a right on the *directory*, not on the file.** If you have `w` + `x` on a directory, you can delete a file in it even if the file itself is read-only.

### 3.8 Reading `ls -l`

```bash
$ ls -l
-rwxr-x---  1 alice developers  2048 Dec  1 10:00 deploy.sh
drwxr-xr-x  2 alice alice       4096 Dec  1 09:00 photos
```

```
 -   rwx   r-x   ---   1  alice  developers  2048 ... deploy.sh
 │   └┬┘   └┬┘   └┬┘      └─┬─┘  └───┬────┘
 │    │     │     │         │        └ group
 │    │     │     │         └ owner
 │    │     │     └ others: no rights
 │    │     └ group: read + execute
 │    └ owner: read + write + execute
 └ type: - file, d directory, l symbolic link
```

### 3.9 Changing permissions with `chmod`

#### Symbolic mode (letters)

`chmod <who><operator><rights> <file>`

- **who**: `u` (owner), `g` (group), `o` (others), `a` (all three)
- **operator**: `+` add, `-` remove, `=` set exactly
- **rights**: `r`, `w`, `x`

```bash
$ chmod u+x script.sh          # owner can now execute
$ chmod go-w report.txt        # remove write for group and others
$ chmod a+r notes.txt          # everyone can read
$ chmod u=rwx,g=rx,o= app      # owner rwx, group r-x, others nothing
```

#### Octal mode (numbers)

Permissions are stored in the file's **inode** as **3 groups of 3 bits**. Each right is worth a number:

| r | w | x |
|---|---|---|
| 4 | 2 | 1 |

Add them up for each of u, g, o:

| Bits | Rights | Value |
|------|--------|-------|
| 111 | `rwx` | 4+2+1 = **7** |
| 110 | `rw-` | 4+2 = **6** |
| 101 | `r-x` | 4+1 = **5** |
| 100 | `r--` | **4** |
| 000 | `---` | **0** |

So `chmod 740 file` means:

```
  7      4      0
 rwx    r--    ---
owner  group  others
```

It is the same as `chmod u=rwx,g=r,o= file`.

**Values you will see all the time:**

| Mode | Meaning | Typical use |
|------|---------|-------------|
| `644` | `rw-r--r--` | Normal files |
| `755` | `rwxr-xr-x` | Programs, scripts, directories |
| `600` | `rw-------` | Private files (SSH keys, secrets) |
| `700` | `rwx------` | Private directories, e.g. `~/.ssh` |
| `777` | `rwxrwxrwx` | ⚠️ Everyone can do everything. Almost never a good idea |

Apply to a whole directory tree with `-R`: `chmod -R 755 mydir`.

### 3.10 Changing owner and group with `chown`

```bash
$ sudo chown bob report.txt               # new owner
$ sudo chown bob:developers report.txt    # new owner and group
$ sudo chown :developers report.txt       # group only (same as chgrp)
$ sudo chown -R alice:alice /srv/site     # recursive
```

### 3.11 Going further: default permissions (`umask`)

New files don't get `777`. The **umask** removes bits:

```bash
$ umask
0022
$ touch f; mkdir d; ls -ld f d
-rw-r--r-- ... f     # 666 - 022 = 644
drwxr-xr-x ... d     # 777 - 022 = 755
```

---

## Common mistakes

- ❌ `chmod 777` to "fix" a permission error. It opens the file to everyone. Find **who** needs **which** right instead.
- ❌ `usermod -G group user` without `-a`: the user loses all their other groups.
- ❌ Adding yourself to a group and expecting it to work immediately. Group changes apply at the **next login** (or run `newgrp <group>`).
- ❌ Giving `r` but not `x` on a directory. You can see the file names, but you can't open the files inside.
- ❌ Working as root all the time. One typo (`rm -rf / tmp` instead of `rm -rf /tmp`) can destroy the system.

---

## Try it yourself

1. Write the octal mode for `rw-r-----`.
2. What does `chmod 751 dir` allow "others" to do with `dir`?
3. Create a file `secret.txt` that only you can read and write.
4. Create user `bob`, add him to group `devs`, and check it.

<details>
<summary>Answers</summary>

1. `640` (rw- = 6, r-- = 4, --- = 0)
2. `1` = `--x`: others can **enter** the directory and open files whose names they already know, but **cannot list** it.
3. `touch secret.txt && chmod 600 secret.txt`
4. 
   ```bash
   sudo addgroup devs
   sudo adduser bob
   sudo usermod -aG devs bob
   groups bob
   ```

</details>

---

[← Previous: Kernel & drivers](02-kernel-and-drivers.md) · [Home](README.md) · [Next: The filesystem →](04-filesystem.md)
