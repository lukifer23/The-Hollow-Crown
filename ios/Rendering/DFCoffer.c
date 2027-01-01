// The lost travel money by the river. The slats roll around the long
// axle into the lower case, so opening the coffer never creates an
// invisible wall or a raised lid across the sightline to the imp.
#include "DFCoffer.h"
#include "DFPoseClock.h"
#include "rig.h"

#if defined(DF_REPLAY_AUDIT)
struct DFCofferTrace dfCofferTrace;
#endif

enum {
    Sawn=0x9e4b28, Lip=0xc87538, Wine=0x623030, Shadow=0x40212b,
    Brass=0xe59a42, Burnish=0xffdd78, Tarnish=0x986033, Inlay=0x247274
};

static void board(V a,V b,V c,V d,Color color,int material) {
    int start=nv;
    quad(a,b,c,d,color);
    appleMaterial(start,material);
}

static void block(float x,float y,float z,float w,float h,float d,Color color,int tag) {
    int start=nv;
    box3(x,y,z,w,h,d,color);
    appleMaterial(start,tag);
}

static V rail(float x,float r,float a) {
    return (V){x,.373f+r*sinf(a),-r*cosf(a)};
}

// Each slat carries the same two straps as the frame. Stop drawing
// where the rear wall conceals it. The leading edge has a brass lip.
static void shutter(float open,bool near) {
    float turn=open*PI;
    int count=near ? 12 : 8;
    for (int i=0;i<count;++i) {
        float a=turn+PI*i/count,b=fminf(PI,turn+PI*(i+1)/count);
        if (a>=b-.00001f) break;
        float light=.80f+.19f*sinf((a+b)*.5f)+.068f*cosf((a+b)*.5f);
        Color wood=shade(i%3==0 ? 0xb65d30 : Sawn,light);
        float inset=near || !i ? fminf(b,a+(!i ? .089f : .028f)) : a;
        if (inset>a)
            board(rail(-.659f,.38f,a),rail(.659f,.38f,a),rail(.659f,.38f,inset),
                  rail(-.659f,.38f,inset),i ? Wine : Brass,i ? DFBeam : DFMetalwork);
        if (b>inset)
            board(rail(-.659f,.38f,inset),rail(.659f,.38f,inset),rail(.659f,.38f,b),
                  rail(-.659f,.38f,b),wood,DFBeam);
        for (int sign=-1;sign<=1;sign+=2) {
            float x=.451f*sign;
            board(rail(x-.052f,.389f,a),rail(x+.052f,.389f,a),
                  rail(x+.052f,.389f,b),rail(x-.052f,.389f,b),
                  shade(Brass,light),DFMetalwork);
            if (near) {
                board(rail(x-.022f,.395f,a),rail(x+.022f,.395f,a),
                      rail(x+.022f,.395f,b),rail(x-.022f,.395f,b),
                      i%3==1 ? Burnish : Tarnish,DFMetalwork);
            }
        }
        if (!i && open>0)
            board(rail(-.659f,.344f,a),rail(.659f,.344f,a),rail(.659f,.38f,a),
                  rail(-.659f,.38f,a),Tarnish,DFMetalwork);
    }
}

static void endPlate(float s,bool near) {
    float inner=.65f*s,outer=.704f*s;
    V pivot={outer,.373f,0};
    int n=near ? 12 : 8;
    for (int k=0;k<n;++k) {
        float a=k*PI/n,b=(k+1)*PI/n;
        int start=nv;
        tri(pivot,rail(outer,.351f,a),rail(outer,.351f,b),shade(Sawn,.85f+.135f*s));
        tri((V){inner,.373f,0},rail(inner,.39f,a),rail(inner,.39f,b),Wine);
        appleMaterial(start,DFCarving);
        board(rail(outer,.351f,a),rail(outer,.398f,a),rail(outer,.398f,b),
              rail(outer,.351f,b),Tarnish,DFMetalwork);
        board(rail(inner,.398f,a),rail(outer,.398f,a),rail(outer,.398f,b),
              rail(inner,.398f,b),shade(Brass,.74f+.32f*sinf(a)),DFMetalwork);
    }
    // A green enamel diamond around each axle and a bright boss.
    for (int j=0;j<3;++j) {
        float x=s*(.708f+.004f*j),r=j==0 ? .205f : j==1 ? .146f : .063f;
        board((V){x,.373f-r,0},(V){x,.373f,-r},(V){x,.373f+r,0},(V){x,.373f,r},
              j==0 ? Tarnish : j==1 ? Inlay : Burnish,DFMetalwork);
    }
}

