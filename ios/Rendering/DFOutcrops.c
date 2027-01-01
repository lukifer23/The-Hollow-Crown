// Snow carried by the wind on the White Spine. The outside rim is
// broken rock. Low banks in the walking lanes have the exact lengths
// of their authored walls, a continuous crest and exposed bedding.
#include "DFOutcrops.h"
#include "thicket.h"

static float grain(unsigned i) {
    i^=i>>16;
    i*=0x7feb352du;
    i^=i>>15;
    i*=0x846ca68bu;
    i^=i>>16;
    return (i>>8)*(1.f/16777216);
}

void dfCrag(float x,float z,float r,float h,int id,bool snowy) {
    // Set the fracture direction once, then move each higher ledge
    // along it. Even adjacent stones in the ring catch different light.
    unsigned seed=37u*id+901;
    bool far=r>4;
    float a=grain(seed)*2*PI, u=sinf(a),v=cosf(a);
    float taper=.54f+.4f*grain(seed+1), slope=(.14f+.26f*grain(seed+2));
    float lean=(grain(seed+3)-.5f)*.54f*r;
    h*=.81f+.30f*grain(seed+4);
    float crown=.40f+.39f*grain(seed+5);
    if (far) {
        // Low saddles between the high spurs. Keep a break in the
        // skyline above the washing lines at the end of the lane.
        h*=.66f+.28f*grain(seed+36);
        if (z>24 && fabsf(x)<10) h*=.71f;
        r*=1.29f;
        crown=.16f+.28f*grain(seed+5);
        lean*=1.31f;
    }
    Color rock=snowy ? blend(0x535976,0x8c93a5,grain(seed+6)) :
                       blend(0x495764,0x707f79,grain(seed+6));
    Color rim=snowy ? 0xbdcfe4 : 0x516c43, top=snowy ? 0xe2eef7 : 0x769555;
    int n=far ? 5 : 7;
    V wall[7][5];
    for (int i=0;i<n;i++) {
        float t=(i+.34f*grain(seed+7+i))*2*PI/n;
        float b=sinf(t),c=cosf(t);
        float w=r*(.84f+.27f*grain(seed+15+i));
        float dx=w*(b*v-c*u*taper),dz=-w*(b*u+c*v*taper);
        float ledge=.26f+.14f*grain(seed+22+i)+.09f*b;
        float crest=.82f+.08f*grain(seed+29+i)-slope*.47f*b;
        float cap=crown+.09f*c;
        wall[i][0]=(V){x+dx,-.15f,z+dz};
        wall[i][1]=(V){x+dx*.91f+lean*v*.33f,h*ledge,z+dz*.91f-lean*u*.33f};
        wall[i][2]=(V){x+dx*cap+lean*v,h*(crest-(far ? .14f : .08f)),z+dz*cap-lean*u};
        wall[i][3]=(V){x+dx*(cap+.045f)+lean*v,h*crest,z+dz*(cap+.045f)-lean*u};
        wall[i][4]=(V){x+dx*cap*.72f+lean*v,h*(crest+.09f),z+dz*cap*.72f-lean*u};
    }
    V peak={x+lean*v,h*(far ? 1.14f : .986f),z-lean*u};
    for (int i=0;i<n;i++) {
        V *p=wall[i],*q=wall[(i+1)%n];
        float light=.86f+.20f*grain(seed+16+i)+.1f*(p[0].x-x)/r;
        int first=nv;
        quad(p[0],q[0],q[1],p[1],shade(rock,light*.78f));
        quad(p[1],q[1],q[2],p[2],shade(rock,light));
        appleMaterial(first,DFShale);
        first=nv;
        quad(p[2],q[2],q[3],p[3],shade(rim,light*.95f));
        quad(p[3],q[3],q[4],p[4],shade(top,.94f+.065f*light));
        tri(peak,p[4],q[4],shade(top,1.035f));
        if (snowy) appleMaterial(first,DFWindSnow);
    }
}

