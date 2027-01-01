// Hearthvale joinery. All lengths are in the wall's local coordinates.
// The inside edge of the jamb follows the doorhead all the way down to
// the step. The wood, setting bed and hardware each have their own depth.
#include "DFJoinery.h"
#include "DFHollows.h"
#include "thicket.h"
#include "DFInterior.h"
#include "DFPoseClock.h"
#include "DFWorldTap.h"
#include "DFSight.h"
#include <assert.h>

// Indices in the village house table, distinct from the six interiors.
enum {
    SugarDoor, KettleDoor=COTTAGE_HOUSE+1, TallaDoor, TorDoor,
    WatchDoor, PawDoor, LostDoor, ClockDoor, Fronts
};

enum {
    Recess=0x332139, Oak=0x774033, EndGrain=0x4a2831, Amber=0xffd27c,
    Wrought=0x33253a, Copper=0xc16932, Honey=0xedab51, Edge=0xffdc8d
};

typedef struct {
    float spring, rise;
    Color paint, hood;
    int boards, panes;
} Joinery;

static void plank(Wall w,float u,float y,float half,float h,float d,Color color,int tag) {
    int first=nv;
    panelAt(w,u,y,half,h,d,color);
    appleMaterial(first,tag);
}

// Continuous reveal and moulding. The lower corners seat on the same
// board as the bottom edge of the door.
static void doorFrame(Wall w,Joinery shape,bool gilded) {
    static const struct {float r,d;Color paint;} moulding[]={
        {0,.093f,0},{0,.165f,Recess},{.037f,.198f,0xb27649},
        {.074f,.191f,0x9b5830},{.097f,.163f,0x603132},
        {.171f,.165f,Oak},{.206f,.123f,0x9d5d3a},{.206f,.025f,EndGrain}
    };
    V last[COUNT(moulding)];
    V inside=pt(w,0,shape.spring-.14f,.069f);
    for (int j=-1;j<=17;++j) {
        float a=PI*clamp(j,0,16)/16;
        float x=cosf(a),y=sinf(a);
        V row[COUNT(moulding)];
        for (int k=0;k<COUNT(row);++k) {
            float r=moulding[k].r;
            float v=j<0 || j>16 ? .096f : shape.spring+(shape.rise+r)*y;
            row[k]=pt(w,x*(.671f+r),v,moulding[k].d);
            if (k && j>=0) {
                Color tint=gilded && k==3 ? Honey : moulding[k].paint;
                float key=(j==0 || j==17) ? .915f : .93f+.127f*y-.107f*x;
                int from=nv;
                quad(last[k-1],last[k],row[k],row[k-1],shade(tint,key));
                appleMaterial(from,gilded && k==3 ? DFMetalwork : j==0 || j==17 ? DFPost : DFBeam);
            }
        }
        if (j>0 && j<17) tri(inside,last[0],row[0],Recess);
        for (int k=0;k<COUNT(row);++k) last[k]=row[k];
    }
}

static float head(Joinery s,float x) {
    return s.spring+s.rise*sqrtf(fmaxf(0,1-x*x/(.692f*.692f)));
}

static void doorLeaf(Wall w,Joinery s) {
    float width=1.37f/s.boards;
    for (int j=0;j<s.boards;++j) {
        float lo=-.685f+j*width, hi=lo+width;
        float l=lo+.009f, r=hi-.009f;
        int first=nv;
        Color c=shade(s.paint,1+.057f*sinf(2.56f*j));
        V a=pt(w,l,.086f,.106f), b=pt(w,r,.086f,.106f);
        V d=pt(w,l,head(s,l),.106f), e=pt(w,r,head(s,r),.106f);
        V left=pt(w,lo,.086f,.084f), right=pt(w,hi,.086f,.084f);
        V cap=pt(w,lo,head(s,lo),.084f), end=pt(w,hi,head(s,hi),.084f);
        quad(a,b,e,d,c);
        quad(left,a,d,cap,shade(c,1.31f));
        quad(b,right,end,e,shade(c,.51f));
        appleMaterial(first,DFPost);
    }
}

// Hinges start on the jamb and taper onto the leaf. A pin through
// the round end and a narrow highlight keep the iron visible at dusk.
static void strap(Wall w,int side,float y,float reach,Color iron) {
    float x=side*.693f, end=x-side*reach;
    int first=nv;
    V a=pt(w,x,y-.068f,.132f), b=pt(w,x,y+.068f,.132f);
    V c=pt(w,end,y+.034f,.127f), d=pt(w,end,y-.034f,.127f);
    quad(a,b,c,d,iron);
    quad(b,c,pt(w,end,y+.046f,.118f),pt(w,x,y+.084f,.121f),shade(iron,1.82f));
    quad(d,a,pt(w,x,y-.077f,.112f),pt(w,end,y-.042f,.112f),Recess);
    tri(d,c,pt(w,end-side*.096f,y,.119f),iron);
    limb(pt(w,x,y-.116f,.195f),pt(w,x,y+.116f,.195f),.042f,.042f,6,Wrought);
    for (int j=0;j<3;++j) {
        float u=x-side*(.16f+.36f*j)*reach;
        disc(w,u,y,.023f,.139f,j==1 ? 0xac7750 : Honey);
    }
    appleMaterial(first,DFMetalwork);
}

