// Camera assistance belongs to a travel-stick contact. The game still
// turns, resolves movement and checks the camera once per simulation step.
#include "DFInput.h"
#include "DFTouchInput.h"

typedef struct {
    int ticks, side;
    float previous, taken, slope, floor;
    Point foot;
} Course;

static Course course;
static bool enabled=true, stick, looking;
static int manual, levelDelay;
static Point stickLook;

int dfTouchCameraFollow(void) { return enabled; }
void dfCameraReset(void) {
    course=(Course){0};
    manual=levelDelay=0;
    looking=stick=false;
    stickLook=(Point){0};
}
void dfTouchSetCameraFollow(int follow) {
    enabled=follow!=0;
    dfCameraReset();
}

void dfTouchSetLooking(int active) { looking=active!=0; }

void dfTouchSetStick(float x,float z) {
    dfInputSetMove(DF_SOURCE_TOUCH,x,z);
    stickLook=(Point){0};
    stick=true;
}

// A release can land between two ticks, just before a new touch. Drop
// any rotation taken from the last course even if no neutral tick ran.
void dfCameraLift(void) {
    stick=false;
    stickLook=(Point){0};
    course=(Course){0};
}

// After a deliberate hold in the center, displacement is an angular
// velocity. Keep the axes independent near the cardinal directions.
void dfTouchSetStickLook(float x,float y) {
    dfTouchSetMove(0,0);
    if (!isfinite(x) || !isfinite(y)) return;
    Point v=shapeStick(x,y,.19f);
    if (fabsf(v.z)<.16f*fabsf(v.x)) v.z=0;
    if (fabsf(v.x)<.16f*fabsf(v.z)) v.x=0;
    stickLook=(Point){v.x*1.08f,v.z*.44f};
}

static float smooth(float t) {
    t=clamp(t,0,1);
    return t*t*(3-2*t);
}

// Measure the grade we actually walked. Sampling the floor beyond a door
// or the crest of a ledge would steer the eye toward an unseen room.
static void grade(const Save *p) {
    float floor=surface(p->area,p->x,p->z);
    float stride=dist(p->x-course.foot.x,p->z-course.foot.z);
    float rise=floor-course.floor;
    float slope=course.ticks && stride>.008f && stride<.4f && fabsf(rise)<.32f ?
        clamp(rise/stride,-.48f,.48f) : 0;
    course.slope+=(slope-course.slope)*.12f;
    course.floor=floor;
    course.foot=(Point){p->x,p->z};
}

void dfCameraTravel(const Game *g,Cmd *c) {
    if (!g || g->page!=PLAY || g->pen.open || g->cart.active ||
        g->line.active || g->wild.progress || g->p.area==KITE_SEA ||
        (g->bout.running && g->bout.rail) || rowing(g)) {
        course=(Course){0};
        return;
    }
    if (stickLook.x || stickLook.z) {
        c->turn=clamp(c->turn+stickLook.x,-4,4);
        c->tilt=clamp(c->tilt+stickLook.z,-3,3);
    }
    if (!enabled) return;
    if (manual) --manual;
    if (levelDelay) --levelDelay;
    if (looking || c->turn || c->tilt || (c->hit&UP)) {
        manual=42;
        levelDelay=112;
    }
    float power=dist(c->x,c->z);
    if (!stick || power<.14f || (c->hit&UP)) {
        course=(Course){0};
        return;
    }

    float angle=atan2f(c->x,c->z);
    float change=remainderf(angle-course.previous,2*PI);
    if (fabsf(change)>1.45f) course=(Course){0};
    // Let the thumb return to twelve o'clock along the new heading.
    // Also unwrap a turn through the bottom of the ring without reversing it.
    if (fabsf(angle)<fabsf(course.previous) && fabsf(angle)<1.9f) {
        if (angle*course.previous<=0) course.taken=0;
        else if (angle*course.taken>0 && fabsf(angle)<fabsf(course.taken)) course.taken=angle;
    }
    course.previous=angle;
    float remaining=remainderf(angle-course.taken,2*PI);
    bool backing=fabsf(remaining)>1.97f;
    bool busy=g->attack || g->dodge || g->fight.conflict || g->fight.chosen ||
              g->gait.lineUp || g->gait.over || g->gait.gliding || drawing(g) ||
              (c->held&(A|B|L|R|X|SHOT));
    bool steering=!busy && !manual && !backing && power>.4f;
    float sensitivity=.016f+.006f*g->opt.speed;
    if (steering) {
        grade(&g->p);
        if (course.ticks<90) ++course.ticks;
        if (fabsf(remaining)>.115f || fabsf(course.taken)>.001f) {
            // A brief lateral nudge is a sidestep. At full stick a
            // sustained turn eases in and brakes smoothly at the heading.
            if (course.side<16) ++course.side;
            float cap=fminf(g->opt.steady ? .021f:.048f,sensitivity*1.25f);
            cap*=smooth((course.side-5)/11.f)*smooth((power-.4f)/.48f);
            float turn=clamp(remaining*.125f,-cap,cap);
            course.taken=remainderf(course.taken+turn,2*PI);
            c->turn=turn/sensitivity;
        } else course.side=0;
        if (!levelDelay && !g->opt.steady && !g->y && course.ticks>22) {
            float target=(g->opt.firstPerson ? .099f:.22f)-.43f*course.slope;
            float goal=clamp((target-g->pitch)*.05f,-.0065f,.0065f);
            float amount=smooth((course.ticks-22)/20.f)*smooth((power-.4f)/.4f);
            c->tilt=goal*amount/sensitivity*(g->opt.invert ? -1:1);
        }
    } else {
        course.side=course.ticks=0;
        course.slope=0;
    }
    // travel() rotates the stick by the NEW yaw. Remove only the part
    // that came from following so a held direction stays a straight path.
    // A second thumb still turns freely, including during the handoff.
    if (course.taken) {
        float cosA=cosf(course.taken),sinA=sinf(course.taken);
        float x=c->x,z=c->z;
        c->x=x*cosA-z*sinA;
        c->z=z*cosA+x*sinA;
    }
}
