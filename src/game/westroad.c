#include "game.h"

static bool inBox(float x, float z, float cx, float cz, float w, float d, float r) {
    return fabsf(x - cx) < w + r && fabsf(z - cz) < d + r;
}

bool fairSolid(float x, float z, float r, float height, int except) {
    // The only dry crossing is down the middle. Movement holds the near
    // lip until the bridge is flat. An overhead camera can see over water.
    if (height < .8f && fabsf(z) < 3.13f + r && fabsf(x) > 1.91f - r)
        return true;
    if (height < 3 && fabsf(z) < .4f && fabsf(x) > 1.72f - r && fabsf(x) < 2.22f + r)
        return true;
    if (height < 2.65f && fabsf(x) > 11.24f - r && z > 3.55f - r && z < 14 + r)
        return true;
    if (height < 3.65f && z > 14.32f - r && fabsf(x) < 8.02f + r)
        return true;
    if (height < 1.35f && except != TOLL_RULE && inBox(x, z, 6.8f, 12.4f, 1.33f, .66f, r))
        return true;
    if (height < 1.7f && fabsf(z + 4.5f) < .99f + r)
        for (int i = SHORT_PAN; i <= LONG_PAN; i++)
            if (i != except && fabsf(x - sites[i].x) < 1.28f + r)
                return true;
    // A load between the lens and the traveler is hidden by fairScene.
    // Only the permanent counter stays solid for the shoulder camera.
    if (height < (except == CAMERA_RAY ? 1.12f : 1.52f) && fabsf(z + 11) < .77f + r)
        for (int i = FREIGHT_1; i <= FREIGHT_6; i++)
            if (i != except && fabsf(x - sites[i].x) < 1.13f + r)
                return true;
    if (height < 4.65f && fabsf(fabsf(x) - 12.21f) < .51f + r && fabsf(z + 11) < 1.3f + r)
        return true;
    return false;
}

bool amberYard(float x, float z, float r, float height, int except) {
    if (x > -21)
        return except != AMBER_WAGON && height < 3.38f && inBox(x, z, -10, -19.4f, 2.35f, 1.18f, r);
    if (x < -155 && x > -169 && z < -37) {
        if (except != TOLL_STAIR && height < 4.68f && inBox(x, z, -162, -42.49f, 3.42f, 2.3f, r))
            return true;
        if (height < 7.3f && inBox(x, z, -165.85f, -42.88f, 1.37f, 1.77f, r))
            return true;
    }
    return except != BARGE_STAIR && height < 2.5f &&
           inBox(x, z, sites[BARGE_STAIR].x, sites[BARGE_STAIR].z + 1.15f, 1.49f, 1, r);
}

Site amberSite(const Game *g, int id) {
    Site s = sites[id];
    unsigned w = g->p.amber;
    if (id == IRIS_WAIN && !(w & IN_YARD)) {
        s.area = UNDERFAIR;
        const Neighbor *iris = &g->folk[actorIndex(IRIS_WAIN)];
        if (g->p.area == UNDERFAIR && iris->station) {
            s.x = iris->at.x;
            s.z = iris->at.z;
        } else if (w & LED_ACROSS) {
            s.x = 2.56f;
            s.z = -7.43f;
        } else {
            s.x = 1.49f;
            s.z = 7.56f;
        }
    } else if (id == PENNY) {
        if (w & IN_YARD) {
            s.area = FIELD;
            s.x = -14.18f;
            s.z = -21.91f;
        } else {
            s.x = g->caravan.at.x;
            s.z = g->caravan.at.z;
        }
    } else if (id == FAIRE_VOICE && (w & FAIR_SPAN))
        s.area = -1;
    else if (id >= FREIGHT_1 && id <= LONG_PAN && (w & FAIR_SPAN))
        s.area = -1;
    return s;
}
