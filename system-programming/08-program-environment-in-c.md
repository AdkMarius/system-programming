# 8. A program's environment in C

[← Previous: Shell scripting in depth](07-shell-scripting.md) · [Home](README.md) · [Next: Lab 2 walkthrough →](09-lab02-walkthrough.md)

## TL;DR

- A program's **environment** = its **arguments** (`argc`/`argv`) + its **environment variables** (`environ`) + its **exit status** back to the caller.
- `main(int argc, char *argv[])`: `argv[0]` is the program name, `argv[argc]` is always `NULL`. The `return` value of `main` is what the shell sees in `$?`.
- `getenv("NAME")` reads one variable and returns **`NULL` if it doesn't exist**. `extern char **environ` is the whole list, ending with `NULL`.
- `system("cmd")` runs `/bin/sh -c "cmd"` and returns a **wait status**: decode it with `WIFEXITED` / `WEXITSTATUS`. `popen()` also lets you **read the output**.
- Failing calls return `-1` or `NULL` and set **`errno`**. Print it with `perror("context")` or `strerror(errno)`. **Always check return values.**

Each shell idea from [chapter 7](07-shell-scripting.md) has a C equivalent:

| Concept | Shell | C |
|---------|-------|---|
| Number of arguments | `$#` | `argc - 1` |
| Arguments | `$0`, `$1`, `"$@"` | `argv[0]`, `argv[1]`, `argv[1..argc-1]` |
| Read a variable | `$HOME` | `getenv("HOME")` |
| List all variables | `printenv`, `env` | `extern char **environ` |
| Set / remove a variable | `export X=1`, `unset X` | `setenv("X", "1", 1)`, `unsetenv("X")` |
| Run a command | `date` | `system("date")` |
| Capture its output | `n=$(printenv \| wc -l)` | `popen("printenv \| wc -l", "r")` |
| Exit status | `exit 3`, `$?` | `return 3;` / `exit(3)`, `WEXITSTATUS(status)` |
| Error message | `echo "…" >&2` | `fprintf(stderr, …)`, `perror()` |

All programs are in [`code/lab02/`](code/lab02/). Outputs are real, from Ubuntu with GCC 15.

---

## 8.1 Arguments: `argc` and `argv`

`main` is a function like the others. It **receives parameters** and **returns a value**:

```c
int main(int argc, char *argv[]);
```

| Parameter | Meaning |
|-----------|---------|
| `int argc` | **Argument count**, **including** the program name, so it is **never 0** in practice |
| `char *argv[]` | **Argument vector**: array of strings. `argv[0]` = name used to start the program; `argv[argc]` = `NULL` |
| return `int` | **Exit status** for the parent process. The shell stores it in `$?` |

The **shell** cuts the command line into words (handling quotes, `$var`, `*`…) **before** the program starts. The program only receives the final words:

```c
/* args.c */
int main(int argc, char *argv[])
{
    printf("My name is %s and I was sent %d parameters\n", argv[0], argc - 1);
    for (int i = 0; i < argc; i++)
        printf("argv[%d] = \"%s\"\n", i, argv[i]);
    printf("argv[%d] = %p (always NULL)\n", argc, (void *)argv[argc]);
    return 0;
}
```

```bash
$ ./args one "two words" 3
My name is ./args and I was sent 3 parameters
argv[0] = "./args"
argv[1] = "one"
argv[2] = "two words"          ← one argument: the shell removed the quotes
argv[3] = "3"                  ← a STRING "3", not the int 3: use atoi/strtol to convert
argv[4] = (nil) (always NULL)
$ echo $?
0
```

```
 argv ──► ┌──────────┐
          │ argv[0] ─┼──► "./args\0"
          │ argv[1] ─┼──► "one\0"
          │ argv[2] ─┼──► "two words\0"
          │ argv[3] ─┼──► "3\0"
          │ argv[4]  │    NULL          ← argv[argc]
          └──────────┘
```

> 💡 Use `argv[0]` in usage messages: `fprintf(stderr, "Usage: %s NAME\n", argv[0]);`. It shows the name the user actually typed.

### The exit status

