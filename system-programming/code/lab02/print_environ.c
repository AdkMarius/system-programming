/*
 * print_environ.c - Lab 2, part 4.3: dump the whole environment through `environ`.
 * Try: ./print_environ | head     env -i A=1 B=2 ./print_environ
 */
#include <stdio.h>

extern char **environ;   /* defined by the C library; NULL-terminated array of "NAME=value" */

int main(void)
{
    for (int nro_var = 0; environ[nro_var] != NULL; nro_var++)
        printf("%d :\t%s\n", nro_var, environ[nro_var]);
    return 0;
}
