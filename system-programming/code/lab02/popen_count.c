/*
 * popen_count.c - Lab 2, part 5 (going further): get a command's OUTPUT into a C variable.
 * system() lets the output go to the terminal; popen() gives it to you as a FILE*.
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>

int main(void)
{
    FILE *fp = popen("printenv | wc -l", "r");   /* "r": we read what the command writes */
    if (fp == NULL) {
        perror("popen");
        return EXIT_FAILURE;
    }

    int count;
    int ok = fscanf(fp, "%d", &count);
    int status = pclose(fp);                     /* waits for the command, returns its status */

    if (ok != 1) {
        fprintf(stderr, "Could not read a number from the command\n");
        return EXIT_FAILURE;
    }
    printf("printenv | wc -l says %d lines (exit code %d)\n",
           count, WIFEXITED(status) ? WEXITSTATUS(status) : -1);
    return EXIT_SUCCESS;
}
