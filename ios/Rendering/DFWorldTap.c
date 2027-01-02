#include "DFWorldTap.h"
#include "DFHollows.h"
#include "DFSpout.h"
#include "DFKittens.h"
#include "DFKitchen.h"
#include "pelt.h"
#include "DFSweetShop.h"
#include "DFPoseClock.h"
#include "standing.h"

// Keep only body bounds while assembling the visible scene. Project these
// on contact, never by reading back depth or allocating per-frame buffers.
typedef struct {
    int subject;
    V feet;
    float height, radius, halfDepth;
    bool solid;
    Point axis; // unit width axis for a rotating panel, zero for world-aligned bounds
} Body;
static struct {
    bool enabled,air;
    int count,site;
    DFWorldLens lens;
    DFFindLid lid;
    float pailAngle;
    Body bodies[1+RESIDENTS+ENCOUNTERS+SITES];
} picks;

static void object(int area,int site,DFObjectBounds f,float bottom) {
    if (picks.count>=COUNT(picks.bodies)) return;
    V base={f.x,surface(area,f.x,f.z)+bottom,f.z};
    picks.bodies[picks.count++]=(Body){site+1,base,f.h-bottom,f.w,f.d,true,{0}};
}

// None of these actions belongs to an entire piece of furniture.
// Two kittens don't even have a walking solid. Keep a single focus
// point on each kitten and stop at the surrounding shelf or its wares.
static void hidingPlace(int area,int site) {
    int k=site-KITTEN;
    V m=dfKittenPerch(k);
    float height=k==SWEET_HOUSE ? .24f : .448f;
    object(area,site,(DFObjectBounds){m.x,m.z,k==SWEET_HOUSE ? .207f : .157f,0,m.y+height},m.y);
    switch (k) {
    case SWEET_HOUSE:
        object(area,-1,(DFObjectBounds){m.x,m.z,.47f,2.15f,.67f},.61f);
        for (int i=0;i<5;i++) if (i!=2) {
            V p=dfSweetJarPlace(i);
            object(area,-1,(DFObjectBounds){p.x,p.z,.321f,0,p.y+dfSweetJarHeight(i)},p.y);
        }
        break;
    case TALLA_HOUSE:
        object(area,-1,(DFObjectBounds){5.45f,-1.4f,.56f,1.66f,.96f},0);
        break;
    case CAT_HOUSE:
        object(area,-1,(DFObjectBounds){6.45f,2.8f,.531f,1,2.5f},0);
        object(area,-1,(DFObjectBounds){6.4f,2.8f,.58f,1.08f,2.6f},2.5f);
        break;
    case LOST_HOUSE:
        object(area,-1,(DFObjectBounds){6.4f,-1,.5f,2.2f,.5f},0);
        for (int i=0;i<5;i++)
            object(area,-1,(DFObjectBounds){6.4f,-2.8f+.88f*i,.398f,0,.84f+.36f*(i%2)},.5f);
        break;
    }
}

