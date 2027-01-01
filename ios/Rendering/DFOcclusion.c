// Near-floor indirect light from fixed room geometry. Build a small
// top-down visibility field while the unindexed triangles are still warm.
// Unlike the camera depth buffer, this includes furniture behind the eye.
#include "gl.h"
#include "DFMetalGL.h"
#include <string.h>

enum { Edge = DFRoomEdge, Count = Edge*Edge };
static unsigned char cover[Count], field[Count], blockers[DFBlockerEdge*DFBlockerEdge];
static unsigned integral[(Edge+1)*(Edge+1)];

// Clip in world height before projecting. A vertical leg or wall can have
// zero projected area and still block almost the entire side hemisphere.
static int clip(V *dst,const V *src,int n,float height,int up) {
    if (!n) return 0;
    V a=src[n-1];
    bool in=(a.y-height)*up>=0;
    int k=0;
    for (int j=0;j<n;++j) {
        V b=src[j];
        bool keep=(b.y-height)*up>=0;
        if (keep!=in) {
            float f=(height-a.y)/(b.y-a.y);
            dst[k++]=(V){a.x+f*(b.x-a.x),height,a.z+f*(b.z-a.z)};
        }
        if (keep) dst[k++]=b;
        in=keep;
        a=b;
    }
    return k;
}

// Split at the two ends of a ramp before subtracting floor height.
// A long wall or bench can extend across a bend. Subtracting height
// only at its corners would project a false step onto the landing.
static int split(V *out,const V *p,int n,DFFloorGrade grade,float y,float side) {
    if (!n) return 0;
    V a=p[n-1];
    float d=(a.x*grade.dx+a.z*grade.dz+grade.bias-y)*side;
    int count=0;
    for (int i=0;i<n;++i) {
        V b=p[i];
        float e=(b.x*grade.dx+b.z*grade.dz+grade.bias-y)*side;
        if ((d<0 && e>0) || (e<0 && d>0)) {
            float f=d/(d-e);
            out[count++]=(V){a.x+f*(b.x-a.x),a.y+f*(b.y-a.y),a.z+f*(b.z-a.z)};
        }
        if (e>=0) out[count++]=b;
        a=b;
        d=e;
    }
    return count;
}

static void raster(unsigned char *dst,int w,int h,const V *p,int n,unsigned char weight) {
    float top=p[0].z,bottom=p[0].z;
    for (int j=1;j<n;++j) {
        top=fminf(top,p[j].z);
        bottom=fmaxf(bottom,p[j].z);
    }
    int first=(int)fmaxf(0,floorf(top)), last=(int)fminf(h-1,floorf(bottom));
    for (int y=first;y<=last;++y) {
        float left=w, right=-1;
        V a=p[n-1];
        for (int j=0;j<n;++j) {
            V b=p[j];
            if (a.z>=y && a.z<=y+1) {
                left=fminf(left,a.x);
                right=fmaxf(right,a.x);
            }
            for (int row=y;row<=y+1;++row) {
                if ((a.z<row)==(b.z<row)) continue;
                float x=a.x+(b.x-a.x)*((row-a.z)/(b.z-a.z));
                left=fminf(left,x);
                right=fmaxf(right,x);
            }
            a=b;
        }
        int begin=(int)fmaxf(0,floorf(left)), end=(int)fminf(w-1,floorf(right));
        if (dst==cover) {
            for (int x=begin;x<=end;++x)
                if (dst[y*w+x]<weight) dst[y*w+x]=weight;
        } else {
            for (int x=begin;x<=end;++x) dst[y*w+x]|=weight;
        }
    }
}

// Keep the full floor resolution. In the coarser lamp texture each
// bit represents one band above the local floor, even on the ramps.
// A tabletop can block a high ray while letting a lower one through.
static void stamp(const V *v,int count,int w,int h,int cols,int rows,float sx,float sz,DFFloorGrade grade) {
    if (count<3) return;
    // Clipping at the two ramp breaks and two slice boundaries
    // can add at most four corners to a triangle.
    V local[5],p[7],q[7];
    float low=1000,high=-1000;
    for (int j=0;j<count;j++) {
        float y=v[j].y-dfFloorHeight(grade,v[j].x,v[j].z);
        local[j]=(V){v[j].x*sx+.5f*w,y,v[j].z*sz+.5f*h};
        low=fminf(low,y);
        high=fmaxf(high,y);
    }
    const float sill=.083f, reach=1.72f, step=(float)DFRoomSliceCm*.01f;
    if (high<sill || low>sill+step*(float)DFRoomLevels) return;
    if (low<reach) {
        int n=clip(q,local,count,sill,1);
        n=clip(p,q,n,reach,-1);
        if (n) {
            float bottom=p[0].y;
            for (int i=1;i<n;i++) bottom=fminf(bottom,p[i].y);
            float amount=(reach-bottom)/(reach-sill);
            unsigned char weight=(unsigned char)(255.f*amount*(.42f+.58f*amount)+.5f);
            raster(cover,w,h,p,n,weight);
        }
    }
    float scaleX=(float)cols/w,scaleZ=(float)rows/h;
    for (int j=0;j<count;j++) {
        local[j].x*=scaleX;
        local[j].z*=scaleZ;
    }
    int first=(int)fmaxf(0,(low-sill)/step);
    int last=(int)fminf(DFRoomLevels-1,(high-sill)/step);
    for (int i=first;i<=last;i++) {
        int n=clip(q,local,count,sill+i*step,1);
        n=clip(p,q,n,sill+(i+1)*step,-1);
        if (!n) continue;
        raster(blockers,cols,rows,p,n,(unsigned char)(1u<<i));
    }
}

