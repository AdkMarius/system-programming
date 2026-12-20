/* shared_file.c: Lab 4 part 2 bonus. Parent and child write to the same file.
 * Usage: ./shared_file none | lock | append
 *   none    one character at a time, no protection: the lines get mixed
 *   lock    same, inside an exclusive fcntl() lock: the lines stay whole
 *   append  no lock, but each line is ONE write() on an O_APPEND descriptor */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define SHARED "shared.txt"
#define LINES  2

static void die(const char *what)
{
    perror(what);
    exit(EXIT_FAILURE);
}

static void setLock(int fd, short type)     /* F_WRLCK or F_UNLCK */
{
    struct flock fl;

    memset(&fl, 0, sizeof fl);
    fl.l_type = type;
    fl.l_whence = SEEK_SET;                 /* l_start = 0, l_len = 0: whole file */
    while (fcntl(fd, F_SETLKW, &fl) == -1)  /* W = wait until the lock is free */
        if (errno != EINTR)
            die("fcntl");
}

static void writeLines(const char *who, const char *mode)
{
    char line[64];
    int locked = strcmp(mode, "lock") == 0;

    int fd = open(SHARED, O_WRONLY | O_APPEND);
    if (fd == -1)
        die(SHARED);
    int len = snprintf(line, sizeof line, "I am the %s, PID %d\n", who, (int) getpid());

    for (int i = 0; i < LINES; i++) {
        if (strcmp(mode, "append") == 0) {
            if (write(fd, line, (size_t) len) != len)
                die("write");
            continue;
        }
        if (locked)
            setLock(fd, F_WRLCK);           /* --- critical section --- */
        for (int j = 0; j < len; j++) {
            if (write(fd, &line[j], 1) != 1)
                die("write");
            usleep(1000);                   /* make the conflict visible */
        }
        if (locked)
            setLock(fd, F_UNLCK);           /* --- end --- */
    }
    if (close(fd) == -1)
        die("close");
}

int main(int argc, char *argv[])
{
    if (argc != 2 || (strcmp(argv[1], "none") != 0 && strcmp(argv[1], "lock") != 0
                      && strcmp(argv[1], "append") != 0)) {
        fprintf(stderr, "Usage: %s none | lock | append\n", argv[0]);
        return 2;
    }

    int fd = open(SHARED, O_WRONLY | O_CREAT | O_TRUNC, 0644);  /* once, before the fork */
    if (fd == -1)
        die(SHARED);
    close(fd);

    pid_t pid = fork();
    if (pid == -1)
        die("fork");
    if (pid == 0) {
        writeLines("child", argv[1]);
        exit(EXIT_SUCCESS);
    }
    writeLines("parent", argv[1]);
    if (waitpid(pid, NULL, 0) == -1)
        die("waitpid");
    return EXIT_SUCCESS;
}