static void furniture(const Game *g) {
    int a=g->p.area,i=g->target;
    if (i<0 || actorIndex(i)>=0 || (i>=SUN && i<=STAR)) return;
    if (i>=KITTEN && i<KITTEN+KITTENS) {
        if (sites[i].area==a && homesOpen(&g->p,i)) hidingPlace(a,i);
        return;
    }
    // Models embedded in the room or street can stand a meter beyond
    // the spot used to offer an action. Follow the art on those walls.
    if (a==FIELD && (i==COTTAGE || i==DOOR || i==WATCH_DOOR ||
                     (i>=HOUSE_DOOR && i<HOUSE_DOOR+HOUSEHOLDS))) {
        // The action markers stand on the road, up to 1.2 m in front
        // of the actual door. Use the wall plane of the matching house.
        Site s=sites[i];
        for (int k=0;k<nhouses;++k) {
            House h=houses[k];
            float front=h.z-h.d;
            if (fabsf(h.x-s.x)>.01f || front<s.z || front-s.z>1.25f) continue;
            object(a,i,(DFObjectBounds){h.x,front-.13f,.883f,.11f,2.61f},0);
            break;
        }
        return;
    }
    if (i>=HOUSE_OUT && i<HOUSE_OUT+HOUSEHOLDS && sites[i].area==a) {
        object(a,i,(DFObjectBounds){0,.24f-places[a].depth,.883f,.127f,2.61f},0);
        return;
    }
    switch (i) {
    case HOMELY+TALLA_HOUSE:
        // Focus on the serving pot. Don't let the walking solid
        // turn the table and every place setting into a button.
        if (a==TALLA_KITCHEN) {
            object(a,i,(DFObjectBounds){DF_STEW_X,DF_STEW_Z,.328f,0,1.111f},.821f);
            object(a,-1,(DFObjectBounds){DF_STEW_X,DF_STEW_Z,1.15f,.72f,.81f},.72f);
        }
        return;
    case HOMELY+CAT_HOUSE: {
        // Keep one focus on the feathers as they follow the reed.
        // The weighted pot below remains a second place to tap.
        if (a!=CAT_HOTEL) return;
        V p=dfCatToy(g).tip;
        object(a,i,(DFObjectBounds){p.x,p.z,.163f,0,p.y+.038f},p.y-.315f);
        return;
    }
    case HOLLOW_LAMP+OLD_HARROW: case HOLLOW_LAMP+THE_SPOUT:
    case HOLLOW_LAMP+THE_DRAUGHT: case HOLLOW_LAMP+TANGLE_HARP:
        return; // Only register the visible lamp. The walking solid is offset.
    case HOLLOW_REST+THE_SPOUT: {
        if (a!=DRIPPING_POOL || !settledIt(&g->p,THE_SPOUT) ||
            g->enemy[HOLLOW_FOES+THE_SPOUT].fading) return;
        const Encounter *pump=encounters+HOLLOW_FOES+THE_SPOUT;
        picks.pailAngle=dfSpoutBucketAngle(g);
        object(a,i,(DFObjectBounds){pump->x,pump->z,.216f,0,2.49f},0);
        return;
    }
    case HOLLOW_FIND+OLD_HARROW:
    case HOLLOW_FIND+THE_SPOUT:
    case HOLLOW_FIND+THE_DRAUGHT:
    case HOLLOW_FIND+TANGLE_HARP: {
        int k=i-HOLLOW_FIND;
        if (hollowOf(a)!=k) return;
        V base=dfHollowFindAt(k);
        // A zero half-depth selects a cylinder. Leave the ground near
        // the curved stone rim outside the wishing pool's hit surface.
        static const V size[HOLLOWS]={
            [OLD_HARROW]={.394f,.49f,.353f},[THE_SPOUT]={1.57f,.286f,0},
            [THE_DRAUGHT]={.5f,.392f,.378f},[TANGLE_HARP]={.44f,.482f,0}
        };
        V r=size[k];
        if (k==OLD_HARROW && (g->p.thanks&TUCKED_AWAY)) r.y=.094f;
        if (k==TANGLE_HARP || k==THE_DRAUGHT) picks.lid=dfFindLid(k,dfFindOpening(g));
        object(a,i,(DFObjectBounds){base.x,base.z,r.x,r.z,r.y},0);
        return;
    }
    case WATCH_EXIT:
        // Low treads between the handrails, open sky above.
        object(a,i,(DFObjectBounds){0,-9.34f,1.065f,.734f,.066f},0);
        return;
    case NOTICEBOARD: object(a,i,(DFObjectBounds){-1.69f,1,.106f,1.1f,2.22f},.76f); return;
    case WARDEN_BOARD: object(a,i,(DFObjectBounds){-9.72f,3.55f,.12f,1.34f,2.72f},.90f); return;
    case LEAVE: case RETURN: object(a,i,(DFObjectBounds){0,-4.7f,1.09f,.17f,3.28f},0); return;
    case CLOSET: object(a,i,(DFObjectBounds){4.76f,.91f,.24f,.82f,2.48f},0); return;
    case STORY_CHAIR: case BOOK_STAND_SITE: {
        Site s=liveSite(g,i);
        if (s.area==a) object(a,i,(DFObjectBounds){s.x,s.z,.49f,.55f,i==STORY_CHAIR ? 1.29f : 2.04f},0);
        return;
    }
    }
    DFObjectBounds f[8];
    int n=dfSiteBounds(a,i,f,COUNT(f));
    for (int k=0;k<n;++k) {
        // Exclude building envelopes. Their interaction belongs to the
        // doorway or its individual marker, never to an entire wall.
        if (f[k].h>5.8f || f[k].w>3.4f || f[k].d>3.4f) continue;
        object(a,i,f[k],i==LOOM ? .47f : 0);
    }
}