// A curled edge with a long tail on the sheltered side. The powder is
// shallow enough to walk across. The rocks stay under the drift.
static void drift(float x,float z,float w,float d,float h,float angle,int id) {
    int first=nv;
    Stand q={{x,0,z},sinf(angle),cosf(angle),1,1};
    V lip[9],base[9];
    for (int i=0;i<9;i++) {
        float a=i*2*PI/9;
        float r=.83f+.24f*grain(9u*id+i);
        float u=sinf(a)*w*r,v=cosf(a)*d*r;
        base[i]=in(&q,u,-.035f,-v);
        lip[i]=in(&q,u*.59f,h*(.70f+.21f*grain(9u*id+i+57)),.19f*d-v*.52f);
    }
    V top=in(&q,w*.21f,h,.24f*d);
    for (int i=0;i<9;i++) {
        int j=(i+1)%9;
        quad(base[i],base[j],lip[j],lip[i],blend(0xa2bddd,0xe1edf8,.5f-.44f*cosf(i*2*PI/9)));
        tri(top,lip[i],lip[j],0xe4eff9);
    }
    appleMaterial(first,DFWindSnow);
}

// Flat splinters embedded along the foot of a bank. Long edges line
// up with the bedding. End points sink into the powder.
static void scree(float x,float z,float r,float angle,int seed) {
    Stand q={{x,0,z},sinf(angle),cosf(angle),r,1};
    int first=nv;
    V near=in(&q,-1,-.08f,-.37f), end=in(&q,.91f,-.06f,-.41f);
    V ridge=in(&q,.48f,.46f,-.21f), back=in(&q,.08f,.67f,.23f);
    V foot=in(&q,-.71f,-.08f,.57f), toe=in(&q,.73f,-.08f,.34f);
    Color stone=blend(0x50526a,0x8994b0,grain(seed));
    tri(near,end,ridge,stone);
    tri(near,ridge,back,shade(stone,1.19f));
    tri(near,back,foot,shade(stone,.88f));
    quad(end,toe,back,ridge,shade(stone,.81f));
    tri(toe,foot,back,stone);
    appleMaterial(first,DFShale);
}

static void tussock(float x,float z,float h,float angle,int id) {
    Stand q={{x,0,z},sinf(angle),cosf(angle),h,1};
    for (int i=0;i<10;i++) {
        float u=i*.19f-.85f, v=grain(10u*id+i)-.5f;
        V a=in(&q,u*.32f,0,.37f*v), b=in(&q,u*.32f+.10f,0,.37f*v);
        V tip=in(&q,u*.91f+.25f,.42f+.56f*grain(17u*id+i+13),v);
        Color c=i%3 ? 0xb18a56 : 0xe5c680;
        tri(a,b,tip,c);
        tri(b,a,tip,c);
    }
}

