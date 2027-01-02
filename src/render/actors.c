#include "shoal.h"
#include "fieldmagic.h"
void showScene(const Game *g);
#include "dungeon.h"
#include "manners.h"
#include "memories.h"
#include "rig.h"
#include "sceneclock.h"
#include "visibility.h"
#include "sight.h"
#if defined(__APPLE__)
#include "standing.h"
#include "DFPanels.h"
#include "DFSight.h"
#include "DFWorldTap.h"
#include "DFCoffer.h"
#include "DFHollows.h"
#include "DFHearth.h"
#include "DFKittens.h"
#include "DFPoseClock.h"
#include "DFRowan.h"
#include "DFSeat.h"

// A short boom at a gate or a wall can leave the player's head over the
// entire path. Use the space above one shoulder, then give that space
// back as the original boom extends. All aiming marks use this same eye.
static bool shoulderClear(const Game *g, V at) {
    const Save *p = &g->p;
    float h = at.y-surface(p->area,at.x,at.z);
    return h >= .45f && !(p->area==CRYPT && sideDoor(p,at.x,at.z,.25f)) &&
           !cameraBlocked(p->area,at.x,at.z,h) &&
           (!otherOccupants(g,p->area,at.x,at.z,.23f) ||
            (snowmanBlocks(p,p->area,at.x,at.z,.23f) && h>dfSnowHeight(p)+.03f)) &&
           !(p->area == FIELD && h<6.1f && roostBlock(p,at.x,at.z,.27f));
}
// Anticipate the edge of a post, rock or building as it enters the
// camera's orbit. A wider probe at the far end gives a similar ease-in
// angle for near and distant obstacles. The result depends only on this
// pose, never on the number of display samples since the last tick.
static float easeBoom(const Game *g, float arm, float rise) {
    const Save *p = &g->p;
    if (arm<=1.72f || g->opt.steady || g->view.aim>=.999f) return arm;
    float dx = (eye.x-p->x)/arm, dz = (eye.z-p->z)/arm;
    float slope = tanf(pitch), focus = eye.y-arm*slope, limit = arm;
    // Taper near the normal walking distance. Leave space behind the
    // lens out of the test once the traveler has cleared a doorway.
    float reach = fmaxf(arm,4.45f);
    for (float d=1.9f; d<limit+.18f; d+=.22f) {
        float x = p->x+dx*d, z = p->z+dz*d;
        // Cancel the soft vertical margin for the low object we just
        // rose over. The solid sweep always uses the true height.
        float h = focus+slope*d+fminf(.55f,rise*2.2f)-surface(p->area,x,z);
        float width = fminf(.53f*d,reach-d+.65f);
        float lo = 0, hi = width;
        if (!appleCameraNear(p->area,x,z,h,hi)) continue;
        for (int i=0; i<10; ++i) {
            float mid = (lo+hi)*.5f;
            if (appleCameraNear(p->area,x,z,h,mid)) hi = mid;
            else lo = mid;
        }
        float t = hi/width;
        float clearance = d-.18f;
        limit = fminf(limit,clearance+t*t*(3-2*t)*(reach-clearance));
    }
    if (limit<arm) {
        float d = limit+(arm-limit)*g->view.aim;
        V at = {p->x+dx*d, focus+slope*d, p->z+dz*d};
        if (shoulderClear(g,at)) {
            eye = at;
            return d;
        }
    }
    return arm;
}
// Keep the apparent walking distance when a low object can be seen
// over. Check the entire raised line for solid walls and the horizon.
// Only the render eye changes. Targeting and camera saves keep the
// original collision result.
static float overLowFixtures(const Game *g,float arm,float *lifted) {
    const Save *p = &g->p;
    *lifted = 0;
    if (g->opt.steady || g->view.aim>0 || g->fight.conflict || g->view.widen>.01f ||
        g->gait.spread>0 || g->y>0 || arm>4.46f || pitch<-.28f || pitch>.54f) return arm;
    float dx=(eye.x-p->x)/arm, dz=(eye.z-p->z)/arm;
    float slope=tanf(pitch), focus=eye.y-slope*arm;
    float amount;
    float rise=appleFixtureLift(p,dx,dz,focus,slope,4.45f,dfSnowHeight(p),&amount);
    if (rise<.001f) return arm;
    float seek=arm+amount*(4.45f-arm), length=0;
    float steepest=-INFINITY;
    float cloak=focus-.94f;
    for (int i=1;i<=28;i++) {
        float d=seek*i/28.f, x=p->x+dx*d, z=p->z+dz*d;
        float floor=surface(p->area,x,z), y=focus+rise+slope*d;
        if (y-cloak<steepest*d || !shoulderClear(g,(V){x,y,z})) break;
        steepest=fmaxf(steepest,(floor+.45f-cloak)/d);
        length=d;
    }
    if (length<.1f) return arm;
    V at={p->x+dx*length,focus+rise+slope*length,p->z+dz*length};
    if (!shoulderClear(g,at)) return arm;
    *lifted=rise;
    eye=at;
    return length;
}
// The camera in the game state keeps its original aim and collision
// history. With combat on the left, shift the presentation eye across
// the traveler's back. Keep authored orbits and street clearances.
static void crossShoulder(const Game *g,float arm,float shift) {
    const Save *p=&g->p;
    float c=cosf(yaw),s=sinf(yaw);
    if (shift<.005f) return;
    V from=eye, base={p->x,eye.y-arm*tanf(pitch),p->z};
    int across=(int)ceilf(shift/.14f),steps=(int)ceilf(arm/.19f);
    for (int j=1;j<=across;++j) {
        float t=shift*j/across;
        V at={from.x-t*c,from.y,from.z+t*s};
        if (!shoulderClear(g,at)) break;
        eye=at;
    }
    // When the end sits in open air but the line back clips a post,
    // approach the closest clear offset from the original shoulder.
    V delta=addV(eye,scaleV(from,-1));
    float lo=0,hi=1;
    for (int attempt=0;attempt<6;++attempt) {
        float u=attempt ? (lo+hi)*.5f : 1;
        V trial=addV(from,scaleV(delta,u)), ray=addV(trial,scaleV(base,-1));
        bool clear=true;
        for (int i=1;i<=steps;++i)
            if (!shoulderClear(g,addV(base,scaleV(ray,(float)i/steps)))) {
                clear=false;
                break;
            }
        if (clear) {
            lo=u;
            if (u==1) return;
        } else hi=u;
    }
    eye=addV(from,scaleV(delta,lo));
}
// The cedar hood in village.c extends farther from the doorstep than
// the wall collision box. Reserve room under its lowest board and ease
// the lift back in as the camera clears the entrance, on either side.
static float doorwayLift(const Game *g,V start,float dx,float dz,float rise) {
    if (g->p.area!=FIELD || rise<=0 || start.y+rise<2 || fabsf(start.x)>34 || fabsf(start.z)>28)
        return rise;
    for (int i=0;i<nhouses;++i) {
        const House *h=houses+i;
        float x=fabsf(start.x+dx-h->x),z=h->z-h->d-start.z-dz;
        if (x>2.65f || z<-.5f || z>2.3f) continue;
        float gap=hypotf(fmaxf(0,x-1.13f),fmaxf(0,z-.704f));
        float t=clamp((gap-.20f)/1.12f,0,1);
        float limit=clamp(ground(h->x,h->z)+2.422f-start.y,0,rise);
        rise=limit+(rise-limit)*t*t*(3-2*t);
    }
    return rise;
}
// A rider's higher sightline travels at the height of the cedar
// canopies. Move the lens out along the facade normal as the side of
// the frame brushes past, keeping the hand's yaw and pitch unchanged.
static void pastCanopies(const Game *g) {
    if (g->p.area!=FIELD || fabsf(eye.x)>34 || fabsf(eye.z)>27 ||
        g->opt.steady || g->gait.spread>0) return;
    float across=clamp((fabsf(sinf(yaw))-.61f)/.37f,0,1);
    if (!across) return;
    float shift=0;
    for (int i=0;i<nhouses;i++) {
        const House *h=houses+i;
        float x=fabsf(eye.x-h->x), d=h->z-h->d-eye.z;
        if (x>=3.84f || d<0 || d>=1.8f) continue;
        float l=clamp((3.84f-x)/2.64f,0,1), t=clamp((1.8f-d)/1.21f,0,1);
        float v=clamp((1.29f-fabsf(eye.y-ground(h->x,h->z)-2.86f))/.77f,0,1);
        shift=fmaxf(shift,.826f*l*l*(3-2*l)*t*t*(3-2*t)*v*v*(3-2*v)*across);
    }
    if (shift<.001f) return;
    V to=eye;
    to.z-=shift;
    for (int i=1;i<=6;i++) {
        V at={eye.x,eye.y,eye.z-shift*i/6};
        if (!shoulderClear(g,at)) return;
    }
    V base={g->p.x,eye.y-tanf(pitch)*g->view.arm,g->p.z};
    V ray=addV(to,scaleV(base,-1));
    for (int i=1;i<28;i++)
        if (!shoulderClear(g,addV(base,scaleV(ray,i/28.f)))) return;
    eye=to;
}
static void nearShoulder(const Game *g) {
    const Save *p = &g->p;
    float arm = g->view.arm;
    bool outdoors=outside(p->area);
    // Small outdoor maps can put an arrival right against the edge of
    // the playable area. Keep the ordinary camera on a clear boom, in
    // the boat and on mounts, but give the short boom room to see.
    bool local=openAir(p->area) && !outdoors;
    bool switchSide=TOUCH_UI && appleDisplay.overlay.movementRight;
    // The kitten reply is a caption over the same room. Keep the
    // current shoulder when the dialogue opens and closes.
    bool found=g->page==TALK && g->dialog>=KITTEN && g->dialog<KITTEN+KITTENS;
    if ((g->page!=PLAY && !found) || p->area==KITE_SEA ||
        (local && (rowing(g) || p->riding || g->opt.steady)) ||
        g->opt.firstPerson || g->cart.active || g->line.active || arm < .1f) return;
    if (p->riding) {
        pastCanopies(g);
        return;
    }
    if (!outdoors) dfHallEye(g,&eye,&arm);
    bool beams=!outdoors && dfHasRafters(p->area);
    float across=switchSide ? 1 : 0, slide=0;
    if (switchSide) {
        // Meet the shelf orbit from either grip. Crossing all the way
        // back during this turn puts the cloak in front of the guest.
        // Keep the normal mirror for a draw and when looking away.
        if (houseOf(p->area)>=0) {
            float t=clamp((g->view.orbit-.382f*g->view.aim)/.51f,0,1);
            across-=t*t*(3-2*t);
        }
        float side=(eye.x-p->x)*cosf(yaw)-(eye.z-p->z)*sinf(yaw);
        float shift=1.8f*across*clamp(side,0,arm*.37f);
        if (beams) slide=shift;
        else crossShoulder(g,arm,shift);
    }
    if (local && arm>=3.6f) return;
    float lift=0;
    if (outdoors) {
        arm = overLowFixtures(g,arm,&lift);
        arm = easeBoom(g,arm,lift);
    }
    if (lift>0) pitch = atanf(tanf(pitch)+lift/fmaxf(arm,1.7f));
    if (arm >= 3.6f || p->area==CRYPT) {
        Point drift=dfCombatDrift(g);
        float weight=(p->area==CRYPT ? 1 : clamp((arm-3.6f)*1.5f,0,1))*(1-g->view.aim);
        if ((drift.x || drift.z) && weight>0) {
            V base={p->x,eye.y-arm*tanf(pitch),p->z};
            V to={eye.x+weight*drift.x,eye.y,eye.z+weight*drift.z};
            if (!shoulderClear(g,scaleV(addV(eye,to),.5f))) return;
            // No roll or impact can pull the viewer through a post or wall.
            V offset=addV(to,scaleV(base,-1));
            int steps=(int)ceilf(arm/.21f);
            for (int i=1;i<=steps;++i)
                if (!shoulderClear(g,addV(base,scaleV(offset,(float)i/steps)))) return;
            eye=to;
        }
        if (arm>=3.6f && slide<.005f) return;
    }
    float close = clamp((3.6f-arm)/2.16f,0,1);
    close *= close*(3-2*close);
    // Avoid zoom changes in Steady camera. Let the game's authored combat
    // or bow lens take over during a draw or a close encounter.
    float weight = close*(1-g->view.aim)*(1-g->view.widen);
    // When a nearby wall cuts the boom short, a level camera can crop
    // the traveler's legs. Lift the eye and tilt toward the ground by
    // the actual clear distance. Ease out for manual looks and draws.
    float room = weight*clamp((pitch+.19f)/.35f,0,1)*clamp((.65f-pitch)/.34f,0,1);
    if (!g->opt.steady) lensScale *= 1-.202f*weight-.044f*room;
    if (weight <= .001f && slide<.005f) return;
    if (p->area==CRYPT) {
        // Preserve the space above a tall opponent's weapon as the
        // camera comes down to shoulder height in front of a pillar.
        float amount=close*(-appleDisplay.battleShift/.158f);
        pitch-=amount*.235f*clamp((pitch+.15f)*3,0,1)*clamp((.82f-pitch)*3,0,1);
    }
    float shoulder = (.45f-.9f*across)*weight*clamp(arm/1.4f,0,1)-slide;
    float rise = (.59f*weight+.40f*room)*clamp(arm/1.4f,0,1)*clamp((.68f-pitch)/.4f,0,1);
    // At the low reef a high pitch hides the horizon under the
    // objective. Use more of the space to the side instead.
    if (local) {
        // The game may already have moved away from a low prop. Aim for
        // a projected offset, rather than adding two full side steps.
        float side=(eye.x-p->x)*cosf(yaw)-(eye.z-p->z)*sinf(yaw);
        float target=(switchSide ? -.46f : .46f)*fminf(arm,1.92f);
        shoulder=weight*clamp(target-side,-.72f,.72f);
        rise*=.63f;
    }
    if (g->opt.steady) rise = 0;
    float dx = shoulder*cosf(yaw), dz = -shoulder*sinf(yaw);
    float requested=rise;
    rise=doorwayLift(g,eye,dx,dz,rise);
    float low=requested-rise;
    lensScale*=1-.133f*low;
    // Check the sweep across the wall and the line back to the player.
    // Keep the last clear position if a post or overhang is in the way.
    V origin = eye;
    if (p->area==CRYPT) {
        // A pier can obstruct the side step half way to the traveler.
        // Reduce the shoulder offset progressively before contact.
        float clearance=1;
        for (int i=1;i<=24;i++) {
            float u=i/24.f;
            float x=p->x+(origin.x-p->x)*u,z=p->z+(origin.z-p->z)*u;
            // Expand the probe at the unshifted ray. A test at the
            // far shoulder alone can pass on the other side of a
            // pillar and jump an entire step at its tangent.
            float margin=.27f+.91f*u;
            if (!cryptSolid(x,z,margin)) continue;
            float lo=0,hi=clearance;
            for (int k=0;k<7;k++) {
                float t=(lo+hi)*.5f;
                if (cryptSolid(x,z,.27f+(margin-.27f)*t)) hi=t;
                else lo=t;
            }
            clearance=lo;
        }
        dx*=clearance; dz*=clearance;
        rise=fminf(rise,fmaxf(0,4.26f-eye.y));
    }
#ifdef DF_IOS_PORT
    // On a short boom a post can enter the line to the shoulder
    // before it reaches the lens. Ease the sideways step out across
    // the entire ray. Keep the height when there's room overhead.
    if ((outdoors || local || beams) && fabsf(shoulder)>.001f) {
        float clearance=1, base=origin.y-arm*tanf(pitch);
        int count=(int)ceilf(arm/.14f);
        float lead=1+.22f/fmaxf(.12f,fabsf(shoulder));
        if (beams) {
            // Slide along a room wall instead of cancelling both axes
            // when the orbit grazes its plaster. Test the full line
            // to the raised eye just once for both shoulder offsets.
            float w=places[p->area].width-.251f,d=places[p->area].depth-.251f;
            dx=clamp(dx,-w-origin.x,w-origin.x);
            dz=clamp(dz,-d-origin.z,d-origin.z);
            lead=1;
        }
        for (int i=1;i<=count && clearance>0;++i) {
            float u=(float)i/count;
            float x=p->x+(origin.x-p->x)*u, z=p->z+(origin.z-p->z)*u;
            float h=base+(origin.y-base+rise)*u;
            float sx=dx*u*lead,sz=dz*u*lead;
            if (shoulderClear(g,(V){x+sx*clearance,h,z+sz*clearance})) continue;
            float lo=0,hi=clearance;
            for (int k=0;k<7;++k) {
                float t=(lo+hi)*.5f;
                if (shoulderClear(g,(V){x+sx*t,h,z+sz*t})) lo=t;
                else hi=t;
            }
            clearance=lo;
        }
        dx*=clearance;
        dz*=clearance;
    }
#endif
    // A bookcase can stop a sideways step below its top. It cannot
    // cancel a clear vertical lift. Otherwise rounding a corner can
    // restore the full lift and tilt in one frame.
    if (beams) {
        if (!shoulderClear(g,(V){origin.x,origin.y+rise,origin.z})) return;
        eye.y=origin.y+rise;
    }
    int samples=beams ? 1+(int)(dist(dx,dz)/.12f) : 6;
    for (int j=1; j<=samples; ++j) {
        float t = (float)j/samples;
        V test = {origin.x+dx*t,origin.y+rise*(beams ? 1 : t),origin.z+dz*t};
        if (!shoulderClear(g,test)) break;
        eye = test;
    }
    if (eye.x == origin.x && eye.z == origin.z && eye.y == origin.y) return;
    V base = {p->x,origin.y-arm*tanf(pitch),p->z};
    int steps = (int)ceilf(arm/.23f);
    for (int i=1; i<steps; ++i) {
        float t = (float)i/steps;
        V at = {base.x+(eye.x-base.x)*t,base.y+(eye.y-base.y)*t,base.z+(eye.z-base.z)*t};
        if (!shoulderClear(g,at)) {
            eye = origin;
            return;
        }
    }
    // The lift already follows pitch in a small room. Applying the
    // same weight twice can nearly double a deliberate vertical drag.
    float tilt=beams ? .218f : .167f+(local ? .036f : .139f)*room;
    pitch += (eye.y-origin.y)*tilt+.067f*low;
}
#endif
static float viewSin, viewCos;
void setSightline(void) {
    viewSin = sinf(yaw);
    viewCos = cosf(yaw);
}
bool inView(float x, float z, float radius) {
    float u = x - eye.x, v = z - eye.z;
    float d = u * viewSin + v * viewCos;
    return d > -radius &&
           fabsf(u * viewCos - v * viewSin) < .85f * d * WORLD_WIDE / lensScale + radius * 1.65f + 1.45f;
}
// Passing a resident can put the camera directly behind their hat.
// Test a short, tapered sight line to the traveler's shoulders. Keep
// conversations, first person and people in front of the player intact.
bool blocksView(const Game *g, V top, float halfWidth) {
    // While sketching, the lens points at the animal. A passer-by can
    // be well beyond the traveler but fill the whole drawing frame.
    bool drawing = g->page == PLAY && g->wild.progress && g->wild.subject >= 0;
    Point target = drawing ? g->wild.animal[g->wild.subject].at : (Point){g->p.x, g->p.z};
    float dx = target.x - eye.x, dz = target.z - eye.z;
    float r = dx * dx + dz * dz;
    if (r < .49f)
        return false;
    float x = top.x - eye.x, z = top.z - eye.z;
    float t = (x * dx + z * dz) / r;
    if (t <= 0 || t >= 1)
        return false;
    float offset = dx * z - dz * x;
    float width = halfWidth + .28f * t;
    if (offset * offset >= width * width * r)
        return false;
    float chest = drawing ? eye.y - tanf(pitch) * sqrtf(r)
                          : surface(g->p.area, g->p.x, g->p.z) + 1.1f + g->y;
    return top.y > eye.y + (chest - eye.y) * t - .28f;
}

