#include "gl.h"
#if defined(__APPLE__)
#include "DFMeadow.h"
#if defined(DF_IOS_PORT)
#include "DFPoseClock.h"
static struct {
    float side,height,depth,strength;
    bool sprays;
} sight;
int dfCanopyOpening(float values[4]) {
    if (!sight.sprays || sight.strength<=0) return 0;
    values[0]=sight.side;
    values[1]=sight.height;
    values[2]=sight.strength;
    values[3]=sight.depth;
    return 1;
}
#endif
static float clearance;
float dfTreeClearance(void) { return clearance; }
#endif

// An opaque tree and a tree between the eye and the traveler use the
// same vertices. The latter gets a narrow depth transition. At chest
// height the trunk reappears just ahead of the player. Low boughs lift
// the transition away from the head. No per-tree state survives a frame.
typedef struct {
    GLuint buffer;
    int first, count;
#if defined(DF_IOS_PORT)
    bool threatOnly;
#endif
} CrownDraw;

static struct {
    float start, end, shoulder, offset, sideX, sideZ;
    int count;
    bool enabled;
    CrownDraw trees[16];
} cut;

void beginCutaway(const Game *g) {
    const Save *p = &g->p;
    cut.count = 0;
#if defined(DF_IOS_PORT)
    sight.depth = sight.strength = 0;
    sight.sprays=false;
#endif
    cut.enabled = outside(p->area) && g->page > CREATE;
    if (!cut.enabled)
        return;
    bool close = g->opt.firstPerson && g->page == PLAY;
    float x = p->x, z = p->z;
    float h = g->y + (p->riding ? 1.95f : 1.23f);
    // Dialogue and field sketches have their own lens. In those shots
    // the subject can be several metres away from the traveler's feet.
    if (g->page == TALK &&
        (actorIndex(g->dialog) >= 0 || g->dialog == FOX_PERCH || g->dialog == WICK ||
         g->dialog == RIVER_WARDEN)) {
        Site actor = liveSite(g, g->dialog);
        x = actor.x;
        z = actor.z;
        h = 1.12f;
    } else if (g->page == PLAY && g->stag.glass) {
        x = g->stag.at.x;
        z = g->stag.at.z;
        h = 1.84f;
        close = false;
    } else if (g->page == PLAY && g->wild.glass) {
        const Bloom *b = nectarBeds + g->wild.glass - 1;
        x = b->at.x;
        z = b->at.z;
        h = 1;
        close = false;
    } else if (g->page == PLAY && neighborInView(g)) {
        const Haunt *h_ = haunts + g->neighbors.looking - 1;
        x = h_->at.x;
        z = h_->at.z;
        h = .5f;
        close = false;
    } else if (g->page == PLAY && g->wild.road) {
        Roost h_ = roadPerch(g, g->wild.road - 1);
        x = h_.at.x;
        z = h_.at.z;
        h = h_.height + .3f;
        close = false;
    } else if (g->page == PLAY && g->wild.progress && g->wild.subject >= 0) {
        const Animal *animal = g->wild.animal + g->wild.subject;
        x = animal->at.x;
        z = animal->at.z;
        h = .42f + animal->lift;
        close = false;
    }
    float d = (x - eye.x) * sinf(yaw) + (z - eye.z) * cosf(yaw);
    cut.offset = close ? 0
                       : clamp(((x - eye.x) * cosf(yaw) - (z - eye.z) * sinf(yaw)) / fmaxf(.4f, d),
                               -.49f, .49f);
    cut.sideX = cosf(yaw);
    cut.sideZ = -sinf(yaw);
    cut.start = close ? .39f : clamp(d - .43f, .41f, 6.39f);
    cut.end = cut.start + (close ? .56f : 1.06f);
    cut.shoulder = surface(p->area, x, z) + h;
#if defined(DF_IOS_PORT)
    if (g->page==PLAY && !g->stag.glass && !g->wild.glass && !g->wild.road &&
        !g->wild.progress && !neighborInView(g)) {
        V aim;
        float weight=dfThreatSight(g,&aim);
        if (weight>0) {
            float dx=aim.x-eye.x,dz=aim.z-eye.z;
            float along=dz*cut.sideX-dx*cut.sideZ;
            float across=dx*cut.sideX+dz*cut.sideZ;
            if (along>1 && fabsf(across)<1.1f*along) {
                sight.depth=along;
                sight.side=across/along;
                sight.height=(aim.y-eye.y)/along;
                sight.strength=weight*clamp((along-1)*1.5f,0,1);
            }
        }
    }
#endif
}

