# 14. Process system calls in C

[← Previous: Processes, signals and job control](13-processes-and-job-control.md) · [Home](README.md) · [Next: Lab 4 walkthrough →](15-lab04-walkthrough.md)

## TL;DR

- **`fork()`** duplicates the process and returns **twice**: **0** in the child, the **child's PID** in the parent, **-1** on error.
- After it, parent and child have **separate memory** but **share the open files** (and their offset). Nobody knows which one runs first.
- **`exec…()`** replaces the program, keeps the PID, and **returns only if it failed**.
- **`waitpid()`** waits for a child, gives its status (`WIFEXITED`, `WEXITSTATUS`, `WIFSIGNALED`, `WTERMSIG`) and removes the zombie.
- **`kill(pid, sig)`** sends a signal, **`sigaction()`** installs a handler. The handler only sets a `volatile sig_atomic_t` flag.
- Two processes writing the same resource = **race condition**. Protect the **critical section** with a lock (`fcntl`).

All programs are in [`code/lab04/`](code/lab04/); outputs are real (Ubuntu, GCC 15). Concepts are in [chapter 13](13-processes-and-job-control.md).

---

## 14.1 The functions at a glance

| Function | Header | Returns |
|----------|--------|---------|
| `pid_t getpid(void)`, `getppid(void)` | `<unistd.h>` | My PID / my parent's. Never fail |
| `pid_t fork(void)` | `<unistd.h>` | 0 / child's PID / -1 |
| `int execvp(const char *file, char *const argv[])` and family | `<unistd.h>` | Only on error: -1 |
| `pid_t waitpid(pid_t pid, int *status, int options)` | `<sys/wait.h>` | PID of the child / 0 (`WNOHANG`, still running) / -1 |
| `void exit(int status)`, `_exit(int status)` | `<stdlib.h>`, `<unistd.h>` | Never |
| `int kill(pid_t pid, int sig)` | `<signal.h>` | 0 / -1 |
| `int sigaction(int sig, const struct sigaction *new, struct sigaction *old)` | `<signal.h>` | 0 / -1 |
| `int nice(int inc)` | `<unistd.h>` | New nice value; -1 is possible on success, so set `errno = 0` first |

---

## 14.2 `fork()`

```c
pid_t pid = fork();
if (pid == -1) {            /* no child was created */
    perror("fork");
    return EXIT_FAILURE;
}
if (pid == 0) {
    /* child only */
    exit(0);                /* don't forget: otherwise it runs the parent's code too */
}
/* parent only: pid = the child's PID */
```

[`fork_basics.c`](code/lab04/fork_basics.c):

```bash
$ ./fork_basics
before fork: PID 59151, x = 10
child : PID 59152, parent 59151, fork() gave 0, x = 15
parent: PID 59151, fork() gave 59152, x = 10        ← the child's x += 5 isn't visible here
parent: child exited with status 7
```

| Copied (then independent) | Shared | Different |
|--------------------------|--------|-----------|
| Memory: variables, heap, stack | Open files: **same offset** for descriptors opened before the fork | PID, PPID |
| Environment, current directory, umask | Memory explicitly created as shared (`mmap` with `MAP_SHARED`) | Pending signals: none in the child |
| Signal handlers and signal mask | | `fcntl` locks: **not inherited** |

**Copy-on-write:** the kernel doesn't copy the memory at once. Both use the same pages, marked read-only; a page is copied when one of them writes to it. So `fork()` + `exec()` is cheap.

### Two classic traps

**1. How many processes?** `n` successive `fork()` without any `if` give **2ⁿ** processes: 3 forks → 8.

**2. The duplicated buffer.** `printf` stores text in a buffer, in memory, so `fork()` copies it:

```c
printf("hello ");       /* no \n: stays in the buffer */
fork();                 /* both processes now own "hello " → printed TWICE */
```

Even with `\n` it happens when the output goes to a file or a pipe. Call **`fflush(stdout)` before `fork()`**.

---

## 14.3 `exec…()`: become another program

| Letter | Meaning |
|--------|---------|
| **l** (list) | Arguments one by one, ended by `(char *) NULL` |
| **v** (vector) | Arguments in an array ended by `NULL` |
| **p** | Searches the program in `PATH` (otherwise give a full path) |
| **e** | You also give the environment |

```c
execl ("/bin/ls", "ls", "-l", (char *) NULL);
execlp("ls", "ls", "-l", (char *) NULL);
char *args[] = { "ls", "-l", NULL };
execvp(args[0], args);

perror("exec");     /* no "if" needed: if we get here, exec failed */
_exit(127);
```

The second `"ls"` is `argv[0]`. After a successful `exec`: new code, data, heap and stack; same PID, parent, current directory and open files (except those opened with `O_CLOEXEC`); caught signals return to default, ignored ones stay ignored.

