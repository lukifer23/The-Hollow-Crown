#include "DFKite.h"
#include "rig.h"

static V planar(V center, V x, V y, float u, float v) {
    return addV(center, addV(scaleV(x, u), scaleV(y, v)));
}

static V radial(V right, float t) {
    return addV(scaleV(right, cosf(t)), (V){0, sinf(t), 0});
}

// The night side, the bevel and the gold meet along shared edges. Overlaid
// decals would flicker against the pale floor, especially in a steep bank.
static void enamel(V center, V u, V v, float radius, float thickness, Color paint) {
    quad(addV(center, scaleV(u, radius)), addV(center, scaleV(v, radius)),
         addV(center, scaleV(v, radius - thickness)), addV(center, scaleV(u, radius - thickness)),
         paint);
}

// A curved quill with two uneven webs. The little gaps open only at
// the edge of a barb, leaving a continuous stem all the way to the tip.
static void bluePlume(V center, V right, float t, float k) {
    static const struct {
        float along, sweep, width, notch;
    } rows[] = {
        {-1.78f, .23f, 0, 0}, {-1.24f, .06f, .13f, 0}, {-.91f, -.04f, .50f, .23f},
        {-.56f, -.1f, .65f, 0}, {-.27f, -.13f, .70f, .32f}, {.08f, -.14f, .71f, 0},
        {.41f, -.11f, .65f, .17f}, {.78f, -.05f, .56f, 0}, {1.08f, .04f, .42f, .15f},
        {1.43f, .19f, .22f, 0}, {1.74f, .39f, 0, 0}
    };
    float a = .38f + .058f * sinf(1.46f * t);
    center.y += .183f * k * sinf(2.15f * t);
    V across = scaleV(radial(right, -a), k), up = scaleV(radial(right, .5f * PI - a), k);
    V shaft[2], edge[2];
    for (int i = 0; i < COUNT(rows); ++i) {
        float h = rows[i].along, x = rows[i].sweep, w = rows[i].width;
        float r = .066f * (1.78f - h) / 3.56f;
        V root[2];
        for (int j = 0; j < 2; j++) {
            int s = j * 2 - 1;
            root[j] = planar(center, across, up, x + s * r, h);
            float span = s * w * (j ? .87f : 1.04f);
            V outer = planar(center, across, up, x + span, h + w * (j ? .64f : .44f));
            if (i > 1) {
                V split = outer;
                if (rows[i].notch > 0)
                    split = addV(outer, scaleV(across, -s * rows[i].notch));
                Color vane = j ? (i % 2 ? 0x0b5b99 : 0x12417d) : (i % 2 ? 0x38e9fa : 0x18bedf);
                quad(shaft[j], edge[j], split, root[j], vane);
                if (rows[i].notch > 0)
                    tri(root[j], split, outer, j ? 0x072953 : 0xf5ffff);
            }
            edge[j] = outer;
        }
        if (i) quad(shaft[0], shaft[1], root[1], root[0], i < 3 ? 0x16416d : 0xe9fffc);
        shaft[0] = root[0];
        shaft[1] = root[1];
    }
}

void dfWindFeather(V center, V right, float time, float gain, float distance) {
    if (gain < .01f) return;
    // Keep a cool rim in front of the sun. Ease up to a wider edge when
    // the original dash is thinner than a pixel on the cover display.
    float far = clamp((distance - 27) / 60, 0, 1);
    float ink = (.075f + .321f * far) * gain;
    float bevel = .052f * (1 - far) * gain;
    const float radius = 5.925f;
    for (int i = 0; i < 24; i++) {
        float t = time * .372f + PI * i / 12;
        V u = radial(right, t), v = radial(right, t + .218f);
        bool key = i % 3 == 0;
        float width = gain * (key ? .341f : .191f);
        enamel(center, u, v, radius, ink, 0x225072);
        enamel(center, u, v, radius - ink, width, key ? 0xffbd3a : 0xfff2a2);
        if (bevel > .001f)
            enamel(center, u, v, radius - ink - width, bevel, key ? 0xa05034 : 0x366484);
        if (i % 6 == 0) {
            V mid = radial(right, t + .109f);
            V tip = addV(center, scaleV(mid, radius + .995f * gain));
            V a = addV(center, scaleV(u, radius)), b = addV(center, scaleV(v, radius));
            V foot = scaleV(addV(a, b), .5f);
            tri(a, tip, foot, 0x1f7797);
            tri(foot, tip, b, 0x64f7ee);
        }
    }
    if (gain >= .07f) bluePlume(center, right, time, gain);
}

