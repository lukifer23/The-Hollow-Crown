#include "DFKittens.h"
#include "DFHearth.h"
#include "DFMaterials.h"
#include "joinery.h"
#include "pelt.h"

// There is one place for each guest. Cuckoo has claimed the chair.
// A visitor to the cottage does not also sleep or play here.
typedef struct {
    float floor, sleep, sit, air, bat, watch, yaw, pitch;
} Attitude;
typedef struct {
    DFPaws paws;
    Attitude last, now;
    int lane,progress;
    bool here;
} Guest;
typedef struct {
    int slot,tick,away,elapsed,travel;
    bool valid,home;
    DFCatToy toy,prior;
    Guest cat[KITTENS];
} Hotel;
static Hotel hotel;
#ifdef DF_REPLAY_AUDIT
DFHotelTrace dfHotelTrace;
V dfHotelPosition(int who,float *bat) {
    Guest *guest=hotel.cat+who;
    Point p=guest->paws.now.center;
    *bat=guest->now.bat;
    return (V){p.x,guest->now.floor,p.z};
}
#endif

static float mix(float a,float b,float t) { return a+(b-a)*t; }
static float smooth(float lo,float hi,float x) {
    float t=clamp((x-lo)/(hi-lo),0,1);
    return t*t*(3-2*t);
}
static float toward(float a,float b,float rate) { return a+clamp(b-a,-rate,rate); }
static float turn(float a,float b,float rate) {
    return remainderf(a+clamp(remainderf(b-a,2*PI),-rate,rate),2*PI);
}

static const int BedLeap=22, Chase=144;
enum { Beat=33, Circle=4*Beat };
static const Point ring[4]={{-2.474f,-2.88f},{-1.907f,-3.484f},
                            {-1.061f,-3.13f},{-1.543f,-2.386f}};
static const int delay[]={8,21,8,23};
static const int arrive[]={88,109,121,131};
static const Point center={-1.731f,-2.972f};
const V dfCatPot={-2.2f,.378f,-3.9f};

// Measure from the clock of the toy. Waving a second time extends
// the game, even while the kittens are already on their way back.
static float beat(int elapsed,int lane) {
    return remainderf(elapsed-(Chase+Beat/2+lane*Beat),Circle);
}
static DFCatToy feather(int travel,int elapsed) {
    float active=smooth(0,27,travel);
    float angle=2*PI*(elapsed-Chase-Beat/2)/(float)Circle;
    float reach=.284f+.116f*sinf(angle*2+.973f);
    float low=.258f*smooth((float)Beat*.54f,0,fabsf(remainderf((float)(elapsed-Chase-Beat/2),Beat)));
    // The slant of the reed carries the string out over the floor.
    // Keep its foot in the pot and let the tassel lag the free end.
    V rest={-1.95f,1.438f,-3.75f};
    V end={center.x-reach*cosf(angle+.244f),1.326f+.084f*sinf(angle*2.0f),
           center.z-reach*sinf(angle+.244f)};
    V tip={center.x-.286f*cosf(angle),.952f-low,center.z-.286f*sinf(angle)};
    // A brief pause at each paw and a flick after the touch. During
    // that beat guide the downy gold vane across the leading toe.
    const float window=(float)Beat*.48f;
    for (int lane=0;lane<4;lane++) {
        float delta=beat(elapsed,lane);
        if (fabsf(delta)>=window) continue;
        Point p=ring[lane];
        float dx=center.x-p.x,dz=center.z-p.z,len=dist(dx,dz);
        float side=lane%2 ? -.042f : .042f;
        float push=.22f+.259f/len;
        V tassel={p.x+push*dx+side*dz/len-.026f,.731f,
                  p.z+push*dz-side*dx/len-.041f};
        float u=smooth(window,2,fabsf(delta))*smooth(Chase-12,Chase,travel);
        tip=between3(tip,tassel,u);
        tip.y+=.137f*u*smooth(0,6,delta);
    }
    return (DFCatToy){between3(rest,end,active),between3((V){rest.x,1.299f,rest.z},tip,active)};
}