// The locked cottage promises a keyhole in the shape of the village
// bell. The dark throat flares into a lip with a clapper below it.
static void bellLock(Wall w,float u) {
    static const float cast[][2]={
        {.812f,.045f},{.851f,.162f},{.905f,.155f},{.975f,.122f},
        {1.112f,.097f},{1.159f,.061f},{1.176f,.022f}
    };
    static const float slot[][2]={
        {.899f,.078f},{.933f,.078f},{.969f,.052f},
        {1.038f,.043f},{1.065f,.024f},{1.069f,.006f}
    };
    int first=nv;
    for (int i=0;i<COUNT(cast)-1;++i) {
        float a=cast[i][0],b=cast[i+1][0];
        for (int j=-1;j<=1;j+=2) {
            V p=pt(w,u+j*cast[i][1],a,.157f),q=pt(w,u+j*cast[i+1][1],b,.157f);
            quad(p,q,pt(w,u,b,.157f),pt(w,u,a,.157f),j>0 ? Honey : Edge);
            quad(p,q,pt(w,u+j*(cast[i+1][1]+.017f),b,.109f),
                 pt(w,u+j*(cast[i][1]+.017f),a,.109f),j>0 ? 0x75322c : Copper);
        }
    }
    for (int i=0;i<COUNT(slot)-1;++i) {
        float a=slot[i][0],b=slot[i+1][0],x=slot[i][1],z=slot[i+1][1];
        quad(pt(w,u-x,a,.165f),pt(w,u+x,a,.165f),pt(w,u+z,b,.165f),pt(w,u-z,b,.165f),Recess);
    }
    disc(w,u,.89f,.028f,.167f,Recess);
    disc(w,u,1.127f,.019f,.164f,Copper);
    appleMaterial(first,DFMetalwork);
}

static void pull(Wall w,int side,int style) {
    float u=side*.436f;
    int first=nv;
    if (style==COTTAGE_HOUSE) bellLock(w,u);
    else {
        disc(w,u,1.049f,.134f,.124f,Wrought);
        disc(w,u,1.049f,.106f,.138f,style==KettleDoor ? Copper : 0x866047);
    }
    float y=style==COTTAGE_HOUSE ? 1.316f : 1.049f;
    limb(pt(w,u,y,.111f),pt(w,u,y,.19f),.068f,.051f,7,0x905036);
    if (style==COTTAGE_HOUSE || style==KettleDoor) {
        V last=pt(w,u,y,.189f);
        for (int j=1;j<=12;++j) {
            float a=2*PI*j/12;
            float down=.092f*(1-cosf(a));
            V end=pt(w,u+.088f*sinf(a),y-.863f*down,.189f+.511f*down);
            linkBeam(last,end,.023f,.023f,5,j<6 ? Honey : Edge);
            last=end;
        }
    } else {
        limb(pt(w,u,y,.175f),pt(w,u,y,.226f),.056f,.079f,7,0xc17a42);
        disc(w,u,y,.063f,.227f,Honey);
    }
    appleMaterial(first,DFMetalwork);
}

// The house lights stay in the same opaque batch as the original
// glowing panes. A leaded spoke separates adjacent pieces of glass.
static V panePoint(Wall w,float y,float along,float across,float angle,float radius,float d) {
    return pt(w,along*radius*sinf(angle),y+across*radius*cosf(angle),d);
}

static void rose(Wall w,int style,int spokes,bool indoors) {
    bool painted=style==TorDoor;
    float y=1.801f, rx=style==WatchDoor ? .257f : .347f, ry=style==WatchDoor ? .437f : .341f;
    int n=style==WatchDoor ? 4 : 16;
    static const Color palette[]={0x67cae8,0xffb054,0xe57370,0xbcdc83};
    if (indoors) dfDoorLight(y,w.z+.145f,painted ? 0xc6dcdb : 0xffdc89);
    for (int i=0;i<n;++i) {
        float a=2*PI*i/n,b=2*PI*(i+1)/n;
        V inner=panePoint(w,y,rx,ry,a,.79f,.145f);
        V next=panePoint(w,y,rx,ry,b,.79f,.145f);
        int pane=nv;
        int wedge=indoors ? n-1-i : i;
        Color dye=painted ? palette[wedge/4] : wedge%4<2 ? Amber : 0xffe4a4;
        tri(pt(w,0,y,.134f),inner,next,dye);
        appleMaterial(pane,indoors ? DFBlownGlass : 0);
        float k=.934f+.163f*cosf(a);
        V e=panePoint(w,y,rx,ry,a,1,.194f), f=panePoint(w,y,rx,ry,b,1,.194f);
        quad(inner,e,f,next,shade(Oak,k));
        quad(e,panePoint(w,y,rx,ry,a,1.1f,.111f),panePoint(w,y,rx,ry,b,1.1f,.111f),f,
             shade(EndGrain,k));
        if (spokes && !(i%(n/spokes)))
            quad(pt(w,0,y,.168f),panePoint(w,y,rx,ry,a-.06f,.93f,.17f),
                 panePoint(w,y,rx,ry,a+.06f,.93f,.17f),
                 panePoint(w,y,rx,ry,a+PI/2,.091f,.168f),Wrought);
    }
    if (style==PawDoor) {
        disc(w,0,y-.074f,.117f,.157f,Oak);
        for (int j=-1;j<=1;++j) disc(w,j*.136f,y+.11f-.056f*j*j,.051f,.156f,Oak);
    } else disc(w,0,y,.058f,.177f,Honey);
}

