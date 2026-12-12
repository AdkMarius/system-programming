/*
 * lseek_demo.c - Lab 3, part 3.4: move the file offset with lseek(), and create a "hole".
 */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

#define CHECK(call) do { if ((call) == -1) { perror(#call); exit(EXIT_FAILURE); } } while (0)

int main(void)
{
    const char *name = "lseek_demo.dat";
    int fd;
    CHECK(fd = open(name, O_RDWR | O_CREAT | O_TRUNC, 0644));

    CHECK(write(fd, "ABCDEFGHIJ", 10));
    printf("after write          : offset = %ld\n", (long) lseek(fd, 0, SEEK_CUR));

    char c;
    CHECK(lseek(fd, 3, SEEK_SET));          /* absolute: byte 3 = 'D' */
    CHECK(read(fd, &c, 1));
    printf("SEEK_SET 3, read     : '%c', offset now %ld\n", c, (long) lseek(fd, 0, SEEK_CUR));

    CHECK(lseek(fd, 2, SEEK_CUR));          /* relative: 4 + 2 = 6 = 'G' */
    CHECK(read(fd, &c, 1));
    printf("SEEK_CUR +2, read    : '%c'\n", c);

    CHECK(lseek(fd, -1, SEEK_END));         /* from the end: last byte 'J' */
    CHECK(read(fd, &c, 1));
    printf("SEEK_END -1, read    : '%c'\n", c);

    printf("file size (SEEK_END) : %ld bytes\n", (long) lseek(fd, 0, SEEK_END));

    /* Jump 1 MiB past the end and write: the gap is a "hole", read as zeros, not stored on disk. */
    CHECK(lseek(fd, 1024 * 1024, SEEK_END));
    CHECK(write(fd, "END", 3));

    struct stat sb;
    CHECK(fstat(fd, &sb));
    printf("with a 1 MiB hole    : st_size = %lld bytes, really allocated = %lld bytes\n",
           (long long) sb.st_size, (long long) sb.st_blocks * 512);

    CHECK(close(fd));
    CHECK(unlink(name));
    return 0;
}
