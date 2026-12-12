/*
 * system_status.c - Lab 2, part 5: run a shell command with system() and decode its status.
 *
 * Default command: "printenv | wc -l" (number of environment variables).
 * Try: ./system_status     ./system_status "exit 3"     ./system_status nosuchcmd
 *      ./system_status "kill -TERM \$\$"
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>   /* WIFEXITED, WEXITSTATUS, WIFSIGNALED, WTERMSIG */

int main(int argc, char *argv[])
{
    const char *cmd = (argc > 1) ? argv[1] : "printenv | wc -l";

    printf("Running: %s\n", cmd);
    fflush(stdout);                 /* flush before the child writes to the same terminal */

    int status = system(cmd);       /* runs: /bin/sh -c "cmd", waits for it */

    if (status == -1) {
        perror("system");           /* the child process couldn't even be created */
        return EXIT_FAILURE;
    }

    printf("raw status = %d (0x%04x)\n", status, status);
    if (WIFEXITED(status))
        printf("shell exited normally, exit code = %d%s\n", WEXITSTATUS(status),
               WEXITSTATUS(status) == 127 ? " (127: command not found)" : "");
    else if (WIFSIGNALED(status))
        printf("shell was killed by signal %d\n", WTERMSIG(status));

    return EXIT_SUCCESS;
}