static void fanlight(Wall w,int style,int panes,bool indoors) {
    float y=1.496f, half=style==KettleDoor ? .467f : .37f;
    float rise=style==TallaDoor ? .03f : style==LostDoor ? .447f : .312f;
    float high=style==TallaDoor ? .298f : style==LostDoor ? .163f : .421f;
    if (indoors)
        dfDoorLight(y+.5f*high+.333f*rise,w.z+.149f,style==LostDoor ? 0xc1e6ce : 0xffcf84);
    plank(w,0,y-.064f,half+.065f,high+.105f,.131f,EndGrain,DFBeam);
    for (int j=0;j<panes;++j) {
        float u=2.f*j/panes-1,v=2.f*(j+1)/panes-1;
        float x=u*half,z=v*half;
        float a=y+high+rise*(1-u*u),b=y+high+rise*(1-v*v);
        int first=nv;
        int stripe=indoors ? panes-1-j : j;
        Color dye=stripe%2 ? (style==LostDoor ? 0x8ee4ce : 0xffbc66) : 0xffde91;
        quad(pt(w,x,y,.149f),pt(w,z,y,.149f),pt(w,z,b,.149f),pt(w,x,a,.149f),dye);
        appleMaterial(first,indoors ? DFBlownGlass : 0);
        quad(pt(w,x,a-.016f,.173f),pt(w,z,b-.016f,.173f),
             pt(w,z,b+.058f,.173f),pt(w,x,a+.058f,.173f),shade(Oak,1.17f+.18f*v));
        plank(w,x,y-.027f,j ? .017f : .038f,a-y+.046f,.181f,Wrought,DFPost);
    }
    plank(w,half,y-.027f,.038f,high+.046f,.181f,Wrought,DFPost);
    plank(w,0,y-.089f,half+.09f,.095f,.188f,Oak,DFBeam);
    if (style==KettleDoor) plank(w,0,y+.337f,half,.04f,.185f,EndGrain,DFBeam);
}

// The village's light list already reserves this spot. Enclose that
// light in amber glass and carry its weight back to the wall with iron.
static void lantern(Wall w,int sides) {
    V p=pt(w,1.08f,1.91f,.429f);
    int first=nv;
    taper(p.x,p.y-.19f,p.z,.126f,.166f,.369f,sides,0xffce71);
    appleMaterial(first,0);
    first=nv;
    taper(p.x,p.y-.317f,p.z,.038f,.154f,.136f,sides,Wrought);
    taper(p.x,p.y-.204f,p.z,.156f,.153f,.048f,sides,Honey);
    taper(p.x,p.y+.142f,p.z,.173f,.18f,.056f,sides,Copper);
    taper(p.x,p.y+.188f,p.z,.21f,.055f,.146f,sides,Wrought);
    for (int j=0;j<sides;++j) {
        float a=j*(2*PI/sides);
        V low={p.x+.126f*sinf(a),p.y-.181f,p.z+.126f*cosf(a)};
        V high={p.x+.166f*sinf(a),p.y+.169f,p.z+.166f*cosf(a)};
        linkBeam(low,high,.016f,.018f,4,Wrought);
    }
    V end=pt(w,1.08f,2.352f,.43f);
    limb(pt(w,1.08f,2.327f,.029f),end,.046f,.039f,5,Wrought);
    limb(pt(w,1.08f,2.186f,.026f),pt(w,1.08f,2.333f,.263f),.028f,.024f,4,Wrought);
    limb(pt(w,1.08f,2.215f,.429f),end,.043f,.024f,5,Oak);
    appleMaterial(first,DFMetalwork);
}

