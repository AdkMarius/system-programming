# 8. Shell scripting & compilation

[← Previous: Environment variables](07-environment-variables.md) · [Home](README.md) · [Next: Package management →](09-package-management.md)

## TL;DR

- A **shell script** is a text file full of shell commands, run from top to bottom.
- Run it with `bash script.sh`, **or** make it executable (`chmod +x`) with a **shebang** line (`#!/bin/bash`) and run `./script.sh`.
- Bash has **variables, conditions, loops, functions, arguments** (`$1`, `$@`) and **exit codes** (`$?`).
- The same shebang trick works for any interpreter: Python, Node…
- **C/C++** must be **compiled** to machine code with `gcc`. Use `make` + a `Makefile` for multi-file projects.

---

## Part A: Shells

### 8.1 sh, bash, zsh

On Unix-like systems the **shell** is both the terminal language and a **Command-Line Interpreter**.

| Shell | Path | Notes |
|-------|------|-------|
| **sh** (Bourne shell) | `/bin/sh` | The original Unix shell, by **Stephen Bourne**. Minimal and POSIX standard |
| **bash** (Bourne Again shell) | `/bin/bash` | `sh` + many extras. Default on most **Linux** distributions |
| **zsh** (Z shell) | `/bin/zsh` | `sh` + many extras. Default on **macOS** |

The shell can interpret:

- commands you **type** in the CLI
- **files** containing commands, called **shell scripts**

The language is **imperative** (step-by-step instructions) and supports **variables, conditions, loops, functions, substitutions, comments…**

### 8.2 Two ways to run a script

**1. Pass the file to the interpreter:**

```bash
$ bash /path/to/script.sh
```

**2. Make the file executable, with a shebang:**

- The file needs the **`x` permission** for the user running it.
- The **first line** must be a **shebang**: `#!` followed by the **absolute path of the interpreter**. It tells the kernel which program should run the file.

```bash
#!/bin/bash
echo "Hello from a script!"
```

```bash
$ chmod +x hello.sh
$ ./hello.sh                  # ./ = "in the current directory"
Hello from a script!
```

> 💡 `#!/usr/bin/env bash` is a more portable shebang: it finds `bash` through `PATH`, wherever it's installed.

---

## Part B: Bash essentials

