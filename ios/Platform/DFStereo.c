#include "mixer.h"
#include <stdlib.h>

// Positive is screen right. This is the same orbit correction as the
// world camera. A source beneath the player tends smoothly to center.
float dfAzimuth(const Game *g,float x,float z) {
    float yaw = g->p.yaw-.936f*g->view.orbit;
    float dx = x-g->p.x, dz = z-g->p.z;
    return .64f*(dx*cosf(yaw)-dz*sinf(yaw))/sqrtf(dx*dx+dz*dz+1.56f);
}

void dfLocate(DFStereo *s,const Game *g) {
    if (g->p.area==WINDMERE) s->positions.at[DFVanes] = (DFSource){-16,21,1};
    for (int i=1; i<DFPanCount; ++i) {
        DFSource p = s->positions.at[i];
        s->aim[i] = p.weight>0 ? dfAzimuth(g,p.x,p.z) : 0;
    }
    s->pan = 0;
    s->emitter = DFMain;
}

void dfStereoStart(DFStereo *s,int i,float last) {
    s->tail += last*s->voices[i].pan;
    int emitter = s->emitter;
    s->voices[i] = (DFPan){emitter ? s->aim[emitter] : s->pan,emitter};
}

void dfStereoStep(DFStereo *s,int i,int16_t middle,float room,float wash,float water,float gain) {
    // The ambience history supplies a diffuse early reflection without a
    // second noise generator. No changes to the bank's event or voice order.
    unsigned k = s->head++;
    const unsigned mask = DFHistory-1;
    float reflections = s->history[(k-71)&mask]-s->history[(k-163)&mask];
    s->history[k&mask] = wash;
    s->water += .0021f*(s->aim[DFBrook]-s->water);
    float spread = s->side[i]+s->tail+s->water*water+(.171f+.14f*room)*reflections;
    s->side[i] = 0;
    s->tail *= .969f;
    if (fabsf(s->tail)<1.e-7f) s->tail = 0;
    // Headroom is shared symmetrically. Fold-down is bit-exact even
    // through the existing mixer's limiter, pauses and option fades.
    int roomLeft = 32767-abs((int)middle);
    int side = (int)lrintf(spread*gain*32767.f);
    if (side>roomLeft) side = roomLeft;
    if (side< -roomLeft) side = -roomLeft;
    *s->destination++ = (int16_t)(middle-side);
    *s->destination++ = (int16_t)(middle+side);
}

void dfStereoFrames(Mixer *m,int16_t *out,unsigned frames) {
    int16_t mono[256];
    m->stereo.destination = out;
    while (frames) {
        unsigned n = frames>COUNT(mono) ? COUNT(mono) : frames;
        mixFrames(m,mono,n);
        frames -= n;
    }
    m->stereo.destination = NULL;
}