// Clear the lip before dropping from the high row. Two lanes pass
// inside the armchair, two peel off across the rug. The same path
// leads home after the last jump. It is independent of display rate.
static V approach(V bed,int lane,float time,float *air) {

    float t=time-delay[lane];
    if (t<=0) return bed;
    // The end basket borders the red armchair. Land on its open side.
    V chest={-4.88f,0,bed.z<0 ? (lane ? .147f : -.714f) : bed.z-.273f};
    if (t<BedLeap) {
        float u=t/BedLeap;
        V p=between3(bed,chest,u);
        p.y+=1.35f*u*(1-u);
        *air=smooth(0,.24f,u)*smooth(1,.75f,u);
        return p;
    }
    float u=clamp((time-delay[lane]-BedLeap)/(arrive[lane]-BedLeap-delay[lane]),0,1);
    V end={ring[lane].x,0,ring[lane].z};
    float outer=lane<2 ? -2.21f : lane==2 ? -.15f : .673f;
    V a={mix(chest.x,outer,.538f),0,mix(chest.z,end.z,.135f)};
    V b={outer,0,end.z+(lane==1 ? 1.81f : lane==3 ? .11f : 1.24f)};
    V mid=between3(a,b,u);
    return between3(between3(between3(chest,a,u),mid,u),between3(mid,between3(b,end,u),u),u);
}

// Look two steps ahead and check the landing before leaving the shelf.
// A blocked hunter watches from the last safe point. When the traveler
// moves, resume there without jumping to the other side of their boots.
static int advanceLane(const Game *g,const Guest *guest,V bed,int lane,int travel) {
    int at=guest->progress;
    if (at>=travel) return travel;
    int next=at+1;
    if (next<delay[lane]) return next;
    int landing=delay[lane]+BedLeap;
    if (next>delay[lane] && next<landing) return next;
    float air=0;
    // Before merging beside a chair, check that the whole narrow
    // stretch is free. Otherwise the cat behind can run into a
    // companion waiting in that stretch. Keep clear of both lanes.
    static const int corner[]={41,59,65,78};
    if (next==corner[lane]) {
        for (int t=next;t<arrive[lane];t+=3) {
            V point=approach(bed,lane,t,&air);
            if (dist(g->p.x-point.x,g->p.z-point.z)<.478f) return at;
        }
    }
    for (int step=0;step<=2;step++) {
        int t=(next==delay[lane] ? landing : next)+step;
        V point=approach(bed,lane,t,&air);
        if (dist(g->p.x-point.x,g->p.z-point.z)<.468f) return at;
    }
    return next;
}