// A pair of knee braces carries the verge. Build each shingle from
// the wall to the verge so the drip edge remains solid seen from below.
static void hood(Wall w,int style,Color color) {
    float reach=style==KettleDoor ? .928f : style==COTTAGE_HOUSE ? .642f : .552f;
    float peak=style==KettleDoor ? 3.254f : style==TorDoor ? 2.912f :
               style==TallaDoor || style==ClockDoor ? 2.813f : 3.031f;
    float width=style==KettleDoor ? 1.281f : 1.145f;
    for (int side=-1;side<=1;side+=2) {
        float edge=width*side;
        int first=nv;
        V a=pt(w,0,peak,.02f), b=pt(w,edge,2.61f,.02f);
        V c=pt(w,edge,2.61f,reach), d=pt(w,0,peak,reach);
        quad(a,b,c,d,EndGrain);
        quad(d,c,pt(w,edge,2.491f,reach),pt(w,0,peak-.119f,reach),Oak);
        quad(pt(w,0,peak-.119f,.02f),pt(w,edge,2.491f,.02f),
             pt(w,edge,2.491f,reach),pt(w,0,peak-.119f,reach),Recess);
        quad(b,c,pt(w,edge,2.491f,reach),pt(w,edge,2.491f,.02f),EndGrain);
        float x=side*.818f;
        limb(pt(w,x,2.141f,.121f),pt(w,x,2.536f,reach-.112f),.067f,.089f,5,Oak);
        limb(pt(w,x,2.58f,.018f),pt(w,x,2.58f,reach+.047f),.126f,.112f,6,EndGrain);
        appleMaterial(first,DFBeam);
        first=nv;
        int courses=style==KettleDoor ? 5 : 4;
        for (int i=0;i<courses;++i) {
            float l=(float)i/courses,r=(i+1.f)/courses;
            float y=peak-(peak-2.61f)*l,z=peak-(peak-2.61f)*r;
            float left=edge*l, right=edge*r+.045f*side;
            float lip=reach+.053f+.018f*(i%2);
            Color slate=shade(color,(side>0 ? 1.114f : .913f)-i*.024f);
            V high=pt(w,left,y+.031f,lip), low=pt(w,right,z+.054f,lip);
            V toe=pt(w,right,z+.054f,.015f);
            V cut=pt(w,right,z+.004f,lip);
            quad(pt(w,left,y+.031f,.015f),toe,low,high,slate);
            quad(toe,low,cut,pt(w,right,z+.004f,.015f),shade(slate,.624f));
            quad(high,low,cut,pt(w,left,y-.037f,lip),shade(slate,1.289f));
            quad(pt(w,left,y-.037f,lip),cut,pt(w,right,z+.004f,reach),
                 pt(w,left,y-.037f,reach),Recess);
        }
        appleMaterial(first,DFRoofZ);
    }
    limb(pt(w,0,peak+.053f,.009f),pt(w,0,peak+.053f,reach+.08f),
         .085f,.083f,7,shade(color,.891f));
}

// Leave the owl over the High Watch in the clear. The nine stones
// are cut to the same curve as the jamb, with a deeper central key.
static void owlArch(Wall w,Joinery s) {
    int first=nv;
    for (int i=0;i<9;++i) {
        float from=PI*(i+.017f)/9, to=PI*(i+.983f)/9;
        float depth=i==4 ? .289f : .229f+.016f*(i%2);
        float top=s.rise+(i==4 ? .274f : .242f);
        V lo=pt(w,.776f*cosf(from),s.spring+(s.rise+.105f)*sinf(from),depth);
        V hi=pt(w,.776f*cosf(to),s.spring+(s.rise+.105f)*sinf(to),depth);
        V a=pt(w,.954f*cosf(from),s.spring+top*sinf(from),depth);
        V b=pt(w,.954f*cosf(to),s.spring+top*sinf(to),depth);
        Color stone=i==4 ? 0xffc477 : (i&1) ? 0xc39270 : 0xb88463;
        quad(lo,hi,b,a,stone);
        quad(lo,hi,pt(w,.774f*cosf(to),s.spring+(s.rise+.102f)*sinf(to),.148f),
             pt(w,.774f*cosf(from),s.spring+(s.rise+.102f)*sinf(from),.148f),
             shade(stone,.515f));
        quad(a,b,pt(w,.975f*cosf(to),s.spring+top*sinf(to),.024f),
             pt(w,.975f*cosf(from),s.spring+top*sinf(from),.024f),
             shade(stone,1.16f));
    }
    for (int side=-1;side<=1;side+=2) {
        V foot=pt(w,side*.856f,.11f,.096f);
        taper(foot.x,foot.y,foot.z,.137f,.118f,.24f,8,0xb98761);
        taper(foot.x,foot.y+.24f,foot.z,.103f,.093f,1.558f,8,0xad7d5f);
        taper(foot.x,w.y+1.901f,foot.z,.109f,.15f,s.spring-1.901f,8,0xdeab78);
    }
    appleMaterial(first,DFStone);
}

