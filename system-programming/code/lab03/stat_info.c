/*
 * stat_info.c - Lab 3, part 3.2: read a file's inode metadata with stat().
 *
 * Usage: ./stat_info PATH...
 * Shows what `stat PATH` shows: inode, type, permissions, links, owner, size, blocks, timestamps.
 * Uses lstat() so a symbolic link is described itself, not the file it points to.
 */
#define _GNU_SOURCE           /* for statx() and the birth time */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pwd.h>              /* getpwuid: UID -> user name */
#include <grp.h>              /* getgrgid: GID -> group name */
#include <fcntl.h>            /* AT_FDCWD */
#include <sys/stat.h>         /* stat, lstat, struct stat, S_IS* macros */
#include <sys/sysmacros.h>    /* major, minor */

/* File type, as the first letter of `ls -l` */
static char typeLetter(mode_t m)
{
    if (S_ISREG(m))  return '-';
    if (S_ISDIR(m))  return 'd';
    if (S_ISLNK(m))  return 'l';
    if (S_ISCHR(m))  return 'c';
    if (S_ISBLK(m))  return 'b';
    if (S_ISFIFO(m)) return 'p';
    if (S_ISSOCK(m)) return 's';
    return '?';
}

/* "rwxr-x---" from the permission bits, including setuid / setgid / sticky */
static void permString(mode_t m, char out[10])
{
    const char *rwx = "rwxrwxrwx";
    for (int i = 0; i < 9; i++)
        out[i] = (m & (0400 >> i)) ? rwx[i] : '-';
    if (m & S_ISUID) out[2] = (m & S_IXUSR) ? 's' : 'S';
    if (m & S_ISGID) out[5] = (m & S_IXGRP) ? 's' : 'S';
    if (m & S_ISVTX) out[8] = (m & S_IXOTH) ? 't' : 'T';
    out[9] = '\0';
}

static void printTime(const char *label, const struct timespec *ts)
{
    char buf[64];
    struct tm tm;
    if (localtime_r(&ts->tv_sec, &tm) == NULL) {
        printf("%s: ?\n", label);
        return;
    }
    strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tm);
    printf("%s: %s.%09ld\n", label, buf, ts->tv_nsec);
}

static int describe(const char *path)
{
    struct stat sb;

    if (lstat(path, &sb) == -1) {     /* lstat: don't follow a final symlink */
        perror(path);
        return -1;
    }

    char perms[10];
    permString(sb.st_mode, perms);
    struct passwd *pw = getpwuid(sb.st_uid);
    struct group  *gr = getgrgid(sb.st_gid);

    printf("  File: %s\n", path);
    printf("  Type: %c   Mode: %c%s (%04o)\n", typeLetter(sb.st_mode), typeLetter(sb.st_mode),
           perms, (unsigned) (sb.st_mode & 07777));
    printf(" Inode: %lu   Links: %lu   Device: %u,%u\n", (unsigned long) sb.st_ino,
           (unsigned long) sb.st_nlink, major(sb.st_dev), minor(sb.st_dev));
    printf(" Owner: %u (%s)   Group: %u (%s)\n", (unsigned) sb.st_uid, pw ? pw->pw_name : "?",
           (unsigned) sb.st_gid, gr ? gr->gr_name : "?");
    printf("  Size: %lld bytes   Blocks: %lld (x 512 B)   IO block: %ld\n",
           (long long) sb.st_size, (long long) sb.st_blocks, (long) sb.st_blksize);
    if (S_ISCHR(sb.st_mode) || S_ISBLK(sb.st_mode))
        printf("Device: major %u, minor %u\n", major(sb.st_rdev), minor(sb.st_rdev));

    printTime("Access", &sb.st_atim);   /* last read of the content */
    printTime("Modify", &sb.st_mtim);   /* last change of the content */
    printTime("Change", &sb.st_ctim);   /* last change of the INODE (rights, owner, links, content) */

    /* The creation ("birth") time is not in struct stat: Linux gives it through statx(). */
    struct statx sx;
    if (statx(AT_FDCWD, path, AT_SYMLINK_NOFOLLOW, STATX_BTIME, &sx) == 0 && (sx.stx_mask & STATX_BTIME)) {
        struct timespec b = { sx.stx_btime.tv_sec, sx.stx_btime.tv_nsec };
        printTime(" Birth", &b);
    } else {
        printf(" Birth: unknown (not supported by this filesystem)\n");
    }
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s PATH...\n", argv[0]);
        return 2;
    }
    int status = 0;
    for (int i = 1; i < argc; i++) {
        if (describe(argv[i]) == -1)
            status = 1;
        if (i + 1 < argc)
            printf("\n");
    }
    return status;
}