static void advanceGuest(Hotel *h,const Game *g,int who,bool next) {
    Guest *guest=h->cat+who;
    bool linked=next && guest->here;
    guest->here=(g->p.homes&CATS_HOME) && who!=h->away;
    if (!guest->here) {
        guest->lane=-1;
        guest->progress=0;
        return;
    }
    int lane=guest->lane;
    // The four regular hunters keep their places throughout a wave.
    // Humbug fills one vacancy. Changing the cottage guest during
    // play must never pull a new sleeper across the room in one tick.
    if (!h->travel || !linked) {
        // Keep basket order, even with a gap. Crossing three paths
        // to fill the farthest vacancy put Humbug through Crumb.
        int ahead=h->away>=1 && h->away<=4 && who<h->away;
        lane=who==5 ? -1 : who-1+ahead;
        if (!linked && next && h->travel) lane=-1;
        guest->lane=lane;
    }
    V bed=who==5 ? dfKittenChair() : dfKittenBed(who);
    V place=bed;
    DFPaws *paw=&guest->paws;
    Attitude a={0};
    float heading=who==5 ? PI+.3f : PI*.5f+.183f*who;
    int look=(h->tick/552)%5;
    if (look==h->away) look=(look+1)%5;
    bool watching=who==look;
    float play=smooth(0,12,h->travel);
    if (who==5) heading-=play*1.412f; // Peek across the arm of the chair.
    float up=0;
    if (lane>=0) {

        int time=linked ? advanceLane(g,guest,bed,lane,h->travel) : h->travel;
        guest->progress=time;
        float t=time-delay[lane];
        up=smooth(-7,4,t);
        place=approach(bed,lane,time,&a.air);
        if (t>0) {
            float strike=beat(h->elapsed,lane);
            float arc=clamp(1-strike*strike/132.25f,0,1)*smooth(Chase-8,Chase,time);
            V reach={mix(place.x,center.x,.22f),0,mix(place.z,center.z,.22f)};
            arc*=smooth(.431f,.49f,dist(g->p.x-reach.x,g->p.z-reach.z));
            a.bat=smooth(.02f,.984f,arc);
            a.air=fmaxf(a.air,smooth(0,.45f,arc));
            place.y+=.241f*arc;
            place.x+=.22f*(center.x-place.x)*arc;
            place.z+=.22f*(center.z-place.z)*arc;
            // Turn towards the next step, not the position just passed.
            bool returning=g->household.feather<=time;
            float dummy=0;
            V ahead=approach(bed,lane,time+(returning ? -9 : 5),&dummy);
            float dx=ahead.x-place.x,dz=ahead.z-place.z;
            if (arc>0 || dist(dx,dz)<.013f) {
                dx=center.x-place.x;
                dz=center.z-place.z;
            }
            heading=atan2f(dx,dz);
        }
    }
    float sleep=(1-play)*!watching;
    float sit=(1-up)*(1-sleep);
    a.sleep=linked ? toward(guest->now.sleep,sleep,.061f) : sleep;
    a.sit=linked ? toward(guest->now.sit,sit,.081f) : sit;
    a.sit=fminf(a.sit,1-a.sleep);
    a.floor=place.y;
    float yaw=linked ? turn(paw->now.yaw,heading,.201f) : heading;
    a.watch=play;
    V aim=add(h->toy.tip,place,-1);
    float want=clamp(remainderf(atan2f(aim.x,aim.z)-yaw,2*PI),-.73f,.73f);
    float high=clamp(atan2f(aim.y-.371f,fmaxf(.23f,dist(aim.x,aim.z))),-.35f,.76f);
    a.yaw=linked ? toward(guest->now.yaw,want,.12f) : want;
    a.pitch=linked ? toward(guest->now.pitch,high,.10f) : high;
    guest->last=linked ? guest->now : a;
    guest->now=a;
    dfPadStep(paw,(Point){place.x,place.z},yaw,DFKitSize,a.sit,a.sleep,a.air,
              .146f*who,linked);
    // A short leg can travel almost a paw length on the last
    // fraction of a bound. The contact solver still has one whole
    // tick to land. Clear the boards during that travel instead of
    // skimming them, without moving a supporting foot.
    for (int i=0;i<4;i++) if (paw->span[i]>0) {
        DFPad *p=paw->now.pad+i;
        Point old=paw->prev.pad[i].at;
        float speed=dist(p->at.x-old.x,p->at.z-old.z)/DFKitSize;
        float curl=clamp(.25f*speed,.047f,.103f);
        p->lift=fmaxf(p->lift,curl);
    }
}

static void advance(Hotel *h,const Game *g) {
    int left=g->household.feather;
    bool same=h->valid && h->slot==g->slot;
    bool home=(g->p.homes&CATS_HOME)!=0;
    if (same && h->tick==g->poseTime && h->away==houseCat(&g->p) && h->home==home) return;
    h->home=home;
    bool next=same && (h->tick+1)%5184000==g->poseTime;
    h->slot=g->slot;
    h->tick=g->poseTime;
    h->away=houseCat(&g->p);
    h->valid=true;
    h->elapsed=left ? (next ? h->elapsed+1 : 420-left) : 0;
    if (h->elapsed>Chase+Circle) h->elapsed-=Circle;
    h->travel=min(left,min(Chase,next ? h->travel+1 : h->elapsed));
    h->prior=h->toy;
    h->toy=feather(h->travel,h->elapsed);
    if (!next) h->prior=h->toy;
    for (int who=0;who<KITTENS;who++) advanceGuest(h,g,who,next);
}

void dfHotelAdvance(const Game *g) {
    if (!g || g->p.area!=CAT_HOTEL) {
        hotel.valid=false;
        return;
    }
    advance(&hotel,g);
}

static bool current(const Game *g) {
    return hotel.valid && hotel.tick==g->poseTime && hotel.slot==g->slot &&
           hotel.away==houseCat(&g->p) && hotel.home==((g->p.homes&CATS_HOME)!=0);
}

DFCatToy dfCatToy(const Game *g) {
    if (!current(g)) {
        int left=g->household.feather;
        return feather(min(Chase,min(left,420-left)),420-left);
    }
    float b=appleDisplay.poseBack;
    return (DFCatToy){between3(hotel.toy.end,hotel.prior.end,b),
                      between3(hotel.toy.tip,hotel.prior.tip,b)};
}

