# 5. Debugging with GDB

[← Previous: From C source to executable](04-compilation-pipeline.md) · [Home](README.md) · [Next: Lab 1 walkthrough →](06-lab01-walkthrough.md)

## TL;DR

- Compile with **`-g`** so GDB knows your **source lines, variable names and types**. Without it GDB only sees machine code.
- Basic loop: `break` → `run` → `next`/`step` → `print` → `continue`.
- `x` examines **raw memory**. `bt` shows the **call stack**. `up`/`frame N` moves in it. `info locals` lists the variables of the selected frame.
- When a program **crashes**, run it in GDB: it stops at the crash, and `bt` tells you **where** and **who called it**.
- A **core dump** is a snapshot of a crashed process's memory. Open it later with `gdb ./prog core`.

All examples use programs from [`code/lab01/`](code/lab01/). The outputs shown are real.

---

## 5.1 Prerequisites: debug symbols (`-g`)

**GDB** (*GNU Debugger*) is installed on (almost) every Linux system (`sudo apt install gdb`). **DDD** (*Data Display Debugger*) is a graphical front-end for it.

To be useful, GDB needs extra information inside the binary, called **debug symbols** (in DWARF format):

- the **name and location of the source file**, to display the code
- the mapping **machine instruction ↔ source line**
- the **names, types and locations of variables**

`-g` tells `gcc` to add them:

```bash
$ gcc -g -Wall -o sentence2words sentence2words.c
```

| | Without `-g` | With `-g` |
|---|---|---|
| `break 17` | ❌ "No symbol table is loaded" | ✅ |
| `list` (show source) | ❌ | ✅ |
| `print i` | ❌ "No symbol table is loaded" | ✅ `$1 = 0` |
| `bt` | Function names only, `?? ()` for some | Functions + **file:line** + arguments |
| DDD source window | **Empty** | Shows the code |

> Use `-g` **during development**. For a release, drop it (or `strip` the binary): it makes the file bigger and reveals your code's structure. Combine with `-O0` (no optimisation) so variables aren't "optimised out".

---

## 5.2 Starting GDB

```bash
$ gdb ./prog                    # load the program (it is NOT running yet)
$ gdb -q ./prog                 # quiet: no banner
$ gdb --args ./prog arg1 arg2   # with command-line arguments
$ gdb ./prog core               # post-mortem: analyse a core dump (5.9)
$ gdb -p 1234                   # attach to an already running process (PID 1234)
```

> 💡 If GDB asks *"Enable debuginfod for this session?"*, answering `n` is fine. To stop the question, put `set debuginfod enabled off` in `~/.gdbinit`.

---

## 5.3 Essential commands

| Command | Short | Does |
|---------|-------|------|
| `run [args] [< file]` | `r` | Start the program (with arguments / input redirection) |
| `break 17` / `break func` / `break file.c:17` | `b` | Set a **breakpoint** |
| `break 17 if i == 5` | | **Conditional** breakpoint |
| `info breakpoints` | `i b` | List breakpoints |
| `delete [n]` / `disable n` | `d` | Remove / disable breakpoint(s) |
| `next` | `n` | Run the next line, **stepping over** function calls |
| `step` | `s` | Run the next line, **going into** function calls |
| `finish` | | Run until the current function **returns** |
| `continue [n]` | `c` | Run until the next breakpoint (`c 6` = ignore it 5 more times) |
| `until 30` | `u` | Run until line 30 (handy to get out of a loop) |
| `print expr` | `p` | Print a variable or expression: `p i`, `p words[2]`, `p *ptr`, `p i*2` |
| `print/x var` | | Print in hexadecimal (`/d` decimal, `/c` char, `/t` binary) |
| `print arr[0]@5` | | Print 5 elements starting at `arr[0]` |
| `display expr` | | Print `expr` **automatically** at each stop |
| `watch var` | | Stop when `var` **changes** (watchpoint) |
| `set var i = 3` | | Change a variable while debugging |
| `x/FMT addr` | | **Examine memory** (5.5) |
| `list [n]` | `l` | Show source around the current line / line n |
| `backtrace` | `bt` | Show the **call stack** (5.6) |
| `frame n` / `up` / `down` | `f` | Select a stack frame |
| `info locals` / `info args` | | Local variables / arguments of the selected frame |
| `info registers` | `i r` | CPU registers |
| `kill` / `quit` | `q` | Stop the program / leave GDB |