void dfSnowBank(float x,float z,float wide,float deep,float height,int id) {
    // The two end profiles are capped. The remaining slices share all
    // edge positions, including the rolling lip over the shale.
    bool across=wide>=deep;
    float length=across ? wide : deep, half=across ? deep : wide;
    int count=(int)ceilf(2*length/.91f);
    unsigned seed=623u+id*191u;
    V last[12];
    for (int i=0;i<=count;i++) {
        float t=2.f*i/count-1;
        float run=length*t;
        float h=height*(.85f+.09f*sinf(4*t+id)+.045f*grain(seed+i));
        if (!i || i==count) h*=.81f;
        V section[12];
        for (int side=0;side<2;side++) {
            unsigned v=seed+2*i+60u*side;
            float w=half*(.93f+.07f*grain(v)), sign=side ? 1 : -1;
            float cap=.62f+.23f*grain(v+2);
            float seam=fminf(cap-.07f,.29f+.20f*grain(v+1)+.11f*t);
            const float width[]={1,.88f+.12f*grain(v+4),.84f,.67f+.13f*grain(v+6),.89f,.53f};
            const float up[]={0,seam,seam+.01f+.05f*grain(v+3),cap,cap+.055f,.91f+.09f*grain(v+5)};
            for (int j=0;j<6;j++) {
                float d=sign*w*width[j];
                float along=run*(1-.035f*up[j]*up[j]);
                section[side ? 11-j : j]=(V){x+(across ? along : -d),
                    j ? up[j]*h : -.075f,z+(across ? d : along)};
            }
        }
        if (i) {
            for (int j=0;j<11;j++) {
                const Color layers[]={0x545976,0x41495f,0x777e99,0xa2b9d8,0xd0e1f0,0xe8f1f9};
                int level=j<6 ? j : 10-j;
                float m=grain(seed+110+i*3+j/3);
                Color col=shade(layers[level],level>=4 ? .96f+.055f*m : .82f+.34f*m);
                int first=nv;
                quad(last[j],section[j],section[j+1],last[j+1],col);
                appleMaterial(first,level<3 ? DFShale : DFWindSnow);
            }
        }
        if (!i || i==count) {
            for (int j=0;j<5;j++) {
                Color col=j<3 ? (j==1 ? 0x485068 : 0x717b96) : (j==3 ? 0xabc2db : 0xcddfed);
                V a=section[j],b=section[11-j],c=section[10-j],d=section[j+1];
                int first=nv;
                if (i) quad(a,b,c,d,col);
                else quad(b,a,d,c,col);
                appleMaterial(first,j<3 ? DFShale : DFWindSnow);
            }
        }
        for (int j=0;j<12;j++) last[j]=section[j];
    }
    for (int k=0;k<5;k++) {
        float along=length*(-.89f+.42f*k+.12f*grain(seed+143+k));
        float offset=(k%2 ? -1 : 1)*half;
        float cx=x+(across ? along : -offset),cz=z+(across ? offset : along);
        float width=1.1f+1.22f*grain(seed+152+k);
        drift(cx,cz,width,.62f+.43f*grain(seed+162+k),.21f+.14f*grain(seed+174+k),
              across ? -.12f : PI*.49f,id*9+k);
        float side=offset<0 ? -1 : 1;
        float px=cx+(across ? -.51f*width : -.18f*side);
        float pz=cz+(across ? .18f*side : -.51f*width);
        if (grain(seed+135+k)>.29f) {
            float angle=across ? .17f : PI*.47f;
            scree(px,pz,.45f+.41f*grain(seed+k),angle,id*7+k);
            scree(px+.34f,pz-.38f,.31f,angle+.34f,id*21+k);
        }
        if (grain(seed+177+k)<.37f)
            tussock(px-.45f,pz+.47f,.56f,side*.51f,id*5+k);
    }
}

// A cold drift against each bank blends to the warm trampled paths.
// Keep the line into camp, lookout barrel and washing lines unobscured.
void dfGullySnow(int first) {
    for (int i=first;i<nv;i++) {
        Vertex *p=verts+i;
        float d=fminf(20-fabsf(p->x),24-fabsf(p->z));
        for (int j=0;j<gullyWallCount;j++) {
            const CryptWall *wall=gullyWalls+j;
            float u=fabsf(p->x-wall->x)-wall->wide;
            float v=fabsf(p->z-wall->z)-wall->deep;
            d=fminf(d,fmaxf(u,v));
        }
        float shade=clamp(1-d*.44f,0,1);
        Color col=blend((p->r<<16)|(p->g<<8)|p->b,0x8aa5c9,.73f*shade);
        p->r=col>>16; p->g=col>>8; p->b=col; p->a=DFWindSnow;
    }
    // The far end of the valley catches the blown snow. Break up the
    // contact line in the yard and keep the tent mouths accessible.
    for (int j=0;j<13;j++) {
        float x=-17.3f+2.81f*j, z=23.4f-.76f*grain(27+j);
        drift(x,z,1.61f+grain(j),1.1f,.21f+grain(58+j)*.45f,-.1f,j+52);
        if (j%3) scree(x-.74f,z-.18f,.64f+grain(36+j)*.66f,grain(j)*.56f,j+80);
    }
    drift(-6.3f,-11.9f,1.7f,.88f,.18f,.18f,109);
    drift(6.3f,-11.7f,1.54f,.68f,.12f,-.09f,110);
    tussock(-6.2f,-12.6f,.48f,.63f,101);
    tussock(6.7f,-12.2f,.45f,-.59f,102);
}

