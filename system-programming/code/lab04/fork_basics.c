/* fork_basics.c: one fork(), two processes, two copies of the variables.
 * Usage: ./fork_basics */
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int x = 10;

    printf("before fork: PID %d, x = %d\n", (int) getpid(), x);
    fflush(stdout);                 /* or the child would inherit (and reprint) the buffer */

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return EXIT_FAILURE;
    }

    if (pid == 0) {                 /* ---- child ---- */
        x += 5;                     /* changes the child's copy only */
        printf("child : PID %d, parent %d, fork() gave %d, x = %d\n",
               (int) getpid(), (int) getppid(), (int) pid, x);
        exit(7);                    /* status read by the parent */
    }

    /* ---- parent ---- */
    int status;
    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        return EXIT_FAILURE;
    }
    printf("parent: PID %d, fork() gave %d, x = %d\n", (int) getpid(), (int) pid, x);
    if (WIFEXITED(status))
        printf("parent: child exited with status %d\n", WEXITSTATUS(status));
    return EXIT_SUCCESS;
}
