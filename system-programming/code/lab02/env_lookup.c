/*
 * env_lookup.c - Lab 2, part 6: count the environment variables and look one up, using `environ`.
 *
 * Usage: ./env_lookup NAME
 * Exit status: 0 = found, 1 = not found, 2 = wrong usage.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern char **environ;

int main(int argc, char *argv[])
{
    /* 1. Count: walk the array until its NULL terminator.
     *    Don't use "printenv | wc -l" as the bound: it counts LINES, not variables. */
    int nb = 0;
    while (environ[nb] != NULL)
        nb++;
    printf("Number of environment variables: %d\n", nb);

    if (argc != 2) {
        fprintf(stderr, "Usage: %s VARIABLE_NAME\n", argv[0]);
        return 2;
    }

    /* 2. Search: an entry matches if it starts with NAME and the next char is '='.
     *    (Just strncmp would make "HOME" match "HOMEBREW=...") */
    const char *name = argv[1];
    size_t len = strlen(name);

    for (int i = 0; environ[i] != NULL; i++) {
        if (strncmp(environ[i], name, len) == 0 && environ[i][len] == '=') {
            printf("%s = %s (entry #%d)\n", name, environ[i] + len + 1, i);
            return 0;
        }
    }

    printf("Variable '%s' does not exist.\n", name);
    return 1;
}