**`exit` or `_exit` in the child?** `exit()` flushes the stdio buffers and runs the `atexit` functions; `_exit()` ends at once. After a failed `exec`, use **`_exit`**, so that buffers inherited from the parent aren't printed twice.

### fork + exec + wait = a shell

[`run_cmd.c`](code/lab04/run_cmd.c) does what the shell does for each command:

```bash
$ ./run_cmd date +%F
2026-12-20
[PID 59155: exit status 0]
$ ./run_cmd nope
nope: No such file or directory
[PID 59158: exit status 127]
$ ./run_cmd sh -c 'kill -SEGV $$'
[PID 59161: killed by signal 11 (Segmentation fault)]
```

| | `system("cmd")` | `fork` + `execvp` + `waitpid` |
|---|---|---|
| Starts a shell | Yes (`sh -c`) | No |
| Pipes, `*`, `$VAR` | Yes | You do it yourself |
| Injection risk with user input | ⚠️ Yes | No: arguments aren't re-interpreted |
| Parent | Blocked until the end | Free to work in parallel |

---

## 14.4 `wait()` and `waitpid()`

```c
int status;
while (waitpid(pid, &status, 0) == -1)
    if (errno != EINTR) {                  /* EINTR: a signal interrupted us, try again */
        perror("waitpid");
        exit(EXIT_FAILURE);
    }

if (WIFEXITED(status))
    printf("exit status %d\n", WEXITSTATUS(status));
else if (WIFSIGNALED(status))
    printf("killed by %s\n", strsignal(WTERMSIG(status)));
```

| Call | Waits for |
|------|-----------|
| `wait(&st)` = `waitpid(-1, &st, 0)` | **Any** child |
| `waitpid(pid, &st, 0)` | **This** child |
| `waitpid(pid, &st, WNOHANG)` | Doesn't block: returns **0** if it's still running |
| `while (wait(NULL) > 0) ;` | All the children |

`status` isn't the exit code: always decode it. Only the low 8 bits of the exit code get through (`exit(256)` gives 0).

> 🔍 The handout says a parent can't wait for one child in particular. True for `wait()`, but that's exactly what `waitpid()` is for. Similarly, "`fork()` is the only way to create a process" was historical: Linux also has `clone()`, `vfork()` and `posix_spawn()`.

---

## 14.5 Signals

```c
static volatile sig_atomic_t gotTerm = 0;

static void onTerm(int sig) { (void) sig; gotTerm = 1; }

struct sigaction sa;
memset(&sa, 0, sizeof sa);
sa.sa_handler = onTerm;             /* or SIG_IGN, SIG_DFL */
sigemptyset(&sa.sa_mask);           /* signals blocked during the handler */
sa.sa_flags = 0;                    /* SA_RESTART: restart interrupted read(), wait()... */
if (sigaction(SIGTERM, &sa, NULL) == -1)
    perror("sigaction");
```

- **`volatile sig_atomic_t`**: `volatile` makes the compiler re-read the variable (the handler changes it behind its back); `sig_atomic_t` is read and written in one go.
- **Do almost nothing in a handler.** It can interrupt `printf` or `malloc` half-way, so calling them again there can deadlock or corrupt memory. Only *async-signal-safe* functions are allowed (`man 7 signal-safety`): `write`, `_exit`, `kill`, `waitpid`…
- Prefer `sigaction()` to `signal()`, whose behaviour varies between systems.
- Standard signals **aren't counted**: two identical signals arriving while blocked are delivered once. So a SIGCHLD handler must loop: `while (waitpid(-1, NULL, WNOHANG) > 0) ;`.

### Waiting for a signal without missing it

```c
while (!gotTerm)      /* ① test                                            */
    pause();          /* ② sleep. Signal between ① and ②? We sleep FOREVER */
```

The window is tiny, but it exists: the handler has already run, and `pause()` waits for a *second* signal. The fix: keep the signal **blocked**, and let `sigsuspend()` unblock it and sleep in **one atomic operation**.

```c
sigset_t block, old;
sigemptyset(&block);
sigaddset(&block, SIGTERM);
sigprocmask(SIG_BLOCK, &block, &old);     /* from now on SIGTERM stays pending */

while (!gotTerm)
    sigsuspend(&old);                     /* unblock + sleep, then block again */
```

Doing the `sigprocmask` **before `fork()`** (the child inherits the mask) also covers a signal sent before the child has installed its handler. That's what [`parent_child.c`](code/lab04/parent_child.c) does.

---

## 14.6 Concurrent access and locks

Parent and child each write a line in the same file, character by character ([`shared_file.c`](code/lab04/shared_file.c)):

