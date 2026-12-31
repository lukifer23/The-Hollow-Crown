#include "render.h"
#include "dungeon.h"
#include "DFInterior.h"
#include "DFHearth.h"
#include "DFWorldTap.h"
#include <assert.h>

// Geometry is authored in metres. Record the fixed lights and finish the
// opaque faces once at carve time. A room the player is about to visit can
// be prepared while the previous one is still being drawn.
// The court has four walls of seven bays and sixteen pendants.
enum { LampLimit=48, WindowLimit=32 };
typedef struct {
    float x,y,z,radius,energy;
    unsigned color;
    float halo;
    bool window;
} Lamp;
typedef struct {
    DFInterior plan;
    Lamp lights[LampLimit];
} Hall;
typedef struct {
    float nx,nz;
    DFArch glass;
} Opening;
static Hall halls[AREAS], *work;
static Opening openings[WindowLimit];
static int openingCount,roomId,firstVertex;
static bool panelled;

void dfJoineryShell(void) {
    if (!work) return;
    panelled=true;
    DFInterior *p=&work->plan;
    if (roomId!=BELLOWS_HALL && roomId!=BIRCH_LOFT && roomId!=REED_VAULT) {
        p->temperature=.65f;
        p->air=0xffcb9a;
        p->haze=.046f;
    }
}

typedef enum { Joinery, Keep, Treasury, Grotto, Foundry, Ice, Dream } Finish;

static Finish finish(int a) {
    switch (a) {
    case VAULT: case HUSH: case ARCHIVE: case CRYPT: case OWLHOLD:
    case PUMP_HALL: case PAPER_LOCK: case FLOODGATE: case RAIN_STAIR:
    case DRILL_YARD: case PLUMB_CELLAR: case LOWER_GEAR: case UPPER_GEAR:
    case REED_VAULT: case RELAY_ROOM: case DARK_BIT: case INN_CELLAR:
    case TIDE_GLASS: case MERIDIAN: case HOURWELL: case UNDERFAIR:
        return Keep;
    case RILL: case LISTENING_MINE: case OLD_WORKINGS: case UNDERDEEP:
    case TIDE_CAVES: case UNDERGLASS: case CROCUS_RUN: case SOUNDING_WELL:
        return Grotto;
    case ARMORY: case EMBER_RISE: case SHIELD_FORGE: case BELLOWS_HALL:
    case FIRST_FURNACE: case SUNK_STORE: case EMBERFALL:
        return Foundry;
    case BAD_WINTER: case WINTER_COURT: case WINTER_TABLE: case HIGH_WALK:
        return Ice;
    case NIGHT_ROOM: case STARLESS: case HALFWAY: case DRIP_END:
    case DAWDLE: case TOPSY: case TOPSIDE: case UM: case UNLIT_ROOMS:
    case LOOKING_ROOMS: case THORN_COURT:
        return Dream;
    case GREAT_HALL: case SCRIPTORIUM: case CHOIR: case GLASS_ABBEY:
    case OBSERVATORY: case CHOIR_LOFT: case ORRERY: case SUN_LOFT:
    case ROUND_ROOM: case SUN_STORE: case LONG_HALL: case TREASURE_HALL:
        return Treasury;
    default:
        return places[a].underground ? Keep : Joinery;
    }
}

// Interior floors with a rise use a constant grade between two
// landings. Validate against surface() on every audited arrival so
// changes to a walkable ramp also change the lighting data.
static DFFloorGrade gradeForRoom(int area) {
    switch (area) {
    case UNDERGLASS: return (DFFloorGrade){0,.25f,-1,1.5f};
    case ORRERY:     return (DFFloorGrade){0,.5f,-1.75f,4};
    case NIGHT_ROOM: return (DFFloorGrade){0,.375f,0,1.5f};
    case EMBER_RISE: return (DFFloorGrade){0,.4f,2,6};
    case GREAT_HALL: return (DFFloorGrade){.46f,0,-1.6f*.46f,1.38f};
    case RAIN_STAIR: return (DFFloorGrade){0,.25f,2,4};
    default:         return (DFFloorGrade){0};
    }
}

