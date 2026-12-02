# 4. From C source to executable

[← Previous: The vi / Vim editor](03-vi-vim-editor.md) · [Home](README.md) · [Next: Debugging with GDB →](05-debugging-gdb.md)

## TL;DR

- `gcc -o prog prog.c` hides **4 stages**: **preprocessing** (`.c` → `.i`), **compiling** (`.i` → `.s` assembly), **assembling** (`.s` → `.o` machine code), and **linking** (`.o` + libraries → executable).
- Stop after each stage with `gcc -E`, `gcc -S` and `gcc -c`.
- Linux executables and object files use the **ELF** format; Windows uses **PE**. Check with `file`.
- Most programs are **dynamically linked**: the C library (`libc.so.6`) is loaded at run time by `ld-linux.so`. See it with `ldd`.
- Always compile with **`-Wall -Wextra`** (warnings) and, during development, **`-g`** (debug info).

---

## 4.1 Prerequisites: a development environment

To compile you need the **compiler**, the **standard libraries**, the **header files** (`.h`), the **assembler**, the **linker**… Distributions bundle all of this in a **meta-package**: a package that only depends on a coherent set of other packages.

| Distribution | Command |
|--------------|---------|
| Debian / Ubuntu | `sudo apt install build-essential` |
| Fedora / RHEL | `sudo dnf group install "Development Tools"` |
| Mageia | `urpmi task-c-devel` |
| Arch | `sudo pacman -S base-devel` |

```bash
$ gcc --version
gcc (Ubuntu 15.2.0-16ubuntu1) 15.2.0
```

---

## 4.2 The 4 stages

```mermaid
flowchart LR
    C["welcome.c<br/>C source"] -->|"1 preprocessor<br/>gcc -E"| I["welcome.i<br/>expanded C"]
    H["stdio.h<br/>headers"] -.-> I
    I -->|"2 compiler<br/>gcc -S"| S["welcome.s<br/>assembly"]
    S -->|"3 assembler<br/>gcc -c"| O["welcome.o<br/>object (machine code)"]
    O -->|"4 linker<br/>gcc"| E["welcome<br/>ELF executable"]
    L["libc, other .o<br/>libraries"] -.-> E
```

Example program, [`code/lab01/welcome.c`](code/lab01/welcome.c):

```c
#include <stdio.h>

int main(void)
{
    /* display a welcome message */
    printf("Rexy is welcome you\n");
    return 0;
}
```

All 4 stages in one go:

```bash
$ gcc -o welcome welcome.c      # without -o the result is called a.out
$ ./welcome
Rexy is welcome you
```

Step by step (or run `make stages` in `code/lab01/`):

```bash
$ gcc -E welcome.c -o welcome.i     # 1. preprocess
$ gcc -S welcome.i -o welcome.s     # 2. compile to assembly
$ gcc -c welcome.s -o welcome.o     # 3. assemble to an object file
$ gcc welcome.o -o welcome          # 4. link into an executable
```

| Option | Stops after | Produces |
|--------|-------------|----------|
| `-E` | Preprocessing | Expanded C (to stdout, or `-o file.i`) |
| `-S` | Compilation | `.s` assembly |
| `-c` | Assembly | `.o` object file |
| *(none)* | Linking | Executable |
| `-save-temps` | Nothing: runs everything **and keeps** `.i`, `.s`, `.o` | All of them |

> ⚠️ **Correction to the course handout:** it says `gcc -c welcome.i` produces the `.s` file and `gcc welcome.s` produces the `.o`. In fact **`-S`** produces `.s`, **`-c`** produces `.o`, and `gcc welcome.s` with no option goes all the way to an executable (`a.out`).

---

## 4.3 Stage 1: preprocessing (`gcc -E`)

The **preprocessor** works on the text before real compilation:

- **removes comments** (`//` and `/* */`)
- executes **directives** starting with `#`:
  - `#include <stdio.h>` → **pastes** the whole header file in place
  - `#define MAX 1024` → replaces every `MAX` with `1024`
  - `#if`, `#ifdef`, `#ifndef`, `#else`, `#elif`, `#endif` → conditional compilation
  - also `#undef`, `#error`, `#pragma`, `#line`

