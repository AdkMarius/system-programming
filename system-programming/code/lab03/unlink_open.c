/*
 * unlink_open.c - Lab 3, part 3.1: an inode is freed only when it has 0 names AND nobody has it open.
 */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

#define CHECK(call) do { if ((call) == -1) { perror(#call); exit(EXIT_FAILURE); } } while (0)

int main(void)
{
    int fd;
    CHECK(fd = open("ghost.txt", O_RDWR | O_CREAT | O_TRUNC, 0644));
    CHECK(write(fd, "still here\n", 11));

    CHECK(unlink("ghost.txt"));                         /* remove its only name */
    printf("unlink done; access(\"ghost.txt\") -> %s\n",
           access("ghost.txt", F_OK) == -1 ? "no such file" : "exists");

    struct stat sb;
    CHECK(fstat(fd, &sb));                              /* the inode is still alive */
    printf("fstat(fd): inode %lu, links = %lu, size = %lld\n", (unsigned long) sb.st_ino,
           (unsigned long) sb.st_nlink, (long long) sb.st_size);

    char buf[32];
    CHECK(lseek(fd, 0, SEEK_SET));
    ssize_t n;
    CHECK(n = read(fd, buf, sizeof buf - 1));
    buf[n] = '\0';
    printf("read(fd) -> \"%.*s\"\n", (int) n - 1, buf);

    CHECK(close(fd));                                   /* NOW the inode and its blocks are freed */
    printf("closed: the inode is freed now\n");
    return 0;
}