static void plate(float half,float base,float top,float z,Color c,int tag) {
    board((V){-half,base,z},(V){half,base,z},(V){half,top,z},(V){-half,top,z},c,tag);
}

static void escutcheon(float s,bool near) {
    float z=.423f*s;
    board((V){-.17f,.372f,z},(V){.17f,.372f,z},(V){.121f,.174f,z},
          (V){-.121f,.174f,z},Brass,DFMetalwork);
    tri((V){-.121f,.174f,z},(V){.121f,.174f,z},(V){0,.109f,z},Tarnish);
    plate(.129f,.336f,.372f,z+.003f*s,Burnish,DFMetalwork);
    if (!near) return;
    float offset=z+.006f*s;
    if (s<0) {
        // A keyhole in the face toward the old road.
        plate(.018f,.189f,.265f,offset,Shadow,DFCarving);
        board((V){0,.22f,offset},(V){.047f,.268f,offset},(V){0,.315f,offset},
              (V){-.047f,.268f,offset},Shadow,DFCarving);
    } else {
        plate(.096f,.205f,.316f,offset,Inlay,DFMetalwork);
    }
}

static void letter(void) {
    // The note is all that remains. One corner has been turned down.
    V a={-.371f,.321f,-.123f}, b={.248f,.321f,-.222f}, c={.293f,.321f,.067f};
    V d={.153f,.321f,.221f},e={-.305f,.321f,.293f};
    quad(a,b,c,e,0xffe0a0);
    tri(e,c,d,0xf7db9c);
    tri(c,d,(V){.146f,.368f,.082f},0xcc864b);
    for (int k=0;k<3;++k) {
        float x=k==2 ? -.033f : .084f,z=.169f-.06f*k;
        quad((V){-.231f,.326f,z},(V){x,.326f,z-.048f},
             (V){x,.326f,z-.061f},(V){-.231f,.326f,z-.013f},Wine);
    }
    taper(.124f,.322f,-.074f,.074f,.063f,.02f,7,0xb22c2e);
    taper(.124f,.342f,-.074f,.047f,.032f,.007f,7,0xed6240);
}

void dfRiverChest(const Game *g,V base) {
    float open=dfRiverOpening(g);
    bool near=dist(base.x-eye.x,base.z-eye.z)<13*lensScale;
    int first=nv;
    contact(FIELD,base.x,base.z,.967f,.637f,157);
    // Seat the feet below the turf. The rolled slats pass behind the
    // lining. Their front and rear rims meet the fixed frame at .373 m.
    block(0,-.047f,0,.677f,.342f,.391f,Wine,DFBeam);
    for (int s=-1;s<=1;s+=2) {
        block(.674f*s,.046f,0,.033f,.327f,.408f,Sawn,DFPost);
        block(0,.083f,s*.387f,.674f,.29f,.026f,Sawn,DFBeam);
        block(0,.05f,s*.388f,.702f,.073f,.031f,Shadow,DFBeam);
        block(0,.326f,s*.39f,.709f,.048f,.03f,Lip,DFBeam);
        if (near) plate(.646f,.212f,.227f,s*.416f,Wine,DFBeam);
        for (int i=-1;i<=1;i+=2) {
            float x=i*.451f;
            block(x,.021f,.405f*s,.054f,.352f,.016f,Tarnish,DFMetalwork);
            if (near) {
                for (int k=0;k<2;k++)
                    block(x,.081f+.204f*k,s*.424f,.022f,.042f,.009f,Burnish,DFMetalwork);
            }
        }
        endPlate(s,near);
        escutcheon(s,near);
    }
    if (open>0) {
        board((V){-.653f,.299f,-.371f},(V){.653f,.299f,-.371f},
              (V){.653f,.299f,.371f},(V){-.653f,.299f,.371f},0x273e48,DFCloth);
        letter();
    }
    shutter(open,near);
#if defined(DF_REPLAY_AUDIT)
    dfCofferTrace.lip=addV(base,rail(0,.38f,open*PI));
    dfCofferTrace.faces=(nv-first)/3;
#endif
    for (int i=first;i<nv;i++) {
        verts[i].x+=base.x;
        verts[i].y+=base.y;
        verts[i].z+=base.z;
    }
}
