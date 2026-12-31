#include "masonry.h"
#include "DFInterior.h"

typedef enum { PlainArch, PalaceArch, AbbeyArch, FoundryArch } GlazingStyle;
static GlazingStyle styleFor(int area) {
    switch (area) {
    case WINTER_TABLE: case WINTER_COURT: case PLUMB_CELLAR:
    case UPPER_GEAR: case LOWER_GEAR: return PalaceArch;
    case GLASS_ABBEY: case CHOIR_LOFT: case SOUNDING_WELL: return AbbeyArch;
    case FIRST_FURNACE: case SUNK_STORE: case CROCUS_RUN: case RELAY_ROOM: return FoundryArch;
    default: return PlainArch;
    }
}

// At 32 metres the court's far windows and even its machinery disappear
// into the haze. Keep a veil across the room's longer dimension.
float dfHallHorizon(int area) {
    if (styleFor(area)==PlainArch) return 32.f;
    return 22.f+2.15f*fmaxf(places[area].width,places[area].depth);
}

// Cut stone and copper on the room mesh. The tangent follows upon() so
// the same mouldings turn the corner with their supporting walls.
static void band(const Face *f,float u,float y,float d,float w,float h,float lip,
                 Color edge,Color bevel) {
    V a=upon(f,u-w,y,d), b=upon(f,u+w,y,d);
    V c=upon(f,u+w,y+h,d), e=upon(f,u-w,y+h,d);
    quad(a,b,c,e,edge);
    quad(e,c,upon(f,u+w,y+h+lip,d-lip),upon(f,u-w,y+h+lip,d-lip),bevel);
    quad(b,a,upon(f,u-w,y-lip,d-lip),upon(f,u+w,y-lip,d-lip),shade(edge,.63f));
}

static void lozenge(const Face *f,float u,float y,float d,float w,float h,Color fill) {
    quad(upon(f,u-w,y,d),upon(f,u,y-h,d),upon(f,u+w,y,d),upon(f,u,y+h,d),fill);
}

// The lamp's cage fits over the pier, above the walkable area. The
// light is just forward of the glass to keep its own frame out of the
// visibility test. Place a single light for the entire lantern.
static void pendant(const Face *f,float u,float y,Color glow) {
    V p=upon(f,u,y,.636f);
    int first=nv;
    slab(f,u,y+.48f,.511f,.058f,.087f,.173f,0x885441);
    taper(p.x,y+.291f,p.z,.234f,.091f,.202f,6,0xb87849);
    taper(p.x,y+.247f,p.z,.220f,.242f,.053f,6,0xffd381);
    taper(p.x,y-.285f,p.z,.117f,.186f,.082f,6,0xcf8147);
    taper(p.x,y-.438f,p.z,.012f,.102f,.161f,6,0xefbd65);
    for (int i=0;i<6;i++) {
        float a=i*PI/3, dx=cosf(a),dz=sinf(a);
        linkBeam((V){p.x+.167f*dx,y-.21f,p.z+.167f*dz},
                 (V){p.x+.195f*dx,y+.25f,p.z+.195f*dz},.017f,.023f,3,0x724039);
    }
    appleMaterial(first,DFMetalwork);
    first=nv;
    linkBeam((V){p.x,y-.218f,p.z},(V){p.x,y+.264f,p.z},.163f,.197f,6,glow);
    appleMaterial(first,0);
    dfInteriorFixture(p.x+.22f*f->nx,y,p.z+.22f*f->nz,8.12f,glow,1.64f,.77f);
}

