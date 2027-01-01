#pragma once
#include "game.h"

static inline bool closeTo(float x, float z, float a, float b, float radius) {
    float u = x - a, v = z - b;
    return u * u + v * v < radius * radius;
}

// Read the live position, including a changed shift or an event, in the
// same order for walking, landing and tests of a stationary scene.
bool residentAtSite(const Game *g, int area, int index, Point *at);

bool otherOccupants(const Game *g, int area, float x, float z, float radius);

#if defined(DF_IOS_PORT)
static inline bool dfHornPedal(int site) {
    return site>=HORN_PEDAL && site<HORN_PEDAL+PEDALS;
}
// Treat the pedals as one instrument, even when another key is a
// little nearer. Reach, quest state and line of sight apply per key.
static inline bool dfPedalInReach(const Game *g,int site) {
    if (!dfHornPedal(site) || !dfHornPedal(g->target) || g->page!=PLAY ||
        g->p.area!=FIELD || g->p.riding || g->wild.progress) return false;
    const Site *s=sites+site;
    return closeTo(s->x,s->z,g->p.x,g->p.z,TALK_RANGE) && siteStands(g,site) &&
           visibleSite(g,g->p.x,g->p.z,site);
}

// The flared mouth is above and just to the left of the middle
// pedal. The assembly can fade independently of the playable keys.
static inline Point dfHornStand(void) {
    return (Point){sites[HORN_PEDAL+1].x,sites[HORN_PEDAL+1].z+1.7f};
}
static inline Point dfHornRim(void) {
    Point at=dfHornStand();
    return (Point){at.x-.47f,at.z-.82f};
}

// The sun hanging outside Tor's room crosses the mounted camera path.
// The same plaque is used to identify its original lens probes and to
// screen the complete sign. The walls and eaves remain solid.
enum { DFHouseOfSun=4 };
static inline Point dfSunSign(void) {
    House b=houses[DFHouseOfSun];
    return (Point){b.x-b.w+.33f,b.z-b.d-1.083f};
}

// A depth of zero indicates a round footprint. Use the same placements
// for picking as the game uses for walking around a piece of furniture.
typedef struct { float x,z,w,d,h; } DFObjectBounds;
int dfSiteBounds(int area,int site,DFObjectBounds *out,int capacity);
bool dfSiteRay(int area,int site,Point from,float startY,Point to,float endY);
#endif

#if defined(__APPLE__)
float appleFixtureLift(const Save *p,float dx,float dz,float focus,
                       float slope,float reach,float snowHeight,float *amount);
#endif
