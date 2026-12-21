// GNU ld --wrap redirects only this test executable's file operations.
#include "game.h"
#include "conversations.h"
#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>

enum Failure { OK, FULL, SHORT, SYNC, DENIED } failure;

ssize_t __real_write(int fd, const void *buf, size_t count);
int __real_fsync(int fd);
int __real_renameat(int olddir, const char *oldname, int newdir, const char *newname);

ssize_t __wrap_write(int fd, const void *buf, size_t count) {
    if (failure == FULL) {
        errno = ENOSPC;
        return -1;
    }
    return __real_write(fd, buf, failure == SHORT ? count / 2 : count);
}

int __wrap_fsync(int fd) {
    if (failure == SYNC) {
        errno = EIO;
        return -1;
    }
    return __real_fsync(fd);
}

int __wrap_renameat(int a, const char *b, int c, const char *d) {
    if (failure == DENIED) {
        errno = EACCES;
        return -1;
    }
    return __real_renameat(a, b, c, d);
}

static void flip(const char *name, off_t offset) {
    int fd = open(name, O_RDWR);
    assert(fd >= 0);
    unsigned char byte;
    assert(pread(fd, &byte, 1, offset) == 1);
    byte ^= 1;
    assert(pwrite(fd, &byte, 1, offset) == 1);
    assert(!close(fd));
}

int main(int argc, char **argv) {
    assert(argc == 2 && !chdir(argv[1]) && storage("."));
    world();
    Game g;
    init(&g);
    g.page = PLAY;
    g.p.gold = 10;
    assert(writeSave(0, &g.p));
    g.p.gold = 15;
    assert(writeSave(0, &g.p));
    g.p.gold = 20;
    g.p.flags |= FAVOR | REED | BEACON;
    askAround(&g, PIP);
    converse(&g, A);
    converse(&g, B);
    assert(metBefore(&g.p, PIP));
    g.p.flags |= BOSS | HATCH | PAID | DEED;
    g.p.puzzle = 3;
    g.p.room.item[BEE_CANDLE] = WEST_GLASS;
    g.p.room.item[READING_CHAIR] = BAY_LAST;
    g.p.room.read = SIX_CHAIRS;
    g.p.watch = WATCH_GLASS | PRESS_OPEN;
    g.p.leads = (1u << Q_WINGS) | (1u << Q_CABLE);
    g.p.flagsOnMap[0] = (MapFlag){425, -34, true};
    g.p.area = SCRIPTORIUM;
    g.p.x = g.p.z = 0;
    g.p.tracked = Q_SHADOW;
    assert(valid(&g.p));
    Save disk;
    for (int i = FULL; i <= DENIED; i++) {
        failure = i;
        g.save = 2;
        finishSave(&g);
        assert(g.page == PAUSE && g.notice && strstr(g.msg, "failed"));
        assert(!g.storyTimer && !(g.finishedStories & (1u << Q_LAMP)));
        failure = OK;
        assert(storage(".") && load(0, &disk) == 1 && disk.gold == 15 && !metBefore(&disk,PIP));
        assert(!disk.watch && !disk.leads && !disk.flagsOnMap[0].set && disk.area == FIELD);
        assert(!disk.room.read && !disk.room.item[BEE_CANDLE] && !disk.room.item[READING_CHAIR]);
    }
    assert(writeSave(0, &g.p));
    assert(load(0, &disk) == 1 && disk.gold == 20 && metBefore(&disk,PIP));
    assert(disk.leads == g.p.leads && disk.flagsOnMap[0].set && !disk.sail && !disk.line);
    assert(disk.watch == (WATCH_GLASS | PRESS_OPEN) && disk.area == SCRIPTORIUM &&
           disk.tracked == Q_SHADOW);
    assert(disk.room.read == SIX_CHAIRS && disk.room.item[BEE_CANDLE] == WEST_GLASS &&
           disk.room.item[READING_CHAIR] == BAY_LAST);
    // Newer schema in one bank prevents writing even over a good peer.
    flip("dawn-0-1.save", 5);
    assert(load(0, &disk) < 0 && !writeSave(0, &g.p));
    flip("dawn-0-1.save", 5);
    // A damaged checksum leaves an older, valid revision.
    struct stat st;
    assert(!stat("dawn-0-1.save", &st));
    flip("dawn-0-1.save", st.st_size - 1);
    assert(load(0, &disk) == 2 && disk.gold == 15);
    assert(writeSave(0, &disk) && !access("dawn-0-1.save.bad0", F_OK));
    for (int slot = 1; slot <= 2; slot++) {
        g.p.gold = slot;
        if (slot == 2)
            g.p.watch = WATCH_RECORDS;
        assert(writeSave(slot, &g.p));
    }
    assert(load(0, &disk) == 1 && disk.gold == 15);
    for (int slot = 1; slot <= 2; slot++)
        assert(load(slot, &disk) == 1 && disk.gold == slot && metBefore(&disk, PIP) &&
               disk.watch == (slot == 1 ? (WATCH_GLASS | PRESS_OPEN) : WATCH_RECORDS));
    puts("PASS isolated profiles, ENOSPC, short write, fsync failure, denied rename, future "
         "schema, bad CRC");
}