void dfWorldBegin(const Game *g) {
    picks.enabled=appleDisplay.touch && g->page==PLAY && !g->pen.open &&
                  !g->cart.active && !g->line.active && !g->wild.progress &&
                  g->p.area!=KITE_SEA && !g->p.riding && !(g->bout.running && g->bout.rail);
    picks.air=appleDisplay.touch && g->p.area==KITE_SEA && (g->page==PLAY || g->page==AIRMAIL);
    picks.site=g->target;
    picks.count=0;
    picks.lens.focal=0;
    if (picks.enabled) furniture(g);
}

DFWorldLens *dfWorldCamera(void) {
    return (picks.count || picks.air) && !picks.lens.focal ? &picks.lens : NULL;
}

static void append(int subject,V feet,float height,float radius) {
    if (!picks.enabled || picks.count>=COUNT(picks.bodies)) return;
    picks.bodies[picks.count++]=(Body){subject,feet,height,radius,0,false,{0}};
}

void dfWorldLamp(int site,V post) {
    if (!picks.enabled || site!=picks.site || picks.count>=COUNT(picks.bodies)) return;
    picks.bodies[picks.count++]=(Body){site+1,post,2.945f,.085f,.085f,true,{0}};
}

void dfWorldDoor(int site,V feet,Point axis,float width,float depth,float height) {
    if (!picks.enabled || picks.count>=COUNT(picks.bodies)) return;
    int subject=site==picks.site ? site+1 : 0;
    picks.bodies[picks.count++]=(Body){subject,feet,height,width*.5f,depth*.5f,true,axis};
}

void dfWorldBody(V feet,float height,float radius) {
    append(0,feet,height,radius);
}

void dfWorldSite(int site,V feet,float height,float radius) {
    // A closer neighbor can cover the person who offered the action.
    bool pedal=dfHornPedal(picks.site) && dfHornPedal(site);
    append(site==picks.site || pedal ? site+1 : 0,feet,height,radius);
}

void dfWorldEnemy(int id,V feet,float height,float radius) {
    append(-(id+1),feet,height,radius);
}

typedef struct { float x,y,z,r; } Circle;

static float dot(const float *row,V p) {
    return row[0]*p.x+row[1]*p.y+row[2]*p.z;
}

static bool project(const Body *b,float width,float height,float t,Circle *out) {
    const DFWorldLens *l=&picks.lens;
    V p={b->feet.x-l->eye.x,b->feet.y-l->eye.y+t*b->height,b->feet.z-l->eye.z};
    float z=dot(l->w,p);
    if (z<=l->near || l->focal<=0) return false;
    *out=(Circle){.5f*width*(1+dot(l->x,p)/z),.5f*height*(1-dot(l->y,p)/z),z,
                  b->radius*.5f*height*l->focal/z};
    return true;
}

// A reply needs an anchor even when direct world taps are disabled.
// Reuse the actual Metal projection. No object is added to the hit list.
bool dfWorldToHUD(V at,Point *uv) {
    const AppleDisplay *a=&appleDisplay;
    Circle p;
    const Body focus={.feet=at};
    if (!a->hudWidth || !a->hudHeight || !project(&focus,a->width,a->height,0,&p)) return false;
    *uv=(Point){(p.x-a->x)*640/a->hudWidth,(p.y-a->y)*480/a->hudHeight};
    return true;
}

int dfWorldCount(void) { return picks.count; }

// The numbered lintel and both jambs belong to the same action as
// the moving panel. Try them when looking along the panel's edge.
static const Point *doorFrame(const Body *b) {
    int index=b->subject-1-HOLLOW_DOOR;
    if ((unsigned)index>=LAIR_PROPS || !(b->axis.x || b->axis.z)) return NULL;
    return &hollowProps[THE_DRAUGHT][index];
}

