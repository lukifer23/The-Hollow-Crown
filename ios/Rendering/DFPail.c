// Dot's promise. A little oak tipping bucket hangs between two pins.
// All water in the pail is a horizontal section through the moving
// staves. The spilled stream leaves the lowest point on the inner rim.
#include "DFSpout.h"
#include "thicket.h"

enum {
    Staves=16, Bark=0x573329, Oak=0xad5d30, Ash=0xebad5c, Strap=0x545764,
    Rivet=0xf2be68, Foam=0xc4f5ff, PourBlue=0x52bfe7
};

typedef struct {
    V axis;
    float c,s;
} Pail;

static float ease(float a,float b,float x) {
    float t=clamp((x-a)/(b-a),0,1);
    return t*t*(3-2*t);
}

static V at(const Pail *p,float x,float y,float z) {
    return (V){p->axis.x+x*p->c+y*p->s,p->axis.y+y*p->c-x*p->s,p->axis.z+z};
}

static void rack(V axle) {
    contact(DRIPPING_POOL,axle.x,axle.z,.79f,.823f,151);
    for (int k=-1;k<=1;k+=2) {
        V cap={axle.x,axle.y,axle.z+.475f*k};
        int first=nv;
        for (int s=-1;s<=1;s+=2) {
            V foot={cap.x+.252f*s,0,cap.z};
            limb(foot,cap,.071f,.051f,6,Bark);
        }
        limb((V){cap.x-.312f,.034f,cap.z},(V){cap.x+.312f,.034f,cap.z},.055f,.055f,6,Oak);
        appleMaterial(first,DFCarving);
        first=nv;
        limb((V){cap.x,cap.y,cap.z-.16f*k},(V){cap.x,cap.y,cap.z+.048f*k},.077f,.074f,10,Strap);
        limb((V){cap.x,cap.y,cap.z+.044f*k},(V){cap.x,cap.y,cap.z+.078f*k},.046f,.033f,6,Rivet);
        appleMaterial(first,DFMetalwork);
    }
}

static V crossWater(V a,V b,float water) {
    float u=(water-a.y)/(b.y-a.y);
    return (V){a.x+u*(b.x-a.x),water,a.z+u*(b.z-a.z)};
}

static void waterFace(const V *base,const V *rim,float level) {
    // Intersect a convex shell with the surface. When tipped, the
    // plane leaves the side walls through the bottom of the pail.
    V edge[Staves+2];
    int n=0;
    for (int i=0;i<Staves;i++) {
        int j=(i+1)%Staves;
        if ((base[i].y<level)!=(base[j].y<level))
            edge[n++]=crossWater(base[i],base[j],level);
        if ((base[i].y<level)!=(rim[i].y<level))
            edge[n++]=crossWater(base[i],rim[i],level);
    }
    if (n<3) return;
    V mid={0,level,0};
    for (int i=0;i<n;++i) {
        mid.x+=edge[i].x/n;
        mid.z+=edge[i].z/n;
    }
    float order[Staves+2];
    for (int i=0;i<n;i++) {
        V v=edge[i];
        float a=atan2f(v.z-mid.z,v.x-mid.x);
        int j=i;
        while (j && order[j-1]>a) {
            order[j]=order[j-1];
            edge[j]=edge[j-1];
            j--;
        }
        edge[j]=v;
        order[j]=a;
    }
    int first=nv;
    for (int i=0;i<n;i++) tri(mid,edge[(i+1)%n],edge[i],i%6==1 ? 0x72d4ed : PourBlue);
    aglow(first);
}

static void staves(const Pail *p,float water) {
    V base[Staves],rim[Staves];
    const float y[]={-.292f,-.212f,-.15f,.138f,.193f,.26f,.26f,-.247f};
    const float r[]={.276f,.293f,.306f,.366f,.378f,.392f,.35f,.24f};
    V row[2][COUNT(r)];
    V bottom=at(p,0,-.247f,0);
    for (int i=0;i<=Staves;i++) {
        float angle=i*(2*PI/(float)Staves),x=cosf(angle),z=sinf(angle);
        V *b=row[i%2],*a=row[1-i%2];
        for (int j=0;j<COUNT(r);j++) b[j]=at(p,r[j]*x,y[j],r[j]*z);
        if (i<Staves) {
            base[i]=b[7];
            rim[i]=b[6];
        }
        if (!i) continue;
        Color c=shade(Oak,.82f+.47f*((i*13)%7)/6);
        for (int j=0;j<7;j++) {
            bool band=j==1 || j==3;
            int start=nv;
            Color color=band ? Strap : j==5 ? Ash : j==6 ? Bark : c;
            quad(a[j],a[j+1],b[j+1],b[j],shade(color,.93f+.14f*z));
            if (band && (i&1))
                limb(b[j],b[j+1],.012f,.012f,5,Rivet);
            appleMaterial(start,band ? DFMetalwork : DFCarving);
        }
        tri(bottom,a[7],b[7],Bark);
        tri(at(p,0,y[0],0),b[0],a[0],Bark);
    }
    if (water>base[0].y && water<rim[0].y) waterFace(base,rim,water);
}