static bool inTheWay(const Game *g, int id, float h) {
#if defined(__APPLE__)
    // Let the ordered transition keep a full silhouette in the sun.
    if (dfSightEnabled(g)) return false;
#endif
    Site s=liveSite(g,id);
    return blocksView(g,(V){s.x,h+2.08f*actorHeight(id),s.z},.45f);
}
bool heartToHeart; // Nothing shiny in front of anybody's nose
static bool eyesOnly;    // And somebody big needs a bit more room
static void diamond(float x, float y, float z, Color c) {
    if (heartToHeart && dist(eye.x - x, eye.z - z) < (eyesOnly ? 9 : 5))
        return;
#if defined(__APPLE__)
    float mid=y+.31f, horizontal=(x-eye.x)*sinf(yaw)+(z-eye.z)*cosf(yaw);
    float depth=horizontal*cosf(pitch)-(mid-eye.y)*sinf(pitch);
    float s=dfMarkerScale(depth,lensScale);
    if (s<=0) return;
    // Light the two sides of a narrow bevel separately. Keep the
    // center fixed so the cue stays anchored to the site.
    V top={x,mid+s*.31f,z}, low={x,mid-s*.31f,z};
    V v[4]={{x+.193f*s,mid,z},{x,mid,z+.193f*s},
            {x-.193f*s,mid,z},{x,mid,z-.193f*s}};
    V rim[4];
    for (int i=0;i<4;++i)
        rim[i]=(V){x+(v[i].x-x)*.88f,mid+.058f*s,z+(v[i].z-z)*.88f};
    for (int i=0;i<4;++i) {
        int j=(i+1)%4;
        float light=.92f+.28f*cosf(i*PI*.5f+yaw-.4f);
        tri(rim[i],rim[j],top,shade(c,light+.18f));
        quad(v[i],v[j],rim[j],rim[i],shade(c,light+.46f));
        tri(v[i],v[j],low,shade(c,light-.18f));
    }
#else
    V top = {x, y + .62f, z}, low = {x, y, z};
    for (int i = 0; i < 4; i++) { // Eight sides and no more. There can be sixteen of these in view.
        float a = i * PI / 2, b = a + PI / 2;
        V p = {x + .2f * cosf(a), y + .31f, z + .2f * sinf(a)}, q = {x + .2f * cosf(b), y + .31f, z + .2f * sinf(b)};
        float lit = .8f + .1f * i;
        tri(p, q, top, shade(c, lit + .1f));
        tri(p, q, low, shade(c, lit - .1f));
    }
#endif
}
void goalMarker(float x, float y, float z, Color c) {
    diamond(x, y, z, c);
}
static void lantern(float x, float y, float z, bool lit) {
    taper(x, y, z, .21, .16, 1.55, 6, 0x603e41);
    taper(x, y + 1.55, z, .43, .44, .68, 6, lit ? 0xffda59 : 0x4d536c);
    taper(x, y + 2.23, z, .63, 0, .64, 6, 0x9c3632);
    if (lit)
        taper(x, y + 1.62, z, .45, .44, .42, 6, 0xfffac0);
}
void sparkle(V pos, float t, float r, Color col) {
    for (int j = 0; j < 10; j++) {
        float a = j * 2.4f + t * .7f, k = fmodf(j * .48f + t, 1.6f);
        float x = pos.x + r * sinf(a), z = pos.z + r * cosf(a);
        taper(x, pos.y + k, z, .06, 0, .17, 4, col);
    }
}
// Len tied an old brass bell and a pair of ears to the reed by the burrow.
// Put it on the water side so the traveler doesn't hide it from the fold.
static void rabbitBank(float x, float z, float t) {
    float u = x - .14f, v = z + 1.12f, y = surface(FIELD, u, v);
    float sway = .055f * sinf(t * 2.4f);
    V tip = {u + sway, y + 1.46f, v};
    limb((V){u, y - .1f, v}, tip, .05f, .039f, 5, 0x90603b);
    for (int side = -1; side <= 1; side += 2) {
        V base = {tip.x, tip.y - .03f, v + side * .09f};
        V top = {tip.x + sway + side * .09f, tip.y + .55f, v + side * .24f};
        limb(base, top, .1f, .069f, 5, 0xffe9b9);
        limb((V){base.x + .08f, base.y + .055f, base.z + side * .02f},
             (V){top.x + .05f, top.y - .07f, top.z - side * .02f}, .05f, .031f, 4, 0xec7e54);
    }
    taper(tip.x, tip.y - .23f, v, .17f, .08f, .23f, 6, 0xffbc37);
    taper(tip.x, tip.y - .25f, v, .19f, .18f, .06f, 6, 0xffe079);
    taper(tip.x, tip.y - .32f, v, .045f, .061f, .08f, 5, 0x783925);
    // Two long prints, two short ones. Their toes point upriver.
    for (int i = 0; i < 4; i++) {
        float a = x + 1.05f + .84f * i, b = z + .08f + i * .42f;
        for (int j = 0; j < 4; j++) {
            float dx = j < 2 ? .12f : .065f;
            float px = a + (j >= 2 ? .29f : 0), pz = b + (j >= 2 ? .15f : 0) + (j % 2 ? .11f : -.11f);
            float h = surface(FIELD, px, pz) + .022f;
            quad((V){px - dx, h, pz - dx * .5f}, (V){px - .035f, h, pz + .067f},
                 (V){px + dx, h, pz + dx * .5f}, (V){px + .035f, h, pz - .067f}, 0x764337);
        }
    }
}
static void cradle(const Game *g) {
    bool birth = g->page == CHOICE;
    int key = 0;
    int age = shellSongAge(g, &key);
    float voice = age >= 0 && age < 24 ? sinf((age + 1) * PI / 25) : 0;
    float t = renderPose(g) * DT;
    if (!(g->p.flags & HATCH) && (!birth || g->hatching > 57)) {
        float bob = .045f * sinf(t * 2), x = birth ? .117f * sinf(g->hatching * .741f) : 0;
        taper(x, .889f + bob, 11, .457f, .689f, .61f, 10, 0x1e9b9b);
        taper(x, 1.499f + bob, 11, .689f, .644f, .324f, 10, 0x62e2db);
        taper(x, 1.823f + bob, 11, .644f, .363f, .51f, 10, 0xffdc96);
        taper(x, 2.333f + bob, 11, .363f, .111f, .134f, 10, 0xffefbe);
        for (int i = 0; i < 10; i++) {
            float a = .6283f * i;
            float u = x + .665f * sinf(a), v = 11 + .665f * cosf(a);
            taper(u, 1.323f + bob, v, .015, .107, .239, 5, PEARL);
            taper(u, 1.562f + bob, v, .107, 0, .237, 5, PEARL);
        }
        sparkle((V){x, 1, 11}, t, .855f, 0x89fff2);
        return;
    }
    float lift = birth ? clamp((57.f - g->hatching) / 28.f, 0, 1) : 1;
    for (int j = 0; j < 10; j++) {
        float u = j * PI / 5, r = .399f + lift * .613f;
        float h = .867f + (j % 3) * .034f;
        if (birth)
            h += sinf(lift * PI) * .702f;
        else if (age >= 0 && (j + key) % 3 == 0)
            h += .18f * voice;
        float x = r * sinf(u), z = 11 + r * cosf(u);
        limb((V){x, h, z}, (V){x * 1.24f, h + .204f + .117f * (j % 3), z + .17f * cosf(u)}, .244,
             .018, 5, j % 2 ? 0x75fcee : 0xffd884);
    }
    if (birth || following(&g->p, BELLWING)) {
        float y = .846f + lift * .393f + .081f * sinf(t * 2.18f);
        float angle = PI - .191f + .183f * sinf(t * 1.413f);
        if (voice > 0) {
            y += .057f * voice * key;
            angle += .135f * voice * (key - 1);
            sparkle((V){0, 1.53f, 10.451f}, t, .614f, 0xffdf86);
        }
        drake((V){0, y, 11}, angle, t, .632f + .257f * lift, 1,
              birth ? .7f + .3f * sinf(t * 6) : .12f + .854f * voice, -1);
        stats.actors++;
        if (birth && g->hatching > 24)
            sparkle((V){0, 1.22f, 11}, t, 1.25f, PEARL);
    }
}

