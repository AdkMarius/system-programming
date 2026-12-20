/* parent_child.c: Lab 4 part 2. The parent controls a child with a signal.
 *   p: ask the child to terminate (SIGTERM), then wait for it
 *   i: show the child's PID and PPID
 *   anything else is ignored; Ctrl-D acts like p
 * Usage: ./parent_child */
#define _GNU_SOURCE                     /* getline, strsignal */
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static volatile sig_atomic_t gotTerm = 0;

static void onTerm(int sig)
{
    (void) sig;
    gotTerm = 1;                        /* a handler should do as little as possible */
}

static void child(const sigset_t *oldMask)
{
    struct sigaction sa;

    memset(&sa, 0, sizeof sa);
    sa.sa_handler = onTerm;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGTERM, &sa, NULL) == -1) {
        perror("sigaction");
        exit(EXIT_FAILURE);
    }

    printf("[child]  PID %d, parent %d, waiting for a signal\n",
           (int) getpid(), (int) getppid());
    fflush(stdout);

    /* SIGTERM is blocked since before the fork. sigsuspend() unblocks it AND
     * sleeps in one atomic step, so the signal can't slip in between the test
     * and the sleep (it could with "while (!gotTerm) pause();"). */
    while (!gotTerm)
        sigsuspend(oldMask);

    printf("[child]  SIGTERM received, bye\n");
    exit(EXIT_SUCCESS);
}

static void reap(pid_t pid)
{
    int status;

    while (waitpid(pid, &status, 0) == -1) {
        if (errno != EINTR) {
            perror("waitpid");
            exit(EXIT_FAILURE);
        }
    }
    if (WIFEXITED(status))
        printf("[parent] child %d exited with status %d\n", (int) pid, WEXITSTATUS(status));
    else if (WIFSIGNALED(status))
        printf("[parent] child %d killed by signal %d (%s)\n",
               (int) pid, WTERMSIG(status), strsignal(WTERMSIG(status)));
}

int main(void)
{
    sigset_t block, oldMask;
    char *line = NULL;                  /* getline() allocates: no line is ever cut in two */
    size_t size = 0;

    sigemptyset(&block);
    sigaddset(&block, SIGTERM);
    if (sigprocmask(SIG_BLOCK, &block, &oldMask) == -1) {   /* inherited by the child */
        perror("sigprocmask");
        return EXIT_FAILURE;
    }

    fflush(stdout);
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return EXIT_FAILURE;
    }
    if (pid == 0)
        child(&oldMask);                                    /* never returns */

    if (sigprocmask(SIG_SETMASK, &oldMask, NULL) == -1)     /* parent: back to normal */
        perror("sigprocmask");

    printf("[parent] PID %d, child %d. Commands: p = stop the child, i = info\n",
           (int) getpid(), (int) pid);
    fflush(stdout);

    while (getline(&line, &size, stdin) != -1) {
        if (strcmp(line, "p\n") == 0)
            break;
        if (strcmp(line, "i\n") == 0) {
            printf("[parent] child: PID %d, PPID %d\n", (int) pid, (int) getpid());
            fflush(stdout);
        }
    }

    free(line);

    if (kill(pid, SIGTERM) == -1)
        perror("kill");
    reap(pid);
    return EXIT_SUCCESS;
}
