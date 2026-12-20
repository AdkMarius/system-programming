/* run_cmd.c: what a shell does for each command: fork + exec + wait.
 * Usage: ./run_cmd COMMAND [ARG...] */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s COMMAND [ARG...]\n", argv[0]);
        return 2;
    }

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return EXIT_FAILURE;
    }

    if (pid == 0) {
        execvp(argv[1], &argv[1]);              /* argv is already NULL-terminated */
        /* Only reached if exec FAILED */
        int err = errno;
        fprintf(stderr, "%s: %s\n", argv[1], strerror(err));
        _exit(err == ENOENT ? 127 : 126);       /* same convention as the shell */
    }

    int status;
    while (waitpid(pid, &status, 0) == -1) {
        if (errno != EINTR) {
            perror("waitpid");
            return EXIT_FAILURE;
        }
    }

    if (WIFEXITED(status)) {
        printf("[PID %d: exit status %d]\n", (int) pid, WEXITSTATUS(status));
        return WEXITSTATUS(status);
    }
    printf("[PID %d: killed by signal %d (%s)]\n",
           (int) pid, WTERMSIG(status), strsignal(WTERMSIG(status)));
    return 128 + WTERMSIG(status);
}
