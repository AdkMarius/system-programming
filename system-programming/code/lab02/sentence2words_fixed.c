/*
 * sentence2words_fixed.c - Lab 2, part 3: the classmate's buggy program, fixed.
 *
 * Reads a whole line (spaces included), splits it into words,
 * stores each word in its own exactly-sized heap block, prints them, frees everything.
 *
 * Build: gcc -Wall -Wextra -g -o sentence2words_fixed sentence2words_fixed.c
 */
#include <stdio.h>
#include <stdlib.h>   /* malloc, free, exit: missing in the original */
#include <string.h>   /* strlen, strcspn, memcpy */

#define MAX_SENTENCE 150

static void displayWords(char **words, int nbWords)
{
    for (int i = 0; i < nbWords; i++)
        printf("word %d: \"%s\"\n", i + 1, words[i]);   /* %s for a string, %c for one char */
}

static void freeWords(char **words, int nbWords)
{
    for (int i = 0; i < nbWords; i++)
        free(words[i]);            /* inner blocks first... */
    free(words);                   /* ...then the array of pointers */
}

int main(void)
{
    char sentence[MAX_SENTENCE];

    printf("Enter your sentence: ");
    if (fgets(sentence, sizeof sentence, stdin) == NULL) {   /* fgets keeps spaces, scanf("%s") does not */
        fprintf(stderr, "No input\n");
        return EXIT_FAILURE;
    }
    sentence[strcspn(sentence, "\n")] = '\0';                /* fgets also keeps the '\n': remove it */

    /* Pass 1: count words. A word starts where a non-space follows a space (or the start). */
    int nbWords = 0;
    for (size_t i = 0; sentence[i] != '\0'; i++)
        if (sentence[i] != ' ' && (i == 0 || sentence[i - 1] == ' '))
            nbWords++;

    if (nbWords == 0) {
        printf("No words.\n");
        return EXIT_SUCCESS;
    }

    char **words = malloc(nbWords * sizeof *words);
    if (words == NULL) {
        perror("malloc");
        return EXIT_FAILURE;
    }

    /* Pass 2: copy each word into a block of exactly (length + 1) bytes, +1 for '\0'. */
    size_t i = 0;
    for (int w = 0; w < nbWords; w++) {
        while (sentence[i] == ' ')                  /* skip spaces before the word */
            i++;
        size_t len = strcspn(&sentence[i], " ");    /* length of the word */
        words[w] = malloc(len + 1);
        if (words[w] == NULL) {
            perror("malloc");
            freeWords(words, w);                    /* free what was already allocated */
            return EXIT_FAILURE;
        }
        memcpy(words[w], &sentence[i], len);
        words[w][len] = '\0';
        i += len;
    }

    displayWords(words, nbWords);
    freeWords(words, nbWords);
    return EXIT_SUCCESS;
}
