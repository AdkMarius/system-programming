/*
 * errno_demo.c - Lab 2, part 6: report errors with errno, strerror() and perror().
 * Try: ./errno_demo     ./errno_demo /etc/passwd     ./errno_demo /etc/shadow
 */
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>    /* errno, ENOENT, EACCES... */
#include <string.h>   /* strerror */

int main(int argc, char *argv[])
{
    const char *path = (argc > 1) ? argv[1] : "/etc/password";   /* typo on purpose: it's /etc/passwd */

    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        int err = errno;   /* save it at once: the next library call may overwrite errno */

        /* Way 1: errno + strerror(), you choose the format */
        fprintf(stderr, "Error number : %d (%s)\n", err,
                err == ENOENT ? "ENOENT" : err == EACCES ? "EACCES" : "other");
        fprintf(stderr, "Description  : %s\n", strerror(err));

        /* Way 2: perror(), prints "<your text>: <message for errno>" on stderr */
        errno = err;
        perror(path);
        return EXIT_FAILURE;
    }

    printf("%s opened successfully\n", path);
    fclose(fp);
    return EXIT_SUCCESS;
}
