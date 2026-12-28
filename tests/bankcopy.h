// Test branches run inside a private temporary directory. Each child
// needs the complete store and independent files, including the older bank.
#pragma once
#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void copyStore(DIR *from, const char *folder) {
    int target = open(folder, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    assert(from && target >= 0);
    for (;;) {
        errno = 0;
        struct dirent *e = readdir(from);
        if (!e) {
            assert(!errno);
            break;
        }
        const char *file = e->d_name;
        if (!strcmp(file, ".") || !strcmp(file, ".."))
            continue;
        struct stat st;
        assert(!fstatat(dirfd(from), file, &st, AT_SYMLINK_NOFOLLOW) && S_ISREG(st.st_mode));
        int src = openat(dirfd(from), file, O_RDONLY | O_NOFOLLOW);
        int dst = openat(target, file, O_WRONLY | O_CREAT | O_EXCL, 0600);
        assert(src >= 0 && dst >= 0);
        unsigned char block[8192];
        off_t bytes = 0;
        ssize_t n;
        while ((n = read(src, block, sizeof block)) > 0) {
            assert(write(dst, block, n) == n);
            bytes += n;
        }
        assert(n == 0 && bytes == st.st_size && !close(dst) && !close(src));
    }
    assert(!closedir(from));
    assert(!close(target));
}
