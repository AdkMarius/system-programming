# 7. Environment variables

[← Previous: Memory & processes](06-memory-and-processes.md) · [Home](README.md) · [Next: Shell scripting & compilation →](08-shell-scripting-and-compilation.md)

## TL;DR

- An **environment variable** is a `KEY=value` pair that a **parent process** gives to its **child process**.
- Children **inherit a copy** of their parent's environment. Changes in a child **never** go back to the parent.
- `export NAME=value` sets one for the current shell and its children. `unset NAME` removes it.
- Make it permanent in `~/.bashrc` (you only), or `/etc/environment` and `/etc/profile` (all users).
- **`PATH`** is the most important one: it tells the shell where to look for commands.

---

## 7.1 What is an environment variable?

- It is a variable that a **parent process** places in the memory of its **child process** when creating it. The child **inherits** it.
- It is an alternative to **command-line arguments** for passing information from parent to child.
- It is written as **`KEY=value`** pairs.
- The full list inside a process is called the **process environment**. You can read it in the pseudo-file `/proc/<PID>/environ`.

```
 Parent (bash)                       Child (python script.py)
 ┌─────────────────────┐   fork +    ┌─────────────────────┐
 │ HOME=/home/alice    │   exec      │ HOME=/home/alice    │ ← a COPY
 │ LANG=en_US.UTF-8    │  ───────►   │ LANG=en_US.UTF-8    │
 │ API_URL=http://...  │             │ API_URL=http://...  │
 └─────────────────────┘             └─────────────────────┘
```

```bash
$ cat /proc/$$/environ | tr '\0' '\n' | head -3   # environment of the current shell ($$ = its PID)
SHELL=/bin/bash
HOME=/home/alice
LANG=en_US.UTF-8
```

### Common variables

| Variable | Contains | Example |
|----------|----------|---------|
| `HOME` | Your home directory | `/home/alice` |
| `USER` | Your username | `alice` |
| `PATH` | Directories searched for commands | `/usr/local/bin:/usr/bin:/bin` |
| `SHELL` | Your default shell | `/bin/bash` |
| `PWD` | Current directory | `/home/alice/projects` |
| `LANG` | Language & encoding | `en_US.UTF-8` |
| `EDITOR` | Default text editor | `nano`, `vim` |

---

## 7.2 Where do variables come from? The inheritance chain

On Unix, the kernel starts **one first process, PID 1**, from `/sbin/init`. It runs the start-up scripts and services (*daemons*): session manager, network, GUI, servers…

**Every other process is a child or grandchild of PID 1.**

On modern Linux, `/sbin/init` is a **symlink to systemd**:

```bash
$ ls -la /sbin/init
lrwxrwxrwx 1 root root 20 ... /sbin/init -> /lib/systemd/systemd
```

So variables flow **down** this tree, and each level can add its own:

```mermaid
flowchart TD
    S["systemd (PID 1)<br/>reads /etc/environment<br/>/etc/environment.d/*.conf"] --> L["Login (CLI or GUI)<br/>reads /etc/profile, /etc/profile.d/*.sh<br/>then ~/.profile or ~/.bash_profile"]
    L --> B["Each new interactive bash<br/>reads ~/.bashrc"]
    B --> P["Programs you run<br/>inherit everything above"]
```

### Configuration files

| File | Applies to | Loaded when |
|------|------------|-------------|
| `/etc/environment` | **All** users, all processes started by systemd | System start / login. Format: `KEY=value`, **no** `export`, no scripting |
| `/etc/environment.d/*.conf` | Same (systemd user sessions) | Same. Format: `KEY=value` |
| `/etc/profile` and `/etc/profile.d/*.sh` | **All** users | At **login** (new session), CLI or GUI |
| `~/.profile` or `~/.bash_profile` | **You** | At **login** |
| `~/.bashrc` | **You** | Each time you open a **new interactive shell** (e.g. a new terminal tab), even without a new login |

> ⚠️ So-called **"global" environment variables** are **not shared memory**. Each process gets its **own copy**. Changing a variable in one process doesn't change it anywhere else.

---

## 7.3 Commands

### Display

```bash
$ printenv              # all environment variables
$ env                   # same
$ printenv HOME         # one variable
/home/alice
$ echo $HOME            # one variable, through the shell
/home/alice
$ echo "I am $USER and I live in $HOME"
I am alice and I live in /home/alice
```