int dfWorldJamb(int index,float width,float height,int sample,Point *pixel) {
    if ((unsigned)index>=(unsigned)picks.count) return 0;
    const Body *b=&picks.bodies[index];
    const Point *at=doorFrame(b);
    if (!at || (unsigned)sample>=DFJambSamples) return 0;
    static const Point anchors[DFJambSamples]={
        {0,2.28f},{-.49f,2.28f},{.49f,2.28f},
        {-.85f,1.54f},{.85f,1.54f},{-.85f,.82f},{.85f,.82f}
    };
    Point a=anchors[sample];
    Body spot={.feet={at->x+a.x,a.z,at->z}};
    Circle projected;
    if (!project(&spot,width,height,0,&projected)) return 0;
    *pixel=(Point){projected.x,projected.y};
    return b->subject;
}

int dfWorldCenter(int index,float width,float height,float along,float across,Point *pixel) {
    if ((unsigned)index>=(unsigned)picks.count) return 0;
    const Body *b=&picks.bodies[index];
    Circle c;
    if (!b->subject) return 0;
    // These papers run along Z. Seen almost edge-on, the far
    // right sheet is much farther from the projected center than
    // a flat screen-space radius suggests. Sample the real panel.
    // dfWorldHit still tests the ray, approach side and occluders.
    if (b->subject==NOTICEBOARD+1 || b->subject==WARDEN_BOARD+1) {
        Body sample=*b;
        sample.feet.x+=copysignf(b->radius,picks.lens.eye.x-b->feet.x);
        sample.feet.z+=across*b->halfDepth;
        if (!project(&sample,width,height,along,&c)) return 0;
        *pixel=(Point){c.x,c.y};
        return b->subject;
    }
    if (b->axis.x || b->axis.z) {
        Body sample=*b;
        sample.feet.x+=across*b->axis.x*b->radius;
        sample.feet.z+=across*b->axis.z*b->radius;
        if (!project(&sample,width,height,along,&c)) return 0;
        *pixel=(Point){c.x,c.y};
        return b->subject;
    }
    if (b->solid && !b->halfDepth && b->height<b->radius) {
        // Look for the visible part of a horizontal disk even if the
        // traveler is standing over the middle of it.
        float x=b->feet.x-picks.lens.eye.x,z=b->feet.z-picks.lens.eye.z;
        float delta=b->radius*(2*along-1)/fmaxf(.01f,dist(x,z));
        Body disk=*b;
        disk.feet.x+=x*delta;
        disk.feet.z+=z*delta;
        if (!project(&disk,width,height,1,&c)) return 0;
    } else if (b->solid && b->height<b->halfDepth) {
        // For a floor target, sample along the top rather than down
        // through the floor. Its center can be below the first-person
        // lens even when the far side is clearly on screen.
        Body tread=*b;
        tread.feet.z+=copysignf(b->halfDepth,b->feet.z-picks.lens.eye.z)*(2*along-1);
        if (!project(&tread,width,height,1,&c)) return 0;
    } else if (!project(b,width,height,along,&c)) return 0;
    float r=c.r;
    if (b->solid && b->halfDepth>0) {
        // Project the extent of the remaining world-aligned fixtures.
        const DFWorldLens *l=&picks.lens;
        r=.5f*width*(fabsf(l->x[0])*b->radius+fabsf(l->x[2])*b->halfDepth)/c.z;
    }
    *pixel=(Point){c.x+across*r,c.y};
    return b->subject;
}

// Follow the actual camera ray to the near surface. Test walls, low
// ceilings and banks at their real heights, including when tilted up.
static bool visible(const Game *g,const Body *b,float t) {
    V eye=picks.lens.eye;
    float dx=b->feet.x-eye.x,dz=b->feet.z-eye.z;
    float reach=dist(dx,dz);
    if (reach<=.001f) return false;
    float end=fmaxf(0,1-b->radius/reach);
    Point toward={eye.x+dx*end,eye.z+dz*end};
    float y=eye.y+(b->feet.y+b->height*t-eye.y)*end;
    return sweptShot(g->p.area,(Point){eye.x,eye.z},eye.y,toward,y);
}

// Invert the two screen-plane equations. Parameter t on this ray is
// forward camera depth, the same unit used by the projected bodies.
static V sightRay(float u,float v) {
    const DFWorldLens *l=&picks.lens;
    float x[3],y[3];
    for (int k=0;k<3;++k) {
        x[k]=l->x[k]-u*l->w[k];
        y[k]=l->y[k]-v*l->w[k];
    }
    V r={x[1]*y[2]-x[2]*y[1],x[2]*y[0]-x[0]*y[2],x[0]*y[1]-x[1]*y[0]};
    float depth=dot(l->w,r);
    return (V){r.x/depth,r.y/depth,r.z/depth};
}