// Return true when the opaque range must be split. Spans remain in
// buffer order so that crossing a page adds at most one buffer binding.
bool trimTree(GLuint buffer, int start, int end, Tree t, float depth, float side) {
#if defined(__APPLE__)
    clearance = 1;
#endif
    if (!cut.enabled || t.kind == TREE_BOULDER)
        return false;
    float radius = 2.47f * t.size;
#if defined(DF_IOS_PORT)
    // Only send crowns close to the line from the lens to the focused
    // foe to the ordered cutaway pass. The opening tapers toward the lens.
    bool threat=sight.depth>0 && depth-radius<sight.depth && side<radius+1.1f*sight.depth+1.48f;
    if (threat) {
        float x=(t.x-eye.x)*cut.sideX+(t.z-eye.z)*cut.sideZ;
        float d=clamp(depth,0,sight.depth);
        threat=fabsf(x-d*sight.side)<radius+.25f+1.19f*d/sight.depth;
    }
    if (depth < -radius || (!threat && (depth-radius>=cut.end+2.04f ||
        side>radius+.91f*cut.end+.84f))) return false;
#else
    if (depth < -radius || depth - radius >= cut.end + 2.04f ||
        side > radius + .91f * cut.end + .84f)
        return false;
#endif
    // Discard is expensive for large crowns on a tile GPU. On both
    // sides of the transition use a CPU decision for the entire span.
    // Use a signed projection here: portraits and glides can be off-axis.
    float x = (t.x - eye.x) * cut.sideX + (t.z - eye.z) * cut.sideZ;
    float along = clamp(depth, 0, cut.end);
    float margin = fmaxf(depth - cut.end - .61f * radius,
                         fabsf(x - along * cut.offset) - .865f * radius - .43f);
    if (margin >= .39f) {
#if defined(__APPLE__)
        clearance = clamp((margin - .39f) * 1.35f, 0, 1);
#endif
#if defined(DF_IOS_PORT)
        if (!threat) return false;
#else
        return false;
#endif
    }
#if defined(DF_IOS_PORT)
    else clearance=0;
#endif
    if (margin < -.39f || depth + radius < cut.start - 2.f)
        return true;
    if (cut.count == COUNT(cut.trees)) {
        ++stats.coverFallback;
        return depth < cut.end && side < radius + .53f;
    }
    CrownDraw *last = cut.count ? cut.trees + cut.count - 1 : NULL;
    CrownDraw span = {.buffer=buffer, .first=start, .count=end-start};
#if defined(DF_IOS_PORT)
    // The traveler's depth clip can remove an unrelated part of the same
    // tree. Keep that clip off spans admitted only for the sightline.
    span.threatOnly = margin>=.39f;
    if (span.threatOnly) sight.sprays=true;
    if (last && last->threatOnly!=span.threatOnly) last=NULL;
#endif
    if (last && last->buffer == buffer && last->first + last->count == start)
        last->count += end - start;
    else
        cut.trees[cut.count++] = span;
    return true;
}

void finishCutaway(GLuint leaves, GLuint world, int area) {
    if (!cut.count)
        return;
    cameraUniforms(leaves, area);
    Uniform4f(GetUniformLocation(leaves, "opening"), cut.start, 1.f / (cut.end - cut.start),
              cut.shoulder, cut.offset);
#if defined(DF_IOS_PORT)
    // This program does not sample the survey atlas. Reuse the four
    // uniform slots for the second opening without growing every draw.
    Uniform4f(GetUniformLocation(leaves, "survey"), sight.side, sight.height,
              sight.strength, sight.depth);
#endif
    GLuint current = 0;
    for (int i = 0; i < cut.count; i++) {
        CrownDraw draw = cut.trees[i];
#if defined(DF_IOS_PORT)
        if (draw.threatOnly!=(i>0 && cut.trees[i-1].threatOnly))
            Uniform4f(GetUniformLocation(leaves, "opening"), cut.start,
                      draw.threatOnly ? 0 : 1.f / (cut.end - cut.start), cut.shoulder, cut.offset);
#endif
        if (current != draw.buffer) {
            current = draw.buffer;
            BindBuffer(GL_ARRAY_BUFFER, current);
            VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), 0);
            VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), (void *)12);
        }
        stats.coverDraws++;
        stats.coverTris += draw.count / 3;
        landBatch(draw.buffer, draw.first, draw.count);
    }
    UseProgram(world);
}