void dfHotelGuests(const Game *g) {
    // A still in the gallery may have no preceding simulation step.
    Hotel still;
    const Hotel *h=&hotel;
    if (!current(g)) {
        still=(Hotel){0};
        advance(&still,g);
        h=&still;
    }
    float back=appleDisplay.poseBack;
#ifdef DF_REPLAY_AUDIT
    dfHotelTrace=(DFHotelTrace){.travel=h->travel,.tip=dfCatToy(g).tip};
#endif
    for (int who=0;who<KITTENS;who++) {
        const Guest *guest=h->cat+who;
        if (!guest->here) continue;
        DFStride stride=dfPadSample(&guest->paws,back);
        Attitude a=guest->now,b=guest->last;
        V base={stride.center.x,mix(a.floor,b.floor,back),stride.center.z};
        DFKittenPose pose={.stride=stride,.feet=base,.who=who,.lead=(guest->lane+1)%2,
            .sleep=mix(a.sleep,b.sleep,back),.sit=mix(a.sit,b.sit,back),
            .air=mix(a.air,b.air,back),.bat=mix(a.bat,b.bat,back),
            .watch=mix(a.watch,b.watch,back),.yaw=mix(a.yaw,b.yaw,back),
            .pitch=mix(a.pitch,b.pitch,back)};
        if (base.x>-5.4f && who!=5)
            contact(CAT_HOTEL,base.x,base.z,.234f,.237f,124-87*pose.air);
        dfDrawKitten(&pose,renderPose(g)*DT);
#ifdef DF_REPLAY_AUDIT
        dfHotelTrace.active|=1<<who;
        dfHotelTrace.traveler[who]=pose;
#endif
    }
}

// A sprung wand in a weighted blue jar. The narrow rim leaves enough
// room for the shaft to bend towards any of the four waiting paws.
void dfFeatherPot(void) {
    static const DFLatheRing clay[]={
        {0,.157,BRASSY,DFBrass},{.038,.178,0x365579,DFGlaze},
        {.069,.143,0x438399,DFGlaze},{.172,.221,LINEN,DFGlaze},
        {.194,.226,0x367592,DFGlaze},{.286,.22,LINEN,DFGlaze},
        {.306,.21,0x438399,DFGlaze},{.378,.159,0x315073,DFGlaze},
        {.399,.171,BRASSY,DFBrass},{.431,.175,LINEN,DFGlaze},
        {.431,.149,0x25455f,DFGlaze},{.356,.131,0x4a3848,0},{.356,0,0,0}
    };
    dfTurn(dfCatPot.x,0,dfCatPot.z,1,14,clay,COUNT(clay));
}

static void vane(V top,float a,float length,float tilt,Color dye) {
    V side={cosf(a),0,-sinf(a)},along={sinf(a),0,cosf(a)};
    V prev=top,edge[2]={top,top};
    for (int i=1;i<=5;i++) {
        float u=i*.2f;
        V mid=add(top,along,tilt*u+.029f*sinf(PI*u));
        mid.y-=u*length;
        float width=.053f*sinf(PI*powf(u,1.32f));
        V lip=add(mid,along,-width*.36f);
        for (int s=0;s<2;s++) {
            V rim=add(lip,side,s ? width : -width);
            Color col=shade(dye,s ? .83f : 1.18f);
            if (i==1) tri(prev,mid,rim,col);
            else if (i==5) tri(prev,mid,edge[s],col);
            else quad(prev,mid,rim,edge[s],col);
            edge[s]=rim;
        }
        prev=mid;
    }
    limb(top,prev,.004f,.002f,4,LINEN);
}

void dfFeatherWand(const Game *g) {
    DFCatToy toy=dfCatToy(g);
    V from=dfCatPot;
    from.y-=.053f;
    for (int i=1;i<=7;i++) {
        float u=i/7.f;
        V m=between3(dfCatPot,toy.end,u);
        m.y+=.231f*4*u*(1-u);
        limb(from,m,.023f-.011f*u,.021f-.011f*u,6,i==2 || i==6 ? BRASSY : OAK);
        from=m;
    }
    limb(toy.end,toy.tip,.006f,.004f,5,LINEN);
    ball(toy.tip,.044f,BRASSY);
    float flutter=sinf(renderPose(g)*.153f);
    vane(toy.tip,1.86f,.249f,.118f+.04f*flutter,0xe75065);
    vane(toy.tip,-1.04f,.268f,.13f-.034f*flutter,0x56bfcf);
    vane(toy.tip,.451f,.318f,.07f+.025f*flutter,0xffb639);
}
