/* threads.c: Lab 5, 2.1. N threads get their number and return number * 10.
 * Usage: ./threads [N] */
#include <pthread.h>
#include "check.h"

/* One structure per thread: works for any number of arguments and results */
struct job {
    pthread_t tid;
    int number;                     /* in  */
    int result;                     /* out */
};

static void *task(void *arg)
{
    struct job *job = arg;

    printf("thread %d: hello\n", job->number);
    job->result = job->number * 10;
    return job;                     /* outlives the thread: it's in main's array */
}

int main(int argc, char *argv[])
{
    int n = argc > 1 ? atoi(argv[1]) : 4;
    if (n <= 0) {
        fprintf(stderr, "Usage: %s [N > 0]\n", argv[0]);
        return 2;
    }

    struct job *jobs = calloc((size_t) n, sizeof *jobs);
    if (jobs == NULL) {
        perror("calloc");
        return EXIT_FAILURE;
    }

    for (int i = 0; i < n; i++) {
        jobs[i].number = i;         /* &i would be WRONG: i changes while threads read it */
        check(pthread_create(&jobs[i].tid, NULL, task, &jobs[i]), "pthread_create");
    }
    for (int i = 0; i < n; i++) {
        void *ret;
        check(pthread_join(jobs[i].tid, &ret), "pthread_join");
        printf("main: thread %d returned %d\n", i, ((struct job *) ret)->result);
    }

    free(jobs);
    return EXIT_SUCCESS;
}
