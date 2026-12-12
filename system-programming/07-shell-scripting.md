# 7. Shell scripting in depth

[← Previous: Lab 1 walkthrough](06-lab01-walkthrough.md) · [Home](README.md) · [Next: A program's environment in C →](08-program-environment-in-c.md)

## TL;DR

- A script is a text file of commands, run **one line at a time** by an interpreter chosen by the **shebang** (`#!/bin/sh`).
- Everything in the shell is **text**. Variables need no declaration: `name=value` (**no spaces** around `=`), read with `$name`.
- A child process only sees the variables you **`export`**. Changes never travel back up to the parent.
- `$#`, `$1`…`$9`, `"$@"`, `$?`, `$$`: number of arguments, the arguments, the exit status of the last command, the PID.
- `if`/`while` test an **exit status** (0 = true), usually the one returned by `test` / `[ ]`.
- **Always quote** `"$var"`. Debug with `sh -x script` (trace) and `sh -n script` (syntax check only).

This chapter follows the course handout "Linux – Le script Shell" and goes further than [Foundations ch. 8](../linux-systems-foundations/08-shell-scripting-and-compilation.md), which you can read first for a gentler start. Examples are tested with **dash** (Ubuntu's `/bin/sh`) and **bash 5.3**.

---

## 7.1 What a shell is

The **shell** (*coquille*) is a **command interpreter**. It is **not part of the kernel**: it's an ordinary program that reads a line, works out what you mean, and asks the kernel to run it. It is both a **command language** and a **programming language** (variables, conditions, loops, functions).

| Shell | Path | Notes |
|-------|------|-------|
| Bourne Shell | `/bin/sh` | The original (Steve Bourne). Today `/bin/sh` is a **POSIX shell**: **dash** on Debian/Ubuntu, bash on Fedora |
| Korn Shell | `/bin/ksh` | Added `$(…)`, `${var#…}`, `select`, arithmetic |
| C-Shell | `/bin/csh` | C-like syntax, **incompatible** with sh scripts |
| Bourne Again Shell | `/bin/bash` | sh + ksh features + history, completion, arrays. Default interactive shell on most Linux |

```bash
$ readlink -f /bin/sh       # which shell really runs your #!/bin/sh scripts?
/usr/bin/dash
```

> 💡 **Rule of thumb:** write `#!/bin/sh` and stick to POSIX syntax for portable scripts. Write `#!/bin/bash` as soon as you use bash-only features (`[[ ]]`, arrays, `select`, `set -o pipefail` in older dash…). A bash-only script started with `sh script` fails in strange ways on Ubuntu.

### Two ways to "program" in shell

**Directly at the prompt.** For a multi-line construct the shell shows a **secondary prompt** (`PS2`, `> `) until the construct is complete:

```bash
$ if test "5" = "5"
> then
>   echo "yes"
> fi
yes
```

**In a script file:**

```bash
$ vi prog                # write the commands, one per line
$ chmod u+x prog         # add the execute right
$ ./prog                 # run it (./ because "." is not in PATH)
$ sh prog                # or: give it to an interpreter explicitly; no x right needed
```

The shell does very little parsing, so it is **strict**: case matters, and **words must be separated by spaces**.

```bash
$ echosalut
sh: 1: echosalut: not found
$ echo salut
salut
```

The first word of a line is an **instruction**, which can be:

| Kind | Example | Check with |
|------|---------|------------|
| External program | `date`, `ls`, `grep` | `type date` → `date is /usr/bin/date` |
| Shell script | `./prog` | |
| Shell **built-in** (keyword or internal command) | `if`, `cd`, `export`, `read` | `type cd` → `cd is a shell builtin` |

---

## 7.2 Script basics

### Comments and shebang

```sh
#!/bin/sh
# This program shows the date (a comment line)
date            # a comment after a command: keep a space before the #
```

`#!` on the **first line** is not a comment: it tells the kernel **which interpreter** runs the file. Without it, the file is run by the shell you launch it from, which may not be the one you wrote it for.

### Debugging a script

| Option | Effect |
|--------|--------|
| `set -x` | Print each command **after** expansion, prefixed with `+` (`PS4`) |
| `set -v` | Print each line **as read**, before expansion |
| `set -n` | Read the commands but **don't run them**: a syntax check |
| `set +x` (etc.) | Turn the option back off |

You can enable them for a **part** of the script only (`set -x` … `set +x`), or for the whole run: `sh -x script.sh`, `bash -x script.sh`.

```bash
$ bash -x ./nb_users.sh
++ cat /etc/password
++ wc -l
cat: /etc/password: No such file or directory
+ NB_USERS=0
+ echo 'pipeline exit status: 0'
pipeline exit status: 0
+ '[' 0 -gt 0 ']'
+ echo 'an error must have occurred'
an error must have occurred
```

`++` = command run inside a `$(…)` (one level deeper). You see each command **with its variables already replaced** (`'[' 0 -gt 0 ']'`), which is usually what reveals the bug.

```bash
$ sh -n bad.sh                 # syntax check without running anything
bad.sh: 2: Syntax error: "then" unexpected
```

> ⚠️ The handout describes `set -n` as "exit immediately on error". That's **`set -e`**. `set -n` means *noexec* (syntax check). See [§7.9](#79-error-handling-exit-status-stderr-set--e-pipefail) for `set -e`.

---

## 7.3 Variables

Names start with a **letter or `_`**, then letters, digits, `_`. Content is **always text**: no types, no declarations. A variable is either **unset** (doesn't exist) or **set** (exists, possibly empty).

```bash
$ nom="Mr Pignon"            # quotes because of the space
$ coul=bleue
$ phrase="$nom has a $coul car"
$ echo phrase                # forgot the $ → the word itself
phrase
$ echo $phrase
Mr Pignon has a bleue car
$ x = 5                      # ❌ spaces around = : runs the command "x" with arguments "=" and "5"
x: command not found
```

> ⚠️ `name=value` is **the only shell syntax where spaces are forbidden**.

### Parameter expansion (substitution)

| Syntax | Returns | If `var` is unset or empty |
|--------|---------|----------------------------|
| `${var}` | Value of `var` | Isolates the name: `"${prix}F"` vs `"$prixF"` (variable `prixF`) |
| `${var:-text}` | Value | **`text`** (default value) |
| `${var:=text}` | Value | `text`, **and assigns it** to `var` |
| `${var:?text}` | Value | Prints `text` on stderr and **exits** the script |
| `${var:+text}` | **`text`** if set and non-empty | Nothing |
| `${#var}` | **Length** of the value | |
| `${var#pat}` / `${var##pat}` | Value minus the **shortest / longest prefix** matching `pat` | |
| `${var%pat}` / `${var%%pat}` | Value minus the **shortest / longest suffix** matching `pat` | |

Without the colon (`${var-text}`, `${var=text}`, `${var?text}`, `${var+text}`), only **unset** triggers the alternative; an **empty** variable counts as set.

```bash
$ f=photo.tar.gz
$ echo ${f#*.}  ${f##*.}  ${f%.*}  ${f%%.*}  ${#f}
tar.gz gz photo.tar photo 12
$ e=                                         # set but empty
$ echo "[${e-def}] [${e:-def}]"
[] [def]
$ echo "${DIR:-/tmp}"                        # very common: default value
/tmp
$ echo ${u:?missing var}; echo after         # in a script: stops here, "after" never runs
sh: 1: u: missing var
```

> 💡 The handout says `${var#…}` and friends are Korn/bash only. They're in **POSIX** and work in dash too. Only bash adds extras like `${var/old/new}` and `${var^^}`.

### Reading input, protecting, deleting

```bash
read first rest          # splits the input on IFS; extra words go into the LAST variable
readonly PI              # lock it: can't be changed or unset until the process ends
readonly                 # list the locked variables
unset name               # delete (back to "unset"); fails on a readonly variable
```

```bash
$ read a b
one two three
$ echo "a=$a b=$b"
a=one b=two three
```

### Visibility: `export`

A script runs in a **new process**. It receives only the **exported** variables of its parent (its *environment*), as a **copy**:

```bash
$ cat prog
#!/bin/sh
echo "var contains: $var"
var=Salut                     # changes the copy only

$ var=Bonjour
$ ./prog
var contains:                 # not exported → unknown to the child
$ export var
$ ./prog
var contains: Bonjour
$ echo $var
Bonjour                       # the child's change never comes back up
```

- `export` with no argument lists the exported variables.
- `VAR=value ./prog` exports a variable **for this one command** only.
- To set variables **in the current shell** from a file, don't run it, **source** it: `. ./config.sh`.

How a C program reads this environment is the subject of [chapter 8](08-program-environment-in-c.md).

### Predefined variables

| Variable | Meaning |
|----------|---------|
| `HOME`, `LOGNAME`, `USER` | Home directory, login name |
| `PWD`, `OLDPWD` | Current / previous directory |
| `PATH` | Where to look for commands, `:`-separated |
| `PS1`, `PS2`, `PS3`, `PS4` | Main prompt, continuation prompt, `select` prompt, `set -x` prefix |
| `IFS` | Field separators (space, tab, newline by default) |
| `SHELL`, `TERM` | Your login shell, your terminal type |
| `RANDOM` | Random number 0–32767 (bash/ksh) |
| `$$` | PID of the current shell (handy for unique temp names: `/tmp/out.$$`) |
| `$!` | PID of the last **background** job |
| `$?` | **Exit status** of the last command |

---

## 7.4 Command substitution

`$(command)` is replaced by **what the command prints** (its stdout), minus trailing newlines. The old syntax uses backquotes: `` `command` ``.

```bash
$ today=$(date +%F)
$ echo "Backup of $today"
Backup of 2026-12-12
$ nb=$(ls /etc | wc -l)
$ echo "Current dir has $(ls | wc -l) entries, inside $(basename "$(pwd)")"   # nesting works with $( )
```

| | `` `cmd` `` | `$(cmd)` |
|---|---|---|
| Nesting | Needs `\`` escaping | ✅ Natural: `$(echo $(pwd))` |
| Readability | `` ` `` looks like `'` | ✅ |
| Portability | Everywhere | **POSIX**: dash, bash, ksh, zsh (only the very old Bourne shell lacks it) |

> ⚠️ `` `date` `` alone on a line **runs the output** of `date` as a command (`Sat: command not found`). Substitution gives you text, and the shell then interprets that text where you put it.

---

## 7.5 Parameters (arguments)

```bash
$ ./script.sh one "two words" three
```

| Variable | Value here |
|----------|-----------|
| `$0` | `./script.sh` (name used to start the script) |
| `$1`, `$2` … `$9`, `${10}` | `one`, `two words`, `three` |
| `$#` | `3` (number of arguments, `$0` not counted) |
| `"$@"` | 3 words: `one` · `two words` · `three` ✅ |
| `"$*"` | **1** word: `one two words three` |
| `$*` / `$@` unquoted | Re-split on spaces: `one` · `two` · `words` · `three` ❌ |

```sh
for a in "$@"; do echo "<$a>"; done      # <one> <two words> <three>
```

> 💡 To pass all arguments on, **always** write `"$@"` with the quotes.

### `shift`, `set --`, `IFS`

```bash
shift            # drop $1: $2 becomes $1, $# decreases by 1
shift 2          # drop two

set -- a "b c" d # REPLACE the positional parameters: $1=a $2="b c" $3=d, $#=3

# IFS controls how the shell (and read) split text into words
$ echo "root:x:0:0:root:/root:/bin/bash" | { IFS=: read user pw uid rest; echo "$user has UID $uid"; }
root has UID 0
```

A typical loop over options:

```sh
while [ $# -gt 0 ]; do
    case "$1" in
        -v) VERBOSE=1 ;;
        -o) OUT="$2"; shift ;;
        *)  FILES="$FILES $1" ;;
    esac
    shift
done
```

---

## 7.6 Quoting: neutralising special characters

The shell gives a special meaning to many characters: `$ * ? [ ] ' " \ ` | & ; < > ( ) # ~` and spaces. Quoting turns that off.

| Quoting | Protects | `$var`, `$(…)` inside? | Example → result |
|---------|----------|------------------------|-------------------|
| `\c` | The **next** character | | `echo \$HOME` → `$HOME` |
| `'…'` | **Everything** | ❌ No | `echo '$HOME *'` → `$HOME *` |
| `"…"` | Everything **except** `$`, `` ` ``, `\` | ✅ Yes | `echo "$HOME *"` → `/home/me *` |

```bash
$ f="my file.txt"
$ ls $f            # ❌ 2 arguments: "my" and "file.txt"
ls: cannot access 'my': No such file or directory
ls: cannot access 'file.txt': No such file or directory
$ ls "$f"          # ✅ 1 argument
my file.txt
```

> ⚠️ **Quote every expansion: `"$var"`, `"$1"`, `"$(cmd)"`**, unless you *want* word splitting and globbing. Most shell bugs are missing quotes. The Lab 2 script in [chapter 9](09-lab02-walkthrough.md#part-4-parameters) breaks exactly like this on a directory name containing a space.

---

## 7.7 Conditions: `test` and `[ ]`

In the shell, **a condition is a command**. `if` and `while` run it and look at its **exit status**: **0 = true**, anything else = false. (The opposite of C!)

`test expr` and `[ expr ]` are the same command. `[` is a command name, so **spaces around `[`, `]` and every operator are mandatory**.

```bash
[ -f "$f" ]     # ✅
[-f "$f"]       # ❌ "[-f: command not found"
```

| Files | True if… | Strings | True if… | Integers | True if… |
|-------|----------|---------|----------|----------|----------|
| `-e f` | exists | `-z s` | empty | `a -eq b` | equal |
| `-f f` | regular file | `-n s` | not empty | `a -ne b` | not equal |
| `-d f` | directory | `s1 = s2` | equal | `a -lt b` | less than |
| `-L f` | symbolic link | `s1 != s2` | different | `a -le b` | ≤ |
| `-r -w -x f` | readable / writable / executable | | | `a -gt b` | greater than |
| `-s f` | size > 0 | | | `a -ge b` | ≥ |

Combine: `!` (not), `-a` (and), `-o` (or) inside `test`. Clearer and safer: combine **commands** with `&&` and `||`:

```sh
[ -f "$f" ] && [ -r "$f" ] && echo "readable file"
[ -d "$dir" ] || mkdir -p "$dir"
```

> ⚠️ `=` compares **strings**, `-eq` compares **integers**. `[ 10 = 10.0 ]` is false; `[ "$a" -gt 0 ]` with `a=abc` is an error (`integer expression expected`).

> 💡 bash has `[[ … ]]` (no word splitting, `&&`/`||`, regex with `=~`) and `(( … ))` for arithmetic. They're not POSIX: use them only in `#!/bin/bash` scripts.

---

## 7.8 Control structures

```sh
# if / elif / else
if [ $# -eq 0 ]; then
    echo "no argument"
elif [ -d "$1" ]; then
    echo "$1 is a directory"
else
    echo "something else"
fi

# case: match against glob patterns; ;; ends each branch
case "$answer" in
    [yY]|[yY]es) echo "OK" ;;
    [nN]*)       echo "Cancelled" ;;
    *)           echo "Please answer yes or no" ;;
esac

# while / until: loop on a command's exit status
i=1
while [ $i -le 3 ]; do
    echo "turn $i"
    i=$((i + 1))
done
until ping -c1 -W1 example.com >/dev/null 2>&1; do sleep 5; done

# for: loop over a list of words
for f in *.c; do
    echo "compiling $f"
done
for i in 1 2 3; do echo $i; done

# infinite loop: true always succeeds (status 0), false always fails (1)
while true; do
    read line || break
    echo "got: $line"
done
```

| Interrupt | Effect |
|-----------|--------|
| `break [n]` | Leave the current loop (or `n` nested loops) |
| `continue [n]` | Go to the next iteration |
| `exit [code]` | End the **script** with an exit status (default: status of the last command) |

### `select`: a menu loop (bash/ksh)

```bash
#!/bin/bash
PS3="Your choice? "
select opt in Start Stop Quit; do
    case "$opt" in
        Start) echo "starting" ;;
        Stop)  echo "stopping" ;;
        Quit)  break ;;
        *)     echo "invalid: $REPLY" ;;
    esac
done
```

```
1) Start
2) Stop
3) Quit
Your choice? 2
stopping
```

---

## 7.9 Error handling: exit status, stderr, `set -e`, `pipefail`

Every command returns an **exit status** (0–255). `$?` holds the last one.

```bash
$ ls /nope; echo $?
ls: cannot access '/nope': No such file or directory
2
$ nosuchcmd; echo $?
nosuchcmd: command not found
127
```

| Status | Usual meaning |
|--------|---------------|
| `0` | Success |
| `1`, `2`… | Error (meaning depends on the command; `2` is often "wrong usage") |
| `126` | Found but **not executable** |
| `127` | **Command not found** |
| `128 + n` | Killed by **signal** n (130 = Ctrl-C/SIGINT, 137 = SIGKILL, 139 = SIGSEGV) |

When a command fails, the script **keeps going** by default. The error message goes to **channel 2 (stderr)**, which you can redirect:

```bash
./script.sh 2>/dev/null        # throw error messages away
./script.sh 2>>errors.log      # append them to a file
./script.sh >out.txt 2>&1      # stdout AND stderr into the same file (order matters)
echo "Error: bad input" >&2    # in YOUR scripts: write errors to stderr, then exit non-zero
```

### Pipelines and `pipefail`

The status of a pipeline `a | b | c` is the status of the **last** command only. A failure earlier in the pipe is **invisible**:

```bash
$ cat /etc/password | wc -l; echo "status=$?"
cat: /etc/password: No such file or directory
0
status=0                       # wc succeeded on empty input → "success"

$ set -o pipefail              # bash, ksh, zsh; recent dash too (check: sh -c "set -o pipefail")
$ cat /etc/password | wc -l; echo "status=$?"
cat: /etc/password: No such file or directory
0
status=1                       # the rightmost FAILED command's status
```

With `pipefail` the **output is the same**: `wc` still prints `0`. Only the **status** changes, so `if`, `&&` and `set -e` can now notice the failure.

### Strict mode for bash scripts

```bash
#!/bin/bash
set -euo pipefail
# -e : exit as soon as a command fails (except inside if/while/&&/|| tests)
# -u : using an unset variable is an error (catches typos like $FIEL)
# -o pipefail : a pipeline fails if any command in it fails
```

---

## 7.10 Functions

```sh
greet() {
    echo "Hello $1, you gave me $# argument(s)"   # $1, $#, "$@" are the FUNCTION's arguments
    return 0                                       # exit status (0–255), not a value
}

greet Alice extra
status=$?
```

- A function returns a **status** with `return n`. To return **data**, `echo` it and capture it: `result=$(myfunc arg)`.
- Variables are **global** by default: a function can modify the caller's variables. bash/dash offer `local x` to avoid this.
- Define a function **before** calling it (the script is read top to bottom).

```bash
$ sh -c 'x=1; f(){ x=2; return 5; }; f; echo "$x $?"'
2 5
```

---

## 7.11 Useful tools inside scripts

| Tool | Use | Example |
|------|-----|---------|
| `$(( ))` | Integer arithmetic (POSIX) | `i=$((i + 1))`, `echo $((7 / 2))` → `3` |
| `expr` | Old-style arithmetic / strings | `expr 3 \* 4` → `12` (`*` must be escaped); `expr length "abc"` → `3` |
| `grep` | Find lines matching a pattern | `grep -c "^$USER:" /etc/passwd` |
| `cut` | Extract columns | `cut -d: -f1,7 /etc/passwd` (login and shell) |
| `sort` | Sort lines | `sort -t: -k3 -n /etc/passwd` (by UID, numeric) |
| `sed` | Edit a stream | `sed 's/old/new/g' file`, `sed -n '5,10p' file` |
| `tr` | Translate / delete characters | `tr 'a-z' 'A-Z'`, `tr -d '\r'`, `tr -s ' '` |
| `wc` | Count lines / words / bytes | `wc -l < file` (just the number) |
| `eval` | Build a command as text, then run it | `eval "echo \$$name"` (variable whose **name** is in `$name`) |
| `printf` | Formatted output, more portable than `echo -e` | `printf '%-10s %5d\n' "$name" "$n"` |
| `tput` / ANSI escapes | Screen control | `tput clear`, `printf '\033[1;31mred\033[0m\n'` |

> ⚠️ `eval` runs **any** text as code. Never `eval` data that came from a user or a file.

> 💡 `$((…))` replaces `expr` in modern scripts: no process started, no escaping. `expr` is still worth recognising in old scripts.

---

## Common mistakes

- ❌ `x = 5`: spaces around `=`. Write `x=5`.
- ❌ `[-f $f]`: `[` and `]` need spaces, and `$f` needs quotes: `[ -f "$f" ]`.
- ❌ Unquoted `$1` / `$var`: breaks on spaces, empty values and `*`.
- ❌ Using `==` or `>` in `[ ]` for numbers. Use `-eq`, `-gt`… (`>` is a **redirection** there: it creates a file!).
- ❌ Expecting a child script to change the parent's variables or directory. Use `. ./script` (source) for that.
- ❌ Writing bash syntax under `#!/bin/sh`: works on Fedora, breaks on Ubuntu (dash).
- ❌ Trusting a pipeline's `$?` without `pipefail`.
- ❌ Error messages on stdout with `exit 0`: callers can't detect the failure.

---

## Try it yourself

1. Write `max.sh` that prints the largest of its integer arguments, and a usage message on stderr (status 2) if there are none.
2. `f=/var/log/syslog.1.gz`. Using only parameter expansion, print `syslog.1.gz`, `/var/log`, and `gz`.
3. What does `./count.sh "a b" c` print for `echo $#`, and for `for x in $*; do echo $x; done`?
4. Why does `cat missing | wc -l && echo OK` print `OK`? Fix it in bash.
5. Write a function `is_number` that returns 0 if `$1` contains only digits (hint: `case`).

<details>
<summary>Answers</summary>

1.
```sh
#!/bin/sh
[ $# -eq 0 ] && { echo "Usage: $0 N..." >&2; exit 2; }
max=$1; shift
for n in "$@"; do [ "$n" -gt "$max" ] && max=$n; done
echo "$max"
```
2. `${f##*/}` → `syslog.1.gz`; `${f%/*}` → `/var/log`; `${f##*.}` → `gz`.
3. `$#` = `2`. The unquoted `$*` loop prints `a`, `b`, `c` on 3 lines: the quotes were lost. With `"$@"` you'd get `a b` and `c`.
4. The pipeline's status is `wc`'s (0). Fix: `set -o pipefail` before it.
5.
```sh
is_number() {
    case "$1" in
        ''|*[!0-9]*) return 1 ;;
        *)           return 0 ;;
    esac
}
is_number 42 && echo yes
```

</details>

---

[← Previous: Lab 1 walkthrough](06-lab01-walkthrough.md) · [Home](README.md) · [Next: A program's environment in C →](08-program-environment-in-c.md)
