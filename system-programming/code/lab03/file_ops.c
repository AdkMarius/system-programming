/*
 * file_ops.c - Lab 3, part 3.3 "Create/delete": mkdir, link, symlink, readlink, unlink, rmdir.
 * Works in a fresh directory "sandbox" in the current directory, and cleans up at the end.
 */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

/* Stop at the first failure, with the name of the call and errno's message. */
#define CHECK(call) do { if ((call) == -1) { perror(#call); exit(EXIT_FAILURE); } } while (0)

static void show(const char *path)
{
    struct stat sb;
    if (lstat(path, &sb) == -1) {
        printf("  %-22s -> (gone: no such name)\n", path);
        return;
    }
    printf("  %-22s inode %-9lu links %lu  %s\n", path, (unsigned long) sb.st_ino,
           (unsigned long) sb.st_nlink, S_ISLNK(sb.st_mode) ? "(symlink)" : "");
}

int main(void)
{
    CHECK(mkdir("sandbox", 0755));                       /* 0755 & ~umask */
    int fd;
    CHECK(fd = open("sandbox/original", O_WRONLY | O_CREAT | O_EXCL, 0644));
    CHECK(write(fd, "hello\n", 6));
    CHECK(close(fd));

    CHECK(link("sandbox/original", "sandbox/hard"));     /* new NAME for the same inode */
    CHECK(symlink("original", "sandbox/soft"));          /* new FILE containing a path */

    printf("After mkdir + open + link + symlink:\n");
    show("sandbox"); show("sandbox/original"); show("sandbox/hard"); show("sandbox/soft");

    char target[256];
    ssize_t n;
    CHECK(n = readlink("sandbox/soft", target, sizeof target - 1));   /* NOT '\0'-terminated */
    target[n] = '\0';
    printf("readlink(sandbox/soft) = \"%s\"\n", target);

    CHECK(unlink("sandbox/original"));                   /* remove ONE name */
    printf("\nAfter unlink(original):\n");
    show("sandbox/original"); show("sandbox/hard"); show("sandbox/soft");
    printf("  open(soft) -> %s\n", open("sandbox/soft", O_RDONLY) == -1 ? "fails: dangling symlink" : "ok");

    if (rmdir("sandbox") == -1)                          /* fails: not empty */
        perror("rmdir(sandbox) while not empty");

    CHECK(unlink("sandbox/hard"));                       /* last name -> inode freed */
    CHECK(unlink("sandbox/soft"));
    CHECK(rmdir("sandbox"));
    printf("\nsandbox removed\n");
    return 0;
}
