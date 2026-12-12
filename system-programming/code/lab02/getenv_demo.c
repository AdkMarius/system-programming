/*
 * getenv_demo.c - Lab 2, part 4.3: read one environment variable.
 * Try: ./getenv_demo     ECOLE=esiea ./getenv_demo     ./getenv_demo HOME
 */
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    const char *names[] = { "PATH", "ECOLE" };
    int n = 2;

    if (argc > 1) {                 /* names given on the command line replace the defaults */
        for (int i = 1; i < argc; i++) {
            const char *value = getenv(argv[i]);
            printf("%s = %s\n", argv[i], value ? value : "(not set)");
        }
        return 0;
    }

    for (int i = 0; i < n; i++) {
        const char *value = getenv(names[i]);
        if (value == NULL)          /* getenv returns NULL if the variable doesn't exist */
            printf("%s is not set\n", names[i]);
        else
            printf("%s = %s\n", names[i], value);
    }
    return 0;
}