static bool raySlab(float p,float delta,float low,float high,float *front,float *back) {
    if (fabsf(delta)<.000001f) return p>=low && p<=high;
    float a=(low-p)/delta,b=(high-p)/delta;
    *front=fmaxf(*front,fminf(a,b));
    *back=fminf(*back,fmaxf(a,b));
    return *front<=*back;
}

static float bodyDepth(const Body *b,V eye,V ray) {
    float x=eye.x-b->feet.x,z=eye.z-b->feet.z;
    float front=picks.lens.near,back=INFINITY;
    if (!raySlab(eye.y-b->feet.y,ray.y,0,b->height,&front,&back)) return INFINITY;
    if (b->halfDepth>0) {
        if (b->axis.x || b->axis.z) {
            // Move the finger ray into the same basis as the swinging
            // leaf. The space between the jambs stays empty when open.
            Point u=b->axis;
            float across=u.x*x+u.z*z, dx=u.x*ray.x+u.z*ray.z;
            z=u.x*z-u.z*x;
            ray.z=u.x*ray.z-u.z*ray.x;
            x=across;
            ray.x=dx;
        }
        if (!raySlab(x,ray.x,-b->radius,b->radius,&front,&back) ||
            !raySlab(z,ray.z,-b->halfDepth,b->halfDepth,&front,&back)) return INFINITY;
    } else {
        float a=ray.x*ray.x+ray.z*ray.z;
        float d=x*ray.x+z*ray.z;
        float disc=d*d-a*(x*x+z*z-b->radius*b->radius);
        if (a<.000001f || disc<0) return INFINITY;
        float root=sqrtf(disc);
        front=fmaxf(front,(-d-root)/a);
        if (front>fminf(back,(-d+root)/a)) return INFINITY;
    }
    return front;
}

// Transform two vectors into the lid's local frame. This gives the
// tall open seat and the low drum one accessible target while leaving
// empty space beside the raised cushion clear.
static V lidLocal(const DFFindLid *q,V v) {
    float z=v.x*q->s+v.z*q->c,c=cosf(q->angle),s=sinf(q->angle);
    return (V){v.x*q->c-v.z*q->s,v.y*c+z*s,z*c-v.y*s};
}