// A flagstone with a worn brass-colored bevel. The foundation reaches
// below the lowest corner even on the slope by the Sleepy Paw.
static void flagstone(Wall w,float high,float reach,float half,float below) {
    const float corner[][2]={
        {-1.012f,.023f},{-1.012f,.438f},{-.924f,.535f},{-.718f,.571f},
        {.739f,.562f},{.951f,.518f},{1.008f,.426f},{1.008f,.023f}
    };
    for (int i=1;i<COUNT(corner);++i) {
        float x=half*corner[i-1][0],y=reach*corner[i-1][1];
        float u=half*corner[i][0],z=reach*corner[i][1];
        V a=pt(w,.95f*x,high,y*.94f), b=pt(w,.95f*u,high,z*.94f);
        V l=pt(w,x,high-.046f,y), r=pt(w,u,high-.046f,z);
        quad(l,r,pt(w,u,below,z),pt(w,x,below,y),i%3 ? 0x665562 : 0x685963);
        quad(l,r,b,a,i%2 ? 0xb99e85 : 0xb59a81);
        tri(a,b,pt(w,0,high,.02162f*reach),0x9b8b80);
    }
}

// The terrain height at the wall differs by up to half a meter across
// a single door. Work up from the low corner. The high tread stays
// against the wall, behind the normal walking boundary.
static float doorstep(Wall w) {
    float low=0,high=0;
    for (int i=-1;i<=1;++i) for (int j=0;j<3;++j) {
        V p=pt(w,i,0,j*.31f);
        float y=ground(p.x,p.z)-w.y;
        low=fminf(low,y);
        high=fmaxf(high,y);
    }
    float top=fmaxf(.102f,high+.047f);
    int first=nv;
    if (top-low>.23f) {
        flagstone(w,top,.49f,.98f,top-.222f);
        flagstone(w,top-.178f,.81f,1.031f,low-.119f);
        if (top-low>.41f) flagstone(w,top-.342f,1.113f,1.095f,low-.134f);
    } else flagstone(w,top,1,1,low-.119f);
    appleMaterial(first,DFStonePath);
    return top;
}

// Both the cell mesh and the nearby blades use this clearing. Test it
// after taking the normal random draws so the rest of the lane is stable.
bool dfOnDoorstep(float x,float z) {
    if (x < -25 || x > 28 || z < -24 || z > 15) return false;
    for (int i=0;i<nhouses;i++) {
        House h=houses[i];
        float depth=h.z-h.d-z;
        if (depth>-.2f && depth<1.09f && fabsf(x-h.x)<1.23f) return true;
    }
    return false;
}

static void fittedDoor(Wall w,int style,Color cottage,Color roof,bool indoors) {
    // Hillside and the Copper Kettle have a brass reveal and a loose
    // ring pull. The remaining trades borrow colors from their signs.
    static const Joinery fronts[]={
        [SugarDoor]     = {2.009f,.364f,0x9d424e,0xa44639,7,4},
        [COTTAGE_HOUSE] = {1.987f,.526f,0,       0x305a70,7,4},
        [KettleDoor]    = {2.071f,.474f,0x97422b,0x7d353d,9,4},
        [TallaDoor]     = {2.137f,.101f,0x785042,0x404963,5,4},
        [TorDoor]       = {1.961f,.448f,0x467573,0x2d6275,7,8},
        [WatchDoor]     = {2.061f,.292f,0x72353b,0,       6,2},
        [PawDoor]       = {1.936f,.547f,0x91613a,0x45557a,6,0},
        [LostDoor]      = {1.927f,.593f,0x2d6760,0x9e463d,7,6},
        [ClockDoor]     = {2.239f,.079f,0x4c5765,0x496586,8,8}
    };
    assert(COUNT(fronts)==Fronts && style>=0 && style<Fronts);
    Joinery s=fronts[style];
    if (style==COTTAGE_HOUSE) { s.paint=cottage; s.hood=roof; }
    float sill=indoors ? .098f : doorstep(w);
    doorLeaf(w,s);
    doorFrame(w,s,style==COTTAGE_HOUSE || style==KettleDoor);
    if (style==KettleDoor || style==TallaDoor || style==LostDoor) fanlight(w,style,s.panes,indoors);
    else rose(w,style,s.panes,indoors);
    int hinge=style==SugarDoor || style==TorDoor || style==LostDoor ? 1 : -1;
    // The depth axis flips on the way back. Follow the actual hinge and
    // handle through the wood, and read the painted glass in reverse.
    if (indoors) hinge=-hinge;
    strap(w,hinge,.359f+.54f*sill,style==TallaDoor ? .994f : .566f,Wrought);
    strap(w,hinge,style==KettleDoor ? 1.256f : 1.909f,style==KettleDoor ? .477f : .205f,Wrought);
    if (style==TallaDoor) strap(w,hinge,1.255f,.647f,Wrought);
    pull(w,-hinge,style);
    if (indoors) return;
    if (style==WatchDoor) owlArch(w,s);
    else hood(w,style,s.hood);
    lantern(w,style==TallaDoor || style==WatchDoor ? 4 : 6);
}

