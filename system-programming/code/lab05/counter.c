/* counter.c: Lab 5, 2.2. N threads increment one global variable many times.
 * Usage: ./counter none | mutex | atomic | local  [THREADS] [ITERATIONS]
 *   none    data race: wrong result (and undefined behaviour)
 *   mutex   one lock per increment: right, slow
 *   atomic  C11 atomic increment: right, faster
 *   local   add up in a local variable, lock once at the end: right, fastest */
#include <pthread.h>
#include <stdatomic.h>
#include <time.h>
#include "check.h"

static volatile long total = 0;     /* volatile only stops GCC merging the loop: it does NOT fix the race */
static atomic_long atomicTotal = 0;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static long iterations = 1000000;

static void *raceTask(void *arg)
{
    for (long i = 0; i < iterations; i++)
        total++;                    /* read, add, write: 3 steps */
    return arg;
}

static void *mutexTask(void *arg)
{
    for (long i = 0; i < iterations; i++) {
        check(pthread_mutex_lock(&lock), "lock");
        total++;
        check(pthread_mutex_unlock(&lock), "unlock");
    }
    return arg;
}

static void *atomicTask(void *arg)
{
    for (long i = 0; i < iterations; i++)
        atomic_fetch_add(&atomicTotal, 1);
    return arg;
}

static void *localTask(void *arg)
{
    volatile long mine = 0;         /* on this thread's own stack */

    for (long i = 0; i < iterations; i++)
        mine++;
    check(pthread_mutex_lock(&lock), "lock");
    total += mine;
    check(pthread_mutex_unlock(&lock), "unlock");
    return arg;
}

int main(int argc, char *argv[])
{
    void *(*task)(void *) = NULL;
    int n = argc > 2 ? atoi(argv[2]) : 8;
    if (argc > 3)
        iterations = atol(argv[3]);
    if (argc > 1) {
        if (strcmp(argv[1], "none") == 0)   task = raceTask;
        if (strcmp(argv[1], "mutex") == 0)  task = mutexTask;
        if (strcmp(argv[1], "atomic") == 0) task = atomicTask;
        if (strcmp(argv[1], "local") == 0)  task = localTask;
    }
    if (task == NULL || n <= 0 || iterations <= 0) {
        fprintf(stderr, "Usage: %s none|mutex|atomic|local [THREADS] [ITERATIONS]\n", argv[0]);
        return 2;
    }

    pthread_t *tids = malloc((size_t) n * sizeof *tids);
    if (tids == NULL) {
        perror("malloc");
        return EXIT_FAILURE;
    }

    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (int i = 0; i < n; i++)
        check(pthread_create(&tids[i], NULL, task, NULL), "pthread_create");
    for (int i = 0; i < n; i++)
        check(pthread_join(tids[i], NULL), "pthread_join");
    clock_gettime(CLOCK_MONOTONIC, &t1);
    free(tids);

    long got = total + atomic_load(&atomicTotal), expected = n * iterations;
    printf("%-6s total = %ld, expected = %ld -> %s (%.0f ms)\n", argv[1], got, expected,
           got == expected ? "OK" : "WRONG",
           (t1.tv_sec - t0.tv_sec) * 1e3 + (t1.tv_nsec - t0.tv_nsec) / 1e6);
    return got == expected ? EXIT_SUCCESS : EXIT_FAILURE;
}