static void stream(V mouth,V target,float power,float time) {
    if (power<.002f) return;
    V prev=mouth;
    float r=.041f*power,old=r;
    int first=nv;
    for (int k=1;k<=12;k++) {
        float u=k/12.f;
        V v={mouth.x+(target.x-mouth.x)*u,mouth.y+(target.y-mouth.y)*u*u,
             mouth.z+(target.z-mouth.z)*u};
        float width=r*(1-.36f*u+.074f*sinf(14*u-time*14));
        linkBeam(prev,v,old,width,7,k%5 ? PourBlue : Foam);
        prev=v;
        old=width;
    }
    for (int k=0;k<6;k++) {
        float a=k*2.4f+time,u=fmodf(time*2.9f+k*.27f,1);
        float rad=(.028f+.103f*u)*power;
        V b={target.x+rad*cosf(a),target.y+.336f*u*(1-u)*power,target.z+rad*sinf(a)};
        float width=(1-u)*.027f*power;
        limb(b,(V){b.x,b.y+.033f*power,b.z},width,.33f*width,5,Foam);
    }
    aglow(first);
}

float dfPailAngle(float wet) {
    return 1.78f*(ease(310,377,wet)-ease(403,476,wet));
}

void dfSpoutBucket(V nozzle,float time,float wet) {
    const Encounter *home=encounters+HOLLOW_FOES+THE_SPOUT;
    // Keep the original 500-tick rhythm. Leave time for the last
    // splash to die before the counterweight pulls the pail upright.
    float tip=dfPailAngle(wet);
    float flow=ease(1,16,wet)*(1-ease(282,312,wet));
    Pail p={{home->x,.502f,home->z-1.5f},cosf(tip),sinf(tip)};
    V lip=at(&p,.35f,.26f,0);
    V low=at(&p,.24f,-.247f,0);
    float level=fminf(lip.y-.003f,p.axis.y-.244f+.461f*clamp(wet/299,0,1));
    if (wet>=377 || level<=low.y) level=fminf(lip.y,low.y)-.01f;
    float spill=level>=lip.y-.003f && wet<377 ?
                ease(.113f,.37f,tip)*ease(.003f,.159f,lip.y-low.y) : 0;
#ifdef DF_REPLAY_AUDIT
    int first=nv;
    dfSpoutTrace.lip=lip;
    dfSpoutTrace.water=level;
    dfSpoutTrace.tip=tip;
    dfSpoutTrace.flow=flow;
    dfSpoutTrace.spill=spill;
    dfSpoutTrace.bottom=p.axis.y-.292f*p.c-.276f*p.s;
#endif
    rack(p.axis);
    staves(&p,level);
    stream(nozzle,(V){p.axis.x,level,p.axis.z},flow,time);
    stream(lip,(V){lip.x+.495f,.023f,lip.z},spill,time);
    if (spill>0) {
        int first=nv;
        float u=fmodf(time*2,1),r=.094f+.147f*u;
        for (int i=0;i<10;i++) {
            float a=i*(PI/5)+time;
            V at={lip.x+.495f+r*sinf(a),.021f,lip.z+r*cosf(a)};
            V to={lip.x+.495f+r*sinf(a+.43f),.021f,lip.z+r*cosf(a+.43f)};
            float wetEdge=.018f*(1-u)*spill;
            limb(at,to,wetEdge,wetEdge*.32f,5,Foam);
        }
        aglow(first);
    }
#ifdef DF_REPLAY_AUDIT
    dfSpoutTrace.bucket=(nv-first)/3;
#endif
}