> 💡 Press **Enter** on an empty line to repeat the last command (great with `n` and `s`). Use **`tui enable`** (or start with `gdb -tui`) to see the source code in a panel above the prompt.

---

## 5.4 Basic session: watching an array fill up

[`sentence2words.c`](code/lab01/sentence2words.c) splits `"a little step for the man"` into a `words[6][10]` array:

```c
 4  int main(void)
 5  {
 6      char sentence[] = "a little step for the man";
 7      char words[6][10];
 8      int i = 0, j = 0, k = 0;
 9
10      do {
11          if (sentence[i] != ' ')
12              words[j][k++] = sentence[i];
13          else {
14              words[j++][k] = '\0';
15              k = 0;
16          }
17      } while (sentence[i++] != '\0');
```

```
$ gcc -g -o sentence2words sentence2words.c
$ gdb -q ./sentence2words
(gdb) break 17
Breakpoint 1 at 0x124a: file sentence2words.c, line 17.
(gdb) run
Breakpoint 1, main () at sentence2words.c:17
17          } while (sentence[i++] != '\0');

(gdb) print i                         ← a simple variable
$1 = 0
(gdb) print sentence                  ← a char array is printed as a string
$2 = "a little step for the man"
(gdb) print words[0]                  ← one row of the 2D array
$3 = "a\b\000\000\000\000\000\000\000\200"

(gdb) continue 6                      ← skip 5 more stops at this breakpoint
(gdb) print words                     ← the whole 2D array
$4 = {"a\000\000\000\000\000\000\000\000\200", "littl\000\000\000\200",
      "\000\000\000\000\000\000\200\000\000", "\000\000\000\200\000\000\000\000\000",
      "\350\320\377\377\377\177\000\000\006", "\000\000^\000\000\000\000\000\000"}
(gdb) print j
$5 = 1
(gdb) print k
$6 = 5
(gdb) info locals
sentence = "a little step for the man"
words = {...}
i = 6
j = 1
k = 5
```

**What we observe:**

- `words[0]` is `"a"` followed by `\0`: the first word is finished.
- `words[1]` is filling up: `"littl"` so far (`k = 5` characters).
- `words[2..5]` contain **garbage** (`\350\320\377…`): the array is **not initialised**. A local array holds whatever was left in that part of the stack. This is why you must never read memory you haven't written.
- `\000` is the null byte `'\0'`, and `\200` is the byte 0x80 (octal notation).

> 💡 `display words[j]` then `next`, `next`, `next`… shows the current word growing at each step.

---

## 5.5 Examining memory with `x`

```
x/<count><format><size> <address>
```

| Format | | Size | |
|--------|---|------|---|
| `x` | hexadecimal | `b` | byte (1) |
| `d` | decimal | `h` | half-word (2) |
| `c` | character | `w` | word (4) |
| `s` | string | `g` | giant (8) |
| `i` | instruction | | |

```
(gdb) x/26xb &sentence        ← 26 bytes, in hex, from the address of sentence
0x7fffffffd0d0: 0x61 0x20 0x6c 0x69 0x74 0x74 0x6c 0x65     a ␣ l i t t l e
0x7fffffffd0d8: 0x20 0x73 0x74 0x65 0x70 0x20 0x66 0x6f     ␣ s t e p ␣ f o
0x7fffffffd0e0: 0x72 0x20 0x74 0x68 0x65 0x20 0x6d 0x61     r ␣ t h e ␣ m a
0x7fffffffd0e8: 0x6e 0x00                                    n \0
(gdb) x/s sentence            ← same memory, read as a string
0x7fffffffd0d0: "a little step for the man"
(gdb) x/4i $pc                ← the next 4 machine instructions
```

**How to read it:** each line is `address: bytes`. `0x61` is `'a'` in ASCII, `0x20` is a space, `0x00` is the final `'\0'`. That's **25 characters + 1 terminator = 26 bytes**. Addresses starting with `0x7fff…` are on the **stack**.

> `man ascii` shows the ASCII table.

