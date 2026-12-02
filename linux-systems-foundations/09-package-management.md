# 9. Package management

[← Previous: Shell scripting & compilation](08-shell-scripting-and-compilation.md) · [Home](README.md)

## TL;DR

- A **package** is an archive with **files + metadata** (what it is, where to install it, what it depends on).
- Each OS family has its own format: **`.deb`** (Debian/Ubuntu), **`.rpm`** (Red Hat/Fedora), snap, apk…
- A **package manager** installs, removes and updates packages, resolves **dependencies** and checks **integrity**.
- On Debian/Ubuntu: `sudo apt update` (refresh the list), then `sudo apt install <pkg>`.
- Packages come from **repositories**, configured in `/etc/apt/sources.list` and `/etc/apt/sources.list.d/`.

---

## 9.1 What is a package?

A **package** is an archive format for Unix systems. It contains:

- **files and folders** (programs, libraries, config files, docs, or source code)
- **metadata**: name, version, description, **where and how** to install the content, and which **other packages it needs** (its *dependencies*)

> 💡 Analogy: a package is like an IKEA box 📦. It has the parts (files), the instructions (metadata), and a note saying "requires screws from box #42" (dependencies).

## 9.2 Package formats

| Format | Used by |
|--------|---------|
| **DEB** (`.deb`) | **Debian** and derivatives: **Ubuntu**, Linux Mint… |
| **RPM** (`.rpm`) | **Red Hat**, Fedora, CentOS, openSUSE… |
| **SNAP** | Ubuntu (works on other distributions too). Self-contained, with dependencies bundled |
| **APK** | **Android** (and, as a different format, Alpine Linux) |
| **PKG** (`.pkg`) | **macOS** (not to be confused with **DMG**, a disk image that often *contains* a `.pkg`) |
| Flatpak, AppImage | Cross-distribution desktop apps |

## 9.3 Package managers

A **package manager** usually can:

- **install, uninstall and update** packages
- use packages from **different sources**, local or remote
- **check and install dependencies** automatically
- check the **integrity** of a package (that it wasn't corrupted or tampered with), using checksums such as CRC and cryptographic signatures

| Manager | Format | Level | Distributions |
|---------|--------|-------|---------------|
| **APT** (`apt`) | DEB | High level: resolves dependencies, downloads | Debian, Ubuntu |
| **DPKG** (`dpkg`) | DEB | Low level: installs a local `.deb`, **no** dependency resolution | Debian, Ubuntu |
| **DNF** / YUM | RPM | High level | Fedora, RHEL |
| **RPM** (`rpm`) | RPM | Low level | Fedora, RHEL |
| **pacman** | — | High level | Arch Linux |
| **PKG** / Homebrew | PKG / formulae | — | macOS |

Graphical front-ends exist too, e.g. **Synaptic** or **Aptitude** (text UI) for APT/DPKG.

```mermaid
flowchart LR
    R[(Remote repositories<br/>on the internet)] -- apt update<br/>downloads the package list --> C[Local package index]
    C -- apt install X --> D[Resolve dependencies<br/>download .deb files<br/>verify signatures]
    D --> P[dpkg installs<br/>the files]
```

## 9.4 APT commands

| Goal | Command |
|------|---------|
| **Refresh** the list of available packages | `sudo apt update` |
| **Upgrade** all installed packages | `sudo apt upgrade` |
| Upgrade one package | `sudo apt install --only-upgrade <pkg>` |
| **Install** a package | `sudo apt install <pkg>` |
| **Remove** a package (keep its config files) | `sudo apt remove <pkg>` |
| Remove a package **and its config files** | `sudo apt purge <pkg>` |
| Remove dependencies **nobody needs any more** | `sudo apt autoremove` |
| **Search** for a package | `apt search <word>` (or `apt-cache search <word>`) |
| Show a package's details | `apt show <pkg>` |
| List **installed** packages | `apt list --installed` |
| List packages that can be upgraded | `apt list --upgradable` |

> ⚠️ `apt update` does **not** upgrade anything. It only refreshes the list of what's available. **Always run it first**, then `apt upgrade` or `apt install`.

### Typical session

```bash
$ sudo apt update
Hit:1 http://archive.ubuntu.com/ubuntu noble InRelease
Get:2 http://security.ubuntu.com/ubuntu noble-security InRelease [126 kB]
...
12 packages can be upgraded. Run 'apt list --upgradable' to see them.

$ apt search "image viewer" | head
$ apt show htop
Package: htop
Version: 3.3.0-4
Depends: libc6 (>= 2.38), libncursesw6 (>= 6), libnl-3-200, ...
Description: interactive processes viewer

$ sudo apt install htop
The following NEW packages will be installed:
  htop
Do you want to continue? [Y/n] y

$ sudo apt remove htop
$ sudo apt autoremove
```

### Installing a downloaded `.deb`

```bash
$ sudo apt install ./google-chrome-stable_current_amd64.deb   # apt resolves dependencies ✅
$ sudo dpkg -i package.deb                                    # dpkg does NOT ❌
$ sudo apt -f install                                         # …fix missing dependencies afterwards
$ dpkg -l | grep nginx                                        # is nginx installed?
$ dpkg -L nginx                                               # which files did it install?
```

## 9.5 Repositories

The "databases" listing installable packages are called **repositories** (*repos*). APT reads their locations from:

- the file **`/etc/apt/sources.list`**
- the files in **`/etc/apt/sources.list.d/`** (`*.list`, or `*.sources` on recent versions)

They contain:

- **URLs** of **remote repositories** (on the internet)
- **paths** to **local repositories** (e.g. a CD-ROM or a local mirror)

```bash
$ cat /etc/apt/sources.list
#   type  URL                                  release  components
deb http://archive.ubuntu.com/ubuntu/          noble    main restricted universe multiverse
deb http://security.ubuntu.com/ubuntu/         noble-security main restricted
```

| Field | Meaning |
|-------|---------|
| `deb` | Binary packages (`deb-src` = source code) |
| URL | Where to download from |
| `noble` | Distribution release codename |
| `main restricted…` | Sections (free, proprietary drivers, community…) |

> 🔐 Only add repositories you trust. A repository can install **anything** on your system, as root.

## 9.6 Equivalents on other distributions

| Action | Debian/Ubuntu | Fedora/RHEL | Arch | macOS (Homebrew) |
|--------|---------------|-------------|------|------------------|
| Refresh | `apt update` | `dnf check-update` | `pacman -Sy` | `brew update` |
| Install | `apt install x` | `dnf install x` | `pacman -S x` | `brew install x` |
| Remove | `apt remove x` | `dnf remove x` | `pacman -R x` | `brew uninstall x` |
| Upgrade all | `apt upgrade` | `dnf upgrade` | `pacman -Syu` | `brew upgrade` |
| Search | `apt search x` | `dnf search x` | `pacman -Ss x` | `brew search x` |

---

## Common mistakes

- ❌ `apt install` fails with "Unable to locate package": you forgot `sudo apt update`, or the name is wrong (`apt search` it).
- ❌ Using `dpkg -i` and ending up with broken dependencies. Use `sudo apt install ./file.deb`.
- ❌ Interrupting an upgrade (closing the terminal, powering off). Afterwards run `sudo dpkg --configure -a`.
- ❌ "Could not get lock /var/lib/dpkg/lock": another apt/update process is running. **Wait** for it rather than deleting the lock file.
- ❌ Adding random PPAs or repositories from the internet without checking who maintains them.

---

## Try it yourself

1. Refresh your package list and see how many packages can be upgraded.
2. Find the package that provides the `tree` command, install it, and run `tree ~ -L 1`.
3. What is the difference between `apt remove` and `apt purge`?
4. Which files did the `tree` package install?
5. Remove `tree` and every dependency nobody needs any more.

<details>
<summary>Answers</summary>

1. `sudo apt update && apt list --upgradable`
2. `apt search tree` (it's called `tree`) → `sudo apt install tree` → `tree ~ -L 1`
3. `remove` keeps the configuration files (in `/etc`…); `purge` deletes them too.
4. `dpkg -L tree`
5. `sudo apt purge tree && sudo apt autoremove`

</details>

---

[← Previous: Shell scripting & compilation](08-shell-scripting-and-compilation.md) · [Home](README.md) · [Cheatsheet →](CHEATSHEET.md)