#ifdef DF_REPLAY_AUDIT
static void checkGrade(int area,DFFloorGrade grade) {
    for (int i=0;i<=128;++i) {
        float t=i/64.f-1;
        float x=places[area].width*t,z=places[area].depth*t;
        assert(fabsf(dfFloorHeight(grade,x,z)-surface(area,x,z))<.00001f);
        assert(fabsf(dfFloorHeight(grade,-x,z)-surface(area,-x,z))<.00001f);
    }
}
#endif

void dfInteriorBegin(int a) {
    work=NULL;
    // These two use the exact cottage mullions and weather at the door.
    if (a==HOME || a==INN || a==KITE_SEA || outside(a) || openAir(a)) return;
    roomId=a;
    panelled=false;
    firstVertex=nv;
    openingCount=0;
    work=halls+a;
    DFInterior *p=&work->plan;
    *p=(DFInterior){.active=1,.area=a,.extent=fmaxf(places[a].width,places[a].depth)};
    p->grade=gradeForRoom(a);
#ifdef DF_REPLAY_AUDIT
    checkGrade(a,p->grade);
#endif
    // A high, diffuse key from the open side of a vault. The window
    // registration below supplies its direction when a wall is glazed.
    static const struct { float x,z,warmth,haze; unsigned air; } tones[] = {
        [Joinery]  = {-.52f, .43f, .71f,.050f,0xffc798},
        [Keep]     = { .63f,-.37f,-.24f,.151f,0x787aa9},
        [Treasury] = {-.56f, .63f, .42f,.111f,0xd29d94},
        [Grotto]   = {-.38f, .52f,-.71f,.176f,0x3d92a2},
        [Foundry]  = { .67f, .32f, .94f,.135f,0xe07148},
        [Ice]      = {-.69f,-.44f,-.58f,.128f,0x8aaccf},
        [Dream]    = { .52f, .34f,-.12f,.136f,0x986ab9},
    };
    Finish style=finish(a);
    p->keyX=tones[style].x;
    p->keyZ=tones[style].z;
    p->air=tones[style].air;
    p->temperature=tones[style].warmth;
    p->haze=tones[style].haze;
    p->roof=style==Joinery ? 4.84f : 7.68f;
}

static void fixture(float x,float y,float z,float range,unsigned color,float power,float halo,bool window);

void dfInteriorWindow(float x,float y,float z,float nx,float nz,float radius,float height,int arch,unsigned color) {
    if (!work || y<.3f || x*nx+z*nz>=-.5f || height<=0) return;
    fixture(x+nx*.22f,y+.49f*height,z+nz*.22f,clamp(4.2f+height,5.5f,8.f),color,.87f,0,true);
    if (arch==DFPointed && ((nx==0 && fabsf(nz)==1.f) || (nz==0 && fabsf(nx)==1.f)))
        dfCasement(roomId,x,y,z,(int)nx,(int)nz,radius,height,color);
    float rise=arch==DFCircular ? -1.f : arch==DFRectangular ? 0.f : arch==DFPointed ? 1.3f : 1.f;
    if (openingCount<WindowLimit)
        openings[openingCount++]=(Opening){nx,nz,{x,z,y,radius,height,rise,{color,0,0}}};
}

// Each picture in the Drowned Choir uses three glass colors in five
// rows. Keep the actual swatches together through shadow selection.
void dfChoirGlass(float x,float y,float z,float nx,float radius,float height,const unsigned colors[3]) {
    int start=openingCount;
    dfInteriorWindow(x,y,z,nx,0,radius,height,DFRectangular,colors[0]);
    if (openingCount>start) {
        DFArch *f=&openings[start].glass;
        f->color[1]=colors[1];
        f->color[2]=colors[2];
    }
}

