/* zombie_orphan.c: make a zombie, or an orphan, and look at it.
 * Usage: ./zombie_orphan zombie | orphan */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static pid_t forkOrDie(void)
{
    fflush(stdout);
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        exit(EXIT_FAILURE);
    }
    return pid;
}

static void showProcess(pid_t pid)
{
    char cmd[64];

    snprintf(cmd, sizeof cmd, "ps -o pid,ppid,stat,comm -p %d", (int) pid);
    fflush(stdout);
    if (system(cmd) == -1)
        perror("system");
}

static void zombie(void)
{
    pid_t pid = forkOrDie();
    if (pid == 0)
        _exit(0);                       /* the child dies at once */

    sleep(1);                           /* the parent does NOT wait() yet */
    printf("child %d is dead, not waited for:\n", (int) pid);
    showProcess(pid);

    if (waitpid(pid, NULL, 0) == -1)
        perror("waitpid");
    printf("after waitpid():\n");
    showProcess(pid);                   /* header only: the entry is gone */
}

static void orphan(void)
{
    int done[2];                        /* lets this process wait for its grandchild */
    char c;

    if (pipe(done) == -1) {
        perror("pipe");
        exit(EXIT_FAILURE);
    }

    pid_t middle = forkOrDie();
    if (middle == 0) {
        if (forkOrDie() > 0) {
            sleep(1);
            _exit(0);                   /* the middle process dies first */
        }
        printf("my parent is %d\n", (int) getppid());
        sleep(2);                       /* ...and I outlive it */
        printf("my parent is now %d:\n", (int) getppid());
        showProcess(getppid());
        exit(EXIT_SUCCESS);             /* closes done[1] */
    }

    close(done[1]);
    waitpid(middle, NULL, 0);
    while (read(done[0], &c, 1) > 0)    /* 0 = every writer is gone */
        ;
    close(done[0]);
}

int main(int argc, char *argv[])
{
    if (argc == 2 && strcmp(argv[1], "zombie") == 0)
        zombie();
    else if (argc == 2 && strcmp(argv[1], "orphan") == 0)
        orphan();
    else {
        fprintf(stderr, "Usage: %s zombie | orphan\n", argv[0]);
        return 2;
    }
    return EXIT_SUCCESS;
}
