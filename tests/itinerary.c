// Sharing belongs to the test driver. Never resume a similar-looking
// game from a catalog of saves, another build or an earlier invocation.
#include "pilot.h"
#include "itinerary.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define LEG(name, parent, commands)                                                                \
    static void leg_##name(void) {                                                                 \
        commands;                                                                                  \
    }
#include "itinerary.inc"
#undef LEG

enum {
    FROM_start,
#define LEG(name, parent, commands) FROM_##name,
#include "itinerary.inc"
#undef LEG
};
static const struct {
    const char *name;
    int parent;
    void (*run)(void);
} trip[] = {
    {NULL, -1, NULL},
#define LEG(name, parent, commands) {#name, FROM_##parent, leg_##name},
#include "itinerary.inc"
#undef LEG
};

void reportTrip(const char *name) {
    printf("PASS %s flags=%x coins=%d XP=%d\n", name, g.p.flags, g.p.gold, g.p.xp);
}

// Start from the title for every recording and every focused rerun.
static void through(int i) {
    int parent = trip[i].parent;
    assert(parent >= 0 && parent < i);
    if (parent)
        through(parent);
    trip[i].run();
}

bool directTrip(const char *name) {
    for (int i = 1; i < COUNT(trip); i++)
        if (trip[i].name[0] != '_' && !strcmp(name, trip[i].name)) {
            through(i);
            return true;
        }
    return false;
}

void listTrips(void) {
    for (int i = 1; i < COUNT(trip); i++) {
        int root = i;
        while (trip[root].parent) {
            assert(trip[root].parent > 0 && trip[root].parent < root);
            root = trip[root].parent;
        }
        if (trip[i].name[0] != '_')
            printf("branch %s %s\n", trip[root].name, trip[i].name);
    }
}

// Carry all regular files, even the older bank and options, to a
// fresh sibling store. Only called inside a new, private test tree.
// The branch has its own directory lock. Never hard-link writable files.
static void takeStore(const char *name) {
    DIR *from = opendir(".");
    assert(from && !chdir("..") && !mkdir(name, 0700) && !chdir(name));
    assert(storage("."));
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
        int dst = open(file, O_WRONLY | O_CREAT | O_EXCL, 0600);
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
}

// All simulation state, including the pilot clock, globals, random
// streams and transient action state, continues from this exact call.
// At a fork wait for each side road in turn. One worker remains one
// active simulation. Even a failed child cannot be counted as a pass.
static int visit(int i) {
    const char *name = trip[i].name;
    if (trip[i].parent)
        takeStore(name);
    else
        assert(!mkdir(name, 0700) && !chdir(name) && storage("."));
    trip[i].run();
    if (*name != '_')
        reportTrip(name);
    int last = 0;
    for (int k = i + 1; k < COUNT(trip); k++)
        if (trip[k].parent == i)
            last = k;
    int failed = 0;
    for (int k = i + 1; k <= last; k++) {
        if (trip[k].parent != i)
            continue;
        if (k == last) {
            if (visit(k))
                failed = 1;
            break;
        }
        assert(!fflush(NULL));
        pid_t child = fork();
        assert(child >= 0);
        if (!child)
            exit(visit(k));
        int status;
        assert(waitpid(child, &status, 0) == child);
        if (!WIFEXITED(status) || WEXITSTATUS(status)) {
            fprintf(stderr, "FAIL branch at %s (wait status %d)\n", trip[k].name, status);
            failed = 1;
        }
    }
    return failed;
}

int joinedTrips(const char *name) {
    for (int i = 1; i < COUNT(trip); i++)
        if (!trip[i].parent && !strcmp(name, trip[i].name))
            return visit(i);
    return 2;
}