static void panes(DFInterior *p) {
    int best=-1;
    float score=0;
    for (int i=0;i<openingCount;++i) {
        const Opening *w=openings+i;
        float area=w->glass.radius*(w->glass.height+w->glass.radius*.7f);
        float priority=area*(1.f-.24f*w->nz);
        if (priority>score) { score=priority; best=i; }
    }
    if (best<0) return;
    const Opening *chosen=openings+best;
    p->tx=chosen->nx;
    p->tz=chosen->nz;
    p->glass[0]=chosen->glass;
    p->windows=1;
    p->keyX=-.82f*p->tx+.29f*p->tz;
    p->keyZ=-.82f*p->tz-.29f*p->tx;
    // The brass bars, glass and lanterns can all request a window.
    // Keep one aperture per location, ordered along the wall, and
    // bound the shared shadow footprint even on a long gallery.
    float at[DFPaneLimit]={0};
    for (int i=0;i<openingCount && p->windows<DFPaneLimit;++i) {
        if (i==best) continue;
        const Opening *w=openings+i;
        float x=w->glass.x-chosen->glass.x,z=w->glass.z-chosen->glass.z;
        if (w->nx!=p->tx || w->nz!=p->tz || w->glass.arch!=chosen->glass.arch ||
            fabsf(p->tx*x+p->tz*z)>.004f) continue;
        float t=p->tx*z-p->tz*x;
        if (fmaxf(at[p->windows-1],t)-fminf(at[0],t)>24.f) continue;
        int k=0;
        while (k<p->windows && at[k]<t-.01f) ++k;
        if (k<p->windows && fabsf(at[k]-t)<.01f) continue;
        for (int j=p->windows;j>k;--j) {
            at[j]=at[j-1];
            p->glass[j]=p->glass[j-1];
        }
        at[k]=t;
        p->glass[k]=w->glass;
        ++p->windows;
    }
}

void dfInteriorFixture(float x,float y,float z,float range,unsigned color,float power,float halo) {
    fixture(x,y,z,range,color,power,halo,false);
}

static void fixture(float x,float y,float z,float range,unsigned color,float power,float halo,bool window) {
    if (!work) return;
    DFInterior *plan=&work->plan;
    Lamp *list=work->lights;
    int weak=0;
    for (int i=0;i<plan->lamps;++i) {
        float dx=x-list[i].x,dy=y-list[i].y,dz=z-list[i].z;
        if (dx*dx+dy*dy+dz*dz<.64f) {
            if (list[i].radius<range) list[i]=(Lamp){x,y,z,range,power,color,halo,window};
            return;
        }
        if (list[i].radius<list[weak].radius) weak=i;
    }
    if (plan->lamps<LampLimit) weak=plan->lamps++;
    else if (list[weak].radius>=range) return;
    list[weak]=(Lamp){x,y,z,range,power,color,halo,window};
}

// A lantern can be many triangles. Accumulate a connected patch of
// emissive paint, stopping at another lamp even if the colors match.
// Ignore murals, stars, underfloor pools and pinpoints.
static int emission(int first) {
    float x=verts[first].x,y=verts[first].y,z=verts[first].z;
    float left=x,right=x,top=y,base=y,nearZ=z,farZ=z;
    unsigned r=0,g=0,b=0;
    int i=first;
    for (;i+2<nv && !verts[i].a;i+=3) {
        const Vertex *v=verts+i;
        if (v->x<left-.45f || v->x>right+.45f || v->y<base-.45f || v->y>top+.45f ||
            v->z<nearZ-.45f || v->z>farZ+.45f) break;
        for (int k=0;k<3;++k) {
            left=fminf(left,v[k].x); right=fmaxf(right,v[k].x);
            top=fmaxf(top,v[k].y); base=fminf(base,v[k].y);
            nearZ=fminf(nearZ,v[k].z); farZ=fmaxf(farZ,v[k].z);
            r+=v[k].r; g+=v[k].g; b+=v[k].b;
        }
    }
    int count=i-first;
    r/=count; g/=count; b/=count;
    float extent=(right-left)+(top-base)+(farZ-nearZ);
    y=(top+base)*.5f;
    if (y>.36f && y<7.5f && extent>.22f && extent<6.3f && r+g+b>341 && (r>164 || g>164 || b>164))
        dfInteriorFixture((left+right)*.5f,y,(nearZ+farZ)*.5f,clamp(3.04f+.95f*extent,3.2f,6.73f),
                          r<<16|g<<8|b,clamp(.42f+.15f*extent,.46f,1.04f),0);
    return i;
}

