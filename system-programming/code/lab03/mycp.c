/*
 * mycp.c - Lab 3, part 3.4: copy a file with open/read/write/close only (a mini `cp`).
 *
 * Usage: ./mycp SOURCE DEST
 */
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

#define BUF_SIZE 4096

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: %s SOURCE DEST\n", argv[0]);
        return 2;
    }

    int in = open(argv[1], O_RDONLY);
    if (in == -1) { perror(argv[1]); return 1; }

    struct stat sb;
    if (fstat(in, &sb) == -1) { perror("fstat"); close(in); return 1; }

    /* Same permission bits as the source; O_TRUNC empties DEST if it exists. */
    int out = open(argv[2], O_WRONLY | O_CREAT | O_TRUNC, sb.st_mode & 0777);
    if (out == -1) { perror(argv[2]); close(in); return 1; }

    char buf[BUF_SIZE];
    ssize_t n;
    long long total = 0;
    while ((n = read(in, buf, sizeof buf)) > 0) {      /* 0 = end of file, -1 = error */
        char *p = buf;
        while (n > 0) {                                /* write may be partial: loop */
            ssize_t w = write(out, p, (size_t) n);
            if (w == -1) {
                if (errno == EINTR) continue;
                perror("write"); close(in); close(out); return 1;
            }
            p += w; n -= w; total += w;
        }
    }
    if (n == -1) { perror("read"); close(in); close(out); return 1; }

    close(in);
    if (close(out) == -1) { perror("close"); return 1; }
    printf("%lld bytes copied\n", total);
    return 0;
}
