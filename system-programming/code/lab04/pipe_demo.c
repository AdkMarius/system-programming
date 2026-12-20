/* pipe_demo.c: "ls | wc -l" by hand: pipe + 2 forks + dup2 + exec.
 * Usage: ./pipe_demo */
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/* Start argv with descriptor `from` installed as descriptor `to` */
static pid_t spawn(char *const argv[], int from, int to, const int p[2])
{
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        exit(EXIT_FAILURE);
    }
    if (pid == 0) {
        if (dup2(from, to) == -1) {
            perror("dup2");
            _exit(126);
        }
        close(p[0]);                /* the copy made by dup2 is enough */
        close(p[1]);
        execvp(argv[0], argv);
        perror(argv[0]);
        _exit(127);
    }
    return pid;
}

int main(void)
{
    char *const ls[] = { "ls", NULL };
    char *const wc[] = { "wc", "-l", NULL };
    int p[2];                       /* p[0] = read end, p[1] = write end */

    if (pipe(p) == -1) {
        perror("pipe");
        return EXIT_FAILURE;
    }
    pid_t a = spawn(ls, p[1], STDOUT_FILENO, p);
    pid_t b = spawn(wc, p[0], STDIN_FILENO, p);

    close(p[0]);
    close(p[1]);                    /* forget this one and wc never sees end of file */
    waitpid(a, NULL, 0);
    waitpid(b, NULL, 0);
    return EXIT_SUCCESS;
}
