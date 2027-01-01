#include "DFCompanions.h"
#include "DFFigures.h"
#include "DFMaterials.h"
#include "DFEffects.h"
#include "thicket.h"

enum { DFSeaGlass=TAWNY+1,DFRose,DFBlush,DFHoney,DFWhisker,DFTrim,DFRibbon,
       DFTopaz,DFJade,DFGum,DFApricot,DFLantern };
_Static_assert(DFLantern<MAX_PAINTS,"companion pigments");
#include "DFCompanions.inc"

// Each piece occupies a whole number of Metal instances. Reserve the
// entire animal before changing any of its paint or secondary joints.
#define BLOCKS(m) ((COUNT(m##_faces)+DFBlockSize-1)/DFBlockSize)

static const uint8_t hareFinish[MAX_PAINTS]={
    [DFTrim]=DFBrass,[DFRibbon]=DFCloth,[RIDGE]=DFJewel,[DFSeaGlass]=DFJewel
};

static float projectedSize(const Joint *body,float y,float radius,float height) {
    V axis=body->x;
    float size=sqrtf(axis.x*axis.x+axis.y*axis.y+axis.z*axis.z);
    return dfFigurePixels(transform(body,(V){0,y,0}),size*radius+.09f,size*height);
}

void dfRiverHare(Rig *r,V at,float t,float phase,const HareMotion *motion,
                 const Model *coat,const Model *band) {
    const int blocks=BLOCKS(dfReedHead)+BLOCKS(dfReedNose)+BLOCKS(dfReedPaws)+
                     BLOCKS(dfReedEars)+BLOCKS(dfReedCoat)+(band ? BLOCKS(dfReedBand) : 0);
    // Scale down the range for wild hares in a meadow. Their distant
    // silhouette and white winter coat share the same walking skeleton.
    float scale=band || motion->nest ? 1 : .60f;
    float pixels=projectedSize(r->pose+BODY,.41f,.90f,.986f);
    if (!pixels || !dfFigureFits(at,scale,blocks)) {
        dfFigureBegin(r,at,DFPelt);
        drawModel(r,coat);
        if (band) drawModel(r,band);
        dfFigureEnd();
        return;
    }
    pigment(r,DFSeaGlass,0x75eff0);
    pigment(r,DFRose,0xb45854);
    pigment(r,DFBlush,0xffc3b1);
    pigment(r,DFHoney,r->palette[HIDE][9]);
    pigment(r,TAWNY,blend(r->palette[HIDE][8],r->palette[TAWNY][8],.49f));
    pigment(r,DFWhisker,0x704a42);
    pigment(r,DFTrim,0xffb844);
    pigment(r,DFRibbon,0x088e94);
    r->finish=hareFinish;

    Joint *p=r->pose;
    float effort=clamp(motion->speed*.65f,0,1);
    // The ear base listens with the existing pose. Let the last third
    // lag a bound, then spring back. Keep one moving joint per ear tip.
    for (int i=0;i<2;++i) {
        float side=i ? 1 : -1;
        float flick=motion->nest ? 0 : fidget(t+1.43f*i,4.93f,.29f);
        float curl=.036f*sinf(t*4.77f+i-.66f)+effort*.16f*sinf(phase-1.89f+i*.28f);
        rotateJoint(p+EAR0+i,p+FAN0+i,(V){.151f*side,.73f,.134f},
                    curl-.21f*flick,side*.15f*flick,.055f*side*flick);
    }
    float sniff=motion->nest ? 0 : .028f*sinf(t*17.633f-.53f)*clamp(1.21f*sinf(t*3.04f),0,1);
    rotateJoint(p+NECK_RUFF,p+JAW,(V){0,.322f,.491f},sniff,0,.77f*sniff);
    if (band)
        rotateJoint(p+SAIL0,p+BODY,(V){0,.21f,.356f},effort*.25f*clamp(sinf(phase-.54f),-1,0),
                    .047f*sinf(3.14f*t),.18f*motion->bank+.117f*effort*sinf(phase));
    dfFigureBeginScaled(r,at,DFPelt,scale);
    dfFigureContours(pixels);
    drawModel(r,&dfReedCoat);
    drawModel(r,&dfReedPaws);
    drawModel(r,&dfReedEars);
    drawModel(r,&dfReedHead);
    drawModel(r,&dfReedNose);
    if (band) drawModel(r,&dfReedBand);
    dfFigureEnd();
}