void dfVillageDoor(Wall w,int style,Color cottage,Color roof) {
    fittedDoor(w,style,cottage,roof,false);
}

static V runnerPoint(Wall w,const float corner[2],float scale) {
    return pt(w,scale*corner[0],.019f-.014f*scale,.927f+scale*corner[1]);
}

// The walking surface stays at floor height. The raised saddle and
// bevel sit against the wall, under the jambs and behind the mat.
static void saddle(Wall w,Color trim,Color panel) {
    int first=nv;
    // The threshold follows the unperturbed floor exactly. Close the
    // bevel at both ends so the lip has thickness seen along the wall.
    V left=pt(w,-.951f,.098f,.278f),right=pt(w,.951f,.098f,.278f);
    V a=pt(w,-.951f,0,.414f),b=pt(w,.951f,0,.414f);
    quad(pt(w,-.951f,.098f,-.093f),pt(w,.951f,.098f,-.093f),right,left,Oak);
    quad(left,right,b,a,0xb9723b);
    for (int side=-1;side<=1;side+=2) {
        float edge=.951f*side;
        V top=pt(w,edge,.098f,.278f),base=pt(w,edge,0,.278f);
        quad(base,top,pt(w,edge,.098f,-.093f),pt(w,edge,0,-.093f),EndGrain);
        tri(base,top,pt(w,edge,0,.414f),Oak);
        float x=.796f*side;
        box3(x,.091f,w.z+.097f,.123f,.162f,.134f,EndGrain);
        box3(x,.241f,w.z+.092f,.129f,.049f,.15f,trim);
    }
    appleMaterial(first,DFBeam);
    // A hand-bound runner with clipped corners and two pinstripes.
    static const float border[][2]={
        {-.8f,-.485f},{-.924f,-.384f},{-.924f,.384f},{-.8f,.485f},
        {.8f,.485f},{.924f,.384f},{.924f,-.384f},{.8f,-.485f}
    };
    const float scale[]={1,.933f,.901f,.784f,.761f};
    Color dyes[]={shade(panel,.54f),trim,shade(panel,.787f),trim,shade(panel,.92f)};
    first=nv;
    for (int i=0;i<COUNT(border);++i) {
        int j=(i+1)%COUNT(border);
        V l=runnerPoint(w,border[i],scale[0]),r=runnerPoint(w,border[j],scale[0]);
        for (int k=1;k<COUNT(scale);++k) {
            V p=runnerPoint(w,border[i],scale[k]),q=runnerPoint(w,border[j],scale[k]);
            quad(l,r,q,p,dyes[k-1]);
            l=p;
            r=q;
        }
        tri(l,r,runnerPoint(w,border[i],0),dyes[COUNT(dyes)-1]);
    }
    appleMaterial(first,DFRug);
}

void dfInsideDoor(int house,float depth,Color trim,Color panel) {
    static const int fronts[]={
        [SWEET_HOUSE]=SugarDoor,[TALLA_HOUSE]=TallaDoor,[TOR_HOUSE]=TorDoor,
        [CAT_HOUSE]=PawDoor,[LOST_HOUSE]=LostDoor,[CLOCK_HOUSE]=ClockDoor
    };
    assert(COUNT(fronts)==HOUSEHOLDS && house>=0 && house<HOUSEHOLDS);
    Wall w={0,0,.118f-depth,0,1,1};
    fittedDoor(w,fronts[house],0,0,true);
    saddle(w,trim,panel);
}

static const Color doorPaint[LAIR_PROPS]={0xb84a42,0x3f7f8a,0xd29a3c};

// The posts that stop the traveler are .85 m either side of center.
static void corrieFrame(int index) {
    Point p=hollowProps[THE_DRAUGHT][index];
    Color paint=doorPaint[index];
    for (int side=-1;side<=1;side+=2) {
        float x=p.x+side*.85f;
        int first=nv;
        taper(x,0,p.z,.134f,.109f,2.31f,8,Oak);
        appleMaterial(first,DFPost);
        first=nv;
        taper(x,0,p.z,.16f,.15f,.24f,8,Wrought);
        taper(x,.22f,p.z,.161f,.161f,.036f,8,Copper);
        taper(x,2.1f,p.z,.147f,.147f,.083f,8,shade(paint,.73f));
        appleMaterial(first,DFMetalwork);
    }
    int first=nv;
    box3(p.x,2.19f,p.z,1.048f,.182f,.116f,Oak);
    box3(p.x,2.36f,p.z,1.1f,.068f,.148f,shade(paint,.86f));
    appleMaterial(first,DFBeam);
    first=nv;
    limb((V){p.x-1.08f,2.414f,p.z},(V){p.x+1.065f,2.43f,p.z},.138f,.091f,8,0xdceaff);
    appleMaterial(first,DFWindSnow);
    for (int side=-1;side<=1;side+=2) {
        Wall w={p.x,0,p.z,0,side,1.05f};
        plank(w,0,2.225f,.632f,.106f,.118f,shade(paint,.79f),DFBeam);
        for (int k=0;k<=index;k++) {
            float u=(k-.5f*index)*.187f;
            disc(w,u,2.278f,.042f,.13f,Honey);
        }
    }
}

