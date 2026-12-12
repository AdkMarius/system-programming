# 6. Lab 1 walkthrough: getting started with the environment

[← Previous: Debugging with GDB](05-debugging-gdb.md) · [Home](README.md) · [Next: Shell scripting in depth →](07-shell-scripting.md)

Every question of Lab 1, answered and explained. Commands and outputs were run on Ubuntu (kernel 7.x, GCC 15, GDB 17).

**Lab rules:** use the standard GNU tools (**GCC + GDB**) and a text editor (**vi/Emacs/gedit**). **No IDE.**

| Part | Topic | Background chapter |
|------|-------|--------------------|
| 1 | Preparatory work: basic commands | [Chapter 2](02-linux-commands-essentials.md) |
| 2 | System knowledge + logs | [Chapter 2 §2.9–2.10](02-linux-commands-essentials.md#29-know-your-system-lab-1-system-knowledge) |
| 3 | Permission experiments | [Foundations ch. 3](../linux-systems-foundations/03-users-sessions-permissions.md) |
| 4 | Source → assembly → executable | [Chapter 4](04-compilation-pipeline.md) |
| 5 | Basic debugging | [Chapter 5](05-debugging-gdb.md) |
| 6 | Code evolution: dynamic `sentence2words` | This page + [`code/lab01/`](code/lab01/) |
| 7 | Advanced debugging: call stack, crash, core dump | [Chapter 5](05-debugging-gdb.md) |

---

## Part 1: Preparatory work

Read and run the commands of the "Linux – Basic commands" handout, §1 to §3.7: the shell, variables, wildcards, `man`, history, `tty`, `date`, `whoami`, `who`, `hostname`, `uname`, `pwd`, `cd`, `find`, `whereis`, `grep`. All are covered in [chapter 2](02-linux-commands-essentials.md).

---

## Part 2: System knowledge

**Goal:** know the machine you're working on: distribution, kernel, CPU, RAM, motherboard and disk layout.

| Information | Command | Example result |
|-------------|---------|----------------|
| Distribution | `cat /etc/os-release` | `PRETTY_NAME="Ubuntu …"` |
| Kernel | `uname -srv` | `Linux 7.0.0-34-generic #34-Ubuntu SMP PREEMPT_DYNAMIC …` |
| CPU | `lscpu \| grep -E "Model name\|Socket\|Core\|Thread\|Architecture"` | see below |
| RAM | `free -h` or `sudo lshw -C memory \| grep -A 3 'System Memory'` | `size: 16GiB` |
| Motherboard | `sudo lshw -C bus \| grep -A 6 '\*-core'` or `sudo dmidecode -t baseboard` | `vendor: Dell Inc.`, `product: 0N8J4R` |
| Disk layout | `lsblk` (or `lsblk /dev/sda`) | see below |

```
Architecture:          x86_64
Model name:            Intel(R) Core(TM) i7-6820HQ CPU @ 2.70GHz
Thread(s) per core:    2
Core(s) per socket:    4
Socket(s):             1
```

→ **4 physical cores**, **8 logical CPUs** (Hyper-Threading: 2 threads per core).

```
NAME   MAJ:MIN RM   SIZE RO TYPE MOUNTPOINTS
sda      8:0    0 232.9G  0 disk
├─sda1   8:1    0     1G  0 part /boot/efi      ← EFI System Partition (UEFI boot)
└─sda2   8:2    0 231.8G  0 part /              ← root filesystem
```

> 🔐 If you publish your lab report, hide the **serial numbers** that `lshw` / `dmidecode` print.

### System logs

| Question | Answer |
|----------|--------|
| Events of the **current boot** | `journalctl -b` |
| **Kernel** events | `journalctl -k` (or `sudo dmesg`) |
| Follow new events **in real time** | `journalctl -f` |

> ⚠️ The command is spelled **`journalctl`**, all lowercase. Linux is case-sensitive, so `Journalctl` or `journactl` give "command not found".

---

## Part 3: Permission experiments

Starting point (in your home directory):

```bash
$ mkdir tmp
$ chmod 750 tmp                                  # rwx r-x ---
$ cp /etc/passwd /etc/group /etc/hosts tmp
$ mv tmp/hosts tmp/hotes                         # rename
$ chmod 640 tmp/hotes                            # rw- r-- ---
$ cat tmp/hotes                                  # ✅ readable
```

### Step by step

| # | Action | Command | Result |
|---|--------|---------|--------|
| 1 | Remove **r** from the owner on the **file** and read it | `chmod u-r tmp/hotes` → `cat tmp/hotes` | ❌ `cat: tmp/hotes: Permission denied` |
| 2 | Give it back; remove **w** from the owner on the **directory**; delete the file | `chmod u+r tmp/hotes` → `chmod u-w tmp` → `rm tmp/hotes` | ❌ `rm: cannot remove 'tmp/hotes': Permission denied` |
| 3 | Remove **r** on the **directory**; list it | `chmod u-r tmp` → `ls tmp` | ❌ `ls: cannot open directory 'tmp': Permission denied` |
| 4 | Read `hotes` anyway | `cat tmp/hotes` | ✅ **works** |
| 5 | Remove **x** on the **directory**; enter it | `chmod u-x tmp` → `cd tmp` | ❌ `bash: cd: tmp: Permission denied` |
| 6 | Access `~/tmp/hotes` directly | `ls -l tmp/hotes` | ❌ `ls: cannot open file 'tmp/hotes': Permission denied` |
| 7 | Read `hotes` | `cat tmp/hotes` | ❌ `cat: tmp/hotes: Permission denied` |

Restore at the end: `chmod 750 tmp`.

### Explanations

1. **No `r` on the file:** reading a file's **content** requires `r` on **the file**. Being the owner isn't enough. Permissions apply to the owner too, and only root bypasses them.

2. **No `w` on the directory:** deleting a file **does not modify the file**, it removes an **entry** (name → inode) from the **directory**. A directory is a file listing names, so deleting, creating (`touch tmp/new` fails too) and renaming in it all need **`w` on the directory**. The file's own permissions don't matter here.

3. **No `r` on the directory:** `r` on a directory = permission to **read its list of names**. Without it, `ls` can't list the directory.

4. **Why can we still read `hotes`?** Opening `tmp/hotes` doesn't require **listing** `tmp`. It only needs to **go through** `tmp` to find the entry `hotes`, which is the **`x` (traverse) permission** we still have. Combined with **`r` on the file**, reading works. *You can open a file whose name you already know, even in a directory you can't list.*

5. **No `x` on the directory:** `x` on a directory = permission to **traverse** it (enter it, or use it in a path). Without it, `cd` fails.

6. & 7. **No `x` on the directory, so no access to anything inside**, even with `r` on the file. To reach `tmp/hotes` the kernel must **resolve the path** through `tmp`, and that needs `x` on `tmp`. Not even `ls -l` can read the file's inode information.

### Summary

| Directory right | Allows | Without it |
|-----------------|--------|------------|
| **r** | List the names (`ls`) | Can't list; can still open known names (if `x`) |
| **w** | Create, delete, rename entries (needs `x` too) | `rm`, `touch`, `mv` in the directory fail |
| **x** | Enter / traverse (`cd`, reach `dir/file`) | **Nothing inside is reachable**, whatever the file's rights |

> ⚠️ **`chmod -r file` vs `chmod u-r file`:** without `u`/`g`/`o`, `chmod -r` removes `r` for **everyone** (`--w-------`), not just the owner. The lab asks about the owner, so write **`chmod u-r`**.

---

## Part 4: Source, assembly and executable

Full explanations in [chapter 4](04-compilation-pipeline.md). Program: [`welcome.c`](code/lab01/welcome.c).

### The stages

```bash
$ gcc -E welcome.c -o welcome.i     # preprocessing: #include expanded, comments removed
$ gcc -S welcome.i -o welcome.s     # compilation: C → assembly
$ gcc -c welcome.s -o welcome.o     # assembly: → machine code (object)
$ gcc welcome.o -o welcome          # linking: → executable
$ ./welcome
Rexy is welcome you
```

> No need to `chmod +x welcome.c`: a **source** file is never executed. Only the final binary needs `x`, and `gcc` sets it.

### Which architecture does the assembly target?

```bash
$ gcc -dumpmachine
x86_64-linux-gnu
```

**x86-64** (64-bit Intel/AMD). You can tell from the 64-bit registers (`%rbp`, `%rsp`, `%rdi`, `%rax`) and the `q` (quad = 64-bit) suffixes.

### Some instructions explained

```asm
.LC0:
        .string "Rexy is welcome you"   ; directive: store the string, label .LC0 = its address
        .text                           ; directive: what follows is code
        .globl  main                    ; directive: export 'main' so the LINKER can find it
        .type   main, @function         ; directive: 'main' is a function
main:
        pushq   %rbp                    ; prologue: save the caller's frame pointer
        movq    %rsp, %rbp              ; new frame: rbp points to the top of the stack
        leaq    .LC0(%rip), %rax        ; rax = address of the string
        movq    %rax, %rdi              ; rdi = 1st argument
        call    puts@PLT                ; call puts via the PLT (resolved at run time)
        movl    $0, %eax                ; return value 0
        popq    %rbp                    ; epilogue: restore the caller's frame pointer
        ret                             ; return to the caller
```

- Lines starting with `.` are **assembler directives**, not CPU instructions.
- `.globl main` makes `main` visible to the **linker** (so the start-up code can call it).
- GCC replaced `printf("…\n")` with **`puts("…")`**: it's equivalent and faster when there's no format.

### What is linking for?

The compiler produces **one `.o` per source file**, and each `.o` contains **references to symbols it doesn't define**:

```bash
$ nm welcome.o
0000000000000000 T main      ← defined here
                 U puts      ← Undefined: the code of puts is NOT in this file
```

The **linker**:

1. **merges** all the `.o` files into one file
2. **resolves** every undefined symbol: finds `puts` in the C library (`libc.so.6`), or a function in another `.o`
3. adds the **start-up code** (`_start` → `main` → `exit`)
4. produces the final **ELF executable**

Without linking, the program has calls to code that doesn't exist in the file, so it can't run.

### Which executable is produced? What type?

The file **`welcome`** (or `a.out` without `-o`):

```bash
$ file welcome
welcome: ELF 64-bit LSB pie executable, x86-64, version 1 (SYSV), dynamically linked,
         interpreter /lib64/ld-linux-x86-64.so.2, for GNU/Linux 3.2.0, not stripped
$ file setup.exe              # any Windows program
setup.exe: PE32 executable for MS Windows 4.00 (GUI), Intel i386, …
```

Linux uses **ELF**, Windows uses **PE**. `file` identifies them by their **magic number** (`7f 45 4c 46` = `\x7fELF` for ELF, `MZ` for PE), not by the extension.

---

## Part 5: Basic debugging

Program: [`sentence2words.c`](code/lab01/sentence2words.c). Full session in [chapter 5 §5.4](05-debugging-gdb.md#54-basic-session-watching-an-array-fill-up).

```bash
$ gcc -g -o sentence2words sentence2words.c
$ gdb ./sentence2words          # or: ddd ./sentence2words
```

| Task | GDB command | DDD |
|------|-------------|-----|
| Display a variable | `print sentence` → `"a little step for the man"` | Hover / `graph display sentence` |
| Display the array | `print words` / `print words[1]` | `graph display words` |
| Examine memory | `x/26xb &sentence` (26 bytes in hex) · `x/s sentence` | Data → Memory |
| Step through | `next` / `step`, `display words[j]` | Next / Step buttons |

**What you see:** `words` fills **character by character**. The rows not yet written contain **garbage**, because local arrays are not initialised (they hold the stack's leftover bytes).

`x/26xb &sentence` shows the 25 characters of the sentence in ASCII hex (`0x61` = `a`, `0x20` = space…) followed by `0x00`, the string terminator.

### Why can the debugger show variables and source lines?

Because of **`-g`**: it adds **debug symbols** (DWARF) to the binary: the source file name, the instruction ↔ line mapping, and variable names, types and locations.

- **Without `-g`**: GDB says *"No symbol table is loaded"*, `break 17` and `print i` fail, and DDD's source window is **empty**.
- **With `-g`**: the source appears, and you can break on a line and print variables by name.

The debug info doesn't contain a copy of the source: GDB **reads the `.c` file** from the path recorded in the binary. If you move or delete the `.c`, GDB still knows the line numbers but can't show the code.

---

## Part 6: Code evolution

**Requirements:**

1. ✅ The sentence is **typed by the user** and may contain spaces
2. ✅ The word array is sized **dynamically**: neither the number of words nor their length is fixed
3. ✅ All memory is **freed** before the end
4. ✅ Display goes through **two successive functions**

Full solution: [`code/lab01/sentence2words_dynamic.c`](code/lab01/sentence2words_dynamic.c).

### The memory structure

```
 stack                         heap
┌───────────────┐         ┌────────────────────┐
│ char **words ─┼────────►│ words[0] ──────────┼──►"hello\0"   (6 bytes)
└───────────────┘         │ words[1] ──────────┼──►"big\0"     (4 bytes)
                          │ words[2] ──────────┼──►"world\0"   (6 bytes)
                          └────────────────────┘
                           count × sizeof(char *)
                           = 3 × 8 = 24 bytes
```

Two levels of allocation, so two levels of `free` **in reverse order**: first each word, then the array of pointers.

### Key parts

**Reading a line with spaces**: `scanf("%s")` stops at the first space, so use `fgets`:

```c
char sentence[MAX_SENTENCE];
if (fgets(sentence, sizeof sentence, stdin) == NULL) { /* EOF or error */ }
sentence[strcspn(sentence, "\n")] = '\0';   /* fgets keeps the '\n': remove it */
```

**Counting words robustly**: count the **starts of words**, not the spaces. That way `"a   b"` or `"  a b "` still give 2 words:

```c
int countWords(const char *s)
{
    int count = 0, inWord = 0;
    for (; *s != '\0'; s++) {
        if (*s != ' ' && !inWord) { count++; inWord = 1; }
        else if (*s == ' ')       { inWord = 0; }
    }
    return count;
}
```

**Allocating the array of pointers**, with the right size:

```c
char **words = malloc(count * sizeof(char *));    /* count POINTERS (8 bytes each) */
```

**Allocating each word at its exact length:**

```c
words[k] = malloc(len + 1);          /* +1 for '\0' */
memcpy(words[k], start, len);
words[k][len] = '\0';
```

**Two display functions:**

```c
void displayWord(const char *word)          { printf("%s\n", word); }
void displayWords(char **words, int count)  { for (int i = 0; i < count; i++) displayWord(words[i]); }
```

**Freeing:**

```c
void freeWords(char **words, int count)
{
    for (int i = 0; i < count; i++)
        free(words[i]);      /* 1. each word        */
    free(words);             /* 2. the pointer array */
}
```

### Run

```
$ make sentence2words_dynamic
$ ./sentence2words_dynamic
Type a sentence (max 1022 characters)
>> a little   step for  the man
a
little
step
for
the
man
```

### Pitfalls to avoid (seen in first versions)

| Pitfall | Consequence | Fix |
|---------|-------------|-----|
| `malloc(count)` instead of `malloc(count * sizeof(char *))` | Allocates bytes, not pointers → **heap overflow** → `double free or corruption` | Always `n * sizeof(type)`, or `malloc(n * sizeof *words)` |
| Counting words = spaces + 1 | Double spaces or leading/trailing spaces create **empty words** | Count word starts |
| Fixed buffer `char singleWord[128]` to build each word | A word longer than 127 characters **overflows the stack** | Copy directly from the sentence with the exact length |
| `strlen(sentence)` in the loop condition | Recomputed at every iteration (O(n²)); `int` vs `size_t` comparison warning | Compute it once, or walk with a pointer until `'\0'` |
| Not checking `fgets` / `malloc` return values | Crash on empty input (Ctrl+D) or when out of memory | Test against `NULL` |
| Freeing `words` before `words[i]` | The pointers to the words are lost → **memory leak** | Free the inner allocations first |

> ✅ Check for leaks: `valgrind --leak-check=full ./sentence2words_dynamic` (install `valgrind`), or compile with `-fsanitize=address -g`.

---

## Part 7: Advanced debugging

### The call stack

```bash
$ gcc -g -o sentence2words_dynamic sentence2words_dynamic.c
$ gdb ./sentence2words_dynamic
(gdb) break displayWord          # breakpoint in one of the functions
(gdb) run
>> hello big world
(gdb) bt
#0  displayWord (word=0x55555555b050 "hello") at sentence2words_dynamic.c:20
#1  0x00005555555552c3 in displayWords (words=0x55555555b030, count=3) at sentence2words_dynamic.c:26
#2  0x0000555555555647 in main () at sentence2words_dynamic.c:84
(gdb) up                         # go up one level: the caller
#1  … in displayWords (words=0x55555555b030, count=3) at sentence2words_dynamic.c:26
(gdb) info locals                # local variables of the caller
i = 0
```

| Question | Answer |
|----------|--------|
| Which command shows the call stack? | **`bt`** (`backtrace`), also `where` |
| What does each line represent? | One **stack frame**: one function call that hasn't returned yet. It shows the frame number, the **return address** (where that function will resume), the function name, its **arguments**, and the **file:line** where it currently is |
| Current vs calling function? | The **current function** (#0, `displayWord`) is the one **executing now**; the program counter is inside it. The **calling function** (#1, `displayWords`) is **paused** at the line where it made the call (line 26), and will resume at the shown return address when #0 returns. #2 (`main`) called #1 |
| How to show the locals of the selected function? | Select it with `up` / `down` / `frame N`, then **`info locals`** (and `info args` for its arguments) |

### When it crashes

**1. Cause a simple crash.** Two ready-made examples:

- [`segfault_demo.c`](code/lab01/segfault_demo.c): writes through a **NULL pointer** → `Segmentation fault`
- [`crash_demo.c`](code/lab01/crash_demo.c): `malloc(count)` instead of `malloc(count * sizeof(char *))` → `double free or corruption (out)` → `Aborted`

**2. What happens?**

- The NULL write: address 0 isn't mapped in the process's memory. The CPU raises a fault, and the kernel sends **SIGSEGV** (signal 11), which kills the process (exit code 139).
- The heap overflow: the program writes 48 bytes into a 6-byte block and **overwrites malloc's bookkeeping data** stored next to it. At `free()`, glibc detects the inconsistency, prints `double free or corruption`, and calls `abort()` → **SIGABRT** (signal 6), exit code 134. In GDB the backtrace goes through `free → _int_free_merge_chunk → malloc_printerr → abort`, and the first frame in our code is the `free(words)` line. **The crash is at `free`, but the bug is at the `malloc`.**

**3. Why is the core dump generated or not?**

- `ulimit -c` is **0 by default**, which means core files are disabled. Enable them with `ulimit -c unlimited` (for the current shell).
- **Where** the core goes depends on `/proc/sys/kernel/core_pattern`:
  - `core` / `core.%p`: in the current directory
  - **Ubuntu** (`|/usr/share/apport/apport …`): in `/var/lib/apport/coredump/`
  - systemd-coredump: retrieved with `coredumpctl`
- The directory must be writable, and the program must not be setuid.

**4. Analyse the core with GDB:**

```bash
$ ulimit -c unlimited
$ ./segfault_demo
Segmentation fault (core dumped)
$ gdb ./segfault_demo /var/lib/apport/coredump/core.*segfault_demo*     # Ubuntu
$ gdb ./segfault_demo core.12345                                         # classic core_pattern
$ ddd ./segfault_demo core.12345                                         # graphical
Core was generated by `./segfault_demo'.
Program terminated with signal SIGSEGV, Segmentation fault.
#0  writeValue (p=0x0, value=42) at segfault_demo.c:6
6           *p = value;
(gdb) bt
#0  writeValue (p=0x0, value=42) at segfault_demo.c:6
#1  main () at segfault_demo.c:13
```

GDB shows the **signal**, the **exact line**, and the **arguments** (`p=0x0`), all after the program has died. That's why core dumps matter for crashes you can't reproduce.

---

## What to remember from Lab 1

- 🧰 Toolbox: **terminal + vi + gcc + gdb**, no IDE.
- 🔐 On a **directory**: `r` = list, `w` = create/delete entries, `x` = traverse. **`x` is needed to reach anything inside.**
- ⚙️ `gcc` = **preprocess → compile → assemble → link**; `-E`, `-S`, `-c`; output in **ELF** format.
- 🔗 **Linking** resolves undefined symbols (`U puts`) using other `.o` files and libraries.
- 🐞 **`-g`** → GDB knows the source. `break`, `run`, `next`, `print`, `x`, `bt`, `up`, `info locals`.
- 💥 `malloc(n * sizeof(type))`, free inner allocations first, and check return values.
- 🧾 Core dumps: `ulimit -c unlimited`, find them via `core_pattern`, open with `gdb prog core`.

---

[← Previous: Debugging with GDB](05-debugging-gdb.md) · [Home](README.md) · [Next: Shell scripting in depth →](07-shell-scripting.md)
