/* prodcons.c: Lab 5, part 3. Producers / consumers around a bounded FIFO.
 * Usage: ./prodcons spin | cond  [PRODUCERS] [CONSUMERS] [MESSAGES_PER_PRODUCER] [PRODUCER_PAUSE_US]
 *   spin  busy waiting: unlock, sched_yield(), try again   (3.1 and 3.2)
 *   cond  condition variables: sleep until notified        (3.3)
 * Every message has its own number, so we can check that each is consumed
 * exactly once. Consumers stop on a STOP message, so any numbers work. */
#include <pthread.h>
#include <sched.h>
#include <time.h>
#include <unistd.h>
#include "check.h"

#define FIFO_SIZE 8
#define STOP (-1)

struct fifo {
    int tab[FIFO_SIZE];
    int readIdx;                    /* next slot to read  */
    int writeIdx;                   /* next slot to write */
    int count;                      /* invariant: 0 <= count <= FIFO_SIZE */
    pthread_mutex_t lock;           /* protects all the fields above */
    pthread_cond_t notFull;         /* producers sleep here  */
    pthread_cond_t notEmpty;        /* consumers sleep here */
};

static struct fifo fifo;
static int useCond, messages = 2000, pauseUs = 0;
static int *seen;                   /* seen[m] = how many times message m was consumed */

static void initFifo(struct fifo *f)
{
    f->readIdx = f->writeIdx = f->count = 0;
    check(pthread_mutex_init(&f->lock, NULL), "mutex_init");
    check(pthread_cond_init(&f->notFull, NULL), "cond_init");
    check(pthread_cond_init(&f->notEmpty, NULL), "cond_init");
}

static void destroyFifo(struct fifo *f)
{
    check(pthread_cond_destroy(&f->notEmpty), "cond_destroy");
    check(pthread_cond_destroy(&f->notFull), "cond_destroy");
    check(pthread_mutex_destroy(&f->lock), "mutex_destroy");
}

/* Called with the lock held, returns with the lock held. The caller tests again. */
static void waitChange(struct fifo *f, pthread_cond_t *cond)
{
    if (useCond) {
        check(pthread_cond_wait(cond, &f->lock), "cond_wait");
    } else {
        check(pthread_mutex_unlock(&f->lock), "unlock");    /* or nobody could change the FIFO */
        sched_yield();
        check(pthread_mutex_lock(&f->lock), "lock");
    }
}

static void put(struct fifo *f, int value)
{
    check(pthread_mutex_lock(&f->lock), "lock");
    while (f->count == FIFO_SIZE)                           /* while, never if */
        waitChange(f, &f->notFull);

    f->tab[f->writeIdx] = value;
    f->writeIdx = (f->writeIdx + 1) % FIFO_SIZE;
    f->count++;
    check(pthread_cond_signal(&f->notEmpty), "signal");     /* one slot filled: wake one consumer */
    check(pthread_mutex_unlock(&f->lock), "unlock");
}

static int get(struct fifo *f)
{
    check(pthread_mutex_lock(&f->lock), "lock");
    while (f->count == 0)
        waitChange(f, &f->notEmpty);

    int value = f->tab[f->readIdx];
    f->readIdx = (f->readIdx + 1) % FIFO_SIZE;
    f->count--;
    check(pthread_cond_signal(&f->notFull), "signal");      /* one slot freed: wake one producer */
    check(pthread_mutex_unlock(&f->lock), "unlock");
    return value;
}

static void *producer(void *arg)
{
    int first = (int) (long) arg * messages;

    for (int i = 0; i < messages; i++) {
        if (pauseUs > 0)
            usleep((useconds_t) pauseUs);                   /* simulate slow production */
        put(&fifo, first + i);
    }
    return NULL;
}

static void *consumer(void *arg)
{
    int value;

    (void) arg;
    while ((value = get(&fifo)) != STOP)
        __atomic_fetch_add(&seen[value], 1, __ATOMIC_RELAXED);  /* outside the lock */
    return NULL;
}

static double seconds(clockid_t clock)
{
    struct timespec t;

    clock_gettime(clock, &t);
    return (double) t.tv_sec + (double) t.tv_nsec / 1e9;
}

int main(int argc, char *argv[])
{
    int np = argc > 2 ? atoi(argv[2]) : 4;
    int nc = argc > 3 ? atoi(argv[3]) : 4;
    if (argc > 4)
        messages = atoi(argv[4]);
    if (argc > 5)
        pauseUs = atoi(argv[5]);
    if (argc < 2 || (strcmp(argv[1], "spin") != 0 && strcmp(argv[1], "cond") != 0)
        || np <= 0 || nc <= 0 || messages <= 0 || pauseUs < 0) {
        fprintf(stderr, "Usage: %s spin|cond [PRODUCERS] [CONSUMERS] [MESSAGES] [PAUSE_US]\n", argv[0]);
        return 2;
    }
    useCond = strcmp(argv[1], "cond") == 0;

    int total = np * messages;
    pthread_t *prod = malloc((size_t) np * sizeof *prod);
    pthread_t *cons = malloc((size_t) nc * sizeof *cons);
    seen = calloc((size_t) total, sizeof *seen);
    if (prod == NULL || cons == NULL || seen == NULL) {
        perror("malloc");
        return EXIT_FAILURE;
    }

    initFifo(&fifo);
    double wall = seconds(CLOCK_MONOTONIC);
    for (long i = 0; i < nc; i++)
        check(pthread_create(&cons[i], NULL, consumer, NULL), "create consumer");
    for (long i = 0; i < np; i++)
        check(pthread_create(&prod[i], NULL, producer, (void *) i), "create producer");

    for (int i = 0; i < np; i++)
        check(pthread_join(prod[i], NULL), "join producer");
    for (int i = 0; i < nc; i++)
        put(&fifo, STOP);                                   /* one per consumer, after all the real messages */
    for (int i = 0; i < nc; i++)
        check(pthread_join(cons[i], NULL), "join consumer");
    wall = seconds(CLOCK_MONOTONIC) - wall;

    int bad = 0;
    for (int m = 0; m < total; m++)
        bad += seen[m] != 1;
    printf("%s: %d producers, %d consumers, %d messages, %d lost or duplicated -> %s\n",
           argv[1], np, nc, total, bad, bad == 0 && fifo.count == 0 ? "OK" : "WRONG");
    printf("      elapsed %.2f s, CPU %.2f s\n", wall, seconds(CLOCK_PROCESS_CPUTIME_ID));

    destroyFifo(&fifo);
    free(seen);
    free(cons);
    free(prod);
    return bad == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
