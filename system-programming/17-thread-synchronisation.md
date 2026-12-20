# 17. Synchronising threads

[← Previous: Threads with Pthreads](16-threads.md) · [Home](README.md) · [Next: Lab 5 walkthrough →](18-lab05-walkthrough.md)

## TL;DR

- `x++` is **3 steps** (read, add, write). Two threads doing it together lose updates.
- **Data race** = simultaneous accesses to the same data, at least one being a write, without synchronisation. In C it's **undefined behaviour**.
- **Mutex** = one thread at a time in the critical section. **Every** access must take it, **reads included**. Keep it for as short a time as possible.
- **Condition variable** = sleep until the shared state changes. Always: lock → **`while`** (not OK) `pthread_cond_wait` → act → unlock.
- A signal **isn't memorised**. The truth is in the shared variable, not in the signal.
- "It worked" proves nothing. Test with **`-fsanitize=thread`**.

Programs: [`code/lab05/`](code/lab05/). Outputs are real (8 cores, GCC 15).

---

## 17.1 The problem: data races

```c
total++;
```

```
 thread 1        thread 2          total
 LD  (reads 5)                       5
                 LD  (reads 5)       5
 INC (6)         INC (6)             5
 ST                                  6
                 ST                  6     ← two increments, +1 only
```

[`counter.c`](code/lab05/counter.c), 8 threads × 1 million increments:

```bash
$ ./counter none
none   total = 1045300, expected = 8000000 -> WRONG (27 ms)
$ ./counter none 8 1                 ← one single increment per thread
none   total = 8, expected = 8 -> OK (0 ms)
```

The second run contains **the same bug**. With so little work, the threads hardly overlap, and the error almost never shows.

| | **Data race** | **Race condition** |
|---|---|---|
| What | Unsynchronised memory accesses, one being a write | The result depends on the order of events |
| Level | Language: undefined behaviour | Logic of the program |
| Fixed by | Mutex, atomics | Rethinking *what* must be done in one go |

You can have the second without the first: `if (balance >= 100)` under a lock, unlock, then lock again and `balance -= 100`. Every access is protected, but another thread may have emptied the account in between. The test **and** the action must be in the **same** critical section.

> ⚠️ `volatile` doesn't fix a race: it makes neither an operation indivisible nor the order between threads guaranteed.

### Finding races: ThreadSanitizer

```bash
$ gcc -g -pthread -fsanitize=thread counter.c -o counter_tsan
$ ./counter_tsan none 4 1000
WARNING: ThreadSanitizer: data race
  Read of size 8 at 0x555555558040 by thread T2:
    #0 raceTask counter.c:20
  Previous write of size 8 at 0x555555558040 by thread T1:
    #0 raceTask counter.c:20
  Location is global 'total' of size 8
...
none   total = 4000, expected = 4000 -> OK (150 ms)
```

Look at the last line: the result was **right**, and the race was found **anyway**. That's why this tool is better than running the program many times. It only sees the code that's actually executed.

---

## 17.2 Mutex

```c
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;   /* or pthread_mutex_init(&lock, NULL) */

pthread_mutex_lock(&lock);       /* waits if another thread has it */
total++;                         /* critical section */
pthread_mutex_unlock(&lock);

pthread_mutex_destroy(&lock);    /* when nobody uses it any more */
```

**The rules**