> The course points to [Bash Shell Scripting (Wikibooks EN)](https://en.wikibooks.org/wiki/Bash_Shell_Scripting) and [Programmation Bash (Wikibooks FR)](https://fr.wikibooks.org/wiki/Programmation_Bash). Below is the minimum you need.

### 8.3 Comments and variables

```bash
#!/bin/bash
# This is a comment

name="Alice"            # NO spaces around =
age=30
echo "Hello $name, you are $age"
echo "Braces avoid ambiguity: ${name}_backup"

today=$(date +%F)       # command substitution: store a command's output
echo "Today is $today"

count=$(( age + 5 ))    # arithmetic
echo "In 5 years: $count"
```

| Quotes | Behaviour | Example → output |
|--------|-----------|------------------|
| `"double"` | Variables **are** expanded | `"Hi $name"` → `Hi Alice` |
| `'single'` | Everything is **literal** | `'Hi $name'` → `Hi $name` |

> ✅ **Always quote variables:** `"$file"`. Without quotes, a value with spaces is split into several words.

### 8.4 Arguments and special variables

```bash
#!/bin/bash
# usage: ./greet.sh Alice Bob
echo "Script name: $0"
echo "First argument: $1"
echo "Second argument: $2"
echo "Number of arguments: $#"
echo "All arguments: $@"
```

| Variable | Meaning |
|----------|---------|
| `$0` | Script name |
| `$1` … `$9` | Arguments 1 to 9 |
| `$#` | Number of arguments |
| `$@` | All arguments (use `"$@"` in loops) |
| `$?` | Exit code of the last command (0 = success) |
| `$$` | PID of the current shell |

### 8.5 Reading user input

```bash
read -p "What's your name? " name
echo "Nice to meet you, $name"
```

### 8.6 Conditions

```bash
#!/bin/bash
if [ "$#" -eq 0 ]; then
    echo "Usage: $0 <file>"
    exit 1                              # non-zero = error
fi

file="$1"

if [ -f "$file" ]; then
    echo "$file is a regular file"
elif [ -d "$file" ]; then
    echo "$file is a directory"
else
    echo "$file does not exist"
fi
```

> The spaces inside `[ ... ]` are **required**: `[ -f "$file" ]`, not `[-f "$file"]`.

**Common tests:**

| Files | Strings | Numbers |
|-------|---------|---------|
| `-e f` exists | `"$a" = "$b"` equal | `-eq` equal |
| `-f f` is a file | `"$a" != "$b"` different | `-ne` not equal |
| `-d f` is a directory | `-z "$a"` empty | `-lt` / `-le` less than (or equal) |
| `-r` `-w` `-x` readable/writable/executable | `-n "$a"` not empty | `-gt` / `-ge` greater than (or equal) |

**`case`** for many choices:

```bash
case "$1" in
    start)   echo "Starting..." ;;
    stop)    echo "Stopping..." ;;
    *)       echo "Usage: $0 {start|stop}" ;;
esac
```

### 8.7 Loops

```bash
# for: over a list
for fruit in apple banana kiwi; do
    echo "I like $fruit"
done

# for: over files
for f in *.txt; do
    echo "Processing $f"
done

# for: over numbers
for i in {1..5}; do
    echo "Step $i"
done

# while: as long as a condition is true
n=3
while [ "$n" -gt 0 ]; do
    echo "$n..."
    n=$(( n - 1 ))
done
echo "Go!"

# while read: file line by line
while read -r line; do
    echo "Line: $line"
done < /etc/hostname
```

### 8.8 Functions

```bash
greet() {
    local who="$1"          # 'local' = variable only exists inside the function
    echo "Hello, $who!"
}

is_root() {
    [ "$(id -u)" -eq 0 ]    # a function's exit code = its last command's
}

greet "World"
if is_root; then echo "Running as root"; else echo "Normal user"; fi
```

### 8.9 Safer scripts

Put this right after the shebang:

```bash
set -euo pipefail
# -e : stop at the first command that fails
# -u : error if you use an undefined variable (catches typos)
# -o pipefail : a pipe fails if any command in it fails
```

Debug a script by printing each command before it runs: `bash -x script.sh`.

### 8.10 Complete examples

**Backup script:**

```bash
#!/bin/bash
set -euo pipefail

SOURCE="${1:-$HOME/Documents}"            # 1st argument, or a default value
DEST="$HOME/backups"
STAMP=$(date +%Y-%m-%d_%H-%M)
ARCHIVE="$DEST/backup_$STAMP.tar.gz"

mkdir -p "$DEST"
tar -czf "$ARCHIVE" "$SOURCE"
echo "✅ Backup created: $ARCHIVE ($(du -h "$ARCHIVE" | cut -f1))"

# Keep only the 5 most recent backups
ls -1t "$DEST"/backup_*.tar.gz | tail -n +6 | xargs -r rm --
```

**Disk-space alert:**

```bash
#!/bin/bash
LIMIT=80
usage=$(df / --output=pcent | tail -1 | tr -dc '0-9')

if [ "$usage" -ge "$LIMIT" ]; then
    echo "⚠️  Disk / is ${usage}% full!" >&2     # >&2 = write to stderr
    exit 1
else
    echo "Disk / is at ${usage}%, OK."
fi
```

**Batch-rename files:**

```bash
#!/bin/bash
# rename every .jpeg file to .jpg in the current directory
for f in *.jpeg; do
    [ -e "$f" ] || continue          # skip if no .jpeg file exists
    mv -- "$f" "${f%.jpeg}.jpg"      # ${f%.jpeg} = $f without the .jpeg ending
    echo "Renamed: $f"
done
```

---

## Part C: Other interpreters

Any installed interpreter can run scripts the **same two ways**:

```bash
$ node /path/to/script.js          # 1. pass the file to the interpreter
$ python3 /path/to/script.py
```

```javascript
#!/usr/bin/env node
// 2. shebang + chmod +x
console.log("Hello from Node, PID", process.pid);
```

```python
#!/usr/bin/env python3
import os
print(f"Hello from Python, user {os.environ['USER']}")
```

```bash
$ chmod +x hello.js hello.py
$ ./hello.js
$ ./hello.py
```

---

## Part D: Compilation (C/C++)

### 8.11 Why compile?

Scripts are read by an interpreter at runtime. **C/C++** source code must first be **compiled**: turned into a new file containing **binary machine code**.

- The binary is **platform-specific**: it only runs on the CPU type and OS it was built for.
- When it's loaded into RAM, it makes **system calls** to the kernel directly.
- The binary needs the **`x` permission** to be run.

```mermaid
flowchart LR
    S[hello.c<br/>source] -- preprocess<br/>+ compile --> A[assembly]
    A -- assemble --> O[hello.o<br/>object]
    O -- link with<br/>libraries --> E[hello<br/>executable]
```

### 8.12 `gcc`

Linux uses **GCC** (*GNU Compiler Collection*). The command is `gcc` (or `g++` for C++).

```bash
$ gcc hello.c                      # produces ./a.out
$ gcc -o hello hello.c             # choose the output name
$ gcc -Wall -g -o hello hello.c    # -Wall: show warnings, -g: debug info
$ ./hello
Hello, World!

# multi-file program
$ gcc -c main.c                    # → main.o (compile only)
$ gcc -c utils.c                   # → utils.o
$ gcc -o app main.o utils.o        # link them together
```

### 8.13 `make` and the `Makefile`

For a project with many files compiled in a specific order, use **`make`**, configured by a file called **`Makefile`**. It describes the build order, `gcc` options, variables, directories to create… Best of all, `make` **only recompiles what changed**.

```makefile
# Makefile
CC     = gcc
CFLAGS = -Wall -g
OBJS   = main.o utils.o

# target: dependencies
#<TAB>command          ← must be a real TAB, not spaces!
app: $(OBJS)
	$(CC) $(CFLAGS) -o app $(OBJS)

main.o: main.c utils.h
	$(CC) $(CFLAGS) -c main.c

utils.o: utils.c utils.h
	$(CC) $(CFLAGS) -c utils.c

clean:
	rm -f app $(OBJS)
```

```bash
$ make              # builds the first target (app)
gcc -Wall -g -c main.c
gcc -Wall -g -c utils.c
gcc -Wall -g -o app main.o utils.o
$ make              # nothing changed → nothing to do
make: 'app' is up to date.
$ make clean        # run the "clean" target
```

---

## Common mistakes

- ❌ `name = "Alice"` with spaces. Bash then runs a command called `name`. Write `name="Alice"`.
- ❌ `[$a -eq 1]` without spaces inside the brackets.
- ❌ Unquoted variables: `rm $file` breaks on `my file.txt`. Write `rm "$file"`.
- ❌ `Permission denied` when running `./script.sh`. You forgot `chmod +x`.
- ❌ A script edited on Windows: `/bin/bash^M: bad interpreter`. Convert the line endings with `dos2unix script.sh`.
- ❌ Spaces instead of a **TAB** in a Makefile: `missing separator`.
- ❌ Running `script.sh` without `./`. The current directory is not in `PATH`.

---

## Try it yourself

1. Write `count.sh` that prints how many files (not directories) the directory given as argument contains.
2. Write `guess.sh`: the script picks a number 1–10 (`$(( RANDOM % 10 + 1 ))`) and asks until the user guesses it.
3. Make `count.sh` usable from anywhere by just typing `count.sh`.
4. Compile a C "hello world" with warnings enabled, run it, and check its exit code.

<details>
<summary>Answers</summary>

1. 
   ```bash
   #!/bin/bash
   dir="${1:-.}"
   [ -d "$dir" ] || { echo "Not a directory: $dir" >&2; exit 1; }
   count=$(find "$dir" -maxdepth 1 -type f | wc -l)
   echo "$dir contains $count file(s)"
   ```
2. 
   ```bash
   #!/bin/bash
   secret=$(( RANDOM % 10 + 1 ))
   while true; do
       read -p "Guess (1-10): " g
       if [ "$g" -eq "$secret" ]; then echo "🎉 Correct!"; break
       elif [ "$g" -lt "$secret" ]; then echo "Higher"
       else echo "Lower"; fi
   done
   ```
3. `chmod +x count.sh && mkdir -p ~/bin && mv count.sh ~/bin/`, and make sure `~/bin` is in `PATH` ([chapter 7](07-environment-variables.md)).
4. `gcc -Wall -o hello hello.c && ./hello; echo $?` → `0`

</details>

---

[← Previous: Environment variables](07-environment-variables.md) · [Home](README.md) · [Next: Package management →](09-package-management.md)
