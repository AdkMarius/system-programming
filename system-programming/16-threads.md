# 16. Threads with Pthreads

[← Previous: Lab 4 walkthrough](15-lab04-walkthrough.md) · [Home](README.md) · [Next: Synchronising threads →](17-thread-synchronisation.md)

## TL;DR

- A **thread** is a flow of execution **inside** a process. Threads of one process share code, globals, heap and open files. Each has its **own stack, registers and program counter**.
- **`pthread_create`** starts a thread on a function `void *f(void *)`; **`pthread_join`** waits for it and collects its result.
- Pthread functions **return the error number** (0 = OK). They **don't set `errno`**: no `perror`, use `strerror(rc)`.
- **`return` from `main` ends the whole process**, with all its threads. So join them first.
- Never give a thread the address of something that will change or disappear (loop variable, local variable of a finished function).
- Compile with **`-pthread`**.

This chapter follows the first half of INF4033 lecture 5 and its handout. Sharing data safely is in [chapter 17](17-thread-synchronisation.md). Programs: [`code/lab05/`](code/lab05/). Outputs are real (Ubuntu, GCC 15, 8 cores).

---

## 16.1 Process vs thread

```
 ┌──────────────────────── process ────────────────────────┐
 │  SHARED: code · globals/static · heap · open files · PID │
 │ ┌─────────────┐   ┌─────────────┐   ┌─────────────┐     │
 │ │ thread 1    │   │ thread 2    │   │ thread 3    │     │
 │ │ (main)      │   │             │   │             │     │
 │ │ stack       │   │ stack       │   │ stack       │     │
 │ │ registers   │   │ registers   │   │ registers   │     │
 │ │ PC          │   │ PC          │   │ PC          │     │
 │ └─────────────┘   └─────────────┘   └─────────────┘     │
 └──────────────────────────────────────────────────────────┘
```

| | Processes (`fork`) | Threads (`pthread_create`) |
|---|---|---|
| Memory | Separate | **Shared** |
| Communication | Pipes, files, sockets, shared memory | Just read and write the same variables |
| Creation, switching | Heavier | Lighter |
| A crash | Affects one process | Kills **all** the threads |
| Main danger | | Uncontrolled simultaneous accesses |

A local variable lives on its thread's stack, so it's private **by default**. But nothing physically protects it: if you give its address to another thread, that thread can use it.

**Concurrency or parallelism?** *Concurrency*: several tasks progress, possibly by taking turns on one core. *Parallelism*: they really run at the same instant, on several cores (an SMP machine: several CPUs with their own L1 caches, one shared RAM).

### When are threads useful?

Work that can be done in parallel, reacting to asynchronous events, tasks of different priorities, or long waits for I/O.

| Model | Idea | Example |
|-------|------|---------|
| **Manager / worker** | One thread hands out the work | Web server |
| **Pipeline** | Each thread does one step, like an assembly line | Video compression |
| **Peer** | Like manager/worker, but the manager works too | Sorting, searching, image processing |

---

## 16.2 The API at a glance

| Family | Purpose | Chapter |
|--------|---------|---------|
| `pthread_…`, `pthread_attr_…` | Create, end, wait; attributes | 16 |
| `pthread_mutex_…` | Mutual exclusion | 17 |
| `pthread_cond_…` | Wait for an event | 17 |
| `pthread_rwlock_…`, `pthread_barrier_…` | Read/write lock, meeting point | 17 |
| `pthread_key_…` | Data specific to each thread | 16 |

### Compiling

```bash
gcc -Wall -Wextra -g -pthread prog.c -o prog
```

> 🔍 The lab sheet suggests `-lpthread`. **`-pthread`** (no `l`) is the right option: it applies to both compiling and linking, and the lecture uses it. With `make`'s implicit rules, set `CFLAGS=-pthread`. `CFLAGS=-lpthread` puts the library **before** the source file, which could fail to link on older systems. It works today because glibc (2.34+) includes the thread functions.

### Errors

```c
int rc = pthread_create(&tid, NULL, task, arg);
if (rc != 0)
    fprintf(stderr, "pthread_create: %s\n", strerror(rc));    /* NOT perror() */
```

Checking each call gets heavy, so the examples use a small function, [`check()`](code/lab05/check.h): `check(pthread_create(...), "pthread_create");`.

---

## 16.3 Creating: `pthread_create`

```c
int pthread_create(pthread_t *tid,                 /* out: the thread's identifier */
                   const pthread_attr_t *attr,     /* NULL = default attributes */
                   void *(*function)(void *),      /* where it starts */
                   void *arg);                     /* its only argument */
```

| Returned | Meaning |
|----------|---------|
| 0 | The thread exists. It may have started, not started, or already finished: **no order is guaranteed** |
| `EAGAIN` | Not enough resources, or thread limit reached |
| `EINVAL` | Invalid attributes |
| `EPERM` | Not allowed to set this scheduling policy |

### Passing an argument

```c
for (int i = 0; i < n; i++)
    pthread_create(&tids[i], NULL, task, &i);      /* ❌ all the threads share the same i */
```