```bash
$ ./shared_file none; cat shared.txt
II  aamm  tthhee  pcahrielndt,,  PPIID D 595391312
1
...
$ ./shared_file lock; cat shared.txt
I am the parent, PID 59314
I am the parent, PID 59314
I am the child, PID 59315
I am the child, PID 59315
```

The result depends on who runs when: a **race condition**. The code that must not be executed by two processes at once is the **critical section**; guaranteeing that is **mutual exclusion**.

```c
struct flock fl;
memset(&fl, 0, sizeof fl);
fl.l_type = F_WRLCK;                  /* exclusive; F_RDLCK = shared; F_UNLCK = release */
fl.l_whence = SEEK_SET;               /* l_start = 0, l_len = 0: the whole file */
fcntl(fd, F_SETLKW, &fl);             /* W = wait. F_SETLK would fail at once instead */
/* ... critical section ... */
fl.l_type = F_UNLCK;
fcntl(fd, F_SETLK, &fl);
```

| Solution | How | Remarks |
|----------|-----|---------|
| **`fcntl` lock** | Above | Released automatically if the process dies. **Advisory**: only works if everyone asks for it. Lost as soon as the process closes *any* descriptor of that file |
| **`flock(fd, LOCK_EX)`** | Simpler, whole file | Belongs to the *open file*: a parent and child sharing a descriptor opened **before** the fork share the lock, so it doesn't separate them. Open it in each process |
| **One `write()` + `O_APPEND`** | Build the line, write it in one call | No lock needed for short lines in a local file (mode `append`) |
| **Ordering** | Parent calls `waitpid()` before writing | Simplest, but no more parallelism |
| **Semaphore** | `sem_open`, or `sem_init` in shared memory | Protects any resource, not just a file |

---

## 14.7 Pipes

`pipe(p)` creates two descriptors: you read from **`p[0]`** what is written to **`p[1]`**. After `fork()`, both processes have them: that's the channel. [`pipe_demo.c`](code/lab04/pipe_demo.c) rebuilds `ls | wc -l`:

```
        fork + dup2(p[1], 1)                    fork + dup2(p[0], 0)
   ls ── stdout ──► p[1] ═══════ kernel buffer ═══════ p[0] ──► stdin ── wc -l
```

- **`dup2(old, new)`** makes `new` refer to the same open file as `old`: this is how `>`, `<` and `|` are implemented.
- **Close the ends you don't use.** `read()` returns 0 (end of file) only when **all** the write ends are closed. Forget one in the parent and `wc` waits forever.
- Writing when nobody reads any more: SIGPIPE.

---

## Common mistakes

| Mistake | Consequence | Fix |
|---------|-------------|-----|
| No `exit()` at the end of the child's code | The child goes on with the parent's code | `exit()` / `_exit()` in the child |
| Forgetting `wait` | Zombies accumulate | `waitpid` for each child |
| `if (fork() == 0)` without testing -1 | The error is treated as "parent" | Store `pid`, test the 3 cases |
| `kill(pid, …)` when `pid` is -1 | **-1 = every process you're allowed to signal!** | Test `fork()`'s return value |
| `printf` in a handler | Rare deadlocks | Set a flag |
| Using a variable to communicate after `fork` | Each has its own copy | Pipe, file, shared memory |
| Expecting the parent to run first | The order isn't guaranteed | Synchronise explicitly |

## Try it yourself

1. How many lines does `fork(); fork(); printf("x\n");` print?
2. Create 5 children that each exit with their number, and print the statuses.
3. In `pipe_demo.c`, delete the parent's `close(p[1])`. What happens?
4. Why does `exec` first need `fork` in a shell? What does `exec ls` do, typed in bash?
5. Write a program that forbids Ctrl-C for 5 seconds.

<details>
<summary>Solutions</summary>

1. **4** lines (2² processes).
2. ```c
   for (int i = 0; i < 5; i++)
       if (fork() == 0) _exit(i);          /* without _exit: 2^5 processes */
   int st; pid_t p;
   while ((p = wait(&st)) > 0)
       printf("%d: %d\n", (int) p, WEXITSTATUS(st));   /* in any order */
   ```
   (plus the test for -1)
3. `wc` never sees the end of file, because the parent still holds a write end. `wc` waits for data, the parent waits for `wc`: **deadlock**.
4. `exec` replaces the current program: without `fork`, the shell itself would disappear. That's what `exec ls` does: `ls` runs, then the terminal closes.
5. `sigaction` with `SIG_IGN` on SIGINT, `sleep(5)`, then `SIG_DFL`.

</details>

---

[← Previous: Processes, signals and job control](13-processes-and-job-control.md) · [Home](README.md) · [Next: Lab 4 walkthrough →](15-lab04-walkthrough.md)
