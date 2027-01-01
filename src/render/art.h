#pragma once
// The generated art blobs. The Linux/Tekko build keeps them in assets.S;
// Apple builds map the same bytes from bundle resources through DFArt.c.
#include <stddef.h>
#if defined(__APPLE__)
enum { DF_TYPE_EDGE = 512 * 4, DF_PORTRAIT_WIDTH = 512 * 3,
       DF_PORTRAIT_HEIGHT = 832 * 3, DF_GROUND_EDGE = 1024 };
enum { DF_STUDIO_SCALE = 3, DF_STUDIO_WIDTH = 288, DF_STUDIO_HEIGHT = 480, DF_STUDIO_LEFT = 8 };
enum { DF_WORLD_WIDTH = 2560, DF_WORLD_HEIGHT = 1200, DF_NIGHT_WIDTH = 2048, DF_NIGHT_HEIGHT = 960 };
enum { DF_RIDGE_WIDTH = 4096, DF_RIDGE_HEIGHT = 512, DF_CLOUD_EDGE = 512, DF_YARN_EDGE = 512 };
enum { DF_SPINE_WIDTH = 8192, DF_SPINE_HEIGHT = 192 };
extern const unsigned char *spineSurface, *cloudSeaSurface;
extern const unsigned char *groundSurface, *craftSurface, *strataSurface, *yarnSurface, *ridgeSurface, *cloudSurface;
extern const unsigned char *sheet, *fieldInk, *fieldInkEnd, *windowView, *pigments,
    *cards, *chapters, *gloam, *sky, *cloudCover, *valleyPaper, *worldPaper, *nightPaper, *grain,
    *recordings;
extern const unsigned char *tile_valley, *tile_windmere, *tile_falls, *tile_winter,
    *tile_march, *tile_bellbough, *tile_blackroot, *tile_fields, *tile_bellcut,
    *tile_reach, *tile_watch;
// dir is the bundle folder holding manifest.txt and <name>.bin files.
// Returns 1 on success; on failure artLoadError() names the missing/short file.
int artLoad(const char *dir);
void artUnload(void);
size_t artBankBytes(void);
const char *artLoadError(void);
#endif
