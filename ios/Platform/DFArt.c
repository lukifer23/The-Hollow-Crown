// Read-only loader for the generated art blobs on Apple platforms.
// The upstream Linux/Tekko build links assets.S; here the same bytes are
// bundled resources, checked against manifest names and sizes,
// and mapped privately for the lifetime of the app.
#include "art.h"
#include "DFCharts.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

const unsigned char *groundSurface, *craftSurface, *strataSurface, *yarnSurface, *ridgeSurface, *cloudSurface;
const unsigned char *spineSurface, *cloudSeaSurface;
const unsigned char *sheet, *fieldInk, *fieldInkEnd, *windowView, *pigments, *cards,
    *chapters, *gloam, *sky, *cloudCover, *valleyPaper, *worldPaper, *nightPaper, *grain, *recordings;
const unsigned char *tile_valley, *tile_windmere, *tile_falls, *tile_winter, *tile_march,
    *tile_bellbough, *tile_blackroot, *tile_fields, *tile_bellcut, *tile_reach, *tile_watch;

typedef struct {
    const char *file; // name in manifest / <file>.bin
    const char *name;
    const unsigned char **slot;
    void *map;
    size_t size;
    int loaded;
} Blob;

static Blob blobs[] = {
#define B(file, sym) {#file, #sym, &sym, NULL, 0, 0}
    B(skyline, ridgeSurface), B(cloudbanks, cloudSurface),
    B(ground, groundSurface), B(craft, craftSurface), B(strata, strataSurface), B(yarn, yarnSurface),
    B(type4x, sheet), B(fieldink, fieldInk), B(studio, windowView), B(expressions, pigments),
    B(spinewind, spineSurface), B(cloudsea, cloudSeaSurface),
    B(postcards, cards), B(chapters, chapters), B(gloam, gloam), B(sky, sky),
    B(cloud, cloudCover), B(valley, tile_valley), B(windmere, tile_windmere), B(falls, tile_falls),
    B(winter, tile_winter), B(march, tile_march), B(bellbough, tile_bellbough),
    B(blackroot, tile_blackroot), B(fields, tile_fields), B(bellcut, tile_bellcut),
    B(reach, tile_reach), B(watch, tile_watch), B(charts, valleyPaper), B(farink, worldPaper), B(nightroad, nightPaper), B(grain, grain),
    B(bank, recordings),
#undef B
};
static char failure[256];

const char *artLoadError(void) { return failure; }

void artUnload(void) {
    for (size_t i = 0; i < sizeof blobs / sizeof blobs[0]; i++) {
        if (blobs[i].map)
            munmap(blobs[i].map, blobs[i].size);
        blobs[i].map = NULL;
        blobs[i].size = 0;
        blobs[i].loaded = 0;
        if (blobs[i].slot)
            *(const unsigned char **)blobs[i].slot = NULL;
    }
    fieldInkEnd = NULL;
}

static Blob *find(const char *file) {
    for (size_t i = 0; i < sizeof blobs / sizeof blobs[0]; i++)
        if (!strcmp(blobs[i].file, file))
            return &blobs[i];
    return NULL;
}

size_t artBankBytes(void) {
    return find("bank")->size;
}

int artLoad(const char *dir) {
    if (!dir || !*dir) {
        snprintf(failure, sizeof failure, "no resource directory");
        return 0;
    }
    artUnload();
    char path[1024];
    snprintf(path, sizeof path, "%s/manifest.txt", dir);
    FILE *in = fopen(path, "r");
    if (!in) {
        snprintf(failure, sizeof failure, "cannot open %s: %s", path, strerror(errno));
        return 0;
    }
    char name[64], hash[65];
    unsigned long long want;
    int count = 0, bad = 0;
    while (fscanf(in, "%63s %llu %64s", name, &want, hash) == 3) {
        Blob *b = find(name);
        if (!b || b->loaded) {
            snprintf(failure, sizeof failure, "unknown or duplicate resource in manifest: %s", name);
            bad = 1;
            break;
        }
        snprintf(path, sizeof path, "%s/%s.bin", dir, name);
        int fd = open(path, O_RDONLY);
        if (fd < 0) {
            snprintf(failure, sizeof failure, "missing resource %s: %s", path, strerror(errno));
            bad = 1;
            break;
        }
        struct stat st;
        if (fstat(fd, &st) || st.st_size <= 0 || (unsigned long long)st.st_size != want ||
            ((b->slot == &groundSurface || b->slot == &craftSurface) &&
             want != DF_GROUND_EDGE * DF_GROUND_EDGE * 4) ||
            (b->slot == &strataSurface && want != dfASTCBytes(DF_GROUND_EDGE,DF_GROUND_EDGE,4,0)) ||
            (b->slot == &valleyPaper && want != dfChartBytes(DF_CHARTS)) ||
            (b->slot == &nightPaper && want != dfASTCBytes(DF_NIGHT_WIDTH,DF_NIGHT_HEIGHT,6,0)) ||
            (b->slot == &worldPaper && want != dfASTCBytes(DF_WORLD_WIDTH,DF_WORLD_HEIGHT,6,0)) ||
            (b->slot == &ridgeSurface && want != DF_RIDGE_WIDTH * DF_RIDGE_HEIGHT * 2) ||
            (b->slot == &yarnSurface && want != DF_YARN_EDGE * DF_YARN_EDGE * 4) ||
            (b->slot == &spineSurface && want != DF_SPINE_WIDTH * DF_SPINE_HEIGHT * 2 * 5 / 4) ||
            (b->slot == &cloudSeaSurface && want != DF_CLOUD_EDGE * DF_CLOUD_EDGE * 5) ||
            (b->slot == &cloudSurface && want != DF_CLOUD_EDGE * DF_CLOUD_EDGE * 2) ||
            (b->slot == &windowView && want != dfASTCBytes(DF_STUDIO_WIDTH*DF_STUDIO_SCALE,
                                                          DF_STUDIO_HEIGHT*DF_STUDIO_SCALE,4,4)) ||
            (b->slot == &pigments && want != dfASTCBytes(DF_PORTRAIT_WIDTH,DF_PORTRAIT_HEIGHT,4,4)) ||
            (b->slot == &sheet && want != DF_TYPE_EDGE * DF_TYPE_EDGE)) {
            snprintf(failure, sizeof failure, "resource size mismatch: %s", name);
            close(fd);
            bad = 1;
            break;
        }
        void *map = mmap(NULL, (size_t)want, PROT_READ, MAP_PRIVATE, fd, 0);
        close(fd);
        if (map == MAP_FAILED) {
            snprintf(failure, sizeof failure, "cannot map %s: %s", path, strerror(errno));
            bad = 1;
            break;
        }
        b->map = map;
        b->size = (size_t)want;
        b->loaded = 1;
        *(const unsigned char **)b->slot = map;
        count++;
    }
    int scanError = ferror(in);
    fclose(in);
    if (scanError) {
        snprintf(failure, sizeof failure, "error reading %s/manifest.txt", dir);
        bad = 1;
    }
    for (size_t i = 0; !bad && i < sizeof blobs / sizeof blobs[0]; i++) {
        if (!blobs[i].loaded) {
            snprintf(failure, sizeof failure, "resource missing from manifest: %s", blobs[i].file);
            bad = 1;
        }
    }
    if (bad) {
        artUnload();
        return 0;
    }
    for (size_t i = 0; i < sizeof blobs / sizeof blobs[0]; i++)
        if (!strcmp(blobs[i].name, "fieldInk"))
            fieldInkEnd = fieldInk + blobs[i].size;
    return count == (int)(sizeof blobs / sizeof blobs[0]);
}