- `return n;` from `main` = `exit(n);` anywhere in the program.
- Only the **low 8 bits** reach the parent: `return -1` gives `$?` = **255**, and `return 256` gives **0**!
- Use `EXIT_SUCCESS` (0) and `EXIT_FAILURE` (1) from `<stdlib.h>`, or small documented codes (0 = OK, 1 = not found, 2 = usage error…).

```bash
$ ./prog_that_returns_minus_1; echo $?
255
```

---

## 8.2 Environment variables

When a process starts, the kernel copies a list of `"NAME=value"` strings into its memory, next to `argv`. This list is the **environment**. It's a **copy** of the parent's **exported** variables ([chapter 7 §7.3](07-shell-scripting.md#visibility-export)).

### Reading one variable: `getenv()`

```c
#include <stdlib.h>
char *getenv(const char *name);
```

- Returns a pointer to the **value** (the part after `=`), or **`NULL` if the variable doesn't exist**.
- **Don't modify** the returned string and **don't `free`** it. It isn't yours.

```c
/* getenv_demo.c (extract) */
const char *value = getenv("ECOLE");
if (value == NULL)
    printf("ECOLE is not set\n");
else
    printf("ECOLE = %s\n", value);
```

```bash
$ ./getenv_demo
PATH = /usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin:/snap/bin
ECOLE is not set
$ ECOLE=esiea ./getenv_demo          # variable exported for this command only
PATH = /usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin:/snap/bin
ECOLE = esiea
```

> ⚠️ `printf("%s", getenv("X"))` with an unset `X` passes `NULL` to `%s`: **undefined behaviour**. glibc prints `(null)`, other systems crash. Always test for `NULL`.

### The whole list: `environ`

```c
extern char **environ;     /* declared by you, defined by the C library */
```

Same shape as `argv`: an array of `char *`, **ended by `NULL`**. There's no count variable, so walk until `NULL`:

```c
/* print_environ.c */
extern char **environ;

int main(void)
{
    for (int nro_var = 0; environ[nro_var] != NULL; nro_var++)
        printf("%d :\t%s\n", nro_var, environ[nro_var]);
    return 0;
}
```

```bash
$ env -i A=1 B=2 ./print_environ      # env -i: start with an EMPTY environment
0 :	A=1
1 :	B=2
```

```
 environ ──► ┌───────────┐
             │ [0] ──────┼──► "SHELL=/bin/bash\0"
             │ [1] ──────┼──► "HOME=/home/me\0"
             │ ...       │
             │ [n-1] ────┼──► "PATH=/usr/bin:/bin\0"
             │ [n]  NULL │   ← the only way to know where it ends
             └───────────┘
```

| To… | Use |
|-----|-----|
| Read **one** known variable | ✅ `getenv()`: simpler and safe |
| List / count / search **all** variables | `environ` |

> 💡 You may also see `int main(int argc, char *argv[], char *envp[])`. It works on Linux but isn't standard C or POSIX, and `envp` doesn't follow later `setenv()` changes. Prefer `environ`.

### Changing the environment: `setenv()` / `unsetenv()`

```c
setenv("ECOLE", "esiea", 1);   /* 1 = overwrite if it already exists; returns 0 or -1 */
unsetenv("ECOLE");
```

The change affects **this process** and **the children it starts afterwards** (`system()`, `fork`/`exec`), **never the parent shell**. Same rule as `export` in a script.

---

## 8.3 Running a shell command: `system()`

```c
#include <stdlib.h>
int system(const char *command);
```

`system()` creates a child process running **`/bin/sh -c "command"`**, **waits** for it to finish, and returns its **status**. The child **shares the terminal**: its output goes straight to the screen, and your program can't read it.

```c
int status = system("date");
```

### What is `status`?

It is **not simply the exit code**. It's a **wait status**, the same encoded integer that `waitpid()` returns (Lab 4). Decode it with the macros from `<sys/wait.h>`:

| Return value | Meaning |
|--------------|---------|
| `-1` | The child process **couldn't be created** (`errno` says why) |
| `WIFEXITED(status)` true | The shell **ended normally**. `WEXITSTATUS(status)` = its **exit code** (0–255) |
| `WEXITSTATUS(status) == 127` | The shell **couldn't find / run** the command |
| `WIFSIGNALED(status)` true | The shell was **killed by a signal**. `WTERMSIG(status)` = the signal number |

```c
/* system_status.c (extract) */
int status = system(cmd);
if (status == -1) {
    perror("system");
    return EXIT_FAILURE;
}
printf("raw status = %d (0x%04x)\n", status, status);
if (WIFEXITED(status))
    printf("shell exited normally, exit code = %d\n", WEXITSTATUS(status));
else if (WIFSIGNALED(status))
    printf("shell was killed by signal %d\n", WTERMSIG(status));
```

```bash
$ ./system_status                         # default: "printenv | wc -l"
Running: printenv | wc -l
98
raw status = 0 (0x0000)
shell exited normally, exit code = 0

$ ./system_status "exit 3"
raw status = 768 (0x0300)                 ← 3 × 256: the exit code sits in the 2nd byte
shell exited normally, exit code = 3

$ ./system_status nosuchcmd
sh: 1: nosuchcmd: not found
raw status = 32512 (0x7f00)               ← 127 × 256
shell exited normally, exit code = 127 (127: command not found)

$ ./system_status 'kill -TERM $$'
raw status = 15 (0x000f)                  ← signal number in the low bits
shell was killed by signal 15
```

On Linux the exit code is stored in **bits 8–15** of the status, which is why the raw value is `code × 256`. **Never** rely on that layout yourself: always use the macros.

### Why avoid `system()` in real programs

It's handy for labs, but it:

- starts **an extra shell** (2 processes: `sh` + the command) → slow;
- lets the shell **parse** the string: spaces, quotes, `$`, `*`, `;` are all interpreted;
- gives you **no output** and **little control** (no timeout, no access to the child's stdin/stdout);
- is a **security hole** with untrusted data: `system("ls " + user_input)` with input `; rm -rf ~` runs both commands (*command injection*).

Prefer **recoding the feature in C** (counting `environ` needs no shell at all), or `fork()` + `exec()` (Lab 4), which pass the arguments **without a shell**.

### `fflush()` before `system()`

```bash
$ ./demo                  # on a terminal          $ ./demo | cat          # through a pipe
in C: esiea                                         child shell sees: esiea
child shell sees: esiea                             in C: esiea            ← order flipped!
```

`printf` writes into a **buffer** in your process. On a terminal, the buffer is flushed at each `\n`. Into a pipe or file, it's only flushed when full or at exit. Meanwhile the child writes **directly**, so its text arrives first. Call **`fflush(stdout)`** before `system()`, `fork()` or `popen()`.

---

## 8.4 Reading a command's output: `popen()`

```c
#include <stdio.h>
FILE *popen(const char *command, const char *mode);   /* "r": read its stdout; "w": write its stdin */
int pclose(FILE *stream);                              /* waits for it, returns its wait status */
```

```c
/* popen_count.c (extract) */
FILE *fp = popen("printenv | wc -l", "r");
if (fp == NULL) { perror("popen"); return EXIT_FAILURE; }

int count;
int ok = fscanf(fp, "%d", &count);       /* read the command's output like a file */
int status = pclose(fp);                 /* ALWAYS pclose, not fclose */
```

```bash
$ ./popen_count
printenv | wc -l says 98 lines (exit code 0)
```

It has the same drawbacks as `system()` (extra shell, parsing, injection), and one more: it counts **lines**, not **variables** (next section).

---

## 8.5 Errors: return values, `errno`, `strerror()`, `perror()`

System calls and library functions report failure with a **special return value**: usually **`-1`** (`open`, `read`, `fork`…) or **`NULL`** (`fopen`, `malloc`, `getenv`…). They store the **reason** in the global integer **`errno`** (`<errno.h>`).

| Constant | Value | Message (`strerror`) |
|----------|-------|----------------------|
| `EPERM` | 1 | Operation not permitted |
| `ENOENT` | 2 | No such file or directory |
| `EINTR` | 4 | Interrupted system call |
| `EACCES` | 13 | Permission denied |
| `EEXIST` | 17 | File exists |
| `ENOTDIR` | 20 | Not a directory |
| `EINVAL` | 22 | Invalid argument |
| `ENOMEM` | 12 | Cannot allocate memory |

`man 3 errno` lists them all. `errno -l` (package `moreutils`) prints the table.

### Two ways to print the error

```c
/* errno_demo.c (extract) */
FILE *fp = fopen(path, "r");
if (fp == NULL) {
    int err = errno;                                   /* save it immediately */

    /* 1. strerror(): you choose the format */
    fprintf(stderr, "Error number : %d\n", err);
    fprintf(stderr, "Description  : %s\n", strerror(err));

    /* 2. perror(): "<your text>: <message>\n" on stderr, in one call */
    errno = err;
    perror(path);
    return EXIT_FAILURE;
}
fclose(fp);
```

```bash
$ ./errno_demo                       # default path: /etc/password (typo on purpose)
Error number : 2 (ENOENT)
Description  : No such file or directory
/etc/password: No such file or directory
$ ./errno_demo /etc/shadow           # exists, but only root can read it
Error number : 13 (EACCES)
Description  : Permission denied
/etc/shadow: Permission denied
$ ./errno_demo /etc/passwd
/etc/passwd opened successfully
```

### The rules of `errno`

1. **Only read `errno` after a call has failed** (returned -1/NULL). On success, functions may leave any old value in it.
2. **Save it immediately** (`int err = errno;`). The next library call, even `printf`, may change it.
3. Nothing resets it to 0 for you. If you must detect an error from a function that has no special return value (`strtol`), set `errno = 0` yourself before the call.
4. `errno` is **per thread**, so it's safe with threads (Lab 5).

| Function | Header | Prints | Use when |
|----------|--------|--------|----------|
| `perror("ctx")` | `<stdio.h>` | `ctx: <message>` on **stderr** | Quick, standard error report |
| `strerror(errno)` | `<string.h>` | Nothing: **returns** the message | You need your own format, a log file, etc. |

> 💡 Good practice: **test every return value** (`fopen`, `malloc`, `system`, `popen`, `fscanf`…), print errors on **stderr**, and **exit with a non-zero status** so scripts calling your program can react (`./prog || echo failed`).

---

## Common mistakes

- ❌ Using the result of `getenv()` without checking for `NULL`.
- ❌ Assuming `argv[1]` exists: check `argc` **before** reading `argv[1]`.
- ❌ Printing `system()`'s raw `status` as "the exit code". Use `WEXITSTATUS`.
- ❌ Counting variables with `printenv | wc -l` and then indexing `environ` with that number. It counts **lines**, and the shell may add variables: out-of-bounds read. See [chapter 9, part 6](09-lab02-walkthrough.md#part-6-error-handling).
- ❌ `return -1` from `main`: the shell sees 255. Use small positive codes.
- ❌ Reading `errno` when the call succeeded, or after another call.
- ❌ Building a `system()` string from user input (command injection).
- ❌ Forgetting `fflush(stdout)` before `system()` / `fork()`: output in the wrong order or printed twice.

---

## Try it yourself

1. Write `sum.c`: `./sum 4 5 6` prints `15`. Reject non-numeric arguments with a message on stderr and exit status 2 (hint: `strtol` and its `endptr`).
2. What does `./getenv_demo` print after `export ECOLE=` (empty)? Is `ECOLE` set?
3. Without running it, what does `system("exit 300")` give for `WEXITSTATUS`?
4. Run `env -i ./print_environ`. What do you get, and why is `environ[0]` safe to read anyway?
5. Make `errno_demo` try to open a **directory** for writing (`fopen("/tmp", "w")`). Which `errno`?

<details>
<summary>Answers</summary>

1.
```c
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char *argv[])
{
    long sum = 0;
    for (int i = 1; i < argc; i++) {
        char *end;
        long v = strtol(argv[i], &end, 10);
        if (end == argv[i] || *end != '\0') {
            fprintf(stderr, "%s: not a number: %s\n", argv[0], argv[i]);
            return 2;
        }
        sum += v;
    }
    printf("%ld\n", sum);
    return 0;
}
```
2. `ECOLE = ` (empty value). It **is** set: `getenv` returns a pointer to `""`, not `NULL`.
3. `300 & 255` = **44**. Exit codes are 8 bits.
4. Nothing. The environment is empty, so `environ[0]` is the `NULL` terminator, which is readable and stops the loop at once.
5. `EISDIR` (21): "Is a directory".

</details>

---

[← Previous: Shell scripting in depth](07-shell-scripting.md) · [Home](README.md) · [Next: Lab 2 walkthrough →](09-lab02-walkthrough.md)