static const uint8_t drakeFinish[MAX_PAINTS]={
    [DFTopaz]=DFJewel,[DFTrim]=DFBrass,[AMBER]=DFJewel,[DFLantern]=DFJewel
};

// Stored with the same lifetime as drakeSaddle(). The caller applies
// the light only to a following Cinder who has learned her third lesson.
static V tailLight;

void dfLanternGlow(float strength,float t) {
    V p=tailLight;
    float pulse=(.85f+.084f*sinf(3.87f*t)+.037f*sinf(6.58f*t))*strength;
    dfFXLight(p.x,p.y,p.z,1.86f,0xffb553,.69f*pulse);
    if (dist(eye.x-p.x,eye.z-p.z)>1.1f)
        dfFXFlare(p.x,p.y,p.z,.178f,0xffcb73,.37f*pulse);
}

void dfBellwing(Rig *r,V at,float scale,const Model *basic) {
    const int blocks=BLOCKS(dfCinderHead)+BLOCKS(dfCinderCrown)+BLOCKS(dfCinderMantle)+
                     BLOCKS(dfCinderFeet)+BLOCKS(dfCinderLeft)+BLOCKS(dfCinderRight)+BLOCKS(dfCinderTail);
    tailLight=transform(r->pose+TENDRIL2,(V){0,.88f,-1.712f});
    float pixels=projectedSize(r->pose+BODY,.9f,2.43f,1.94f);
    if (!pixels || !dfFigureFits(at,scale,blocks)) {
        dfFigureBeginScaled(r,at,DFWing,scale);
        drawModel(r,basic);
        dfFigureEnd();
        return;
    }
    // Use each courier's own coat for the new translucent-looking edges.
    pigment(r,DFHoney,blend(r->palette[BELLY][8],r->palette[MEMBRANE][8],.41f));
    pigment(r,DFRose,0xf28678);
    pigment(r,DFGum,0x59253a);
    pigment(r,DFTrim,0xdf8940);
    pigment(r,DFTopaz,0xffec8c);
    pigment(r,DFJade,blend(r->palette[HIDE][8],r->palette[CREST][8],.27f));
    pigment(r,DFApricot,blend(r->palette[MEMBRANE][8],r->palette[SAFFRON][8],.43f));
    pigment(r,DFLantern,0xffcc49);
    r->finish=drakeFinish;
    dfFigureBeginScaled(r,at,DFWing,scale);
    dfFigureContours(pixels);
    drawModel(r,&dfCinderMantle);
    drawModel(r,&dfCinderTail);
    drawModel(r,&dfCinderFeet);
    drawModel(r,&dfCinderCrown);
    drawModel(r,&dfCinderHead);
    drawModel(r,&dfCinderLeft);
    drawModel(r,&dfCinderRight);
    dfFigureEnd();
}

#ifdef DF_REPLAY_AUDIT
const Model *dfWingModel(int side) {
    return side ? &dfCinderRight : &dfCinderLeft;
}
unsigned dfCompanionFacets(int row) {
    if (row==HARE) return dfReedCoat.triangles+dfReedHead.triangles+dfReedNose.triangles+
                          dfReedEars.triangles+dfReedPaws.triangles+dfReedBand.triangles;
    return dfCinderHead.triangles+dfCinderCrown.triangles+dfCinderMantle.triangles+
           dfCinderFeet.triangles+dfCinderTail.triangles+dfCinderLeft.triangles+dfCinderRight.triangles;
}
#endif
