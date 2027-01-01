#include "DFTracks.h"
#include "DFStride.h"
#include <string.h>

enum { Trails=12, Life=44 };
typedef struct {
    int born;
    DFStepSource shoe;
} Contact;
static struct {
    int area,slot,tick,lastLanding,next;
    float x,z,walk;
    bool active;
    Contact strike[Trails];
} trail;
static struct {
    float x,z,weight;
} pressure[Trails];
static unsigned pressed;

void dfTracksReset(void) {
    memset(&trail,0,sizeof trail);
    pressed = 0;
}

// Measure the local ground plane once. Large changes in height are
// ledges. A footprint cannot wrap around the edge of a rock or a bridge.
static DFStepSource dfMeasureSole(int area,float x,float z,float yaw) {
    float y = renderedFloor(area,x,z);
    float gx = (renderedFloor(area,x+.105f,z)-renderedFloor(area,x-.105f,z))*(1.f/.21f);
    float gz = (renderedFloor(area,x,z+.105f)-renderedFloor(area,x,z-.105f))*(1.f/.21f);
    return (DFStepSource){.x=x,.y=y,.z=z,.yaw=yaw,
                         .gx=clamp(gx,-.86f,.86f),.gz=clamp(gz,-.86f,.86f)};
}

static void dfStrikeGround(const Game *g,int sign,bool landing) {
    const Save *p = &g->p;
    GroundStep step;
    if (!dfStrideContact(g,sign>0,&step)) {
        const float a=sinf(g->face),b=cosf(g->face);
        GroundStep local=g->gait.steps ? g->gait.shoe[sign>0] :
            soleStep(g->walk,g->gait.speed,g->stride,g->gait.heading-g->face,sign);
        step=(GroundStep){p->x+b*local.x+a*local.z,p->z-a*local.x+b*local.z,
                          local.lift,local.heel,g->face+local.toe};
    }
    if (step.lift>.061f) return;
    float x=step.x,z=step.z;
    DFStepSource at=dfMeasureSole(p->area,x,z,step.toe);
    if (fabsf(at.y-renderedFloor(p->area,p->x,p->z))>.36f) return;
    Weather w = weatherAt(p);
    bool snowy = w.lying>.4f || p->area==SPINE;
    bool path = p->area==FIELD ? onLane(x,z,.06f) || fabsf(x-road(z))<1.66f :
                onTrail(p->area,x,z,.06f);
    bool exposed = p->area==SPINE && path;
    at.material = snowy && !exposed ? DFPowder : w.rain>.13f ? DFWetStep :
                  path ? DFGravel : DFGrassStep;
    at.heading = g->gait.heading;
    at.strength = landing ? 1.f : clamp((g->gait.speed-.83f)/6.f,0,.96f);
    if (at.material==DFWetStep) at.strength *= clamp(1.7f*w.rain,.35f,1);
    at.seed = (unsigned)g->tick*191u + (sign>0 ? 7u : 11u);
    if (at.strength<=.01f) return;
    trail.strike[trail.next] = (Contact){g->tick,at};
    trail.next = (trail.next+1)%Trails;
}

void dfTracksStep(const Game *g) {
    const Save *p = &g->p;
    if (g->page!=PLAY || !outside(p->area) || p->riding || g->cart.active ||
        g->line.active || g->sitting || g->gait.gliding) {
        if (trail.active) dfTracksReset();
        return;
    }
    if (trail.area!=p->area || trail.slot!=g->slot || g->tick!=trail.tick+1 ||
        fabsf(trail.x-p->x)>.64f || fabsf(trail.z-p->z)>.64f) dfTracksReset();
    if (trail.active && g->y<=0 && !g->dodge) {
        // Same phase boundary as the game's FOOT cue, even when a
        // simultaneous weapon or story cue takes the audio channel.
        if (g->gait.landing>trail.lastLanding) {
            dfStrikeGround(g,-1,true);
            dfStrikeGround(g,1,true);
        } else if (g->moving && (int)(g->walk/PI)!=(int)(trail.walk/PI)) {
            dfStrikeGround(g,g->walk>=PI ? -1 : 1,false);
        }
    }
    trail.active = true;
    trail.area = p->area;
    trail.slot = g->slot;
    trail.lastLanding = g->gait.landing;
    trail.tick = g->tick;
    trail.x = p->x; trail.z = p->z;
    trail.walk = g->walk;
}

void dfTracksDraw(const Game *g) {
    pressed = 0;
    if (appleDisplay.quality<2 || (g->page!=PLAY && g->page!=ANGLING)) return;
    const Skies *s = &g->skies;
    int area = g->p.area;
    // Keep the campaign's snow history, including its spacing and fade.
    int kept = s->steps < STEPS_KEPT ? s->steps : STEPS_KEPT;
    float cover = kept && area!=SPINE ? clamp((weatherAt(&g->p).lying-.08f)/.32f,0,1) : 1;
    for (int k=kept; cover>0 && k>0; --k) {
        int i = (s->steps-k)%STEPS_KEPT;
        if (area!=s->step[i].area) continue;
        float x=s->step[i].x,z=s->step[i].z, d=dist(x-eye.x,z-eye.z);
        if (d>=16 || !inView(x,z,.39f)) continue;
        DFStepSource print = dfMeasureSole(area,x,z,s->step[i].yaw);
        print.material = DFBootPrint;
        print.seed = (unsigned)(s->steps-k);
        print.strength = cover*clamp((STEPS_KEPT-k)*.12f,0,1)*clamp((16-d)*.4f,0,1);
        dfFXFoot(print);
    }
    if (!trail.active || trail.area!=area || trail.slot!=g->slot || trail.tick!=g->tick)
        return;
    for (int k=0;k<Trails;k++) {
        const Contact *touch = &trail.strike[(trail.next+k)%Trails];
        if (touch->shoe.strength<=0) continue;
        float t = (g->tick-touch->born)-appleDisplay.tickBack;
        if (t<0 || t>=(float)Life) continue;
        DFStepSource s = touch->shoe;
        s.age = t*DT;
        dfFXFoot(s);
        float load = 1-t/(float)Life;
        pressure[pressed].weight = load*load*(.37f+.42f*s.strength)*fminf(1,t*.55f);
        pressure[pressed].x = s.x; pressure[pressed++].z = s.z;
    }
}

float dfTreadPressure(float x,float z,float *across,float *along) {
    float best = 0;
    for (unsigned i=0;i<pressed;i++) {
        float dx = x-pressure[i].x, dz = z-pressure[i].z;
        float amount = pressure[i].weight*(1-6.1f*(dx*dx+dz*dz));
        if (amount>best) {
            *across = dx*1.8f; *along = dz*1.8f;
            best = amount;
        }
    }
    return best;
}