```bash
$ wc -l welcome.c welcome.i
   8 welcome.c
 846 welcome.i              ← the 7 lines became 846: stdio.h and everything it includes
$ tail -7 welcome.i
# 3 "welcome.c"             ← "line markers": where each part came from
int main(void)
{
                            ← the comment is gone
    printf("Rexy is welcome you\n");
    return 0;
}
```

The `.i` file has 2 parts: the **contents of the headers** (function prototypes such as `extern int printf(const char *, ...);`, types, macros), then **your code** without its comments.

> 💡 The preprocessor doesn't check C syntax in depth. Syntax errors are found at the next stage.

---

## 4.4 Stage 2: compiling to assembly (`gcc -S`)

The **compiler** checks the C syntax and types, optimises, and translates to **assembly** for a **target architecture**. By default that is the machine running `gcc`:

```bash
$ gcc -dumpmachine
x86_64-linux-gnu            ← CPU x86-64 · OS Linux · GNU toolchain
$ echo $MACHTYPE
x86_64-pc-linux-gnu
```

Cross-compiling (`-m32`, `-march=…`, or a cross-compiler such as `aarch64-linux-gnu-gcc`) produces code for another CPU.

### Reading `welcome.s` (x86-64, AT&T syntax)

```asm
        .file   "welcome.c"
        .section .rodata                ; read-only data section
.LC0:                                   ; a LABEL = a name for an address
        .string "Rexy is welcome you"   ; the string (newline removed, see below)
        .text                           ; code section
        .globl  main                    ; 'main' is visible to the LINKER
        .type   main, @function         ; 'main' is a function
main:
        endbr64                         ; security marker (Intel CET), harmless
        pushq   %rbp                    ; save caller's frame pointer on the stack
        movq    %rsp, %rbp              ; our frame starts here: rbp = rsp
        leaq    .LC0(%rip), %rax        ; rax = address of the string
        movq    %rax, %rdi              ; rdi = 1st argument of the call
        call    puts@PLT                ; call puts() through the PLT (dynamic link)
        movl    $0, %eax                ; return value 0 goes in eax
        popq    %rbp                    ; restore caller's frame pointer
        ret                             ; return to the caller
```

**Directives vs instructions:**

- Lines starting with **`.`** (`.text`, `.globl`, `.string`, `.cfi_*`) are **directives for the assembler**, not CPU instructions. They describe sections, symbols and debugging/unwind information.
- The others (`pushq`, `movq`, `call`…) are **instructions** the CPU will run.

**Key instructions and registers:**

| Element | Meaning |
|---------|---------|
| `%rsp` | **Stack pointer**: top of the stack |
| `%rbp` | **Base/frame pointer**: start of the current function's stack frame |
| `%rdi`, `%rsi`, `%rdx`, `%rcx`, `%r8`, `%r9` | Registers for the 1st to 6th **arguments** of a function (System V calling convention) |
| `%rax` / `%eax` | **Return value** (`eax` = its lower 32 bits) |
| `%rip` | **Instruction pointer** (the *program counter*): address of the next instruction |
| `push` / `pop` | Put on / take off the stack |
| `mov src, dst` | Copy (**AT&T order: source first, destination second**) |
| `lea` | Compute an address (*load effective address*) |
| `call` / `ret` | Call a function (push the return address) / return to it |
| suffix `q` / `l` | 64-bit (*quad*) / 32-bit (*long*) operand |
| `@PLT` | Go through the **Procedure Linkage Table**: the real address of `puts` in `libc.so` is only known **at run time** |

**The prologue / epilogue** is the same in every function:

```
pushq %rbp ; movq %rsp, %rbp     → prologue: create a stack frame
...
popq %rbp  ; ret                  → epilogue: destroy it and return
```

> 💡 **Where did `printf` go?** GCC noticed `printf("...\n")` has no `%` format and ends with `\n`, so it replaced it with the simpler, faster **`puts("...")`**. Compilers optimise even at the default `-O0`.

> Prefer Intel syntax (`mov rdi, rax`, destination first)? Use `gcc -S -masm=intel welcome.c`.

---

## 4.5 Stage 3: assembling (`gcc -c`)

