/*
 * new_user_xml.c - Lab 3, part 3.4: create a file ONLY if it doesn't exist (rw for the owner only)
 * and write an XML record into it with write().
 *
 * Usage: ./new_user_xml FILE
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <fcntl.h>        /* open, O_* */
#include <unistd.h>       /* write, close, getuid */
#include <pwd.h>          /* getpwuid */
#include <sys/random.h>   /* getrandom: random bytes from the kernel */

#define TAG "AB_"         /* prefix the tags with your initials */
#define PWD_LEN 10

/* Fill pwd with PWD_LEN random characters + '\0'. Returns 0 or -1. */
static int makePassword(char *pwd)
{
    static const char charset[] =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    unsigned char bytes[PWD_LEN];

    /* getrandom() uses the kernel's secure generator; rand() is predictable. */
    if (getrandom(bytes, sizeof bytes, 0) != (ssize_t) sizeof bytes)
        return -1;
    for (int i = 0; i < PWD_LEN; i++)
        pwd[i] = charset[bytes[i] % (sizeof charset - 1)];   /* 256 % 62 != 0: tiny bias, fine here */
    pwd[PWD_LEN] = '\0';
    return 0;
}

/* write() may write LESS than asked (signal, full disk, pipe...): loop until everything is written. */
static int writeAll(int fd, const char *buf, size_t len)
{
    while (len > 0) {
        ssize_t n = write(fd, buf, len);
        if (n == -1) {
            if (errno == EINTR)        /* interrupted by a signal before writing: retry */
                continue;
            return -1;
        }
        buf += n;
        len -= (size_t) n;
    }
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s FILE\n", argv[0]);
        return 2;
    }

    /* O_CREAT | O_EXCL: create it, and FAIL if it already exists, in one atomic step.
       0600 = rw------- (the umask can only remove bits, so the result stays 0600). */
    int fd = open(argv[1], O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd == -1) {
        if (errno == EEXIST)
            fprintf(stderr, "%s: already exists, not overwritten\n", argv[1]);
        else
            perror(argv[1]);
        return 1;
    }

    char date[32];
    time_t now = time(NULL);
    struct tm tm;
    localtime_r(&now, &tm);
    strftime(date, sizeof date, "%Y-%m-%dT%H:%M:%S", &tm);

    uid_t uid = getuid();
    struct passwd *pw = getpwuid(uid);

    char pwd[PWD_LEN + 1];
    if (makePassword(pwd) == -1) {
        perror("getrandom");
        close(fd);
        unlink(argv[1]);               /* don't leave a half-made file behind */
        return 1;
    }

    char buf[512];
    int len = snprintf(buf, sizeof buf,
        "<" TAG "nouvel_usager>\n"
        "  <" TAG "date>%s</" TAG "date>\n"
        "  <" TAG "nom>%s</" TAG "nom>\n"
        "  <" TAG "uid>%u</" TAG "uid>\n"
        "  <" TAG "password>%s</" TAG "password>\n"
        "</" TAG "nouvel_usager>\n",
        date, pw ? pw->pw_name : "unknown", (unsigned) uid, pwd);

    if (len < 0 || (size_t) len >= sizeof buf || writeAll(fd, buf, (size_t) len) == -1) {
        perror("write");
        close(fd);
        unlink(argv[1]);
        return 1;
    }

    if (close(fd) == -1) {             /* close can report a delayed write error (e.g. NFS) */
        perror("close");
        return 1;
    }
    printf("%s created (%d bytes)\n", argv[1], len);
    return 0;
}