#if defined(DF_REPLAY_AUDIT)
struct DFDoorTrace dfDoorTrace;
#endif

static float swing(int left,int i,float time) {
    float open=left>0 ? clamp(1-left/14.f,0,1) : 1;
    return open*(1.35f+.12f*sinf(time*1.6f+2*i));
}

void dfCorrieDoor(const Game *g,int index) {
    Point p=hollowProps[THE_DRAUGHT][index];
    const Game *prior=dfPriorPlay(g);
    float a=swing(g->hollow.door[index],index,g->poseTime*DT);
    if (prior) {
        // The leaf hits the jamb on the original sound and stun tick.
        // At high refresh the preceding half frame is still in flight.
        float from=swing(prior->hollow.door[index],index,prior->poseTime*DT);
        a+=(from-a)*appleDisplay.poseBack;
    }
    float c=cosf(a),s=sinf(a);
    Color paint=doorPaint[index];
    Wall w={p.x-.72f+.71f*c,0,p.z+.71f*s,s,-c,.71f};
    DFSight sight=dfSightGroup();
    if (!g->opt.firstPerson && dist(eye.x-p.x,eye.z-p.z)<8) {
        // Check both narrow posts and the swept, full-height face.
        // At the middle of an open doorway the gap is already clear.
        for (int side=-1;side<=1;side+=2) {
            V post={p.x+side*.85f,2.47f,p.z};
            int level=dfSightLevel(g,post,.16f);
            if (level<sight.level) sight.level=level;
        }
        for (int i=-2;i<=2;++i) {
            int level=dfSightLevel(g,pt(w,i*.31f,2.17f,0),.175f);
            if (level<sight.level) sight.level=level;
        }
    }
    // Keep an occluding surface for picking. A hidden or latched door
    // cannot be an action even if the simulation still reports its site.
    int site=sight.level>=8 && !g->hollow.door[index] ? HOLLOW_DOOR+index : -1;
    dfWorldDoor(site,(V){w.x,.04f,w.z},(Point){c,s},1.42f,.12f,2.12f);
    corrieFrame(index);
#if defined(DF_REPLAY_AUDIT)
    int start=nv;
    if (!index) {
        dfDoorTrace.pivot=pt(w,-.71f,1.05f,0);
        dfDoorTrace.angle=a;
        dfDoorTrace.coverage=sight.level;
    }
#endif
    // The reveal, inset boards, hinges and both knobs share one pivot.
    for (int side=1;side>=-1;side-=2) {
        if (side<0) { w.nx=-s; w.nz=c; }
        V bottom=pt(w,.71f,.04f,-.04f), edge=pt(w,.71f,.04f,.04f);
        quad(bottom,edge,pt(w,.71f,2.16f,.04f),pt(w,.71f,2.16f,-.04f),EndGrain);
        if (side>0)
            quad(pt(w,-.71f,2.16f,-.04f),pt(w,.71f,2.16f,-.04f),
                 pt(w,.71f,2.16f,.04f),pt(w,-.71f,2.16f,.04f),Oak);
        panelAt(w,0,.04f,.71f,2.12f,.04f,shade(paint,.52f));
        int boards=5+index;
        float span=1.39f/boards;
        for (int k=0;k<boards;k++) {
            float u=(k-.5f*(boards-1))*span;
            panelAt(w,u,.06f,.5f*span-.007f,2.08f,.046f,shade(paint,.91f+.046f*(k*7%5)));
            panelAt(w,u-.5f*span+.011f,.071f,.005f,2.06f,.047f,shade(paint,1.29f));
        }
        for (int k=-1;k<=1;k+=2) {
            panelAt(w,.622f*k,.062f,.071f,2.075f,.052f,shade(paint,.79f));
            float y=1.1f+.814f*k;
            panelAt(w,0,y-.118f,.70f,.195f,.058f,shade(paint,.64f));
            panelAt(w,0,y-.09f,.7f,.174f,.061f,shade(paint,1.05f));
            panelAt(w,0,y+.084f,.69f,.016f,.062f,shade(paint,1.34f));
            Wall fitting=w;
            fitting.x-=.063f*w.nx; fitting.z-=.063f*w.nz;
            strap(fitting,-side,y,.445f,Wrought);
            // Fasten the knuckle to the strap at the pivot.
            limb(pt(w,-side*.693f,y,.056f),pt(w,-side*.693f,y,.132f),.036f,.036f,5,Wrought);
        }
        float u=.49f*side;
        int first=nv;
        disc(w,u,1.05f,.113f,.05f,Wrought);
        limb(pt(w,u,1.05f,.049f),pt(w,u,1.05f,.095f),.069f,.037f,8,Copper);
        V knob=pt(w,u,1.05f,.136f);
        limb(pt(w,u,1.05f,.093f),knob,.069f,.061f,9,Honey);
#if defined(DF_REPLAY_AUDIT)
        if (!index) {
            if (side>0) dfDoorTrace.knob=knob;
            dfDoorTrace.faces=(nv-start)/3;
        }
#endif
        appleMaterial(first,DFMetalwork);
    }
    dfSightEnd(sight);
}