// A fold of fire feeds upward from a fixed spot on the coal bed.
// Hot air bends the tip inward. The wider, slower edge is orange and
// thin. The shorter waves inside it catch the light of the core.
static void flare(V bed, float t, float heat, float seed, float r, float half,
                  float rise, const Color *color) {
    static const float profile[]={.84f,.932f,.657f,.424f,.186f,0};
    V last[6];
    float a=seed+.142f*sinf(2.81f*t+seed);
    V front={sinf(a),0,cosf(a)}, side={front.z,0,-front.x};
    float wave=(5.591f+.772f*sinf(seed))*t+3.711f*seed;
    float w=half*heat;
    float h=rise*heat*(.94f+.112f*sinf(3.96f*t+seed*1.386f)+.056f*cosf(wave));
    for (int i=0;i<COUNT(profile);++i) {
        float u=i*.2f;
        float angle=wave-6.873f*u;
        float width=w*profile[i]*(1+.237f*sinf(angle));
        float pull=heat*r*(1-.457f*u*u)+w*u*.281f*sinf(angle);
        float lean=w*u*(.865f*cosf(angle)+.294f*sinf(3.83f*t-8.64f*u+seed));
        V center=planar(bed,front,side,pull,lean);
        center.y+=u*h;
        center.x+=u*u*heat*(.791f+.562f*sinf(2.197f*t));
        V layer[6];
        for (int j=0;j<6;++j) {
            float b=j*PI/3;
            layer[j]=planar(center,front,side,width*.792f*cosf(b),width*sinf(b));
        }
        if (i) {
            for (int j=0;j<6;++j) {
                int k=(j+1)%6;
                Color c=shade(color[i-1],.978f+.052f*sinf(j*PI/3+angle));
                tri(last[j],last[k],layer[j],c);
                if (width) tri(layer[j],last[k],layer[k],c);
            }
        }
        for (int j=0;j<6;++j) last[j]=layer[j];
    }
}

void dfSunFire(V bed, float t, float heat) {
    // The spark spreads across the bowl before the updraft reaches
    // full height. Read time from the moving world, even under the letter.
    static const Color copper[]={0xe9351c,0xf75412,0xff9821,0xfe6b18,0xf6361e};
    static const Color gold[]={0xff7824,0xffaa09,0xffbc21,0xffdf5d,0xff9b2a};
    static const Color white[]={0xffdb47,0xffe95b,0xfff9ae,0xfff5a6,0xffdc54};
    int first=nv;
    float core=clamp(heat*1.391f,0,1);
    float reach=heat*heat*(3-2*heat);
    float rim=reach*(1+.115f*sinf(5.7f*heat));
    for (int j=0;j<7;++j)
        flare(bed,t,rim,j*2*PI/7,1.847f,.997f,2.785f+1.012f*sinf(j*2.43f),copper);
    for (int j=0;j<4;++j)
        flare(bed,t,core,.6f+j*PI/2,.882f,.924f,3.845f+.564f*sinf(j*4.713f),gold);
    flare(bed,t,core,1.7f,0,1.003f,5.214f,white);
    // A few cinders uncurl beyond the tip. Both ends of each life
    // shrink to a point before it comes round to the bed again.
    for (int i=0;i<13;++i) {
        float a=2.4f*i;
        float cycle=(.518f+.073f*sinf(a))*t+.786f*i;
        float age=cycle-floorf(cycle);
        float span=.13f*sinf(age*PI)*reach;
        float angle=a+age*1.719f;
        float x=sinf(angle), z=cosf(angle);
        float r=reach*(.79f+age*(2.21f+.464f*cosf(a)));
        V v={bed.x+r*x+age*age*1.084f,bed.y+core*(1.058f+age*(5.288f+.462f*x)),bed.z+r*z};
        V tip={v.x+z*span*1.687f,v.y+span*3.44f,v.z-x*span*1.687f};
        limb(v,tip,span,.012f*span,4,i%3==1 ? 0xfffa81 : 0xff7b1d);
    }
    appleMaterial(first,DFKiteLight);
    float pulse=1+.072f*sinf(5.317f*t)+.031f*cosf(8.257f*t);
    dfFXLight(bed.x,bed.y+4.137f*core,bed.z,16.49f*core,0xff7934,1.674f*core*pulse);
    dfFXFlame(bed.x,bed.y+1.46f*core,bed.z,2.986f*core,0xffaa32,t);
    dfFXFlare(bed.x,bed.y+2.561f*core,bed.z,4.881f*core,0xffb540,.358f*core);
}
