# 18. Lab 5 walkthrough: Pthreads

[← Previous: Synchronising threads](17-thread-synchronisation.md) · [Home](README.md)

Every question of Lab 5, answered and explained, with a guided reading of the 8 course examples and a review of the handed-in programs.

**Lab idea:** create threads, protect shared memory, then make producers and consumers cooperate. Only Pthreads: no `fork`, no `exec`.

| Question | Topic | Background | Solution here | Handed in |
|----------|-------|------------|---------------|-----------|
| 2.1 | Create N threads, get results back | [Ch. 16](16-threads.md) | [`threads.c`](code/lab05/threads.c) | `exo2_NAME.c` |
| 2.2 | Shared global variable | [Ch. 17 §17.1–17.2](17-thread-synchronisation.md#171-the-problem-data-races) | [`counter.c`](code/lab05/counter.c) | `exo2_NAME.c` |
| 3.1–3.2 | Producer/consumer, then several of each | [Ch. 17 §17.4](17-thread-synchronisation.md#174-producer--consumer) | [`prodcons.c`](code/lab05/prodcons.c) `spin` | `exo3_part1.c` |
| 3.3 | Notification instead of busy waiting | [Ch. 17 §17.3](17-thread-synchronisation.md#173-condition-variables) | [`prodcons.c`](code/lab05/prodcons.c) `cond` | `exo3_NAME.c` |
| Going further | Two locks | [Ch. 17 §17.2](17-thread-synchronisation.md#deadlock-interblocage) | [`deadlock.c`](code/lab05/deadlock.c) | |

---

## The 8 course examples

| # | Shows | What to notice |
|---|-------|----------------|
| 1 | Creation, passing a number | `main` does `sleep(1)` like the threads, without joining. Who wins? Over 4 runs I got **13, 30, 30 and 19** lines out of 30 |
| 2 | End of the process | `main` returns at once: 4 or 5 messages out of 5, depending on the run |
| 3 | Returning a value with `malloc` + `pthread_join` | Correct, but the result is **never freed**: AddressSanitizer reports 40 bytes lost in 5 blocks. Add `free(a)` |
| 4 | Shared variable **without protection** | Data race, on purpose. `main` also ends with `for(;;);`, which keeps a core at 100% |
| 5 | Mutex | No more race, but the workers still do **polling** |
| 6 | `trylock` | If the lock is taken, the boss **skips** its production round. The workers loop with `sched_yield()` |
| 7 | Condition + `broadcast` | All the workers are woken. `main` ends with `pthread_exit(NULL)`: the others go on |
| 8 | Condition + `signal` | One worker woken per production: work is left waiting while 3 workers sleep ([measurements](17-thread-synchronisation.md#signal-or-broadcast)) |

> 🔍 In examples 5 and 6, replace the final `for(;;);` with `pthread_exit(NULL)` or `pthread_join`: same behaviour, without burning a core.

---

## 2.1 Creating threads

> *N threads print the number they received and return it × 10; the main thread prints the N values.*

| Question to ask yourself | Answer |
|--------------------------|--------|
| How do I pass the number? | By value in the pointer, or in one structure per thread. **Never `&i`** |
| How do I return the result? | Also in the pointer: `return (void *) (num * 10);` |
| How do I wait? | A **second** loop of `pthread_join` |
| Is the display in order? | Not that of the threads. That of `main` is, since it joins in order |

## 2.2 Consistency of a variable

> *Each thread adds its number to a global variable.*

`total += num` is a read, an addition and a write: it needs a mutex. Expected value: 0 + 1 + … + (N−1) = **N(N−1)/2**.

**The trap of this question:** without a mutex, it *looks* right. Each thread does one single addition, and is often finished before the next one starts. I removed the mutex from the handed-in program and ran it 200 times with 100 threads: wrong only **2 times**. Two ways to make the bug visible:

- many additions per thread: `./counter none` → 1,045,300 instead of 8,000,000;
- ThreadSanitizer: found at the first run, even when the result is right.

`main` reads `total` **after** the joins, without a lock: that's correct, because `pthread_join` guarantees that the finished thread's writes are visible.

### 🔍 Review of `exo2_ADJAKOTAN.c`

Tested: compiles without warnings, 100 correct runs out of 100, correct with 1000 threads, **nothing reported by ThreadSanitizer**. It covers both 2.1 and 2.2. Strong points: every return value checked (with `strerror`, not `perror`), a tiny critical section with the `printf` outside, an automatic check against N(N−1)/2, and an exit status.

| Point | Why | Fix |
|-------|-----|-----|
| `DEFAULT_N` is 5 | The sheet asks for at least as many threads as cores (8 here) | A larger default, or `sysconf(_SC_NPROCESSORS_ONLN)` |
| One addition per thread | Doesn't show that the mutex is **necessary** | Compare with a version without it, as `exo2_2.c` does with `-DUNSAFE` |
| `total`, `mutex`, `task`… are global and visible from other files | Possible name clashes in a larger program | `static` |
| `atoi` | `"12abc"` gives 12, with no error | `strtol` + check |

---

## 3. Producer / consumer

### 3.1 First version

Shared fields: `tab`, `ptr_lecteur`, `ptr_ecrivain`, `nb_elem`, all protected by **one mutex** added to the structure and initialised in `init_fifo`.

The delicate point: when the FIFO is full, you must **release the mutex** before waiting, otherwise no consumer can ever empty it.

```c
for (;;) {
    lock;
    if (nb_elem < SIZE_FIFO) { store; unlock; return; }
    unlock;
    sched_yield();          /* courtesy only: synchronises nothing */
}
```

### 3.2 Several producers and consumers

If the test **and** the modification are in the same critical section, nothing changes in `put` and `get`. New questions:

- **How many messages per consumer?** Total / `NB_CONSO`, which must be an exact division. Otherwise, messages are left over, and producers may stay blocked on a full FIFO. A *stop message* removes this limit.
- **How do I check?** Each message consumed **exactly once**.

### 3.3 Notification

Two conditions: one for the producers (a slot is free), one for the consumers (a slot is filled). `pthread_cond_wait` in a `while`; `signal` is enough because one change = one task. The gain, with a slow producer and 4 consumers: **3.98 s** of CPU down to **0.01 s**.

### 🔍 Review of `exo3_part1.c` and `exo3_ADJAKOTAN.c`

Tested with 4 producers and 4 consumers: 100 correct runs out of 100 for each, **no race reported by ThreadSanitizer**. The logic of the final version is the textbook solution: two conditions, `while`, state changed and signalled under the mutex, `printf` outside the lock, conditions and mutex destroyed after the joins. Also good: `rand_r` with one seed per producer, because `rand()` shares a hidden state.

| Point | Why | Fix |
|-------|-----|-----|
| The check compares **sums** | Two errors can compensate: a lost 10 and a 10 read twice give the same sum | Number the messages and count each one (`seen[]` in `prodcons.c`) |
| `NB_PROD * NB_MESSAGE` must be divisible by `NB_CONSO` | Well detected, but it limits the tests | One stop message per consumer |
| The comment says the number of messages *per producer* must be a multiple | The code (rightly) tests the **total** | Correct the comment |
| Constants set at compile time | Recompile for each combination | Read them from `argv` |
| Names `cond_prod` / `cond_conso` | They say *who* waits, not *for what* | `non_pleine` / `non_vide`, as in your draft `exo3_3.c` |

---

## What to remember from Lab 5

- 🧵 Threads share globals, heap and files; each has its own stack and registers.
- 🚪 `return` from `main` kills all the threads: `pthread_join` first.
- 🔢 Pthread functions **return** the error: `strerror(rc)`, not `perror`.
- 💥 `x += n` isn't atomic. A data race is undefined behaviour, even if the result is right.
- 🔒 One mutex ↔ specific data, taken for **all** accesses, for a short time.
- 😴 Waiting = condition variable, in a **`while`**, under the mutex.
- 📣 `signal` if one thread can progress, `broadcast` if several can. Neither is memorised.
- 🔁 Several locks: always in the same order.
- 🧪 `gcc -fsanitize=thread` rather than "it worked 100 times".

---

[← Previous: Synchronising threads](17-thread-synchronisation.md) · [Home](README.md)