When the thread reads `*arg`, the loop has already moved on: numbers are duplicated, skipped, and it's a data race. Two correct ways:

| Way | Code | When |
|-----|------|------|
| The integer **in** the pointer | `task, (void *) (long) i` then `long num = (long) arg;` | A single small integer |
| One structure per thread | `task, &jobs[i]` then `struct job *job = arg;` | Several values, or a result to return |

[`threads.c`](code/lab05/threads.c) uses a structure:

```bash
$ ./threads
thread 0: hello
thread 3: hello                      ← execution order: unpredictable
thread 2: hello
thread 1: hello
main: thread 0 returned 0            ← order of the joins: fixed by main's loop
main: thread 1 returned 10
main: thread 2 returned 20
main: thread 3 returned 30
```

---

## 16.4 Ending

| Action | Effect |
|--------|--------|
| `return value;` from the thread's function | Ends **this** thread |
| `pthread_exit(value)` | Same, from any depth of function call |
| `return` from `main`, or `exit()` anywhere | Ends the **whole process** |
| `pthread_exit(NULL)` in `main` | Ends the main thread only; the others go on |
| `pthread_cancel(tid)` | Asks a thread to end. To avoid: it may hold a lock |

The returned value must **outlive the thread**:

```c
int r = 42;                          /* on the thread's stack */
return &r;                           /* ❌ dangling pointer */

return (void *) (long) 42;           /* ✅ integer in the pointer */
int *p = malloc(sizeof *p);          /* ✅ heap: whoever joins must free() it */
return p;
job->result = 42; return job;        /* ✅ memory belonging to the creator */
```

---

## 16.5 Waiting: `pthread_join`

```c
void *ret;
check(pthread_join(tid, &ret), "pthread_join");      /* NULL instead of &ret to ignore the result */
```

It blocks until `tid` ends (returns at once if it already has), gives its return value and frees its resources. Errors: `EINVAL` (detached thread), `ESRCH` (no such thread), `EDEADLK` (a thread joining itself).

It's the equivalent of `waitpid()`: a thread that's never joined is a kind of zombie. Differences: there's no "wait for any thread" in POSIX, and any thread can join any other.

### Joinable or detached

| | Joinable (default) | Detached |
|---|---|---|
| Result | Retrieved by `pthread_join` | Lost |
| Resources | Freed by the join | Freed automatically at the end |
| Can you wait for it? | Yes | No |

```c
pthread_detach(tid);                                             /* after creation, or: */

pthread_attr_t attr;
pthread_attr_init(&attr);
pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
pthread_create(&tid, &attr, task, NULL);
pthread_attr_destroy(&attr);
```

Attributes also set the **stack size** (`pthread_attr_setstacksize`; on Linux the default is that of `ulimit -s`, usually 8 MiB) and the scheduling policy (real-time ones need privileges).

---

## 16.6 Data specific to a thread

A "global" variable with one copy per thread:

```c
static _Thread_local int counter = 0;      /* C11: the simple way */
```

`pthread_key_create` / `pthread_setspecific` / `pthread_getspecific` is the older API; it also allows a destructor function. `errno` works this way: each thread has its own.

Some library functions keep a **shared hidden state**, so they aren't **thread-safe**: `strtok` → `strtok_r`, `localtime` → `localtime_r`, `rand` → one seed per thread (`rand_r`). Check the *ATTRIBUTES* section of the man page (*MT-Safe* / *MT-Unsafe*).

---

## Common mistakes

| Mistake | Consequence | Fix |
|---------|-------------|-----|
| `main` returns without joining | Threads killed before they finish | `pthread_join` |
| `sleep()` to "wait" for threads | Works by luck | `pthread_join` |
| Passing `&i` | Wrong numbers | `(void *)(long) i` or a structure |
| Returning the address of a local variable | Undefined behaviour | Heap, or the creator's memory |
| `perror` after a pthread function | Unrelated message | `strerror(rc)` |
| `create` then `join` in the same loop | No parallelism: one thread at a time | Two loops |

## Try it yourself

1. In `threads.c`, put the `pthread_join` in the creation loop. What changes in the output?
2. Write a thread that receives two integers and returns their sum.
3. What does a program print if `main` creates a thread that prints "hi" and then returns at once?
4. Split the sum of an array of 10 million integers between 4 threads, without any lock.

<details>
<summary>Solutions</summary>

1. The order becomes 0, 1, 2, 3, each "hello" followed by its "returned": the threads run **one after the other**.
2. `struct { int a, b, sum; }`, passed by address; the thread writes `sum`; `main` reads it **after** the join.
3. "hi" or nothing: it depends on who's faster.
4. Each thread gets `start`, `end` and its own `sum` field; `main` adds the 4 sums after the joins. No data is written by two threads, so there's nothing to protect.

</details>

---

[← Previous: Lab 4 walkthrough](15-lab04-walkthrough.md) · [Home](README.md) · [Next: Synchronising threads →](17-thread-synchronisation.md)
