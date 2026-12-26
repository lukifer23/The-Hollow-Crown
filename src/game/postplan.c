#include "game.h"
#include <math.h>

int mailCount(const Save *p) {
    return p->night / MAIL_COUNT & 7;
}

// Where the old road goes, and what's solid on it and in the Sorting Office.
const RoadPoint postLamps[POST_LAMPS] = {{1.6f, -26}, {4, -19.5f}, {2.6f, -13}, {-1.6f, -6.5f}, {-4.2f, 0}, {-3, 6.5f}, {1, 13}, {4.2f, 19.5f}, {2.4f, 26}};
static float between(float a, float b, float t) {
    return a + (b - a) * t;
}
float roadMiddle(float z) { // Where the road is, this far along
    if (z <= postLamps[0].z)
        return between(0, postLamps[0].x, clamp((z + 33) / 7, 0, 1));
    for (int i = 1; i < POST_LAMPS; i++)
        if (z <= postLamps[i].z) {
            const float t = (z - postLamps[i - 1].z) / (postLamps[i].z - postLamps[i - 1].z);
            return between(postLamps[i - 1].x, postLamps[i].x, t * t * (3 - 2 * t));
        }
    return between(postLamps[POST_LAMPS - 1].x, 0, clamp((z - 26) / 6, 0, 1));
}
bool roadSolid(float x, float z, float r, float height) {
    if (fabsf(z) > ROAD_DEEP - 2.5f - r || fabsf(x - roadMiddle(z)) > 2.4f - r)
        return true;
    for (int i = 0; i < POST_LAMPS; i++)
        if (height < 2.6f && dist(x - (postLamps[i].x + 1.9f), z - postLamps[i].z) < .22f + r)
            return true;
    return false;
}
bool officeSolid(float x, float z, float r, float height) {
    static const float things[][5] = {{-2.6f, .75f, 1.62f, .5f, 1.5f}, {2.7f, .75f, 1.25f, .65f, 1}, {-3, 3.9f, .85f, .85f, .85f}, {5.6f, 2.4f, .35f, 1.35f, 3}, {4.1f, -5.1f, 1.25f, .5f, .9f}, {-4.9f, -4.7f, .5f, .5f, 3}};
    if (fabsf(x) > OFFICE_WIDE - .15f - r || fabsf(z) > OFFICE_DEEP - .25f - r)
        return true;
    for (int i = 0; i < COUNT(things); i++)
        if (height < things[i][4] && fabsf(x - things[i][0]) < things[i][2] + r && fabsf(z - things[i][1]) < things[i][3] + r)
            return true;
    return false;
}
