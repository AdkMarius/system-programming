/* segfault_demo.c - simplest possible crash: writing through a NULL pointer. */
#include <stdio.h>

void writeValue(int *p, int value)
{
    *p = value;          /* p is NULL -> Segmentation fault */
}

int main(void)
{
    int *ptr = NULL;
    printf("About to crash...\n");
    writeValue(ptr, 42);
    return 0;
}