void dfWinterWall(int area,float x,float z,int nx,int nz,float span,float top,int bays,unsigned stone) {
    Face f={x,z,nx,nz};
    bool court=area==WINTER_COURT || area==WINTER_TABLE;
    float floor=area==WINTER_TABLE ? -7.f : 0.f;
    float step=2*span/bays;
    // The shared slab and the upper ends of the piers begin halfway
    // up the elevation. Carry them down to the lower hall, including
    // the seven metres below the open centre of the speaking ring.
    int first=nv;
    facing(&f,0,floor-.09f,.003f,span,top*.5f-floor+.10f,stone);
    if (floor<0.f) facing(&f,0,-.02f,.043f,span,.167f,0x594860);
    for (int i=1;i<bays;i++) {
        float u=i*step-span;
        slab(&f,u,floor,.211f,.209f,top*.5f-floor,.225f,0x52435d);
        slab(&f,u,0,.232f,.316f,.378f,.256f,0x41364e);
        slab(&f,u,.387f,.24f,.273f,.174f,.233f,0x8d767d);
    }
    appleMaterial(first,DFVaultStone);
    first=nv;
    band(&f,0,.153f,.113f,span,.092f,.064f,0x654557,0xb99078);
    band(&f,0,1.017f,.092f,span,.055f,.033f,0x9a5c49,0xe5b977);
    for (int i=0;i<bays;i++) {
        float u=(i+.5f)*step-span;
        float half=step*.5f-.313f;
        // Leave the archways and stair mouths in front of the bronze rails.
        for (int side=-1;side<=1;side+=2) {
            float length=(half-.30f)*.5f;
            facing(&f,u+side*(.3f+length),1.49f,.059f,length,.032f,0x936358);
        }
        lozenge(&f,u,1.506f,.056f,.309f,.355f,0xb58257);
        lozenge(&f,u,1.506f,.063f,.244f,.281f,court ? 0x416281 : 0x482f45);
        lozenge(&f,u,1.506f,.07f,.086f,.172f,0xf2c682);
        if (i) {
            float at=u-step*.5f;
            band(&f,at,.508f,.504f,.291f,.074f,.047f,0xad6441,0xf4b661);
            facing(&f,at,.627f,.447f,.031f,1.392f,0xad7152);
            facing(&f,at,2.19f,.455f,.041f,top*.5f-2.18f,0xc48a65);
        }
    }
    appleMaterial(first,DFMetalwork);
    // Keep the glow above eye height on each walkable floor.
    float lamp=area==WINTER_COURT ? 3.27f : area==WINTER_TABLE ? 2.64f : 2.83f;
    for (int i=1;i<bays;i++) {
        if (i!=1 && i!=bays-1 && !(court && (i==3 || i==4))) continue;
        pendant(&f,i*step-span,lamp,area==LOWER_GEAR ? 0xffb251 : 0xffd690);
    }
}

void dfCasement(int area,float x,float y,float z,int nx,int nz,float r,float height,unsigned color) {
    GlazingStyle style=styleFor(area);
    if (style==PlainArch) return;
    Face f={x,z,nx,nz};
    int first=nv;
    // An inner sheet follows the actual arch and stays behind the
    // mullion. Keep it 3 mm behind the transmission plane and in front
    // of the opaque backing. The moving puzzle in the nave is separate.
    lancet(&f,0,y+.012f,-.003f,r*.972f,height-.024f,true,color);
    appleMaterial(first,DFStainedGlass);
    float spring=y+height;
    Color brass=style==PalaceArch ? 0xeac082 : style==FoundryArch ? 0xc87e4e : 0xa99cab;
    first=nv;
    for (int s=-1;s<=1;s+=2) {
        slab(&f,s*(r+.044f),y,.054f,.052f,height,.058f,0x463947);
        facing(&f,s*(r+.026f),y,.119f,.018f,height,brass);
        facing(&f,s*r*.849f,y,.006f,.019f,height,shade(brass,.72f));
    }
    archBand(&f,0,spring,.069f,r+.012f,.049f,true,brass);
    band(&f,0,y-.112f,.181f,r+.146f,.065f,.072f,0x774655,brass);
    band(&f,0,y-.164f,.105f,r+.084f,.042f,.031f,0x453646,0xbb8c65);
    // Small gilded quatrefoil in the head of the lancet.
    float center=spring+r*.46f;
    lozenge(&f,0,center,.143f,.42f*r,.54f*r,0x493449);
    lozenge(&f,0,center,.15f,.36f*r,.47f*r,brass);
    for (int i=0;i<4;i++) {
        float a=i*PI*.5f;
        lozenge(&f,.133f*r*cosf(a),center+.171f*r*sinf(a),.159f,
                .106f*r,.137f*r,0x5c4260);
    }
    appleMaterial(first,DFMetalwork);
}