// Preserve the authored paint, seams and unlit story cues. Only the
// material byte changes. Slabs and railings follow their long grain.
static int surfaceFinish(DFInterior *p,Finish style,const Vertex *v) {
    const Vertex *b=v+1,*c=v+2;
    if (v->a!=255 || b->a!=255 || c->a!=255) return 0;
    float dx=fmaxf(v->x,fmaxf(b->x,c->x))-fminf(v->x,fminf(b->x,c->x));
    float dy=fmaxf(v->y,fmaxf(b->y,c->y))-fminf(v->y,fminf(b->y,c->y));
    float dz=fmaxf(v->z,fmaxf(b->z,c->z))-fminf(v->z,fminf(b->z,c->z));
    float span=fmaxf(dx,dz);
    bool flat=dy<.006f, longFace=span>.72f || dy>.8f;
    if (flat && dx>places[roomId].width && dz>places[roomId].depth && v->y>3.57f)
        p->roof=fminf(p->roof,v->y-.037f);
    bool honey=(int)v->r>v->b+37 && v->g>v->b+17;
    bool metal=honey && v->g*4>=v->r*3 && v->b*3<v->r*2;
    if (fmaxf(dy,span)<.19f) return 0;
    bool paving=flat && v->y>-.35f && v->y<.033f;
    if (p->grade.top>0) {
        paving=true;
        for (int k=0;k<3;++k) {
            float lift=v[k].y-dfFloorHeight(p->grade,v[k].x,v[k].z);
            if (lift<-.35f || lift>.033f) paving=false;
        }
    }
    if (paving && dx*dz>.29f) {
        if (style==Joinery && (honey || span>=3.5f*fminf(dx,dz)))
            return dz>dx ? DFParquet : DFFloor;
        return style==Treasury || style==Ice ? DFMarbleFloor : DFSlateFloor;
    }
    if (metal && v->g>89 && (dy<.4f || span<.57f)) return DFMetalwork;
    if (honey && !metal && v->g*5<v->r*4) {
        if (flat) return dz>dx ? DFParquet : DFFloor;
        return dy>span ? DFPost : DFBeam;
    }
    if (!longFace) return 0;
    if (flat) return style==Joinery ? DFCarving : DFSlateFloor;
    if (style==Joinery && dy>1.04f && span>1.1f) return DFPlaster;
    if (style==Joinery && (dy>span*2.9f || span>dy*3.f))
        return dy>span ? DFPost : DFBeam;
    // Bricks belong on walls and vaults, not the sides of a small
    // chest or a cushion. Retain finer tooling on furniture.
    return style==Joinery || (dy<1.65f && span<1.48f) ? DFCarving : DFVaultStone;
}

void dfInteriorEnd(void) {
    if (!work) return;
    DFInterior *p=&work->plan;
    Finish style=panelled ? Joinery : finish(roomId);
    panes(p);
    for (int i=firstVertex;i+2<nv;) {
        Vertex *v=verts+i;
        if (!v->a) {
            i=emission(i);
            continue;
        }
        int tag=surfaceFinish(p,style,v);
        if (tag) {
            v[0].a=v[1].a=v[2].a=(unsigned char)tag;
            ++p->textured;
        }
        i+=3;
    }
    work=NULL;
}

const DFInterior *dfInteriorInfo(int a) {
    return halls[a].plan.active ? &halls[a].plan : NULL;
}

void dfInteriorLamps(const DFInterior *p,float seconds,float sky) {
    for (int i=0;i<p->lamps;++i) {
        const Lamp *s=halls[p->area].lights+i;
        float glow=s->energy*(s->window ? .16f+.84f*sky : 1.f);
        if ((s->halo>0 || s->radius<4.5f) && (s->color>>16)>(s->color&255)+50)
            glow*=1.f+.046f*sinf(7.49f*seconds+s->x)+.027f*sinf(12.16f*seconds-s->z);
        dfFXLight(s->x,s->y,s->z,s->radius,s->color,glow);
        if (s->halo>0) dfFXFlare(s->x,s->y,s->z,s->halo,s->color,.29f*glow);
    }
}

