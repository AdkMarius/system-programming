/* deadlock.c: two threads, two mutexes.
 * Usage: ./deadlock bad | ordered
 *   bad      each thread takes the locks in a different order: deadlock
 *            (detected here with a 1-second timeout instead of hanging forever)
 *   ordered  everybody takes A then B: no deadlock possible */
#include <errno.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include "check.h"

static pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER, B = PTHREAD_MUTEX_INITIALIZER;
static int ordered;

static void *task(void *arg)
{
    int id = (int) (long) arg;
    int swap = id == 2 && !ordered;             /* thread 2 takes B first */
    pthread_mutex_t *first = swap ? &B : &A, *second = swap ? &A : &B;
    struct timespec limit;

    check(pthread_mutex_lock(first), "lock");
    printf("thread %d: has %s, wants %s\n", id, swap ? "B" : "A", swap ? "A" : "B");
    usleep(100000);                             /* leave the other one time to lock */

    clock_gettime(CLOCK_REALTIME, &limit);
    limit.tv_sec += 1;
    int rc = pthread_mutex_timedlock(second, &limit);
    if (rc == ETIMEDOUT) {
        printf("thread %d: still waiting after 1 s: DEADLOCK\n", id);
    } else {
        check(rc, "timedlock");
        printf("thread %d: has both\n", id);
        check(pthread_mutex_unlock(second), "unlock");
    }
    check(pthread_mutex_unlock(first), "unlock");
    return NULL;
}

int main(int argc, char *argv[])
{
    pthread_t t1, t2;

    if (argc != 2 || (strcmp(argv[1], "bad") != 0 && strcmp(argv[1], "ordered") != 0)) {
        fprintf(stderr, "Usage: %s bad | ordered\n", argv[0]);
        return 2;
    }
    ordered = strcmp(argv[1], "ordered") == 0;
    check(pthread_create(&t1, NULL, task, (void *) 1L), "create");
    check(pthread_create(&t2, NULL, task, (void *) 2L), "create");
    check(pthread_join(t1, NULL), "join");
    check(pthread_join(t2, NULL), "join");
    return EXIT_SUCCESS;
}
