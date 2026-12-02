/*
 * sentence2words_dynamic.c - Lab 1 "code evolution"
 *
 *  - reads a sentence typed by the user (it may contain spaces)
 *  - stores each word in an array sized DYNAMICALLY (number of words and the
 *    length of each word are not fixed in advance)
 *  - frees all memory before exiting
 *  - displays the array through two functions (displayWords -> displayWord)
 *
 * Build: gcc -Wall -Wextra -g -o sentence2words_dynamic sentence2words_dynamic.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SENTENCE 1024

void displayWord(const char *word)
{
    printf("%s\n", word);
}

void displayWords(char **words, int count)
{
    for (int i = 0; i < count; i++)
        displayWord(words[i]);
}

/* Count words: a word starts where a non-space follows a space (or the start). */
int countWords(const char *s)
{
    int count = 0, inWord = 0;
    for (; *s != '\0'; s++) {
        if (*s != ' ' && !inWord) { count++; inWord = 1; }
        else if (*s == ' ')       { inWord = 0; }
    }
    return count;
}

void freeWords(char **words, int count)
{
    for (int i = 0; i < count; i++)
        free(words[i]);          /* 1. free each word        */
    free(words);                 /* 2. then the pointer array */
}

int main(void)
{
    char sentence[MAX_SENTENCE];

    printf("Type a sentence (max %d characters)\n>> ", MAX_SENTENCE - 2);
    if (fgets(sentence, sizeof sentence, stdin) == NULL) {
        fprintf(stderr, "No input.\n");
        return EXIT_FAILURE;
    }
    sentence[strcspn(sentence, "\n")] = '\0';   /* remove the trailing newline */

    int count = countWords(sentence);
    if (count == 0) {
        printf("(no words)\n");
        return EXIT_SUCCESS;
    }

    /* array of `count` POINTERS: note sizeof(char *), not 1 byte per word */
    char **words = malloc(count * sizeof(char *));
    if (words == NULL) { perror("malloc"); return EXIT_FAILURE; }

    int k = 0;
    const char *p = sentence;
    while (*p != '\0') {
        while (*p == ' ') p++;                  /* skip spaces (handles "a   b") */
        if (*p == '\0') break;
        const char *start = p;
        while (*p != ' ' && *p != '\0') p++;    /* find the end of the word */
        size_t len = (size_t)(p - start);

        words[k] = malloc(len + 1);             /* +1 for the final '\0' */
        if (words[k] == NULL) { perror("malloc"); freeWords(words, k); return EXIT_FAILURE; }
        memcpy(words[k], start, len);
        words[k][len] = '\0';
        k++;
    }

    displayWords(words, count);
    freeWords(words, count);
    return EXIT_SUCCESS;
}