// Two world-space radii share a summed area table. Costs one lookup in
// the final pass regardless of triangle count or number of light sources.
static void integrate(int w,int h) {
    memset(integral,0,(w+1)*sizeof *integral);
    for (int y=0;y<h;++y) {
        unsigned row=0, *a=integral+y*(w+1), *b=a+w+1;
        b[0]=0;
        for (int x=0;x<w;++x) {
            row+=cover[y*w+x];
            b[x+1]=a[x+1]+row;
        }
    }
}
static inline float average(int x,int y,int dx,int dy,int w,int h) {
    int left=x>dx ? x-dx : 0, right=x+dx<w ? x+dx+1 : w;
    int low=y>dy ? y-dy : 0, high=y+dy<h ? y+dy+1 : h;
    const unsigned *a=integral+low*(w+1), *b=integral+high*(w+1);
    return (b[right]-b[left]-a[right]+a[left]) / (float)((right-left)*(high-low));
}

DFRoomShade dfBakeRoomShade(int area,int budget) {
    if (area==KITE_SEA || outside(area) || openAir(area)) return (DFRoomShade){0};
    // Extra margin places wall faces inside the filter footprint.
    float spanX=2*(places[area].width+.84f),spanZ=2*(places[area].depth+.84f);
    int w=((int)clamp(ceilf(spanX*10),96,Edge)+15)&~15;
    int h=((int)clamp(ceilf(spanZ*10),96,Edge)+15)&~15;
    // Geometry is authoritative. Retain the original per-room ceiling
    // even for the largest cave, and adapt both blur kernels in metres.
    if (budget<512) return (DFRoomShade){0};
    int available=budget-16*16;
    if (w*h>available) {
        float ratio=sqrtf((float)available/(w*h));
        w=(int)fmaxf(16,w*ratio)&~15;
        h=(int)fmaxf(16,h*ratio)&~15;
        while (w*h>available) {
            if (w>h) w-=16;
            else h-=16;
        }
    }
    float sx=w/spanX, sz=h/spanZ;
    memset(cover,0,w*h);
    int cols=((w+2)/3+15)&~15,rows=((h+2)/3+15)&~15;
    while (cols*rows>budget-w*h) {
        if (cols>rows) cols-=16;
        else rows-=16;
    }
    memset(blockers,0,cols*rows);
    const DFInterior *plan=dfInteriorInfo(area);
    DFFloorGrade grade=plan ? plan->grade : (DFFloorGrade){0};
    for (int i=0;i+2<nv;i+=3) {
        const Vertex *v=verts+i;
        if (!v->a || !v[1].a || !v[2].a) continue;
        if (v->y<.083f && v[1].y<.083f && v[2].y<.083f) continue;
        float high=grade.top+.083f+DFRoomLevels*DFRoomSliceCm*.01f;
        if (v->y>=high && v[1].y>=high && v[2].y>=high) continue;
        V tri[3];
        for (int j=0;j<3;++j) tri[j]=(V){v[j].x,v[j].y,v[j].z};
        if (!grade.top) {
            stamp(tri,3,w,h,cols,rows,sx,sz,grade);
            continue;
        }
        V part[5],rise[4];
        int count=split(part,tri,3,grade,0,-1);
        stamp(part,count,w,h,cols,rows,sx,sz,grade);
        count=split(part,tri,3,grade,grade.top,1);
        stamp(part,count,w,h,cols,rows,sx,sz,grade);
        count=split(rise,tri,3,grade,0,1);
        count=split(part,rise,count,grade,grade.top,-1);
        stamp(part,count,w,h,cols,rows,sx,sz,grade);
    }
    integrate(w,h);
    int nx=(int)fmaxf(1,roundf(.146f*sx)), nz=(int)fmaxf(1,roundf(.146f*sz));
    int fx=(int)fmaxf(nx+1,roundf(.58f*sx)),fz=(int)fmaxf(nz+1,roundf(.58f*sz));
    for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
        float tight=average(x,y,nx,nz,w,h),soft=average(x,y,fx,fz,w,h);
        field[y*w+x]=(unsigned char)fminf(255,.69f*tight+.63f*soft+.5f);
    }
    unsigned floor=dfMetalRoomShade(field,w,h,0);
    if (!floor) return (DFRoomShade){0};
    unsigned walls=dfMetalRoomShade(blockers,cols,rows,1);
    if (!walls) {
        glDeleteTextures(1,&floor);
        return (DFRoomShade){0};
    }
    float bias=fmaxf(.19f,.69f*fmaxf(spanX/cols,spanZ/rows));
    return (DFRoomShade){floor,walls,w*h+cols*rows,cols*rows,1/spanX,1/spanZ,bias};
}