static float objectDepth(const Body *b,V ray) {
    V eye=picks.lens.eye;
    float front=bodyDepth(b,eye,ray);
    if (b->subject>KITTEN && b->subject<=KITTEN+KITTENS) {
        // Include the particular hiding place, never the other boxes,
        // jars or the whole work surface. Shadow and Upstairs sit free.
        Body box;
        switch (b->subject-KITTEN-1) {
        case SWEET_HOUSE:
            box=(Body){.feet=dfSweetJarPlace(2),.height=dfSweetJarHeight(2),.radius=.337f};
            break;
        case TALLA_HOUSE: {
            // Test the curved silhouette in the plane of the two
            // end boards. Neither the jars nor the worktop are a hit.
            V p=dfBreadArc;
            Body lid={.feet={p.x,p.z-.495f,p.y},.height=.99f,.radius=.348f};
            front=fminf(front,bodyDepth(&lid,(V){eye.x,eye.z,eye.y},(V){ray.x,ray.z,ray.y}));
            box=(Body){.feet={p.x,.96f,p.z},.height=p.y-.96f,.radius=.373f,.halfDepth=.522f};
            break;
        }
        case LOST_HOUSE:
            box=(Body){.feet={5.8f,.5f,-1.6f},.height=.20f,.radius=.314f};
            break;
        case CLOCK_HOUSE:
            box=(Body){.feet={-5.5f,0,-1.9f},.height=.9f,.radius=.4f,.halfDepth=.5f};
            break;
        default: return front;
        }
        return fminf(front,bodyDepth(&box,eye,ray));
    }
    if (b->subject==HOMELY+TALLA_HOUSE+1) {
        // Project both vectors into the actual diagonal ladle's frame.
        V v=add(dfLadleTip,dfLadleBase,-1);
        V up=unit(v),x=unit(cross3(up,(V){0,1,0})),z=cross3(x,up);
        V e=add(eye,dfLadleBase,-1);
        Body handle={.height=sqrtf(dot3(v,v)),.radius=.046f};
        front=fminf(front,bodyDepth(&handle,(V){dot3(e,x),dot3(e,up),dot3(e,z)},
                                    (V){dot3(ray,x),dot3(ray,up),dot3(ray,z)}));
        for (int s=-1;s<=1;s+=2) {
            Body lug={.feet={DF_STEW_X+s*.382f,.996f,DF_STEW_Z},
                      .height=.09f,.radius=.098f,.halfDepth=.131f};
            front=fminf(front,bodyDepth(&lug,eye,ray));
        }
        return front;
    }
    if (b->subject==HOMELY+CAT_HOUSE+1) {
        Body pot={.feet={dfCatPot.x,0,dfCatPot.z},.height=.431f,.radius=.214f};
        return fminf(front,bodyDepth(&pot,eye,ray));
    }
    if (b->subject>HOLLOW_OUT && b->subject<=HOLLOW_OUT+HOLLOWS) {
        // One action covers the leaves and common frame. Keep the
        // daylight beside the roof and between its ornaments clear.
        V p=b->feet;
        Body beam={.feet={p.x,2.25f,p.z+.237f},.radius=1.344f,.halfDepth=.148f,.height=.182f};
        front=fminf(front,bodyDepth(&beam,eye,ray));
        for (int side=-1;side<=1;side+=2) {
            Body jamb={.feet={p.x+1.279f*side,0,beam.feet.z},.radius=.178f,.halfDepth=.166f,.height=2.25f};
            front=fminf(front,bodyDepth(&jamb,eye,ray));
        }
        return front;
    }
    if (b->subject>HOLLOW_LAMP && b->subject<=HOLLOW_LAMP+HOLLOWS) {
        Body cage={.feet={b->feet.x-.43f,2.064f,b->feet.z},.radius=.242f,.height=.637f};
        return fminf(front,bodyDepth(&cage,eye,ray));
    }
    if (b->subject==1+HOLLOW_REST+THE_SPOUT) {
        // The sleeping spout, its foot and the tipping pail share a
        // single action. Leave the space between them empty.
        V at=b->feet;
        Body head={.feet={at.x,1.55f,at.z},.height=.75f,.radius=.35f};
        Body shoe={.feet=at,.height=.18f,.radius=.48f};
        Body nose={.feet={at.x,1.55f,at.z-.59f},.height=.256f,.radius=.126f,.halfDepth=.34f};
        front=fminf(front,bodyDepth(&head,eye,ray));
        front=fminf(front,bodyDepth(&shoe,eye,ray));
        front=fminf(front,bodyDepth(&nose,eye,ray));
        float c=cosf(picks.pailAngle),s=sinf(picks.pailAngle);
        float x=eye.x-at.x,y=eye.y-.502f;
        V local={x*c-y*s,x*s+y*c,eye.z-at.z+1.5f};
        V d={ray.x*c-ray.y*s,ray.x*s+ray.y*c,ray.z};
        Body pail={.feet={0,-.292f,0},.height=.552f,.radius=.312f};
        Body lip={.feet={0,.10f,0},.height=.16f,.radius=.363f};
        front=fminf(front,bodyDepth(&pail,local,d));
        return fminf(front,bodyDepth(&lip,local,d));
    }
    const Point *frame=doorFrame(b);
    if (frame) {
        // Walk collision already tests the posts. Intersect their real
        // surfaces first so the sight ray stops there, never in the gap.
        Body lintel={.feet={frame->x,2.19f,frame->z},.height=.182f,.radius=1.048f,.halfDepth=.116f};
        front=fminf(front,bodyDepth(&lintel,eye,ray));
        for (int side=-1;side<=1;side+=2) {
            Body post={.feet={frame->x+.85f*side,0,frame->z},.height=2.19f,.radius=.117f};
            front=fminf(front,bodyDepth(&post,eye,ray));
        }
        return front;
    }
    bool seat=b->subject==HOLLOW_FIND+TANGLE_HARP+1;
    if (!seat && b->subject!=HOLLOW_FIND+THE_DRAUGHT+1) return front;
    const DFFindLid *q=&picks.lid;
    V rel={eye.x-q->pin.x,eye.y-q->pin.y,eye.z-q->pin.z};
    Body lid=seat ? (Body){.feet.z=-.418f,.radius=.477f,.height=.136f} :
                    (Body){.feet.z=-.17f,.radius=.512f,.height=.1f,.halfDepth=.17f};
    return fminf(front,bodyDepth(&lid,lidLocal(q,rel),lidLocal(q,ray)));
}