The **assembler** (`as`) turns assembly into **binary machine code**: an **object file** (`.o`).

- The `.o` is **relocatable**: addresses of external functions (`puts`) and global data are **not final yet**. They're left as "holes" for the linker.
- For calls to **dynamic libraries**, the code goes through the PLT, and the program will need the **dynamic loader** `ld-linux.so` at run time.

```bash
$ file welcome.o
welcome.o: ELF 64-bit LSB relocatable, x86-64, version 1 (SYSV), not stripped
$ nm welcome.o                      # symbols in the object file
0000000000000000 T main             ← T = defined here, in the code (text) section
                 U puts             ← U = Undefined: must be found by the linker
$ objdump -d welcome.o              # disassemble: machine code bytes + assembly
0000000000000000 <main>:
   0:   f3 0f 1e fa             endbr64
   4:   55                      push   %rbp
   5:   48 89 e5                mov    %rsp,%rbp
   ...
```

---

## 4.6 Stage 4: linking

The **linker** (`ld`, called by `gcc`):

- **merges** all `.o` files of the project into one file
- **resolves symbols**: every `U` (undefined) must match a `T` (defined) somewhere, in another `.o` or a **library**
- adds the **start-up code** (`_start`, which calls `main` and then `exit`)
- produces the final **ELF executable**

**Why is it necessary?** Your `.o` contains a call to `puts` but **not its code**. Without linking, the program can't run. In projects with several `.c` files, each one is compiled **separately** into a `.o`. The linker is what connects `main.c`'s call to the function defined in `utils.c`.

```bash
$ gcc -c main.c utils.c                 # → main.o utils.o
$ gcc main.o utils.o -o app             # link
```

Typical **linker errors** (as opposed to compiler errors):

```
undefined reference to `helper'          ← declared but never defined, or a .o forgotten
multiple definition of `counter'         ← same global defined in two .c files
undefined reference to `sqrt'            ← library not linked: add -lm
```

### Static vs dynamic linking

| | **Dynamic** (default) | **Static** (`gcc -static`) |
|---|---|---|
| Library code | Loaded **at run time** from `libc.so.6` | **Copied** into the executable |
| Executable size | Small (~16 KB) | Big (~800 KB+) |
| Library update (security fix) | Every program benefits | Must recompile |
| Runs without the libs installed | ❌ | ✅ |

### Inspect dynamic dependencies

```bash
$ file welcome
welcome: ELF 64-bit LSB pie executable, x86-64, version 1 (SYSV), dynamically linked,
         interpreter /lib64/ld-linux-x86-64.so.2, for GNU/Linux 3.2.0, not stripped
$ ldd welcome                                   # shared libraries needed at run time
        linux-vdso.so.1 (0x00007b745671e000)     ← virtual library provided by the kernel
        libc.so.6 => /usr/lib/x86_64-linux-gnu/libc.so.6
        /lib64/ld-linux-x86-64.so.2              ← the dynamic loader itself
```

**How the dynamic loader finds libraries:**

- default directories: `/lib`, `/usr/lib`, `/usr/local/lib` (plus architecture subfolders)
- extra directories listed in files under **`/etc/ld.so.conf.d/`**
- after adding one, **rebuild the cache**: `sudo ldconfig`
- list every library in the cache: `ldconfig -p`
- one-off: `LD_LIBRARY_PATH=/my/libs ./prog`

```bash
$ ldconfig -p | grep libc.so
        libc.so.6 (libc6,x86-64, OS ABI: Linux 3.2.0) => /lib/x86_64-linux-gnu/libc.so.6