static void postRoad(const Game *g, float t) {
    int target = g->p.riding - 2;
    for (int i = target; i < GATES && i <= target + 1; i++) {
        Point gate = circuit[i], prev = circuit[i ? i - 1 : GATES - 1];
        if (!inView(gate.x, gate.z, 4) || dist(eye.x - gate.x, eye.z - gate.z) > 43)
            continue;
        float angle = atan2f(gate.x - prev.x, gate.z - prev.z);
        bool hot = i == target;
        Color cloth = hot ? 0xff9c1a : 0x279591;
        for (int j = -1; j <= 1; j += 2) {
            float x = gate.x + j * cosf(angle) * 2.7f, z = gate.z - j * sinf(angle) * 2.7f;
            float y = surface(WINDMERE, x, z);
            if (dist(x - eye.x, z - eye.z) < 2.8f)
                continue;
            taper(x, y - .19f, z, .074, .056, 3.68, 6, 0x753e33);
            if (hot) {
                for (int k = 0; k < 5; k++)
                    taper(x, y + .41f * k + .35f, z, .102, .102, .209, 5, 0xffc94d);
            }
            taper(x, y + 3.48f, z, .131, 0, .376, 5, cloth);
            float flap = .254f * sinf(t * 5.f + j + i);
            V a = {x, y + 3.43f, z}, b = {x, y + 2.51f, z};
            V c = {x - j * cosf(angle) * 1.17f + flap * sinf(angle), y + 2.856f,
                   z + j * sinf(angle) * 1.17f + flap * cosf(angle)};
            tri(a, b, c, cloth);
            V u = {x, y + 3.251f, z}, v = {x, y + 2.698f, z};
            V tip = {(x + c.x) * .5f + .026f * sinf(angle), y + 2.909f,
                     (z + c.z) * .5f + .026f * cosf(angle)};
            tri(u, v, tip, hot ? 0xfffaac : 0xaeedc9);
            if (hot)
                sparkle((V){x, y + 1.77f, z}, t, .34f, 0xffff9e);
        }
        if (hot) {
            float h = surface(WINDMERE, gate.x, gate.z);
            float last = 0;
            for (int k = -7; k <= 7; k++) {
                float u = k * .381f;
                float v = h + 3.541f + .251f * (float)(k * k) / 49 + .086f * sinf(t * 3 + u);
                V to = {gate.x + u * cosf(angle), v, gate.z - u * sinf(angle)};
                V from = {gate.x + (u - .381f) * cosf(angle), last,
                          gate.z - (u - .381f) * sinf(angle)};
                if (k > -7) {
                    limb(from, to, .022f, .022f, 4, 0xbd5833);
                    tri(from, to, (V){(to.x + from.x) / 2, v - .371f, (to.z + from.z) / 2},
                        k % 2 ? 0xffbd32 : 0xfff3a8);
                }
                last = v;
            }
            diamond(gate.x, h + 2.51f + .16f * sinf(t * 3), gate.z, 0xffdd4f);
            sparkle((V){gate.x, h + .076f, gate.z}, t, 1.8f, 0xffe694);
        }
    }
}
static void windfall(float x, float y, float z, Color color, float t) {
    taper(x, y - .01f, z, .138f, .272f, .251f, 7, color);
    taper(x, y + .239f, z, .272f, .173f, .169f, 7, color);
    taper(x, y + .391f, z, .174f, .013f, .009f, 7, color);
    limb((V){x, y + .383f, z}, (V){x + .061f, y + .578f, z}, .026f, .014f, 4, 0x754434);
    tri((V){x, y + .469f, z}, (V){x + .264f, y + .596f, z}, (V){x + .179f, y + .482f, z + .083f},
        0x468323);
    sparkle((V){x, y, z}, t, .52f, 0xffea93);
}
// At arm's length the traveler's shoulder can hide a low find. Hold
// the lid, fastener or pouch in view until the player closes the note.
static void inspectFind(int id) {
    const Site *s = sites + id;
    V at = {s->x, .39f, s->z};
    switch (id) {
    case APPLE_PIP:
        at.y = surface(WINDMERE, at.x, at.z) + .657f;
        eye = (V){at.x + 1.03f, at.y + .893f, at.z - 2.119f};
        break;
    case FROST_TUB:
        at = (V){RAIN_TUB_X, surface(BELLBOUGH, RAIN_TUB_X, RAIN_TUB_Z) + .595f, RAIN_TUB_Z};
        eye = (V){at.x - 1.455f, at.y + 1.153f, at.z - .447f};
        break;
    case STEAM_VALVE:
        at = (V){OLD_VALVE_X, .719f, OLD_VALVE_Z};
        eye = (V){5.92f, 1.474f, -2.92f};
        break;
    case LAMP_STEPS:
        at = (V){11.8f, 1.387f, -13.16f};
        eye = (V){10.886f, 1.616f, -16.782f};
        break;
    case FORGE_STRAP:
        eye = (V){-2.21f, 2.12f, -2.34f};
        at.y = 1.52f;
        break;
    case HALL_LINING:
        eye = (V){-6.21f, 1.09f, 4.93f};
        at.x = -7.884f;
        break;
    case SIEVE:
        eye = (V){9.13f, 1.66f, 5.93f};
        at.y = .271f;
        break;
    case CHIMNEY_SHELF:
        eye = (V){-4.87f, 1.37f, -13.94f};
        at.y = .532f;
        break;
    case FERRY_PURSE:
        eye = (V){10.34f, 2.04f, 7.79f};
        at.x = 12.08f;
        at.y = 1.71f;
        break;
    default:
        eye = (V){-9.72f, 1.56f, 5.76f};
        break;
    }
    yaw = atan2f(at.x - eye.x, at.z - eye.z);
    pitch = atan2f(eye.y - at.y, dist(eye.x - at.x, eye.z - at.z)) + .153f;
}
void scene(Game *g) {
    // Dedicated views return early. Never carry a greeting (or its
    // marker exclusion radius) across frames or from another camera.
    heartToHeart = g->page == TALK && hasFolkPage(kindFolk(g->dialog));
    eyesOnly = g->page == WATCH_PAGE || (g->page == TALK && g->dialog >= KIND_SIT && g->dialog <= WIND_END);
    Save p = g->p;
    int a = p.area;
    beholder = g->page > CREATE && g->page != FIELD_GUIDE ? (V){p.x, 0, p.z} : (V){1e6f, 0, 1e6f};
    float t = renderTick(g) * DT, gy = renderedFloor(a, p.x, p.z);
    day = !outside(a) && !openAir(a)
              ? 1
              : clamp(.62 + .68 * sinf(p.clock * 2 * PI / 51840 + .54), 0, 1);
    if (a==FIELD && g->page>CREATE) day=weatherAt(&p).sun;
    if (a == BRIAR || a == THORNWILD || a == GULLY || a == TOLL_CUT || a == HARES_TURN || a == TOOTH_GAP || hollowOf(a) >= 0) // Brock's lamps keep it a clear dusk. Every warning has to be easy to see.
        day = fmaxf(day, .5f);
    if (a == SNOW_FAIR) // Always just about lantern time
        day = feastOn(g) && g->fair.page >= 4 ? .3f : clamp(day, .46f, .62f);
    if (inPalace(a))
        day = a == PLUMB_CELLAR ? .79f : .92f;
    if (inAudience(a))
        day = a == HIGH_WALK ? .72f : .89f;
    if (inFurnace(a))
        day = a == SUNK_STORE ? .77f : .92f;
    if (inAbbey(a))
        day = a == KILN_YARD ? .71f - ashDraw(&g->p) * .22f : .88f;
    if (greyWalk(a))
        day = a == GREY_MILE ? .78f - ashDraw(&g->p) * .26f : .81f;
    if (a == ASHBANK || a == CINDER_CUT)
        day = .72f - ashDraw(&g->p) * .33f;
    if (a == TRESTLE || a == PEAR_YARD)
        day = fmaxf(day, .55f);
    if (a == SUNDRIFT || a == FARSTEP)
        day = fmaxf(day, .48f);
    if (a == TALLRAIN)
        day = fmaxf(day, .55f);
    if (a == SHIP_DECK)
        day = fmaxf(day,.62f);
    if (a == OSIER_TOWN)
        day = fmaxf(day, .42f);
    if (a == GLASS_COAST) // The sea holds on to the light. The sun gets into the observatory at any hour.
        day = fmaxf(day, .74f);
    if (a == KINGS_REST) // Always nearly night, whatever it's doing anywhere else
        day = p.table & DAWN_CAME ? fmaxf(day, .72f) : p.city & LID_OPEN ? .46f : .34f;
    bellwingGrown(cinderGrown(&p));
    yaw = p.yaw - .936f * g->view.orbit;
    pitch = g->view.pitch;
    eye = (V){g->view.x, g->view.y, g->view.z};
#if defined(DF_IOS_PORT)
    if (a==BELLWATER && fabsf(p.x)<8 && fabsf(p.z-12)<2.7f) {
        // The incoming eye already interpolates the two simulation
        // floors. Subtract that exact blend even at the old vertical
        // step so a half-tick sample cannot bob above the deck.
        const Game *from=dfPriorPlay(g), *to=appleDisplay.paging.source;
        float raw=surface(a,p.x,p.z);
        if (from && to) {
            raw=surface(a,to->p.x,to->p.z);
            raw+=(surface(a,from->p.x,from->p.z)-raw)*appleDisplay.poseBack;
        }
        eye.y+=gy-raw;
    }
#endif
    if (visiting(g)) {
        if (g->page == KEEPSAKES)
            keepsakePortrait(g);
        else if (g->page == FIELD_GUIDE)
            guidePortrait(g);
        else
            portraitPet(g);
        return;
    }
    if (g->page == TITLE) {
        coverCamera(g);
    }
    if (buttonCamera(g))
        return;
    if (cressTalk(g) || greenCamera(g) || cupCamera(g) || pocketsCamera(g) || workCamera(g) || drillCamera(g) || westCamera(g) || caseScene(g))
        return;
#if defined(__APPLE__)
    float facing = dfActorFacing(g);
#else
    float facing = g->face;
#endif
    if (g->page == PLAYBILL) {
        modelAct(g);
        return;
    }
    if (amongBells(g)) {
        bellFloor(g);
        return;
    }
    if (g->page == PALACE_PAGE && palaceCamera(g))
        return;
    if ((inAudience(a) || a == FIRST_FURNACE) && audienceCamera(g))
        return;
    if (inFurnace(a) && furnaceCamera(g))
        return;
    if (inAbbey(a) && abbeyCamera(g))
        return;
    if (greyWalk(a) && greyCamera(g))
        return;
    if ((a == ASHBANK || a == CINDER_CUT) && ashCamera(g))
        return;
    if (a == PEAR_YARD && supperCamera(g))
        return;
    if ((a == FARSTEP || a == SHIP_DECK) && farstepCamera(g))
        return;
    if ((a == TRESTLE || a == SHIP_DECK) && trestleCamera(g))
        return;
    if ((a == SUNDRIFT || a == UNDERGLASS) && sandCamera(g))
        return;
    if (a == TALLRAIN && rainCamera(g))
        return;
    if (atHelm(g)) {
        helmScene(g);
        return;
    }
    if (shipCamera(g))
        return;
    if (g->page == THURSDAY) {
        ticketStage(g);
        return;
    }
    if (g->page == MOVES) {
        demonstration(g);
        return;
    }
    if (g->page == FINERY_BOX) {
        fittingScene(g);
        return;
    }
    if (g->page == PORTRAIT_PAGE) {
        portraitFriend(g);
        return;
    }
    if (fittingRoom(g)) {
#if defined(__APPLE__)
        float spin, zoom;
        dfMirrorPose(g,&spin,&zoom);
#else
        float spin = g->spin;
#endif
        if (packView(g)) {
            eye = (V){0, 1.649f, -3.544f};
            yaw = 0;
            pitch = .137f;
            day = 1;
            traveler(g, (V){0}, PI - .42f + spin);
            stats.actors = 1;
            return;
        }
#if defined(__APPLE__)
        V near = outfitView(g) ? (V){0,1.472f,-1.904f} : (V){0,1.641f,-1.73f};
        V far = outfitView(g) ? (V){0,1.402f,-2.923f} : (V){0,1.411f,-2.785f};
        eye = (V){0, far.y+(near.y-far.y)*zoom, far.z+(near.z-far.z)*zoom};
#else
        eye = g->closeUp ? (V){0, 1.641f, -1.73f} : (V){0, 1.411f, -2.785f};
        if (outfitView(g))
            eye = g->closeUp ? (V){0, 1.472f, -1.904f} : (V){0, 1.402f, -2.923f};
#endif
        yaw = 0;
        pitch = .145f;
        day = 1;
        traveler(g, (V){0}, PI - .445f + spin);
        stats.actors = 1;
        return;
    }
    if (a == KITE_SEA) {
        skyScene(g);
        return;
    }
    if (g->page == ROOT_RUN) {
        leafScene(g);
        return;
    }
    bool portrait = g->page == AUDIENCE_PAGE || portraitCamera(g);
    if (inSkyworks(a) && (g->page == TALK || g->page == CLOCK_FACE))
        portrait = instrumentView(g);
    if (petTalk(g))
        portrait = petCamera(g);
    if (a == NIGHT_ROOM && g->page == TALK)
        portrait = nightCamera(g->dialog);
    if (a == OWLHOLD && g->page == TALK && actorIndex(g->dialog) < 0)
        portrait = holdCamera(g->dialog);
    if (a == MARCH && g->page == TALK && actorIndex(g->dialog) < 0)
        portrait = marchCamera(g->dialog);
    if (inCitadel(a) && g->page == TALK)
        portrait = glassView(g);
    if (g->page == TALK && (isSalvage(g->dialog) || g->dialog == STEAM_VALVE ||
                            g->dialog == FROST_TUB || g->dialog == APPLE_PIP || g->dialog == LAMP_STEPS)) {
        inspectFind(g->dialog);
        portrait = true;
    }
    bool sketch = g->page == PLAY &&
                  ((g->wild.progress && g->wild.subject >= 0) || g->wild.glass || g->wild.road || neighborInView(g) || g->stag.glass);
    if (g->page == PAPER_FLEET) {
        portrait = true;
        boatCamera(g);
    }
#if defined(DF_IOS_PORT)
    if (g->page==TALK && g->dialog>=HOLLOW_FIND && g->dialog<HOLLOW_FIND+HOLLOWS &&
        hollowOf(a)==g->dialog-HOLLOW_FIND) {
        // The normal close reach is underneath the reply card. Frame
        // each find in the open part of the scene while reading.
        portrait=true;
        if (!g->opt.steady) {
            static const V from[HOLLOWS]={
                [OLD_HARROW]={1.02f,1.74f,-1.63f},[THE_SPOUT]={-2.42f,3.18f,-3.46f},
                [THE_DRAUGHT]={.78f,1.96f,-2.25f},[TANGLE_HARP]={-1.18f,2.23f,-2.08f}
            };
            static const float slope[HOLLOWS]={.927f,.836f,.852f,.783f};
            int k=g->dialog-HOLLOW_FIND;
            V at=dfHollowFindAt(k);
            eye=addV(at,from[k]);
            yaw=atan2f(at.x-eye.x,at.z-eye.z);
            pitch=slope[k];
        }
    }
    if (a==DRIPPING_POOL && g->page==TALK && g->dialog==HOLLOW_REST+THE_SPOUT &&
        !g->enemy[HOLLOW_FOES+THE_SPOUT].fading) {
        // The pail tips to the east. Leave space for the stream
        // above the text, and keep the head in the same shot.
        portrait=true;
        if (!g->opt.steady) {
            const Encounter *pump=encounters+HOLLOW_FOES+THE_SPOUT;
            eye=(V){pump->x+3.48f,2.23f,pump->z-5.63f};
            yaw=atan2f(pump->x+.19f-eye.x,pump->z-.82f-eye.z);
            pitch=.338f;
        }
    }
    if (a==FIELD && g->page==TALK && g->dialog==CHEST) {
        // Frame the lock and the paper above the reply. Leave the play
        // camera alone. In steady mode only clear the traveler.
        const Site *s=sites+CHEST;
        portrait=true;
        if (!g->opt.steady) {
            eye=(V){s->x+1.14f,surface(a,s->x,s->z)+2.26f,s->z-2.59f};
            yaw=atan2f(s->x-eye.x,s->z-eye.z);
            pitch=.798f;
        }
    }
    if (a==CRYPT && g->page==TALK && g->dialog==CLASP_STAND && (p.crypt & BEAT_UNDERTOW)) {
        // Give the captain the same quiet study on the return visit.
        // The note sits below the coral comb, clear of the traveler's hair.
        portrait=true;
        eye=(V){-1.85f,1.84f,16.98f};
        yaw=.484f;
        pitch=.284f;
    }
#endif
    bool readingFrames = g->page == TALK && g->dialog == IVI_FRAMES && a == FIELD;
    if (readingFrames) {
        // Read the actual eight pictures above the text, even on horseback.
        const Site *s = sites + IVI_FRAMES;
        portrait = true;
        eye = (V){s->x, ground(s->x, s->z + 1.1f) + 1.26f, s->z - 1.62f};
        yaw = 0;
        pitch = .174f;
    }
    if (g->page == TALK && g->dialog == LARK_SLATE && a == SCHOOLROOM) {
        portrait = true;
        eye = (V){-2.08f, 1.99f, 2.8f};
        yaw = -PI * .5f;
        pitch = .191f;
    }
    if (g->page == TALK && g->dialog == CLASS_PANTRY && a == SCHOOLROOM) {
        portrait = true;
        eye = (V){3.25f, 1.36f, 2.8f};
        yaw = PI * .5f;
        pitch = .312f;
    }
    if (g->page == TALK && g->dialog == ROSE_GLASS && a == SCHOOLROOM) {
        portrait = true;
        eye = (V){-1.57f, 4.76f, 5.11f};
        yaw = 0;
        pitch = .279f;
    }
    if (g->page == WAYSIDE && g->inspected >= LAUREL_POST) {
        watchCamera(g->inspected);
        portrait = true;
    }
    if (g->page == WAYSIDE && g->inspected == RELAY) {
        portrait = true;
        hawkCamera();
    }
    if (g->page == WAYSIDE && g->inspected == BARGE && g->school.keel) {
        const Waymark *barge = waymarks + BARGE;
        portrait = true;
        eye = (V){barge->x, ground(barge->x, barge->z) + .791f, barge->z - 2.411f};
        yaw = 0;
        pitch = .327f;
    }
    if (g->page == OAR_BOUT) {
        portrait = true;
        eye = (V){1.5f, 2.75f, 6.1f};
        yaw = -.13f;
        pitch = -.02f;
    }
    if (g->page == ROSE_WINDOW) {
        portrait = true;
        yaw = pitch = 0;
        eye = (V){0, 3.01f, .67f};
    }
    if (g->page == LOCK_PILOT) {
        portrait = true;
        pilotView();
    }
    if (g->page == SURVEY_GLASS) {
        portrait = true;
        surveyCamera(g);
    }
    if (sketch) {
        sketchView(g);
        portrait = true;
    }
    if (g->page == REVEAL) {
        portrait = true;
        riverCamera(g);
    }
    if (g->page == CARILLON) {
        portrait = true;
        eye = (V){-3, 1.34f, -3.29f};
        yaw = 0;
        pitch = -.17f;
    }
    if (g->page == TALK && (g->dialog == TALLY || g->dialog == MEMORY)) {
        portrait = true;
        recordCamera(g->dialog);
    }
    if (g->page == TALK && g->dialog == NEST && following(&g->p, BELLWING)) {
        portrait = true;
        eye = (V){1.18f, 1.806f, 6.38f};
        yaw = -.247f;
        pitch = .125f;
    }
    if (g->page == CHOICE) {
        portrait = true;
        float progress = 1 - g->hatching / 90.f;
        eye = (V){.581f, 1.861f, 7.041f - progress * .298f};
        yaw = -.139f;
        pitch = .056f + progress * .068f;
    }
    if (g->page == POTTERY) {
        portrait = true;
        potCamera(g);
    }
    if (g->page == READING) {
        portrait = true;
        readerCamera(g);
    }
    if (g->page == ARRANGE) {
        portrait = true;
        roomCamera(g);
    }
    if (g->page == WEAVING) {
        portrait = true;
        if (g->row == 0) {
            // Keep both the quilt and the center of the rug above the controls.
            eye = (V){-.79f, 3.91f, -4.61f};
            yaw = -.097f;
            pitch = .839f;
        } else if (g->row == 1) {
            eye = (V){0, 1.69, 1.01};
            yaw = 0;
            pitch = .167;
        } else {
            eye = (V){2.57, 1.736, 2.55};
            yaw = 0;
            pitch = .541;
        }
    }
    if (g->page == BAND_PAGE) {
        portrait = true;
        bandCamera(g);
    }
    if (g->page == FISH_BOOK) {
        portrait = true;
        fishPage(g);
    }
    if (g->page == ANGLING) {
        portrait = true;
        fishingScene(g);
    }
    if (g->page == WIND_TALE || g->page == SKY_LIFT) {
        portrait = true;
        wingCamera(g);
    }
#if defined(__APPLE__)
    if (!portrait) {
        nearShoulder(g);
        dfRafterEye(g,&eye);
    }
#ifdef DF_REPLAY_AUDIT
    // Fixed tracking shots on the bell road. Never turn the game camera
    // or change where the recorded traveler looks, walks or swings.
    if (appleDisplay.walkView && g->page==PLAY && !portrait) {
        int view=appleDisplay.walkView;
        bool close=view>=5;
        float radius=close ? 2.02f : 2.66f, height=close ? 1.325f : 1.01f;
        yaw=close ? (view==5 ? -.71f : -PI*.5f) : (1-view)*PI*.5f;
        pitch=close ? .004f : .048f;
        eye=(V){p.x-sinf(yaw)*radius,surface(a,p.x,p.z)+height+g->y,
                p.z-cosf(yaw)*radius};
    }
    // Follow the same post-road commands with an independent review eye.
    if (dfReinsView>DFReinsPlay && g->page==PLAY && p.riding && !portrait) {
        bool close=dfReinsView==DFReinsClose;
        float radius=close ? 2.43f : 3.98f;
        yaw=g->face+(dfReinsView==DFReinsSide ? PI*.5f : dfReinsView==DFReinsBack ? .25f :
                     dfReinsView==DFReinsFront ? PI-.29f : -PI+.823f);
        pitch=close ? .032f : .049f;
        eye=(V){p.x-radius*sinf(yaw),surface(a,p.x,p.z)+(close ? 1.945f : 1.588f)+g->y,
                p.z-radius*cosf(yaw)};
    }
    if (appleDisplay.houndView>DFHoundPlay && g->page==PLAY && !portrait &&
        (a==FIELD || a==TRAINING)) {
        int lens=appleDisplay.houndView;
        const Enemy *e=g->enemy+(a==FIELD ? ROAD_HOUND : BOLT);
        // Translate without turning the lens with every change in heading.
        // Both approaches face down the road, toward decreasing Z.
        if (e->hp>0 || e->fading) {
            float radius=3.74f;
            yaw=lens==DFHoundFront ? .236f : lens==DFHoundRear ? PI-.33f :
                lens==DFHoundSide ? PI*.5f : -PI*.5f;
            pitch=.088f;
            eye=(V){e->x-radius*sinf(yaw),surface(a,e->x,e->z)+1.31f,e->z-radius*cosf(yaw)};
        }
    }
    // Follow the recorded position, independent of changes to a
    // model's gait or the route it takes home after being settled.
    if (appleDisplay.hollowView && hollowOf(a)>=0 && (g->page==PLAY || g->page==TALK)) {
        int lens=appleDisplay.hollowView,id=HOLLOW_FOES+hollowOf(a);
        const Enemy *e=g->enemy+id;
        const Encounter *home=encounters+id;
        float t=e->hp>0 ? 0 : 1-e->fading/(float)STILL_TICKS;
        float u=t*t*(3-2*t),radius=4.36f;
        float x=e->x+(home->x-e->x)*u,z=e->z+(home->z-e->z)*u;
        yaw=lens==DFSignalFront ? .48f : lens==DFSignalRear ? PI-.32f :
            lens==DFSignalSide ? PI*.5f : -PI*.5f;
        pitch=.134f;
        eye=(V){x-radius*sinf(yaw),surface(a,x,z)+1.79f,z-radius*cosf(yaw)};
        portrait=true;
    }
    // Review the patrol and Unlit Rooms without steering the simulation or
    // spinning the lens with a turning creature.
    if (appleDisplay.signalView>DFSignalPlay && g->page==PLAY && !portrait &&
        a==encounters[appleDisplay.signalFoe].area) {
        int lens=appleDisplay.signalView, id=appleDisplay.signalFoe;
        const Enemy *e=g->enemy+id;
        // Hold the review lens on the side door before and after the
        // second split. These guests can disappear within three seconds.
        bool guest=id>=CURIOUS_FOES && id<DEEP_END;
        if (guest || e->hp>0 || e->fading) {
            float x=guest ? encounters[id].x : e->x, z=guest ? encounters[id].z : e->z;
            bool imp=id==CACHE_STONE;
            int kind=encounters[id].kind;
            float radius=imp ? 3.04f : kind==DIMLING ? 1.94f :
                         kind==SNUFFER ? 2.68f : kind==BIG_DIM ? 4.52f : 3.26f;
            float height=imp ? 1.21f : kind==DIMLING ? .834f :
                         kind==SNUFFER ? 1.25f : kind==BIG_DIM ? 1.88f : 1.53f;
            float heading=imp ? -.52f : id==WOOD_MOTH ? .42f : 0;
            yaw=heading+(lens==DFSignalFront ? .46f : lens==DFSignalRear ? PI-.18f :
                         lens==DFSignalSide ? PI*.5f : -PI*.5f);
            pitch=.088f;
            eye=(V){x-radius*sinf(yaw),surface(a,x,z)+height,z-radius*cosf(yaw)};
        }
    }
    if (appleDisplay.guestView && g->page==PLAY && a==FIELD && !portrait) {
        int lens=appleDisplay.guestView;
        const Site *s=sites+HOLLIS;
        bool field=lens==DFGuestField, rear=lens==DFGuestBack;
        float radius=field ? 5.36f : rear ? 2.48f : 2.16f;
        float height=field ? 2.13f : rear ? 1.86f : 1.14f;
        yaw=PI*.5f+(rear ? 2.6f : lens==DFGuestRight ? -.85f :
                      lens==DFGuestLeft ? .85f : field ? -.72f : 0);
        pitch=field || rear ? atan2f(height-1.005f,radius) : .034f;
        eye=(V){s->x-radius*sinf(yaw),surface(a,s->x,s->z)+height,s->z-radius*cosf(yaw)};
    }
#endif
#endif
    setSightline();
    if (a == BELLBOUGH || a == UNDERDEEP || (a == FIELD && eye.z < -500))
        partnerWindows(g);
    if (a==FIELD) {
        if (p.x > 221 && p.x < 450 && p.z > -191 && p.z < 25)
            shepherdHollow(g);
        copperLine(g);
        if (eye.z < -365)
            saltAir(g);
        if (eye.z < -536)
            firedClay(g);
        if (eye.z < -431)
            ternFlight(g);
        countryLife(g);
        paperBoats(g);
    }
    if (outside(a) && g->page != TITLE)
        bustleScene(g);
    SceneMark mark = markScene();
    bool mounted = p.riding && g->page != TITLE;
    // A shelter or cliff behind the lens can fill most of the view with
    // hair even out by the lake. Use the same clearance as the open valley.
    bool backcountry = outside(a) && (a != FIELD || dist(p.x, p.z - 24) > 58);
    // The lamp can also press the lens into the cloak as we round
    // the Kettle. Give the view the same clearance as at Bellwater.
    const Site *lamp = sites + KETTLE_LIGHT;
    bool byLamp = a == FIELD && lightOpen(&p) && dist(eye.x - lamp->x, eye.z - lamp->z) < 3;
    float room = mounted ? 1.88f : backcountry || byLamp ? 1.97f : 1.15f;
#if defined(DF_IOS_PORT)
    // The raised, offset shoulder can still see the full head well
    // inside the original countryside cutoff. Only thin the traveler
    // as the lens actually closes in, including the coat and umbrella.
    bool onFoot=g->page==PLAY && !mounted && !g->cart.active && !g->line.active &&
                !g->opt.firstPerson && !sketch;
    if (onFoot) {
        room=1.04f;
        if ((a==CRYPT || openAir(a)) && !g->opt.steady)
            room-=.54f*clamp(eye.y-gy-g->y-1.72f,0,.76f)*(1-g->view.aim);
    }
#endif
    if (g->page == TITLE)
        coverCompany(g);
    if (chairSat(g) >= 0 || (g->page == TALK && (g->dialog == SNUG_CHAIR || g->dialog == SNUG_GUEST))) // Whatever that town's own camera thinks
        portrait = portraitCamera(g);
    heartToHeart = (portrait && heartToHeart) || g->page == WATCH_PAGE;
    bool showPlayer = (g->page != BRAID_PAGE || g->braid.mode == RACK_PACK) && g->page != CASE_PAGE && !portrait && !rowing(g) && g->page != FAIR_GAME && g->page != MAKING_PAGE && g->page != POT_FLIGHT && g->page != ROUND_PAGE && g->page != COUNT_PAGE && g->page != LABEL_PAGE && !potScene(g) && (g->page != TITLE || coverTraveler(g)) && (g->cart.active || g->line.active || g->page == SKATING ||
                                    dist(eye.x - p.x, eye.z - p.z) > room);
    if (showPlayer && g->cart.active)
        brakeCart(g, -1);
    else if (showPlayer) {
        if (mounted) {
            contact(a, p.x, p.z, .82f, .98f, 156 - g->y * 71);
            HartSpring spring=hartSpring(g);
#if defined(DF_IOS_PORT)
            DFReins reins;
            V studs[2];
            spring.studs=studs;
            dfReinsSample(g,&reins,&spring);
            if (spring.ride) facing=reins.face;
#endif
            Joint saddle =
                sunhart((V){p.x, gy + g->y, p.z}, facing, t, g->walk, fminf(1, g->stride), 1,
                        rowansPost(&p, finerOn(&p, BLANKET_PLACE), finerOn(&p, ANTLER_PLACE)), 0,
                        footing(a, p.x, p.z, facing, 1), spring);
#ifdef DF_IOS_PORT
            dfMountedTraveler(g,&saddle,&spring);
#else
            postRider(g, &saddle);
#endif
            for (int i = 0; i < 4; i++)
                if (spring.tracks->held & (1u << i)) {
                    Point at = spring.tracks->spot[i];
                    contact(a, at.x, at.z, .136f, .157f, 138);
                }
        }
        if (!g->line.active)
            contact(a, p.x, p.z, .57f, .426f, 142 - g->y * 68);
#if defined(DF_IOS_PORT)
        DFSight body=dfSightGroup();
        if (onFoot) {
            float u=clamp((dist(eye.x-p.x,eye.z-p.z)-room)/.55f,0,1);
            body.level=(int)(16*u*u*(3-2*u)+.5f);
        }
#endif
        if (!mounted)
            traveler(g, (V){p.x, gy + g->y, p.z}, facing);
#if defined(DF_IOS_PORT)
        if (!mounted && body.level>=8)
            dfWorldBody((V){p.x,gy+g->y,p.z},2.03f,.404f);
#endif
        if (!mounted && g->page == PLAY && (p.school & SCHOOL_LESSONS))
            handLights(g);
        if (!mounted)
            ownUmbrella(g, (V){p.x, gy + g->y, p.z}, facing);
#if defined(DF_IOS_PORT)
        dfSightEnd(body);
#endif
        petsAlong(g, facing, mounted);
        setAlong(g, (V){p.x, gy + g->y, p.z}, facing);
    }
#if defined(DF_IOS_PORT)
    // A wall or a first-person lens can hide the traveler while Sasha
    // keeps walking ahead. There is no shoulder transform in that case.
    else if (g->page==PLAY && !portrait && !rowing(g) && (p.pets & WALKIES))
        petsAlong(g,facing,true);
#endif
    if (!portrait && g->attack && g->fight.action.form == KESTREL)
        divePlume(a, (V){p.x, gy + g->y, p.z}, facing, renderStrike(g,KESTREL),
                  g->fight.action.dive.crest);
    stats.actors += showPlayer ? 1 + mounted : 0;
    if (p.school || a == OSIER_TOWN || a == UNDERDEEP || a == EMBERFALL || a == BELLBOUGH)
        schoolProps(g);
    if (a == UNDERFAIR || (a == FIELD && (p.amber & IN_YARD)))
        lampBeetle(g);
    // Tansy's little blue cup. A soft light underfoot, only outdoors after dark.
    if (showPlayer && fedOn(&p, MOON_SOUP) && outside(a) && (localMinute(&p) >= 1170 || localMinute(&p) < 330) && g->page != TITLE)
        glowPool(a, p.x, p.z, 3.2f + .08f * sinf(t * 1.7f), 130, 0xd8f0c8); // Very slightly shiny
    if (showPlayer && cupLight(&p) && g->page != TITLE)
        glowPool(a, p.x, p.z, 1.9f + .05f * sinf(t * 3), 120, 0x8fd8ff);
    finishPart(mark, &costs.walker, &costs.walkerTris);
    mark = markScene();
    int candidates;
    // A site can be in the wide approach cone while the entire resident
    // is off screen. Keep their simulation, shadow, sign and umbrella.
    // Restrict this tighter test to the ordinary unshifted walking view.
    bool street = a == FIELD && g->page == PLAY && !portrait;
    Frustum streetView;
    if (street)
        streetView = townLens(); // Somebody round the back of a house needn't be posed
    const uint16_t *visible = sceneSites(a, p.x, p.z, &candidates);
    for (int j = 0; j < candidates; j++) {
        int i = visible[j];
        if ((i >= GILT_KID && i <= HIGH_CALL) || (i >= JUNIPER && i < HOMELY) || (i >= WAYBELL && i <= WAYBELL_LAST) || i == STELLUM || i == CLAUDE || i == SASHA || i == ANDARNA || i == SNUG_FIRE || i == SNUG_CHAIR || i == SNUG_GUEST || (rowing(g) && dist(sites[i].x - p.x, sites[i].z - p.z) < 3.5f) || (rowing(g) && i == ROW_BOAT) || petTalk(g) || sittingTogether(g) || circusOn(g) || homecomingOn(g) || feastOn(g) || g->page == FAIR_GAME || g->page == MAKING_PAGE)
            continue; // You can see them perfectly well
        if ((i >= VISITOR_CHAIR && i < LOFT_OUT) || (i >= LOFT_OUT && g->page == TALK) || (i >= DAY_OUT && i <= SUPPER_GUEST))
            continue;
        if (g->page == TALK && i == g->dialog && (a == ROUND_ROOM || i == RIME_QUAY || readingFrames)) // Not in front of his face
            continue;
        if (i >= NOUGHT && i <= RUNAWAY + 2) // They do their own glowing
            continue;
        if (i >= WIND_BOARD && i <= WIND_END && (g->page == LABEL_PAGE || g->page == WING_PAGE || g->page == ROUND_PAGE || g->page == COUNT_PAGE || g->page == TALK)) // Or in front of a drawer
            continue;
        if ((i >= FOLD_SHEEP && i < FOLD_SHEEP + CLOUD_SHEEP) || (i >= TEA_BALL && i < TEA_BALL + TEA_BALLS) || (g->page == TALK && (a == HALFWAY || a == DRIP_END || a == HIGH_TIDE || a == DAWDLE || a == LONG_HALLWAY || a == TOPSY || a == TOPSIDE || a == UM || a == BACK_CUPBOARD || a == DARK_BIT || a == HOP_HILL) && i == g->dialog) || (i >= SMALL_CLOUD && i < SMALL_CLOUD + SMALL_CLOUDS && cloudInLine(g, i - SMALL_CLOUD)))
            continue;
        if (g->page == TALK && g->dialog == SHOW_JUDGE && i >= SHOW_JUDGE && i <= SHOW_BENCH + 2)
            continue;
        Site b = liveSite(g, i);
        if (a != b.area || dist(b.x - p.x, b.z - p.z) > (float)SITE_RADIUS || !inView(b.x, b.z, 2.2f))
            continue;
        float x = b.x, z = b.z, y = surface(a, x, z);
        if (i >= SALT_TENDER && i <= BUILDERS) {
            if (i == SALT_TENDER)
                tender(g, (V){x,y,z});
            continue;
        }
        if (i >= TIN_SALT && i <= TIN_ECHO) {
            if (thursdaySite(&p, i))
                midwayCord(g, i, (V){x, y, z});
            continue;
        }
        if (isSalvage(i)) {
            showFind(g, i, (V){x, y, z});
            continue;
        }
        if (i >= CART_HIGH && i <= CART_LOW) {
            brakeCart(g, i);
            continue;
        }
        if (g->page == CARILLON || g->page == WEAVING || g->page == DRESSING ||
            g->page == ARRANGE || g->page == READING || i == LOOM || i == STORY_CHAIR || i == BOOK_STAND_SITE ||
            i == CLOSET || (g->page == ANGLING && (i == FISH || i == WISH_POOL || i == POND_LINE)))
            continue;
        if (g->page == SKATING)
            continue;
        // Devices and doors already have models. Keep the paper, seals and
        // floor markings visible without a floating diamond in a close view.
        if (i >= FIRST_MILE)
            continue; // Somebody's work, or somewhere to sit. It can be seen for what it is.
        if (i >= GOOSE_TABLE && i <= ROADHOUSE_BOX)
            continue; // Blue cloth or a letter box matched to the night lamp.
        if (i >= TURN_WAYSIDE && i <= TURN_BARROW)
            continue; // The hare posts, cut stones and desk carry their own signs.
        if (i == KETTLE_LIGHT || i == BELLWATER_LIGHT)
            continue; // A tall lamp with the chosen silhouette occupies this space.
        if (i >= THREE_BOWLS && i <= SLATE_RACK) {
            // The wool and the wax seal are smaller than their own markers.
            if (dist(p.x - x, p.z - z) > 3.4f) {
                float height = i == SLATE_ARCH || i == SLATE_EXIT ? 3.62f :
                               i == THREE_BOWLS || i == SLATE_LAMP ? 2.91f : 2.17f;
                diamond(x, y + height + .064f * sinf(t * 3), z, b.color);
            }
            continue;
        }
        if (i == COURT_LIFT && !(p.keeper & LIFT_OPEN))
            continue;
        if ((i >= COPY_BELL && i <= RAIN_GAUGE && i != JOSS) ||
            (i >= BASS_ROOT && i <= BREAD_ROOT) ||
            (i >= HOLD_DOOR && i <= BIG_WOLF && i != BROCK && i != DOT) ||
            (i >= ROW_ROPES && i <= RED_STEPS) || (i >= DOTS_LOG && i <= LAST_ARMOR) || i == MARCH_DOOR || i == MARCH_OUT ||
            (i >= AMBER_WAGON && i <= TOLL_RULE && i != IRIS_WAIN) ||
            (i >= HALL_DOOR && i <= TINY_BOOTS) || (i >= SKY_STAIRS && i <= COURT_LIFT)) {
            if (!portrait && g->page == PLAY && showNeedle(g) && goal(g)->site == i &&
                dist(x - p.x, z - p.z) > 3.31f && dist(eye.x - x, eye.z - z) > 2.4f)
                diamond(x, y + (i <= MESS_EAST ? 2.94f : 1.76f) + .061f * sinf(t * 3), z, b.color);
            continue;
        }
        if (i >= SALT_ROOST && i <= LOFT_BEACON) {
            saltLantern(g, i, (V){x, y, z});
            if (g->page == PLAY && showNeedle(g) && goal(g)->site == i &&
                dist(x - p.x, z - p.z) > 3.4f)
                diamond(x, y + 3.23f, z, 0xffd543);
            continue;
        }
        if (i == PARADE_DRUM || i == BLUE_JUG)
            continue;
        if ((i >= WICK && i <= FOLDING_BENCH) || i == WATCH_EXIT || i == WATCH_DOOR || i == HOURGLASS || i == TIDE_STAIR ||
            i == TIDE_DOOR || (i >= SKATES && i <= WIND_SHELTER)) {
            if (g->page == PLAY && !g->parade.active && showNeedle(g) && goal(g)->site == i &&
                dist(x - p.x, z - p.z) > 2.7f)
                diamond(x, y + (i == HOURGLASS ? 2.15f : 1.57f), z, b.color);
            continue;
        }
        if (i >= WEST_DOCK && i <= DIADEM) {
            if (g->page == PLAY && showNeedle(g) && goal(g)->site == i &&
                dist(x - p.x, z - p.z) > 2.71f && dist(eye.x - x, eye.z - z) > 3.37f)
                diamond(x, y + (dock(i) ? 1.17f : i == COUNTER ? 1.86f : 3.75f), z, 0xffda62);
            continue;
        }
        if (i == EAST_CISTERN || i == WEST_CISTERN) {
            cistern(g, i);
            if (showNeedle(g) && goal(g)->site == i)
                diamond(x, y + 2.42f, z, 0xffc548);
            continue;
        }
        if (i == CHIMES) {
            if (showNeedle(g) && goal(g)->site == i)
                diamond(x, 1.19f, z - .19f, 0xffce38);
            continue;
        }
        if (i == HERON_RISE) {
            if (showNeedle(g))
                diamond(x, y + 3.92f, z, b.color);
            continue;
        }
        if (i == ROWAN) {
            if (!mounted && dist(x - eye.x, z - eye.z) > 1.6f) {
                contact(a, x, z, .83f, .87f, 165);
                sunhart((V){x, y, z}, 1.982f, t, 0, 0, 1,
                        rowansPost(&p, finerOn(&p, BLANKET_PLACE), finerOn(&p, ANTLER_PLACE)), .81f * fmaxf(0, sinf(t * 1.23f)),
                        footing(a, x, z, 1.982f, 1), (HartSpring){0});
                stats.actors++;
                if (showNeedle(g) && goal(g)->site == ROWAN)
                    diamond(x, y + 3.04f, z, 0xffc346);
            }
        } else if (i >= APPLE_RED && i <= APPLE_GREEN) {
            if (!(p.apples & (1 << (i - APPLE_RED)))) {
                windfall(x, y, z, b.color, t);
                if (showNeedle(g) && goal(g)->site == -10 && nextApple(&p) == i)
                    diamond(x, y + 1.17f + .104f * sinf(t * 3), z, 0xffde61);
            }
        } else if (actorIndex(i) >= 0) {
            if (celebrating(g) || onTheStand(g, i)) // They're all on the green
                continue;
            float d = dist(x - eye.x, z - eye.z);
            if (d > 33 || d < .43f || (d < 7 && (showPlayer || (sketch && g->wild.progress &&
                                                            g->wild.subject >= 0)) && inTheWay(g, i, y)))
                continue;
            if (!portrait && d > 5 && behindHouse(a, (V){x, y, z}, 1, 2.5f))
                continue;
            float facing =
                portrait && g->dialog == i ? yaw + PI + .18f : g->folk[actorIndex(i)].facing;
            if (g->page == TALK && g->stories.mode == SALT_TEA && (i == BESS || i == KIT))
                facing = (i == BESS ? 1 : -1) * (g->dialog == i ? .67f : 1.09f);
            contact(a, x, z, .54f, .43f, 167);
            y += bandHop(g, i, x, z, &facing);
            V feet = {x, y, z};
            bool draw = true;
            if (street) {
                Bounds person = workingBounds(i, feet, d);
                draw = inFrustum(&streetView, &person);
            }
#if defined(__APPLE__)
            DFSight sight=dfSightBegin(g,(V){x,y+2.08f*actorHeight(i),z},.45f);
#endif
            passingVillager(g, i, feet, facing, d, draw);
            if (d < 24 && showery(g))
                neighborUmbrella(g, i, (V){x, y, z}, facing, actorHeight(i));
#if defined(__APPLE__)
            dfSightEnd(sight);
#if defined(DF_IOS_PORT)
            if (draw && sight.level>=8)
                dfWorldSite(i,feet,2.08f*actorHeight(i),.456f*actorHeight(i));
#endif
#endif
            stats.actors++;
            if (!portrait && showNeedle(g) && goal(g)->site == i)
                diamond(x, y + 2.4 + .14 * sinf(t * 3), z, 0xffce38);
        } else if (i == CHEST) {
#if defined(DF_IOS_PORT)
            dfRiverChest(g,(V){x,y,z});
            if (!(p.flags & FOUND))
                dfWorldSite(i,(V){x,y,z},.77f,.68f);
#else
            if (!(p.flags & FOUND)) {
                box3(x, y, z, .72, .77, .44, 0x893c20);
                box3(x, y + .48, z, .76, .15, .48, 0xffba48);
            }
#endif
        } else if (i >= HERB1 && i <= HERB4) {
            if (!(p.picked & (1 << (i - HERB1)))) {
                taper(x, y, z, .24, 0, .84, 5, 0x20645a);
#if defined(DF_IOS_PORT)
                dfWorldSite(i,(V){x,y,z},.84f,.27f);
#endif
                diamond(x, y + .39, z, b.color);
            }
        } else if (i >= SUN && i <= STAR) {
#if defined(__APPLE__)
            dfVaultPlinth(x,z);
#else
            taper(x, 0, z, .78, .55, 1.1, 7, 0x55476a);
            taper(x, .994, z, .665, .644, .148, 7, BRONZE);
#endif
        } else if (i == VALVE || i == LENS || (i >= MIRROR_A && i <= MIRROR_E) || i == WELL ||
                   i == TALLY || i == MEMORY) {
            if ((i == TALLY || i == MEMORY) && !portrait)
                diamond(x, y + 1.48f, z - .55f, b.color);
        } else if (sourceAt(i)) {
            const Forage *f = sourceAt(i);
#if defined(DF_IOS_PORT)
            dfWorldSite(i,(V){x,y,z},f->item==COMB ? 1.46f : .77f,.49f);
#endif
            if (f->item == COMB) {
                taper(x, y, z, .22, .26, .51, 6, 0x734734);
                for (int j = 0; j < 4; j++) {
                    float r = .32f + .06f * sinf(j * 1.63f);
                    taper(x, y + .51f + .154f * j, z, r, r * .93f, .145f, 7,
                          j % 2 ? 0xe29639 : 0xffb94f);
                }
                taper(x, y + 1.12f, z, .42, 0, .317f, 7, 0x794729);
                if (!(p.harvest & f->bit)) {
                    sparkle((V){x, y + .68f, z}, t, .64f, 0xffbd50);
                    // When following a hive, keep its glint above the traveler's head.
                    float top = 1.39f;
                    if (spotPin(g) == i || (!g->pin && g->arrived == i + 1 && g->target == i))
                        top += 1.02f * clamp(3.3f - dist(p.x - x, p.z - z), 0, 1);
                    diamond(x, y + top + .089f * sinf(t * 3), z, 0xffea92);
                }
            } else {
                taper(x, y - .11, z, .63, .36, .42, 7, 0x5f5769);
                if (!(p.harvest & f->bit))
                    for (int k = -1; k <= 1; k++)
                        limb((V){x, y + .02f, z},
                             (V){x + .391f * k, y + 1.32f - .383f * fabsf((float)k), z + .114f * k},
                             .228f, .016f, 5, k ? 0x3085b6 : 0x68faf6);
            }
        } else if (i == LANTERN) {
            lantern(x, y, z, p.flags & BEACON);
            if (p.flags & BEACON)
                sparkle((V){x, y + 1.5, z}, t, .6, 0xffea7e);
        } else if (i == BURROW) {
            if (!(p.flags & REED)) {
                if (!heartToHeart && dist(x - p.x, z - p.z) < 21)
                    rabbitBank(x, z, t);
                hare((V){x, y + .025f, z}, PI, t, 1, 0, 0, -1);
            }
        } else if (i == GARDEN) {
            box3(x, y, z, 1, .13, 1, 0x774439);
            if (p.crop)
                for (int j = -1; j <= 1; j++)
                    taper(x + j * .6, y + .12, z, .2, 0, p.crop == 3601 ? 1 : .42, 5, 0x96e943);
        } else if (i == BOTTOM_DRAWER || i == DADS_HAT) { // Not while you're looking into it, or once it's all gone home
            if (g->page != TALK && !threadsTied(&p) && threadsOpen(&p, i))
                diamond(x, y + 1.7f + .06f * sinf(t * 3), z + (i == DADS_HAT ? -1 : .6f), b.color);
        } else if (i == QUAVER || i == BANDSTAND) {
            if (!portrait && showNeedle(g) && goal(g)->site == i)
                diamond(x, y + (i == QUAVER ? 2 : 1.6f) + .06f * sinf(t * 3), z, b.color);
        } else if (i >= YEAR_WHEEL && i <= YEAR_LAST) { // You can see what each of them is
            if (g->page != TALK && (i == YEAR_WHEEL ? !yearTurns(&p) : i >= YEAR_SPOT && !yearSaw(&p, i - YEAR_SPOT)))
                diamond(x, y + (i == YEAR_WHEEL ? 4.2f : 1.9f) + .06f * sinf(t * 3), z + (i == YEAR_WHEEL ? 1.5f : .9f), b.color);
        } else if (i == SECOND_BOOK) { // Over it, and not in front of the drawings
            if (secondOpen(&p))
                diamond(x, y + 1.62f + .06f * sinf(t * 3), z - .9f, b.color);
        } else if (i >= FIRST_CLUE && i <= HOLLOW_LAST && (!hollowOpen(&p, i) || i >= HOLLOW_DOOR || (i >= HOLLOW_REST && i < HOLLOW_REST + HOLLOWS))) {
            // Not yet, or somebody's face, or a door or a peg that speaks for itself
#if defined(DF_IOS_PORT)
        } else if (i==HOMELY+CAT_HOUSE) {
            if (g->page==PLAY && g->target!=i && !g->household.feather)
                diamond(dfCatPot.x,1.771f+.06f*sinf(t*3),dfCatPot.z,b.color);
        } else if (i>=KITTEN && i<KITTEN+KITTENS) {
            // The marker used to float in front of the face at ankle
            // height, including on the far side of the clock case.
            // Set it above the hiding place until the named prompt
            // takes over. Upstairs still waits for all five friends.
            if (g->page==PLAY && g->target!=i && homesOpen(&p,i)) {
                V at=dfKittenPerch(i-KITTEN);
                diamond(at.x,at.y+.59f+.064f*sinf(t*3),at.z,b.color);
            }
        } else if (i>=HOLLOW_FIND && i<HOLLOW_FIND+HOLLOWS) {
            // The old marker pointed to the approach, sometimes a
            // metre from the find. Clear the view in reach and on reply.
            int k=i-HOLLOW_FIND;
            if (g->page==PLAY && g->target!=i && !(p.thanks&((unsigned)TUCKED_AWAY<<k))) {
                static const float high[HOLLOWS]={.63f,.55f,.96f,.84f};
                V at=dfHollowFindAt(k);
                diamond(at.x,at.y+high[k]+.06f*sinf(3*t),at.z,b.color);
            }
#endif
        } else if (i != NEST && i != HEARTH && i != BED && i != STORE) {
            // Looking up at the pantry can put Talla's marker against
            // the lens. It still marks the plans when you approach them.
            if (i == COTTAGE_PLANS && dist(eye.x - x, eye.z - z) < 1.6f &&
                dist(p.x - x, p.z - z) > 1.6f)
                continue;
            diamond(x, y + .55 + .17 * sinf(t * 3), z, b.color);
        }
    }
    finishPart(mark, &costs.sites, &costs.siteTris);
    if (a == SPINE) {
        emberGateGlow(g);
        winterScene(g);
        if (g->page == SKATING)
            return;
    }
    if (a == BLACKROOT) {
        livingWood(g);
        listeningWood(g);
    } else if (a == BELLBOUGH) {
        dialLights(g);
        workScene(g);
    } else if (a == MARCH) {
        marchScene(g);
        workScene(g);
    }
    if ((a == WINDMERE || a == BELLWATER || a == FIELD) && g->page != TITLE && g->page != CREATE)
        parcelScene(g);
    if (a == FIELD && g->page != TITLE && g->page != CREATE)
        buttonScene(g);
    if ((a == WINDMERE || a == FIELD) && g->page != TITLE && g->page != CREATE)
        roadside(g);
    if (a == WINDMERE || a == BELLWATER)
        countryMotion(g);
    if (a == WINDMERE && runningCourse(p.riding) && g->page != TITLE)
        postRoad(g, t);
    if ((!portrait || sketch) && outside(a) && g->page != TITLE && g->page != CREATE) {
        mark = markScene();
        showWildlife(g);
        finishPart(mark, &costs.wildlife, NULL);
    }
    if (!portrait && outside(a) && g->page >= PLAY)
        showSignal(g);
    if (a == FIELD) {
        if (g->page >= PLAY)
            bankDetails(g);
        townRope(g);
        greenTable(g);
    }
    if (g->page >= PLAY && (a == FIELD || a == HOME))
        newcomersScene(g);
    if (g->page >= PLAY && outside(a))
        clubScene(g);
    if (g->page >= PLAY)
        waybell(g);
    if (g->page >= PLAY)
        dawnLights(g);
    if (g->page >= PLAY && g->fight.glow)
        glowRound(g);
    if (g->page == PLAY)
        wayLightsDrawn(g);
    if (g->page >= PLAY && (a == BELLBOUGH || a == MARCH || a == BLACKROOT || signedDanger(a) || a == VAULT))
        frostScene(g);
    if (g->page >= PLAY)
        showScene(g);
    if (g->page >= PLAY && !fittingRoom(g))
        chairScene(g, portrait), kindScene(g, renderPose(g) * DT);
    if (a == TRAINING)
        trainingMotion(g);
    if ((!portrait || sketch) && g->page >= PLAY)
        roadLife(g), milestoneScene(g);
    if ((!portrait || sketch) && g->page >= PLAY) {
        neighborScene(g);
        glassTrail(g);
        gullyGate(g);
        droveArch(g);
        slateRoad(g);
        turnRoad(g);
        hollowTrail(g);
        lullNotes(g);
        homewardLamp(g);
        towerSmoke(g);
        weatherStation(g);
        fathomsPitch(g);
        pondLife(g);
        fishingStools(g);
        troveOutdoors(g);
    }
    if (g->page >= PLAY && (!portrait || sketch || readingFrames))
        ivisFrames(g);
    if (g->page >= PLAY && (!portrait || sketch || (g->page == TALK && g->dialog >= YEAR_WHEEL && g->dialog <= YEAR_LAST)))
        seasonsScene(g);
    if (g->page >= PLAY && a == FIELD)
        bandScene(g);
    if (g->page == BAND_PAGE)
        bandPlayer(g);
    if (g->page >= PLAY && !fittingRoom(g))
        togetherScene(g);
    if (portrait && !sketch && g->page == TALK && (g->dialog == IZZY_BARR || g->dialog == WEATHER_HEN))
        weatherStation(g);
    if (g->page == ANGLING)
        pondLife(g);
    if (portrait && !sketch && g->page == TALK && g->dialog == FATHOM)
        fathomsPitch(g);
    foes(g);
    if (g->page == PLAY && g->attack && g->fight.action.form == STARWEAVE) {
        if (g->opt.firstPerson)
            lightThreads(visorGlass(g), &g->fight.action.stars,
                         forms[STARWEAVE].duration - g->attack);
        else if (!showPlayer && !portrait) {
            // A wall may push the camera inside the traveler's shoulders.
            // The dashes of light beyond the hidden hand must stay visible.
            V at = {g->p.x + 1.64f * sinf(facing), gy + g->y + 1.68f,
                    g->p.z + 1.64f * cosf(facing)};
            lightThreads(at, &g->fight.action.stars, forms[STARWEAVE].duration - g->attack);
        }
    }
    if (!portrait && g->page >= PLAY)
        showMarks(g);
    if (a == SCHOOLROOM)
        schoolScene(g);
    if (a == HOME || a == INN)
        furnishings(g);
    if (a == HOME && g->page >= PLAY) {
        cellarHatch(g);
        if (p.thursday & FRONT_SEAT)
            littleParade(&p);
    }
    if (a == UNDERFAIR)
        fairScene(g);
    else if (a == NIGHT_ROOM)
        nightScene(g);
    else if (a == OWLHOLD) {
        holdScene(g);
        workScene(g);
    } else if (a == CHOIR) {
        choirScene(g);
        workScene(g);
    } else if (a == CRYPT)
        cryptScene(g);
    else if (a == THORNWILD) {
        thornScene(g);
        workScene(g);
    } else if (a == THORN_COURT) {
        courtScene(g);
        workScene(g);
    } else if (a == ROADHOUSE) {
        innScene(g);
        workScene(g);
    } else if (a == INN_CELLAR)
        cellarScene(g);
    else if (a == EMBERFALL) {
        emberScene(g);
        if (p.palace & FAMILY_FIRE)
            firstMorning(g);
        workScene(g);
    } else if (a == LISTENING_MINE) {
        mineScene(g);
        deepLid(g);
        workScene(g);
    } else if (a == OLD_WORKINGS)
        workingsScene(g);
    else if (a == UNDERDEEP) {
        hushScene(g);
        workScene(g);
    } else if (a == PILLOW) {
        pillowScene(g);
        workScene(g);
    } else if (a == UNLIT_ROOMS)
        unlitScene(g);
    else if (a == GLASS_COAST) {
        coastScene(g), warmRock(g);
        workScene(g);
    } else if (a == TIDE_CAVES)
        caveScene(g);
    else if (a == OBSERVATORY)
        starScene(g);
    else if (a == LOOKING_ROOMS)
        lookingScene(g);
    else if (a == KINGS_REST) {
        cityScene(g);
        westSquare(g);
        workScene(g);
    } else if (a == LONG_HALL) {
        hallScene(g);
        westHall(g);
        workScene(g);
    } else if (a == SUN_LOFT)
        loftScene(g);
    else if (a == ARMORY)
        armoryScene(g);
    else if (a == ROUND_ROOM)
        roundScene(g);
    else if (a == SUN_STORE)
        storeScene(g);
    else if (a == BAD_WINTER)
        badWinterScene(g);
    else if (a == HARES_TURN)
        turnScene(g);
    else if (a == TOLL_CUT)
        slateScene(g);
    else if (a == TOOTH_GAP)
        droveScene(g);
    else if (a == GULLY)
        gullyScene(g);
    else if (a == OSIER_TOWN)
        osierScene(g);
    else if (a == SNOW_FAIR)
        snowfairScene(g);
    else if (a == SHED_ROOM)
        shedScene(g);
    else if (hollowOf(a) >= 0)
        hollowScene(g);
    else if (a == HALFWAY)
        halfwayScene(g);
    else if (a == DRIP_END)
        dripScene(g);
    else if (a == HIGH_TIDE)
        tideScene(g);
    else if (a == DAWDLE)
        dawdleScene(g);
    else if (a == LONG_HALLWAY)
        longHallScene(g);
    else if (a == TOPSY)
        topsyScene(g);
    else if (a == TOPSIDE)
        topsideScene(g);
    else if (a == UM)
        umScene(g);
    else if (a == BACK_CUPBOARD)
        cupboardScene(g);
    else if (a == HOP_HILL)
        (roundUp(g) ? weatherRound : hillScene)(g);
    else if (inPalace(a))
        palaceLife(g);
    else if (inAudience(a))
        relayLife(g);
    else if (inFurnace(a))
        furnaceLife(g);
    else if (inAbbey(a))
        abbeyLife(g);
    else if (greyWalk(a))
        greyLife(g);
    else if (a == ASHBANK || a == CINDER_CUT)
        ashLife(g);
    else if (a == PEAR_YARD)
        pearLife(g);
    else if (a == FARSTEP)
        farstepLife(g);
    else if (a == TRESTLE)
        trestleLife(g);
    else if (a == SUNDRIFT || a == UNDERGLASS)
        desertLife(g);
    else if (a == TALLRAIN)
        riverLife(g);
    else if (aboardShip(a))
        shipScene(g);
    else if (a == NURSERY)
        cressNow(g);
    else if (a == DROWNED_STAGE)
        greenHall(g);
    else if (a == WEIGH_HOUSE)
        weighScene(g);
    else if (a == DRILL_YARD)
        drillHall(g);
    else if (a == WEST_ROOM)
        westScene(g);
    else if (a == DRAGON_HOUSE)
        roostScene(g);
    else if (a == REED_LOFT)
        reedScene(g);
    else if (a == AIRING)
        airingScene(g);
    else if (a == SORTING_ROOM)
        officeScene(g);
    else if (a == WARM_ROCK)
        warmScene(g);
    else if (a == OLD_ROAD)
        oldRoadScene(g);
    else if (a == DARK_BIT)
        darkScene(g);
    else if (a == TEAPOT_ROOM)
        teapotScene(g);
    else if (a == STARLESS)
        islesScene(g);
    else if (houseOf(a) >= 0)
        homeScene(g);
    else if (callOf(a) >= 0)
        callScene(g);
    else if (a == TREASURE_HALL)
        treasureScene(g);
    else if (a == BIG_ROOM)
        bigRoomScene(g);
    else if (a == SNUG)
        snugScene(g);
    else if (a == BACK_YARD)
        backYardScene(g);
    else if (ownRoom(a))
        annexScene(g);
    else if (a == BRIAR) {
        briarScene(g);
        workScene(g);
    }
    else if (inSkyworks(a)) {
        skyEngine(g);
        if (p.keeper & COURT_SIGNAL)
            nightScene(g);
        glassRoom(g);
    } else if (inCitadel(a))
        glassRoom(g);
    else if (places[a].underground)
        devices(g);
    if (a == VAULT)
        cradle(g);
    if (a == FIELD && thirdOpen(&p))
        cupScene(g);
    if (a == SHED_ROOM || a == SNOW_FAIR)
        drawPockets(g);
    if (!portrait && g->page > TITLE && !g->line.active && !g->cart.active &&
        (g->page != BRAID_PAGE || g->braid.mode == RACK_PACK)) {
        mark = markScene();
        partyMembers(g);
        finishPart(mark, &costs.party, &costs.partyTris);
    }
    if (!a) {
        amberCart(g);
        if ((p.keeper & LIFT_OPEN) || (p.watch & WATCH_GLASS))
            courtSignal(g);
        if ((p.tales & PIPES) && inView(-3, 1, 2.6f))
            pipes(g);
        if (p.flags & BEACON) {
            sparkle((V){-3, 2.6, 1}, t, 1.3, 0xffdf66);
            lantern(-1.4, 0, 0, true);
#if defined(__APPLE__)
            dfFXLight(-1.4f,1.92f,0,4.46f,0xffc752,1.07f-.77f*day);
            dfFXFlare(-1.4f,1.92f,0,1.8f,0xffd370,.58f-.36f*day);
#endif
        }
        if (p.flags & PAID)
            for (int j = -5; j <= 5; j++)
                tri((V){j, 4, -3}, (V){j + .81, 4, -3}, (V){j + .4, 3.28, -3},
                    j % 2 ? 0xec6850 : 0xffcc54);
#if defined(__APPLE__)
        if (inView(8.74f,2.71f,4)) {
            int glow = nv;
            for (int i = 0; i < 7; ++i) {
                float a = (i-3)*.133f;
                float flicker = sinf(8.1f*t+2.75f*i);
                V base = {8.74f+a,1.181f,2.69f+.21f*sinf(i*2.34f)};
                V tip = {base.x+.081f*sinf(5.21f*t+i),1.87f-.49f*fabsf(a)+.13f*flicker,
                         base.z+.062f*cosf(t*6.42f+i)};
                limb(base,tip,.133f,.006f,6,i%2 ? 0xffa127 : 0xff5b24);
                taper(base.x,base.y,base.z-.063f,.098f,0,.68f*(tip.y-base.y),6,0xffe986);
            }
            appleMaterial(glow,0);
            dfFXFlame(8.74f,1.38f,2.69f,.88f,0xff7328,t);
            dfFXLight(7.51f,1.20f,2.32f,1.57f,0xff7b26,.81f);
            dfFXFlare(7.51f,1.14f,2.32f,.52f,0xff8e21,.39f);
        }
#endif
        for (int i = 0; i < nhouses; i++) {
            House b = houses[i];
            if (dist(b.x - p.x, b.z - p.z) > 38 || !inView(b.x, b.z, 5))
                continue;
#if defined(__APPLE__)
            appleVillageEffects(i,t,day);
#else
            for (int j = 0; j < 4; j++) {
                float k = fmodf(t + i + j, 4);
                taper(b.x + b.w * .63 + k * .38, ground(b.x, b.z) + b.h + 4 + k, b.z + .6,
                      .26 + .09 * k, .32 + .08 * k, .68, 5, 0xdacdc1);
            }
#endif
        }
    }
}
