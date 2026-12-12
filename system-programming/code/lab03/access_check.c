/*
 * access_check.c - Lab 3, part 3.3: which rights does THIS process have on a path?
 *
 * Usage: ./access_check PATH
 * Exit status: 0 = path exists, 1 = doesn't exist / unreachable, 2 = wrong usage.
 *
 * access() checks with the REAL user and group IDs of the process.
 * Only use it to REPORT rights. To actually use a file, just open() it and handle the error.
 */
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>      /* access, F_OK, R_OK, W_OK, X_OK */
#include <sys/stat.h>

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s PATH\n", argv[0]);
        return 2;
    }
    const char *path = argv[1];

    if (access(path, F_OK) == -1) {
        /* ENOENT: doesn't exist. EACCES: a directory on the way can't be traversed (no x). */
        fprintf(stderr, "%s: %s\n", path, strerror(errno));
        return 1;
    }

    struct stat sb;
    int isDir = (stat(path, &sb) == 0 && S_ISDIR(sb.st_mode));

    printf("Rights of this process (uid %u) on '%s'%s:\n", (unsigned) getuid(), path,
           isDir ? " (directory)" : "");

    const struct { int mode; const char *file, *dir; } tests[] = {
        { R_OK, "read",    "read    (list it)" },
        { W_OK, "write",   "write   (create/delete entries)" },
        { X_OK, "execute", "execute (traverse it)" },
    };
    for (int i = 0; i < 3; i++) {
        if (access(path, tests[i].mode) == 0)
            printf("  %-32s yes\n", isDir ? tests[i].dir : tests[i].file);
        else
            printf("  %-32s no (%s)\n", isDir ? tests[i].dir : tests[i].file, strerror(errno));
    }
    return 0;
}