```

---

## 4.7 ELF, PE and the `file` command

| Format | OS | Example `file` output |
|--------|----|-----------------------|
| **ELF** (*Executable and Linkable Format*) | Linux, BSD, Android | `ELF 64-bit LSB pie executable, x86-64` |
| **PE** (*Portable Executable*) | Windows (`.exe`, `.dll`) | `PE32+ executable (GUI) x86-64, for MS Windows` |
| **Mach-O** | macOS, iOS | `Mach-O 64-bit executable arm64` |

Decoding `ELF 64-bit LSB pie executable, x86-64`:

- **ELF 64-bit**: 64-bit ELF file
- **LSB**: *Least Significant Byte first* = **little-endian** (x86 stores `0x1234` as `34 12`)
- **pie**: *Position-Independent Executable*: can be loaded at a random address (ASLR security)
- **x86-64**: target CPU

ELF types: **relocatable** (`.o`), **executable**, **shared object** (`.so`, and PIE executables), **core** (crash dumps, see [chapter 5](05-debugging-gdb.md)).

```bash
$ readelf -h welcome            # ELF header: type, machine, entry point
$ xxd welcome | head -1         # magic number: 7f 45 4c 46 = "\x7fELF"
00000000: 7f45 4c46 0201 0100 ...  .ELF....
```

> Why won't a Windows `.exe` run on Linux (or the reverse)? Different **format** (PE vs ELF), different **system calls**, different **libraries**. Same CPU doesn't mean same OS interface.

---

## 4.8 Permissions of the executable

```bash
$ ls -l welcome
-rwxrwxr-x 1 alice alice 15952 Dec  1 07:37 welcome
```

`gcc` creates the executable **with the `x` permission** (as allowed by your `umask`), so you can run it directly. If it's missing (copied from a USB stick, downloaded…): `chmod u+x welcome`.

> The course handout says Linux doesn't give the `x` permission "for security reasons". That's not what happens with GCC today, but `chmod u+x` is the fix whenever it is missing.

---

## 4.9 GCC options you'll use all the time

| Option | Effect |
|--------|--------|
| `-o name` | Output file name |
| `-Wall -Wextra` | Enable (almost) all **warnings**. Always use them ⭐ |
| `-Werror` | Treat warnings as errors |
| `-g` | Add **debug information** for GDB ([chapter 5](05-debugging-gdb.md)) |
| `-O0` / `-O2` / `-O3` | Optimisation level (none / standard / aggressive) |
| `-std=c11` / `-std=c17` | Choose the C standard |
| `-I dir` | Extra directory to search for `#include` files |
| `-L dir` / `-lname` | Library directory / link `libname.so` (e.g. `-lm` for maths, `-lpthread`) |
| `-D NAME=val` | Define a macro (`-DDEBUG`) |
| `-static` | Static linking |
| `-fsanitize=address` | Detect memory errors at run time (great with `-g`) |

```bash
$ gcc -Wall -Wextra -g -o app main.c utils.c -lm
```

---

## Common mistakes

- ❌ Ignoring warnings. Most bugs (uninitialised variables, wrong `printf` formats, missing `return`) are reported as warnings with `-Wall -Wextra`.
- ❌ "undefined reference to …": a **linker** problem (missing `.o` or `-l`), not a syntax error.
- ❌ `#include "stdio.h"` vs `<stdio.h>`: quotes search **your** directory first, angle brackets search the system directories.
- ❌ Confusing `-c` and `-S`.
- ❌ Running `prog` instead of `./prog`. The current directory isn't in `PATH`.

---

## Try it yourself

1. Run the 4 stages on `welcome.c` by hand and identify each file with `file`.
2. In `welcome.s`, which register holds the string's address when `puts` is called? Why that one?
3. Change the message to `"Hello %s\n"` with an argument. Does GCC still use `puts`?
4. Compile `welcome.c` with `-static`. Compare the sizes and the `ldd` output.
5. Create `utils.c` with `int add(int a, int b)` and `main.c` calling it. Link them. What happens if you forget `utils.o`?

<details>
<summary>Answers</summary>

1. `gcc -E welcome.c -o welcome.i; gcc -S welcome.i; gcc -c welcome.s; gcc welcome.o -o welcome; file welcome.*  welcome`
2. `%rdi`: in the x86-64 System V convention, the 1st argument of a function goes in `rdi`.
3. No: with a real format, GCC must call `printf` (`call printf@PLT`).
4. `gcc -static -o welcome_static welcome.c`: ~800 KB vs ~16 KB; `ldd` says "not a dynamic executable".
5. `gcc main.o -o app` → `undefined reference to 'add'`: the linker can't find the definition.

</details>

---

[← Previous: The vi / Vim editor](03-vi-vim-editor.md) · [Home](README.md) · [Next: Debugging with GDB →](05-debugging-gdb.md)