static int surfaceHit(const Game *g,float width,float height,float x,float y,bool *empty) {
    if (!picks.enabled || g->page!=PLAY || !picks.lens.focal ||
        !(x>=0 && x<width && y>=0 && y<height)) return 0;
    // Exact silhouettes take priority over the extra space that keeps
    // small objects finger-sized. Resolve overlap front to back.
    float best=INFINITY,covered=INFINITY,along=0;
    const Body *pick=NULL;
    V ray=sightRay(2*x/width-1,1-2*y/height);
    for (int i=0;i<picks.count;++i) {
        const Body *b=&picks.bodies[i];
        if (b->solid) {
            float front=objectDepth(b,ray);
            if (front<best) {
                best=front;
                pick=b;
            }
            continue;
        }
        Circle lo,hi;
        float inset=fminf(.45f,b->radius/b->height);
        if (!project(b,width,height,inset,&lo) || !project(b,width,height,1-inset,&hi)) continue;
        float dx=hi.x-lo.x,dy=hi.y-lo.y;
        float t=clamp(((x-lo.x)*dx+(y-lo.y)*dy)/fmaxf(.001f,dx*dx+dy*dy),0,1);
        float d=dist(x-lo.x-t*dx,y-lo.y-t*dy), r=lo.r+t*(hi.r-lo.r);
        if (d>fmaxf(22,r)) continue;
        float depth=lo.z+t*(hi.z-lo.z)-b->radius;
        if (d<=r && depth<covered) covered=depth;
        if (!b->subject) continue;
        // Subject matter is within 15 m of the player. An expanded
        // target can only win when there is no actual surface here.
        float rank=d<=r ? depth : 64+d-r;
        if (rank>=best) continue;
        best=rank;
        along=inset+t*(1-2*inset);
        pick=b;
    }
    if (empty) *empty=!pick && !isfinite(covered);
    if (!pick || !pick->subject || covered<best) return 0;
    if (pick->solid) {
        V eye=picks.lens.eye;
        if (pick->subject==NOTICEBOARD+1) {
            // Papers face east a few centimeters inside the tower's
            // rectangular walking boundary. Stop at its outside face.
            if (eye.x<=-1.55f || ray.x>=0) return 0;
            best=fminf(best,fmaxf(0,(-1.505f-eye.x)/ray.x));
        }
        Point to={eye.x+ray.x*best,eye.z+ray.z*best};
        if (!dfSiteRay(g->p.area,pick->subject-1,(Point){eye.x,eye.z},eye.y,to,eye.y+ray.y*best))
            return 0;
    } else if (!visible(g,pick,along)) return 0;
    return pick->subject;
}

// Loose feathers are much smaller than a fingertip from behind the
// traveler. Accept a near miss only over empty space. The exact ray
// through the tassel must still hit it, and the finger's own ray must
// reach the same depth before it hits a chair or another fixture.
int dfWorldHit(const Game *g,float width,float height,float x,float y) {
    bool empty=false;
    int id=surfaceHit(g,width,height,x,y,&empty);
    if (!empty || picks.site!=HOMELY+CAT_HOUSE) return id;
    for (int i=0;i<picks.count;i++) {
        const Body *b=picks.bodies+i;
        if (b->subject!=picks.site+1) continue;
        Circle c;
        // Use the same point on the visible plumes as the first
        // VoiceOver anchor. Halfway up gives a different hit circle
        // on the larger canvas, particularly above the feather.
        if (!project(b,width,height,DF_SCENE_FOCUS,&c) || dist(x-c.x,y-c.y)>22) continue;
        if (surfaceHit(g,width,height,c.x,c.y,NULL)!=b->subject) continue;
        V e=picks.lens.eye;
        V r=sightRay(2*x/width-1,1-2*y/height);
        Point to={e.x+r.x*c.z,e.z+r.z*c.z};
        if (dfSiteRay(g->p.area,picks.site,(Point){e.x,e.z},e.y,to,e.y+r.y*c.z)) return b->subject;
    }
    return 0;
}