1. One mutex protects **specific data**: write which in a comment. All the code touching that data takes **that** mutex, reads included.
2. The thread that locked it is the one that unlocks it. (A binary semaphore has no owner: that's the main difference.)
3. Unlock on **every** path: early `return`, error…
4. Keep it short: no `sleep`, slow computation or `printf` inside. Copy to local variables, unlock, then display.
5. Don't lock it twice in the same thread: with a default mutex, that blocks forever.

### `trylock`

`pthread_mutex_trylock` never waits: it returns **0** (you have it) or **`EBUSY`**. Useful if you have something else to do meanwhile. Retrying in a loop is just **busy waiting**.

### What does it cost?

8 million increments:

| Method | Result | Time |
|--------|--------|------|
| No protection | ❌ 1,045,300 | 27 ms |
| Mutex at each increment | ✅ | 933 ms |
| `atomic_fetch_add` (C11, `<stdatomic.h>`) | ✅ | 246 ms |
| Local variable, one lock at the end | ✅ | **9 ms** |

The best synchronisation is the one you avoid: **work locally, share rarely**. The last one is even faster than the wrong version, because the cores don't fight over the same cache line.

An **atomic** is enough for an isolated variable. As soon as several variables must stay consistent with each other (an index *and* a counter), use a mutex.

### Deadlock (*interblocage*)

[`deadlock.c`](code/lab05/deadlock.c):

```bash
$ ./deadlock bad
thread 1: has A, wants B
thread 2: has B, wants A
thread 2: still waiting after 1 s: DEADLOCK
thread 1: still waiting after 1 s: DEADLOCK
$ ./deadlock ordered
thread 1: has A, wants B
thread 1: has both
thread 2: has A, wants B
thread 2: has both
```

A deadlock needs four conditions at once: mutual exclusion, holding one resource while waiting for another, no forced release, and a **circular wait**. The usual remedy is to break the last one: **everybody takes the locks in the same order**.

To examine a blocked program: `gdb -p PID`, then `thread apply all bt`.

---

## 17.3 Condition variables

How do you wait for "the FIFO isn't empty any more"?

| Solution | Problem |
|----------|---------|
| `while (count == 0) ;` without a lock | Data race, 100% CPU |
| Lock, test, unlock, `sched_yield()`, again | Correct, but **busy waiting**: burns CPU |
| The same with `sleep(1)` | Less CPU, but reacts late |
| **Condition variable** | Sleeps, woken at the right time ✅ |

```c
/* The one who WAITS */                        /* The one who CHANGES the state */
pthread_mutex_lock(&m);                        pthread_mutex_lock(&m);
while (count == 0)            /* while! */     count++;                     /* 1. change    */
    pthread_cond_wait(&c, &m);                 pthread_cond_signal(&c);     /* 2. notify    */
count--;                                       pthread_mutex_unlock(&m);
pthread_mutex_unlock(&m);
```

`pthread_cond_wait` does three things:

1. **releases the mutex and falls asleep, atomically** (so no notification can slip in between);
2. sleeps, without using the CPU;
3. once woken, **takes the mutex back** before returning.

### Why `while` and not `if`?

When `wait` returns, the condition may be **false**:

- another thread got the mutex first and took the element;
- `broadcast` woke several threads for a single element;
- **spurious wakeup**: POSIX allows `wait` to return for no reason.

### `signal` or `broadcast`?

| | `pthread_cond_signal` | `pthread_cond_broadcast` |
|---|---|---|
| Wakes | **At least one** waiting thread (in practice one, unspecified) | **All** |
| Use when | One thread can progress, and any of them will do | Several can progress, or they wait for different things |
| Risk if badly chosen | **Work left waiting** while threads sleep | Useless wakeups, but correct |

When in doubt, `broadcast` is the safe choice. If nobody is waiting, the notification is **lost**: that's harmless as long as you always test the variable before sleeping.

**The proof, with the course's examples.** The boss adds 100 units every 5 s; each of the 4 workers takes 10 per second. I measured each period:

| Period | `exemple_7` (`broadcast`) | `exemple_8` (`signal`) |
|--------|-----------------|---------------|
| 1 | 10 tasks, 4 workers | 10 tasks, 4 workers (none was asleep yet) |
| 2 | 10 tasks, 4 workers | **5 tasks, 1 worker**: 50 units left over |
| 3 | 10 tasks, 4 workers | 10 tasks, 2 workers |
| 4 | 10 tasks, 4 workers | 15 tasks, 3 workers |

With `signal`, 100 units arrive (10 tasks) but only one worker is woken. There's work for the others, and they go on sleeping. Here, `broadcast` is right. `signal` is right when **one change = one task**, as in the FIFO below.

---

## 17.4 Producer / consumer

```
 producers ──put()──► [ 3 | 7 | 1 |   |   |   |   |   ] ──get()──► consumers
                        ▲           ▲
                     readIdx     writeIdx        count = 3
```

A **bounded circular buffer**: indices advance with `(i + 1) % SIZE`.

**Method** (the one from the handout):

1. **Shared data:** `tab`, `readIdx`, `writeIdx`, `count` → one mutex for all of them, since they change together.
2. **Invariants:** `0 <= count <= SIZE`, and `writeIdx == (readIdx + count) % SIZE`. True whenever the mutex is free.
3. **Waits:** producer if full, consumer if empty → **two** conditions.
4. **Wakeups:** a `put` makes a consumer useful → signal `notEmpty`; a `get` frees a slot → signal `notFull`.

```c
void put(struct fifo *f, int value)            int get(struct fifo *f)
{                                              {
    lock(&f->lock);                                lock(&f->lock);
    while (f->count == FIFO_SIZE)                  while (f->count == 0)
        wait(&f->notFull, &f->lock);                   wait(&f->notEmpty, &f->lock);
    f->tab[f->writeIdx] = value;                   int value = f->tab[f->readIdx];
    f->writeIdx = (f->writeIdx + 1) % SIZE;        f->readIdx = (f->readIdx + 1) % SIZE;
    f->count++;                                    f->count--;
    signal(&f->notEmpty);                          signal(&f->notFull);
    unlock(&f->lock);                              unlock(&f->lock);
}                                                  return value;
                                               }
```

(Names shortened; complete code in [`prodcons.c`](code/lab05/prodcons.c).)

**Why two conditions?** With only one, `signal` could wake a producer when a consumer was needed. Everyone could end up asleep. With a single condition you would need `broadcast`.

### Busy waiting vs notification

One slow producer (one message every 5 ms), 4 consumers:

```bash
$ ./prodcons spin 1 4 200 5000
      elapsed 1.07 s, CPU 3.98 s          ← nearly 4 cores at 100%, to do nothing
$ ./prodcons cond 1 4 200 5000
      elapsed 1.02 s, CPU 0.01 s
```

But when everybody is always busy (4 × 2000 messages, no pause), I measured 0.01 s for `spin` and 0.02 s for `cond`: sleeping and waking have a cost too. Condition variables win when you have to **wait**.

### How do consumers stop?

| Technique | Note |
|-----------|------|
| Each consumes a number fixed in advance | Simple, but the total must be divisible |
| **Stop message** (*poison pill*): one per consumer after the last real one | Works with any numbers (used in `prodcons.c`) |
| A `finished` flag protected by the mutex + `broadcast` | Test: `while (count == 0 && !finished)` |

---

## 17.5 The other tools

| Tool | Use | Functions |
|------|-----|-----------|
| **Read/write lock** | Many readers together, **or** one writer. Good when reads dominate | `pthread_rwlock_rdlock`, `wrlock`, `unlock` |
| **Barrier** | N threads wait for each other before the next step | `pthread_barrier_init(&b, NULL, n)`, `wait` |
| **Once** | Initialise something exactly once | `pthread_once(&once, init)` |
| **Semaphore** | Counter: `sem_wait` takes a unit or waits, `sem_post` gives one back | `<semaphore.h>` |
| **Timed wait** | Give up after a deadline (an **absolute** time) | `pthread_cond_timedwait`, `pthread_mutex_timedlock` |

---

## Common mistakes

| Mistake | Consequence | Fix |
|---------|-------------|-----|
| Protecting writes only | Still a data race | Lock reads too |
| `if` before `cond_wait` | Reads an empty FIFO | `while` |
| `cond_wait` without holding the mutex | Undefined behaviour | Lock first |
| Waiting for "full" while keeping the mutex (with `sched_yield`) | Nobody can empty the FIFO: blocked | Unlock before yielding |
| Changing the state without the mutex, then `signal` | Lost wakeup | Change under the mutex |
| Two locks in different orders | Deadlock | A single global order |
| "I ran it 100 times" | Proves nothing | ThreadSanitizer + reasoning on invariants |

## Try it yourself

1. Why must `pthread_cond_wait` take the mutex as a parameter?
2. In `prodcons.c`, replace the `while` of `get` with `if`, run `./prodcons cond 1 8 20000`. What can go wrong?
3. Write a barrier for N threads with a mutex, a condition and a counter (used once).
4. Transfer money between two accounts, each with its own mutex, with no possible deadlock.

<details>
<summary>Solutions</summary>

1. To release it **at the same instant** as it falls asleep. Otherwise, a change between "unlock" and "sleep" would go unnoticed, and the thread would sleep for nothing.
2. A woken consumer can find the FIFO already emptied by another: it re-reads an old slot and `count` becomes -1. I tried it 6 times: 6 failures, with about 18,000 of the 20,000 messages lost or duplicated.
3. ```c
   pthread_mutex_lock(&m);
   if (++arrived == N)
       pthread_cond_broadcast(&c);
   else
       while (arrived < N)
           pthread_cond_wait(&c, &m);
   pthread_mutex_unlock(&m);
   ```
4. Always lock the account with the **smallest number** first, whatever the direction of the transfer (and refuse a transfer from an account to itself).

</details>

---

[← Previous: Threads with Pthreads](16-threads.md) · [Home](README.md) · [Next: Lab 5 walkthrough →](18-lab05-walkthrough.md)
