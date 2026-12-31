#pragma once

#include <stddef.h>

// The same world rectangles feed the texture loader, map projection and
// size checks. Each edge includes the neighboring four metres of paint.
enum { DF_CHARTS = 3, DF_CHART_SCALE = 6, DF_CHART_MARGIN = 4 };
typedef struct { int west,north,width,height; } DFChartTile;
static const DFChartTile dfChartTiles[DF_CHARTS] = {
    {-256,280,512,512}, {-128,-232,256,512}, {256,88,256,256}
};

static inline int dfChartPixels(int metres) {
    return (metres+2*DF_CHART_MARGIN)*DF_CHART_SCALE;
}
static inline size_t dfASTCBytes(int width,int height,int block,int levels) {
    size_t bytes = 0;
    for (;;) {
        bytes += 16u*((width+block-1)/block)*((height+block-1)/block);
        if ((width==1 && height==1) || levels==1) break;
        if (levels>0) --levels;
        if (width>1) width/=2;
        if (height>1) height/=2;
    }
    return bytes;
}
static inline size_t dfChartBytes(int count) {
    size_t total = 0;
    for (int i=0; i<count; ++i) {
        DFChartTile t = dfChartTiles[i];
        total += dfASTCBytes(dfChartPixels(t.width),dfChartPixels(t.height),6,0);
    }
    return total;
}