void dfCorrieFloor(int first) {
    // The rings are polished by the Draught. Reinforce the swept ice
    // with a cool radial wash. Avoid white clipping by the camp light.
    for (int i=first;i<nv;i++) {
        Vertex *v=verts+i;
        float x=v->x,z=v->z,r=dist(x,z-4);
        float edge=clamp((fabsf(x)-9)*.22f,0,1);
        float gust=.46f+.23f*sinf(x*.62f+z*.91f)+.29f*cosf(z*1.8f+.51f*x);
        Color ice=blend(0x698eb3,0x96bed1,clamp(.51f+.24f*sinf(r*2.9f)+.16f*gust,0,1));
        Color col=blend(0xa7c1df,0xd7e4ee,clamp(.22f+.71f*gust-.4f*edge,0,1));
        col=blend(col,ice,clamp((9.f-r)*.74f,0,1));
        float path=clamp(2.5f-fabsf(x+.5f*cosf(z)),0,1)*clamp((-6-z)*.45f,0,1);
        col=blend(col,0x94a5c1,path*.74f);
        v->r=col>>16; v->g=col>>8; v->b=col; v->a=DFPolishedIce;
    }

    // Snow comes under the doors from the west. Leave the gap through
    // the posts and the full swing of the loose leaf clear.
    for (int i=0;i<LAIR_PROPS;i++) {
        Point p=hollowProps[THE_DRAUGHT][i];
        drift(p.x-1.35f,p.z+.04f,.93f,.53f,.21f,-.14f,3+i);
        drift(p.x+1.19f,p.z,.52f,.33f,.14f,-.33f,6+i);
    }
    for (int i=0;i<22;i++) {
        float a=(i+grain(i))*(2*PI/22),r=8.7f+.83f*grain(i*4);
        float x=r*sinf(a),z=4+r*cosf(a);
        float w=.38f+.83f*grain(58+i);
        drift(x,z,w,.24f+.34f*grain(111+i),.075f+.086f*grain(92+i),a,17+i);
    }
    for (int s=-1;s<=1;s+=2) {
        for (int i=0;i<9;i++) {
            float z=-15+3.7f*i+.73f*grain(i+10);
            float x=s*(13.4f+.32f*grain(i));
            drift(x,z,2,.87f,.19f+.42f*grain(i+25),PI*.49f,41+i);
            if (i%3) scree(x-.56f*s,z,.41f+.27f*grain(i+62),1.18f,25+i);
        }
    }
}

void dfSweptIce(void) {
    // Seven overlapping sets of scuffs polished by the chase. Taper the
    // ends of each scratch into the ice and break before a complete loop.
    int first=nv;
    for (int ring=0;ring<7;ring++) {
        int count=3+ring;
        float step=2*PI/count;
        for (int i=0;i<count;i++) {
            int seed=51*ring+3*i;
            float start=ring+step*(i+.17f*grain(seed));
            float arc=step*(.36f+.42f*grain(seed+1));
            float mid=1.6f+1.05f*ring+.34f*grain(seed+2);
            float skew=.35f*grain(seed+25)-.175f;
            float width=.025f+.07f*grain(seed+26);
            Color line=blend(0x698eaf,0xbad7e2,grain(seed+27));
            V prev={0},rim={0};
            const int n=3+(int)(arc*mid*1.55f);
            for (int k=0;k<=n;k++) {
                float t=k/(float)n,a=start+arc*t;
                float r=mid+skew*t+.051f*sinf(a*3+ring);
                float outer=r+width*(.07f+.93f*sinf(PI*t));
                V in={r*sinf(a),.013f,4+r*cosf(a)};
                V out={outer*sinf(a),.013f,4+outer*cosf(a)};
                if (k) quad(prev,rim,out,in,line);
                prev=in; rim=out;
            }
        }
    }
    appleMaterial(first,DFPolishedIce);
}