// Wrought brackets and a six-rib cage around a cut glass body. A real
// opening below the foot lets light land on the floor close to the wall.
void dfInteriorSconce(float x,float y,float z,int side,unsigned glow) {
    float center=x-side*.324f;
    V hook={center,y-.078f,z};
    int start=nv;
    linkBeam((V){x,y-.47f,z},hook,.076f,.065f,6,0x65424a);
    linkBeam((V){x,y-.08f,z},hook,.054f,.061f,6,0xa6754d);
    taper(center,y-.15f,z,.096f,.256f,.179f,12,0x954f3d);
    taper(center,y+.027f,z,.251f,.218f,.046f,12,0xe5ac58);
    taper(center,y+.611f,z,.236f,.259f,.057f,12,0xd2984c);
    taper(center,y+.667f,z,.269f,.077f,.188f,12,0x764039);
    taper(center,y+.849f,z,.069f,.009f,.139f,8,0xe0ab6b);
    for (int j=0;j<6;j++) {
        float a=PI*j/3, dx=.215f*cosf(a),dz=.215f*sinf(a);
        V low={center+dx*.86f,y+.048f,z+dz*.86f};
        V fold={center+dx,y+.426f,z+dz};
        V high={center+dx*.87f,y+.635f,z+dz*.87f};
        linkBeam(low,fold,.023f,.018f,4,0xb4743f);
        linkBeam(fold,high,.018f,.031f,4,0xe1ac66);
    }
    appleMaterial(start,DFMetalwork);
    start=nv;
    linkBeam((V){center,y+.04f,z},(V){center,y+.43f,z},.171f,.204f,12,glow);
    linkBeam((V){center,y+.43f,z},(V){center,y+.637f,z},.204f,.176f,12,shade(glow,.91f));
    appleMaterial(start,0);
    dfInteriorFixture(center-side*.21f,y+.347f,z,5.67f,glow,1.33f,.72f);
}

// Cut fine flutes between the wider faces. The original square plinth,
// gilded collar, top and collision radius still surround the new stone.
void dfInteriorPier(float x,float z,float radius) {
    V last={0},base={0};
    int start=nv;
    for (int i=0;i<=48;i++) {
        float a=i*(2*PI/48), r=radius*(i%3==1 ? .937f : 1.f);
        float dx=r*cosf(a), dz=r*sinf(a);
        V bottom={x+.693f*dx,.807f,z+.693f*dz};
        V top={x+.626f*dx,7.162f,z+.626f*dz};
        if (i) quad(base,bottom,top,last,i%3==0 ? 0x565177 : i%3==1 ? 0x373658 : 0x47446b);
        base=bottom;
        last=top;
    }
    appleMaterial(start,DFVaultStone);
    for (int i=0;i<2;i++) {
        float y=i ? 6.618f : 1.221f;
        start=nv;
        taper(x,y,z,radius*.749f,radius*.737f,.047f,24,0xbb7953);
        taper(x,y+.064f,z,radius*.724f,radius*.731f,.026f,24,0xe2aa65);
        appleMaterial(start,DFMetalwork);
    }
}

void dfInteriorJoint(float x,float z,float w,float d,unsigned stone) {
    if (w<=0 || d<=0) return;
    V lower[4],upper[4];
    for (int i=0;i<4;i++) {
        float u=i==1 || i==2 ? 1 : -1,v=i>=2 ? 1 : -1;
        upper[i]=(V){x+w*u,0,z+d*v};
        lower[i]=(V){x+(w+.009f)*u,-.014f,z+(d+.011f)*v};
    }
    int start=nv;
    for (int i=0;i<4;i++) {
        int j=(i+1)%4;
        quad(upper[i],upper[j],lower[j],lower[i],shade(stone,i==0 || i==1 ? 1.26f : .81f));
    }
    appleMaterial(start,DFSlateFloor);
}

