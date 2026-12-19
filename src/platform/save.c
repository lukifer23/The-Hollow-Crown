#include "game.h"
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <unistd.h>
static int dir = -1;
bool storage(const char *path) {
    if (dir >= 0)
        close(dir);
    dir = -1;
    if (mkdir(path, 0700) && errno != EEXIST)
        return false;
    dir = open(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    if (dir < 0 || flock(dir, LOCK_EX | LOCK_NB)) {
        if (dir >= 0)
            close(dir);
        dir = -1;
        return false;
    }
    return true;
}
bool valid(const Save *p) {
#define CHECK(n, m)                                                                                \
    if ((unsigned)p->n > m)                                                                        \
        return false;
    FIELDS(CHECK)
#undef CHECK
    return isfinite(p->x) && isfinite(p->z) && isfinite(p->yaw) && fabsf(p->yaw) < 7 &&
           !solid(p->area, p->x, p->z, .31f) && p->hp > 0 &&
           ((p->flags & ARMED) ? weapon(p->weapon) != NULL : !p->weapon) &&
           (!(p->flags & BOSS) || p->puzzle == 3) && (!(p->flags & HATCH) || (p->flags & BOSS)) &&
           (!(p->flags & PAID) || (p->flags & HATCH)) &&
           (!(p->flags & DEED) || (p->flags & PAID)) && (p->area != HOME || (p->flags & DEED));
}
typedef struct {
    unsigned char data[1024];
    int i;
} Buf;
static void put(Buf *b, uint32_t u) {
    for (int i = 0; i < 4; i++)
        b->data[b->i++] = u >> (i * 8);
}
static uint32_t get(Buf *b) {
    uint32_t u = 0;
    for (int i = 0; i < 4; i++)
        u |= (uint32_t)b->data[b->i++] << (i * 8);
    return u;
}
static uint32_t crc(Buf *b) {
    uint32_t c = ~0u;
    for (int j = 0; j < b->i; j++) {
        c ^= b->data[j];
        for (int i = 0; i < 8; i++)
            c = (c >> 1) ^ ((0u - (c & 1)) & 0xedb88320u);
    }
    return ~c;
}
#define ONE(n, m) +1
enum { DATA = 3 FIELDS(ONE), PREF = 0 SETS(ONE) };
_Static_assert(DATA < 240 && PREF < 240 && sizeof(float) == 4, "record size");
typedef struct {
    Save p;
    Settings s;
    uint32_t rev;
    char name[32];
    int status;
} Record;
static int readOne(Record *r, int slot, int bank) {
    snprintf(r->name, sizeof r->name, "dawn-%d-%d.save", slot, bank);
    int fd = openat(dir, r->name, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0)
        return errno == ENOENT ? 0 : -2;
    Buf b = {0};
    int n = read(fd, b.data, sizeof b.data);
    close(fd);
    if (n < 0)
        return -2;
    if (n < 16 || get(&b) != 0x4e574144)
        return -1;
    if (get(&b) != 1)
        return -2;
    if (n != 4 * (5 + (slot == 3 ? PREF : DATA)) || get(&b) != (unsigned)slot)
        return -1;
    r->rev = get(&b);
    if (slot == 3) {
#define READ(n, m)                                                                                 \
    r->s.n = get(&b);                                                                              \
    if ((unsigned)r->s.n > m)                                                                      \
        return -1;
        SETS(READ)
#undef READ
    } else {
#define READ(n, m) r->p.n = get(&b);
        FIELDS(READ)
#undef READ
        float *v[] = {&r->p.x, &r->p.z, &r->p.yaw};
        for (int i = 0; i < 3; i++) {
            uint32_t u = get(&b);
            memcpy(v[i], &u, 4);
        }
        if (!valid(&r->p))
            return -1;
    }
    uint32_t sum = crc(&b);
    return sum == get(&b) && r->rev ? 1 : -1;
}
static int accessSlot(int slot, Record *val, bool putIt) {
    if (dir < 0 || (unsigned)slot > 3)
        return -1;
    Record a[2] = {0};
    for (int i = 0; i < 2; i++) {
        a[i].status = readOne(&a[i], slot, i);
        if (a[i].status == -2)
            return -1;
    }
    int best = a[1].status == 1 && (a[0].status != 1 || a[1].rev > a[0].rev);
    Record *good = a + best, *out = a + !best;
    bool exists = good->status == 1;
    if (!exists && (good->status || out->status))
        return -1;
    if (!putIt) {
        *val = *good;
        return !exists ? 0 : out->status < 0 ? 2 : 1;
    }
    if (good->rev == UINT32_MAX)
        return -1;
    Buf b = {0};
    put(&b, 0x4e574144);
    put(&b, 1);
    put(&b, slot);
    put(&b, good->rev + 1);
    if (slot == 3) {
#define WRITE(n, m)                                                                                \
    if ((unsigned)val->s.n > m)                                                                    \
        return -1;                                                                                 \
    put(&b, val->s.n);
        SETS(WRITE)
#undef WRITE
    } else {
        if (!valid(&val->p))
            return -1;
#define WRITE(n, m) put(&b, val->p.n);
        FIELDS(WRITE)
#undef WRITE
        float v[] = {val->p.x, val->p.z, val->p.yaw};
        for (int i = 0; i < 3; i++) {
            uint32_t u;
            memcpy(&u, v + i, 4);
            put(&b, u);
        }
    }
    put(&b, crc(&b));
    char tmp[64];
    snprintf(tmp, sizeof tmp, "%s.pending", out->name);
    if (unlinkat(dir, tmp, 0) && errno != ENOENT)
        return -1;
    int fd = openat(dir, tmp, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd < 0)
        return -1;
    bool ok = write(fd, b.data, b.i) == b.i && !fsync(fd);
    if (close(fd) || !ok)
        return -1;
    if (out->status < 0) {
        char bad[64];
        int i;
        for (i = 0; i < 100; i++) {
            snprintf(bad, sizeof bad, "%s.bad%d", out->name, i);
            struct stat st;
            if (fstatat(dir, bad, &st, AT_SYMLINK_NOFOLLOW) && errno == ENOENT)
                break;
        }
        if (i == 100 || renameat(dir, out->name, dir, bad))
            return -1;
    }
    if (renameat(dir, tmp, dir, out->name) || fsync(dir))
        return -1;
    return 1;
}
int load(int slot, Save *p) {
    if ((unsigned)slot >= 3)
        return -1;
    Record r = {0};
    int n = accessSlot(slot, &r, false);
    if (n > 0)
        *p = r.p;
    return n;
}
bool writeSave(int slot, const Save *p) {
    Record r = {.p = *p};
    return (unsigned)slot < 3 && accessSlot(slot, &r, true) > 0;
}
bool options(Settings *s, bool putIt) {
    Record r = {.s = *s};
    int n = accessSlot(3, &r, putIt);
    if (n > 0 && !putIt)
        *s = r.s;
    return n > 0;
}