---

## 5.6 The call stack: `bt`, `frame`, `up`, `info locals`

Each function call creates a **stack frame** holding its arguments, local variables and return address. `bt` (*backtrace*) lists the frames, **from the current function (#0) down to `main`**.

Using [`sentence2words_dynamic.c`](code/lab01/sentence2words_dynamic.c), where `main` → `displayWords` → `displayWord`:

```
$ gcc -g -o sentence2words_dynamic sentence2words_dynamic.c
$ gdb -q ./sentence2words_dynamic
(gdb) break displayWord
(gdb) run                      (then type: hello big world)
Breakpoint 1, displayWord (word=0x55555555b050 "hello") at sentence2words_dynamic.c:20
20          printf("%s\n", word);

(gdb) bt
#0  displayWord (word=0x55555555b050 "hello") at sentence2words_dynamic.c:20
#1  0x00005555555552c3 in displayWords (words=0x55555555b030, count=3) at sentence2words_dynamic.c:26
#2  0x0000555555555647 in main () at sentence2words_dynamic.c:84
```

**Reading each line:**

```
#1  0x00005555555552c3  in displayWords (words=0x55555555b030, count=3)  at sentence2words_dynamic.c:26
 │         │                   │               │                                  │
 │         │                   │               └ argument values                  └ file:line of the call
 │         │                   └ function
 │         └ RETURN ADDRESS: where execution resumes in this function when the callee returns
 └ frame number (0 = innermost = currently executing)
```

- **Frame #0** is the **current function**, the one actually running (the CPU's program counter is inside it). It has no return address shown, because it's where we are.
- **Frame #1** is its **caller**: `displayWords` called `displayWord` at line 26, and will continue at `0x…52c3` when `displayWord` returns.
- **Frame #2**: `main` called `displayWords` at line 84.

**Moving in the stack:**

```
(gdb) info args               ← arguments of the selected frame (#0)
word = 0x55555555b050 "hello"
(gdb) up                      ← select the caller (#1)
#1  0x00005555555552c3 in displayWords (words=0x55555555b030, count=3) at sentence2words_dynamic.c:26
26              displayWord(words[i]);
(gdb) info locals             ← locals of displayWords
i = 0
(gdb) frame 2                 ← jump straight to main
(gdb) info locals
count = 3
words = 0x55555555b030
k = 3
...
(gdb) down                    ← back towards #0
```

> `up` / `down` / `frame` only change **which frame you inspect**. The program doesn't move. Use `finish` to really return from the current function.

---

## 5.7 When it crashes

### Crash 1: segmentation fault

[`segfault_demo.c`](code/lab01/segfault_demo.c) writes through a NULL pointer:

```c
void writeValue(int *p, int value) { *p = value; }   /* line 6 */
int main(void) { int *ptr = NULL; ...; writeValue(ptr, 42); }   /* line 13 */
```

```
$ ./segfault_demo
About to crash...
Segmentation fault (core dumped)
$ echo $?
139                                   ← 128 + 11: killed by signal 11 (SIGSEGV)

$ gdb -q ./segfault_demo
(gdb) run
Program received signal SIGSEGV, Segmentation fault.
0x000055555555515f in writeValue (p=0x0, value=42) at segfault_demo.c:6
6           *p = value;
(gdb) bt
#0  0x000055555555515f in writeValue (p=0x0, value=42) at segfault_demo.c:6
#1  0x0000555555555198 in main () at segfault_demo.c:13
(gdb) frame 1
(gdb) info locals
ptr = 0x0                             ← the culprit: NULL passed from main
```

GDB **stops exactly at the faulty line** and shows that `p = 0x0`. Address 0 is never mapped, so the kernel sends **SIGSEGV**.

### Crash 2: heap corruption (`double free or corruption`)

[`crash_demo.c`](code/lab01/crash_demo.c) reproduces a classic bug:

```c
char **words = malloc(count);          /* BUG: count BYTES, not count POINTERS */
/* correct:     malloc(count * sizeof(char *))  → count × 8 bytes on x86-64 */
```

With `count = 6`, the program allocates **6 bytes** but then writes **6 pointers × 8 bytes = 48 bytes**. It overflows the block and **overwrites the metadata** `malloc` keeps next to each block. Later, `free()` finds that metadata corrupted and **aborts**:

```
$ ./crash_demo
double free or corruption (out)
Aborted (core dumped)
$ echo $?
134                                   ← 128 + 6: signal 6 (SIGABRT)

$ gdb -q ./crash_demo
(gdb) run
double free or corruption (out)
Program received signal SIGABRT, Aborted.
(gdb) bt
#0  __pthread_kill_implementation (...) at ./nptl/pthread_kill.c:44
 ...
#4  __GI_abort () at ./stdlib/abort.c:77
 ...
#7  malloc_printerr (str="double free or corruption (out)") at ./malloc/malloc.c:5341
#8  _int_free_merge_chunk (...) at ./malloc/malloc.c:4420
#9  _int_free_chunk (...) at ./malloc/malloc.c:4368
#10 0x0000555555555333 in main () at crash_demo.c:24     ← first frame in OUR code
```

**How to read this backtrace:** frames #0–#9 are inside the **C library** (glibc). Go down to the **first frame in your own file**: `main () at crash_demo.c:24`, which is the `free(words)` line. The crash happens at `free`, but the **bug is earlier**, at the `malloc`. Heap corruption is detected **late**, so you have to trace back to where the memory was written.

> 🔎 **Tool tip:** compile with `-fsanitize=address -g`. AddressSanitizer stops at the **exact line that writes out of bounds** and prints "heap-buffer-overflow … 0 bytes after 6-byte region". You can also use `valgrind ./prog` (install the `valgrind` package).

> Note: in `crash_demo`, the words may not even be printed before the abort. When the output goes to a pipe or file, `stdout` is buffered and the buffer is lost when the process is killed by `abort()`.

### Common crash signals

| Message | Signal | Exit code | Usual cause |
|---------|--------|-----------|-------------|
| `Segmentation fault` | SIGSEGV (11) | 139 | NULL/invalid pointer, out-of-bounds access, stack overflow |
| `Aborted` | SIGABRT (6) | 134 | `abort()`, failed `assert()`, glibc heap check (`double free`, `corruption`) |
| `Floating point exception` | SIGFPE (8) | 136 | **Integer** division by zero |
| `Bus error` | SIGBUS (7) | 135 | Misaligned or invalid memory-mapped access |

---

## 5.8 Core dumps

A **core dump** is a file containing the **memory and registers of a process at the moment it crashed**. "(core dumped)" in the message means the kernel tried to produce one. It lets you analyse a crash **afterwards**, even one you can't reproduce (it happened on a server, or randomly).

### Why is there no `core` file?

Two settings decide whether and where it's written:

**1. The size limit**, which is often **0** by default (= disabled):

```bash
$ ulimit -c
0
$ ulimit -c unlimited        # enable for THIS shell and its children
```

**2. Where the kernel sends it**, set in `core_pattern`:

```bash
$ cat /proc/sys/kernel/core_pattern
```

| Value | Where the core goes | How to open it |
|-------|---------------------|----------------|
| `core` or `core.%p` | A file `core` / `core.<PID>` in the **current directory** | `gdb ./prog core.<PID>` |
| `\|/usr/share/apport/apport …` (**Ubuntu**) | Apport collects it in `/var/lib/apport/coredump/` (when `ulimit -c` allows) | `gdb ./prog /var/lib/apport/coredump/core.<…>.<PID>.<…>` |
| `\|/usr/lib/systemd/systemd-coredump …` (Fedora, Arch, Debian with systemd-coredump) | Stored by systemd | `coredumpctl list` then `coredumpctl gdb <PID>` |

Example on Ubuntu:

```bash
$ ulimit -c unlimited
$ ./segfault_demo
Segmentation fault (core dumped)
$ ls /var/lib/apport/coredump/
core._home_alice_..._segfault_demo.1000.aac6….14872.246724
$ gdb -q ./segfault_demo /var/lib/apport/coredump/core.*segfault_demo*
Core was generated by `/home/alice/.../segfault_demo'.
Program terminated with signal SIGSEGV, Segmentation fault.
#0  0x00005e7f5bd4615f in writeValue (p=0x0, value=42) at segfault_demo.c:6
6           *p = value;
(gdb) bt
#0  0x00005e7f5bd4615f in writeValue (p=0x0, value=42) at segfault_demo.c:6
#1  0x00005e7f5bd46198 in main () at segfault_demo.c:13
```

Want classic `core` files in the current directory instead (until reboot)?

```bash
$ sudo sysctl -w kernel.core_pattern=core.%p
```

> With a core file you can use `bt`, `frame`, `print`, `info locals` and `x`, but not `run`, `next` or `continue`: the process is dead, you're looking at a snapshot.
> Core files can contain **sensitive data** (passwords in memory…). Don't share them carelessly.

---

## 5.9 DDD: the graphical front-end

```bash
$ ddd ./sentence2words
$ ddd ./sentence2words core.12345      # open a core dump
```

| Area | Purpose |
|------|---------|
| **Source window** (centre) | Your code. Right-click a line number → set a breakpoint |
| **GDB console** (bottom) | Type any GDB command |
| **Command Tool** (floating) | Buttons: `Run`, `Next`, `Step`, `Cont`, `Finish`… |
| **Data window** (`View → Data Window`) | Variables displayed as boxes, updated live |
| **Execution window** (`View → Execution Window`) | The program's input/output |

Tips:

- `Source → Display Line Numbers`
- Hover over a variable to see its value. **Double-click** it to add it to the data window. Right-click there to display it in hex or decimal.
- `Data → Display Local Variables` shows all locals at once.
- In the console, `graph display words` adds an expression to the data window (a DDD-specific command).
- ⚠️ To pass **arguments** use `Program → Run…` (F2). The `Run` button of the Command Tool doesn't ask for them.

---

## 5.10 Quick reference

```
START     gdb -q ./prog        gdb --args ./prog a b       gdb ./prog core
RUN       r   r < input.txt    kill   q
BREAK     b 17   b func   b f.c:17   b 17 if i==5   i b   d 1   watch x
STEP      n (over)   s (into)   finish (out)   c (continue)   until 30
LOOK      p x   p/x x   p *ptr   p arr[0]@5   display x   info locals   info args
MEMORY    x/16xb &var   x/s str   x/4i $pc   info registers
STACK     bt   frame 1   up   down
VIEW      list   tui enable
```

---

## Common mistakes

- ❌ Forgetting `-g`: "No symbol table is loaded".
- ❌ Debugging an **old binary**: you edited the `.c` but didn't recompile. GDB warns *"source file is more recent than executable"*.
- ❌ Debugging with `-O2`: lines jump around and variables show `<optimized out>`. Use `-O0 -g`.
- ❌ Looking only at frame #0 of a crash inside glibc. Go down to the **first frame in your code**.
- ❌ Concluding the bug is at the crash line. For heap corruption it's usually **earlier** (a bad `malloc` size, an out-of-bounds write).

---

## Try it yourself

1. In `sentence2words`, set a breakpoint that triggers only when `sentence[i] == ' '`.
2. Watch `k` change with a watchpoint and explain each stop.
3. In `sentence2words_dynamic`, break in `displayWord`, then display the 3rd word of `words` from the `main` frame.
4. Run `crash_demo` compiled with `-fsanitize=address -g`. Which line does it point to?
5. Produce and analyse a core dump of `segfault_demo` on your system.

<details>
<summary>Answers</summary>

1. `break 11 if sentence[i] == ' '`
2. `break main` → `run` → `watch k` → `continue`…: it stops each time `k` is incremented (line 12) or reset to 0 (line 15).
3. `break displayWord` → `run` → `frame 2` → `print words[2]`
4. `crash_demo.c:18`, the line `words[i] = malloc(...)`: "heap-buffer-overflow … WRITE of size 8 … 0 bytes after 6-byte region". Writing the first 8-byte pointer already overflows the 6-byte block.
5. `ulimit -c unlimited` → `./segfault_demo` → find the core using `cat /proc/sys/kernel/core_pattern` → `gdb ./segfault_demo <core>` → `bt`.

</details>

---

[← Previous: From C source to executable](04-compilation-pipeline.md) · [Home](README.md) · [Next: Lab 1 walkthrough →](06-lab01-walkthrough.md)
