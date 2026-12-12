/*
 * args.c - Lab 2, part 4.2: what main() receives from the shell.
 * Try: ./args one "two words" 3
 */
#include <stdio.h>

int main(int argc, char *argv[])
{
    printf("My name is %s and I was sent %d parameters\n", argv[0], argc - 1);

    for (int i = 0; i < argc; i++)
        printf("argv[%d] = \"%s\"\n", i, argv[i]);
    printf("argv[%d] = %p (always NULL)\n", argc, (void *)argv[argc]);

    return 0;   /* read it in the shell with: echo $? */
}