void dfVaultPlinth(float x,float z) {
    int n=appleDisplay.quality>=2 ? 16 : 8;
    int stone=nv;
    taper(x,0,z,.78f,.76f,.096f,n,0x55476a);
    taper(x,.096f,z,.76f,.665f,.093f,n,0x807598);
    taper(x,.189f,z,.665f,.533f,.792f,n,0x5d5176);
    appleMaterial(stone,DFVaultStone);
    int brass=nv;
    taper(x,.19f,z,.69f,.681f,.049f,n,COPPER);
    taper(x,.935f,z,.555f,.679f,.08f,n,BRONZE);
    taper(x,1.015f,z,.679f,.679f,.094f,n,COPPER);
    taper(x,1.109f,z,.679f,.64f,.033f,n,SUNLIT);
    appleMaterial(brass,DFMetalwork);
    int enamel=nv;
    taper(x,1.142f,z,.604f,.604f,.008f,n,BASALT);
    appleMaterial(enamel,DFGlaze);
    if (n==16) {
        int studs=nv;
        for (int i=0;i<8;++i) {
            float a=(i+.25f)*PI/4;
            float dx=sinf(a),dz=cosf(a);
            limb((V){x+.646f*dx,1.061f,z+.646f*dz},(V){x+.693f*dx,1.061f,z+.693f*dz},
                 .035f,.024f,6,PEARL);
        }
        appleMaterial(studs,DFBrass);
    }
}

// Once the three stones agree, seat the medallions in their sockets.
// The player can see the keeper past a solved stone. The same rigid
// rotation moves every face, the bezel and the cast shadow together.
void dfVaultSigil(int site,int index,int puzzle,int cleared,unsigned color,
                  float time,float ticks) {
    bool high=appleDisplay.quality>=2, lit=index<puzzle;
    float a=puzzle<3 ? 0 : clamp((ticks-3*(2-index))/32.f,0,1);
    float close=a*a*(3-2*a), angle=close*(PI*.5f);
    float c=cosf(angle),s=sinf(angle);
    float radius=.674f-.097f*close;
    float h=1.178f+c*(.728f+.066f*sinf(time*2.4f+index));
    float x=sites[site].x,z=sites[site].z;
    // The disk rises well above the plinth until it folds flat.
    dfWorldSite(site,(V){x,0,z},h+c*radius,.68f);
    V center={x,h,z};
    int first=nv;
    rune(index,center,radius*.773f,true,color);
    if (lit) appleMaterial(first,0);
    int metal=nv;
    int segments=high ? 32 : 16;
    wheel((V){x,h,z+.012f},radius,.046f,segments,lit ? PEARL : BRONZE);
    if (high) {
        wheel(center,radius-.055f,.019f,segments,lit ? COPPER : SUNLIT);
        for (int i=0;i<16;++i) {
            float a=i*PI/8, r=radius-.022f;
            float dx=r*sinf(a),dy=r*cosf(a);
            limb((V){x+dx,h+dy,z+.014f},(V){x+dx,h+dy,z-.015f},
                 .027f,.021f,5,i%4 ? COPPER : SUNLIT);
        }
    }
    appleMaterial(metal,DFMetalwork);
    if (angle>0) for (int i=first;i<nv;++i) {
        float v=verts[i].y-h,w=verts[i].z-z;
        verts[i].y=h+v*c-w*s;
        verts[i].z=z+v*s+w*c;
    }
    if (!lit) return;
    dfFXLight(x,h+.18f,z,2.85f,MOONLIT,.72f+.06f*sinf(time*3.1f+index));
    if (cleared) return;
    // Keep the light paths to the door. Recess them in the floor as
    // the lock releases, below the flight of the player's projectiles.
    float low=1-close;
    V from={x,.052f+low*1.139f,z},to={0,.052f+low*4.198f,13.164f};
    int line=nv;
    dais(x,.037f,z,1.33f,.06f,segments,MOONLIT);
    limb(from,to,.021f,.021f,5,color);
    appleMaterial(line,0);
    float q=fmodf(time*.56f+index*.331f,1.f);
    dfFXFlare(from.x*(1-q),from.y+q*(to.y-from.y),z+q*(to.z-z),.129f,MOONLIT,.68f);
}
