/*
 * crash_demo.c - a DELIBERATELY broken program to practise crash debugging.
 * Bug: malloc(count) allocates `count` BYTES instead of `count` POINTERS
 * (count * sizeof(char *) = count * 8 bytes on x86-64).
 * Writing past the allocated block corrupts the heap -> free() aborts.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *list[] = { "a", "little", "step", "for", "the", "man" };
    int count = 6;

    char **words = malloc(count);              /* BUG: should be count * sizeof(char *) */
    for (int i = 0; i < count; i++) {
        words[i] = malloc(strlen(list[i]) + 1);
        strcpy(words[i], list[i]);
    }
    for (int i = 0; i < count; i++)
        printf("%s\n", words[i]);
    for (int i = 0; i < count; i++)
        free(words[i]);
    free(words);
    return 0;
}