### Set and remove (current shell only)

```bash
$ export MAISON="habitants"     # create + export to child processes
$ echo $MAISON
habitants
$ bash -c 'echo "child sees: $MAISON"'
child sees: habitants
$ unset MAISON                  # remove it
$ echo $MAISON
                                # (empty)
```

### `export` vs a plain variable

```bash
$ COLOR=blue                    # shell variable: NOT passed to children
$ bash -c 'echo "[$COLOR]"'
[]
$ export COLOR                  # now it's an environment variable
$ bash -c 'echo "[$COLOR]"'
[blue]
```

### Set a variable for one command only

```bash
$ env MAISON="habitants" /path/to/program     # only this program sees it
$ MAISON="habitants" ./program                # same thing, shorter (bash)
$ LANG=C ls --help                            # run one command in English
```

### Make it permanent

```bash
$ echo 'export EDITOR=nano' >> ~/.bashrc   # add to your config
$ source ~/.bashrc                         # reload now (or close and reopen the terminal)
```

> `source file` (or `. file`) runs the file **inside the current shell**, so its `export`s apply right away. Running `bash file` would apply them in a child shell, which then disappears.

---

## 7.4 `PATH`, the most important variable

When you type `ls`, how does the shell find `/usr/bin/ls`? It searches each directory listed in **`PATH`**, from left to right, separated by `:`.

```bash
$ echo $PATH
/usr/local/bin:/usr/bin:/bin:/usr/sbin:/sbin
$ which python3
/usr/bin/python3
```

**Add your own scripts directory:**

```bash
$ mkdir -p ~/bin
$ echo 'export PATH="$HOME/bin:$PATH"' >> ~/.bashrc
$ source ~/.bashrc
# now any executable script in ~/bin can be run by its name, from anywhere
```

> ⚠️ Always keep `$PATH` in the new value: `PATH="$HOME/bin:$PATH"`. Writing `PATH="$HOME/bin"` **replaces** it, and suddenly `ls`, `cat`… are "command not found". (Fix in that shell: `export PATH=/usr/bin:/bin`.)

---

## 7.5 Real-world use: configuration without hard-coding

Applications read settings from environment variables, so the same code runs in dev and in production:

```bash
$ export DATABASE_URL="postgres://localhost/dev_db"
$ export DEBUG=true
$ python app.py
```

```python
import os
db = os.environ.get("DATABASE_URL")
debug = os.environ.get("DEBUG", "false") == "true"
```

> 🔐 Avoid putting real secrets (passwords, API keys) in files committed to git. Use a `.env` file listed in `.gitignore`, or a secret manager.

---

## Common mistakes

- ❌ Spaces around `=`: `export NAME = value` is wrong. Write `export NAME=value`.
- ❌ Forgetting quotes when the value has spaces: `export MSG="hello world"`.
- ❌ Editing `~/.bashrc` and expecting it to apply in the **already open** terminal. Run `source ~/.bashrc`.
- ❌ Overwriting `PATH` instead of extending it.
- ❌ Expecting a script to change your shell's variables: `./set_vars.sh` runs in a **child**. Use `source set_vars.sh`.
- ❌ Writing `export` in `/etc/environment`. That file only accepts `KEY=value` lines.

---

## Try it yourself

1. Print your `PATH` one directory per line (hint: `tr`).
2. Create a variable `GREETING=hi` that a child `bash -c` can see. Then remove it.
3. Run `date` once in French without changing your settings (hint: `LC_ALL=fr_FR.UTF-8`, if that locale is installed).
4. Make the alias `ll='ls -la'` permanent and load it.
5. Why does `./script.sh` containing `export X=1` not leave `X` set in your terminal?

<details>
<summary>Answers</summary>

1. `echo $PATH | tr ':' '\n'`
2. `export GREETING=hi` → `bash -c 'echo $GREETING'` → `unset GREETING`
3. `LC_ALL=fr_FR.UTF-8 date`
4. `echo "alias ll='ls -la'" >> ~/.bashrc && source ~/.bashrc`
5. The script runs in a **child process**. Its environment is a copy that is destroyed when it exits; children never modify the parent. Use `source script.sh`.

</details>

---

[← Previous: Memory & processes](06-memory-and-processes.md) · [Home](README.md) · [Next: Shell scripting & compilation →](08-shell-scripting-and-compilation.md)