// The Draught has tried sixteen other doors. They have no jambs,
// hinges to the ground or matching numbers like the three in play.
void dfDiscardedDoor(float x,float z,int index,Color paint) {
    float sign=x>0 ? -1 : 1;
    float h=1.61f+.11f*(index*11%5), a=.434f+.042f*(index*3%4);
    Wall w={x,0,z,sign,0,a};
    Color wood=blend(paint,Oak,.29f);
    int first=nv;
    box3(x,0,z,.069f,h,a,shade(wood,.64f));
    int boards=4+index%3;
    for (int k=0;k<boards;k++) {
        float u=((k+.5f)*2/boards-1)*a;
        panelAt(w,u,.02f,a/boards-.007f,h-.03f,.078f,shade(wood,.87f+.043f*((index+k*7)%5)));
    }
    for (int k=0;k<2;k++) {
        float y=k ? h-.3f : .17f;
        panelAt(w,0,y,a-.03f,.13f,.085f,shade(wood,.71f));
        panelAt(w,0,y+.13f,a-.03f,.024f,.091f,shade(wood,1.17f));
    }
    appleMaterial(first,DFBeam);
    if (!(index%3)) {
        plank(w,0,h-.76f,.213f,.355f,.087f,Oak,DFBeam);
        for (int k=-1;k<=1;k+=2)
            plank(w,.092f*k,h-.726f,.076f,.29f,.09f,0x496277,DFBlownGlass);
    }
    first=nv;
    float u=(index%4>1 ? 1 : -1)*(a-.127f);
    float y=.494f*h;
    panelAt(w,u,y-.09f,.051f,.187f,.086f,Wrought);
    limb(pt(w,u,y,.083f),pt(w,u,y,.161f),.032f,.055f,6,Honey);
    appleMaterial(first,DFMetalwork);
    first=nv;
    limb(pt(w,-a-.02f,h-.005f,0),pt(w,a+.025f,h+.011f,.014f),.12f,.081f,6,0xcbdaf0);
    appleMaterial(first,DFWindSnow);
}

void dfFrozenBasket(void) {
    V at=dfHollowFindAt(THE_DRAUGHT);
    Wall w={at.x,0,at.z,0,-1,.51f};
    float x=w.x,z=w.z;
    int first=nv;
    box3(x,0,z,.48f,.087f,.334f,0x76452f);
    box3(x,.087f,z,.466f,.012f,.31f,0x883332);
    for (int k=-1;k<=1;k+=2) {
        box3(x+.462f*k,.08f,z,.022f,.275f,.334f,0x76452f);
        box3(x,.08f,z+.309f*k,.458f,.275f,.022f,0x76452f);
    }
    for (int row=0;row<7;row++) {
        Color reed=row%2 ? 0xaf7340 : 0xc98d4b;
        for (int k=-1;k<=1;k+=2) {
            box3(x,.042f+row*.045f,z+.331f*k,.492f,.033f,.015f,reed);
            box3(x+.475f*k,.042f+row*.045f,z,.017f,.033f,.319f,reed);
        }
    }
    for (int k=-1;k<=1;k+=2) {
        for (int j=-1;j<=1;j+=2)
            box3(x+k*.32f,.019f,z+.336f*j,.038f,.329f,.021f,0x74412c);
        box3(x+k*.32f,.135f,z-.362f,.042f,.067f,.012f,Honey);
    }
    box3(x,.35f,z+.171f,.513f,.075f,.194f,Oak);
    V last=pt(w,-.42f,.36f,-.043f);
    for (int j=1;j<=12;j++) {
        float a=PI*j/12;
        V here=pt(w,-.42f*cosf(a),.36f+.454f*sinf(a),-.043f-.046f*sinf(a));
        limb(last,here,.036f,.036f,7,j>=5 && j<=8 ? 0x563833 : 0xbe804b);
        last=here;
    }
    appleMaterial(first,DFCarving);
    first=nv;
    limb(pt(w,-.47f,.417f,-.18f),pt(w,.481f,.42f,-.179f),.102f,.077f,7,0xb6cde9);
    appleMaterial(first,DFWindSnow);
    // A corner of the note under the rim, held by the red seal.
    panelAt(w,0,.133f,.139f,.23f,.368f,0xffe3ab);
    disc(w,0,.31f,.058f,.38f,0xa43e32);
}
