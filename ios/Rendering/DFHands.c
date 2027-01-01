#include "DFHands.h"
#include <stdlib.h>

enum {
    PAD = CURL + 4, KNUCKLE = PAD + 4, MIDDLE = KNUCKLE + 4,
    CREASE = MIDDLE + 4, THUMB = CREASE + 4, THENAR
};
_Static_assert(THENAR < MAX_JOINTS, "view hand pose");

typedef struct {
    int16_t x, y, z;
    int8_t nx, ny, nz;
    uint8_t joint, ink, value;
} HandPoint;
typedef struct {
    const HandPoint *points;
    const uint16_t *indices;
    int count, length;
} HandMesh;
#define HAND_MESH(m) {m##Points, m##Faces, COUNT(m##Points), COUNT(m##Faces)}
#include "DFHands.inc"

// The foreground draw already has its own depth plane and daylight.
// Shade each shared vertex once in that camera, including mirrored
// left hands and the varying length of the sleeve. No new draw calls.
static void draw(const Rig *r, const HandMesh *mesh) {
    Vertex posed[1024];
    if (mesh->count > COUNT(posed) || nv + mesh->length > COUNT(verts)) abort();
    for (int i = 0; i < mesh->count; ++i) {
        const HandPoint *p = mesh->points + i;
        const Joint *j = r->pose + p->joint;
        V v = transform(j, (V){p->x / 8192.f, p->y / 8192.f, p->z / 8192.f});
        float z = p->nz;
        if (p->joint == SLEEVE) {
            float length2 = j->z.x*j->z.x + j->z.y*j->z.y + j->z.z*j->z.z;
            z /= fmaxf(.01f, length2);
        }
        V n = vector(j, (V){p->nx, p->ny, z});
        n = scaleV(n, 1 / sqrtf(fmaxf(1, n.x*n.x + n.y*n.y + n.z*n.z)));
        float key = fmaxf(0, -.45f*n.x + .74f*n.y - .5f*n.z);
        float level = .806f + .137f*n.y + .277f*key;
        if (p->ink == TRIM || p->ink == METAL || p->ink == PIPING)
            level += .24f*key*key*key*key;
        if (p->ink == EMBER) level = 1.17f;
        Color c = shade(r->palette[p->ink][8], level * (p->value / 128.f));
        posed[i] = (Vertex){v.x, v.y, v.z, c >> 16, c >> 8, c, 255};
    }
    for (int i = 0; i < mesh->length; ++i)
        verts[nv++] = posed[mesh->indices[i]];
}

V dfClosedHand(const Rig *r, int weapon, bool other) {
    bool bell = weapon == MAUL && !other;
    draw(r, bell ? &bellGrip : weapon == MAUL ? &panGrip :
            weapon == SWORD ? &hiltHand : &uprightGrip);
    return transform(r->pose+FIST, bell ? (V){.063f, -.012f, -.103f} :
                     (V){.047f, -.012f, -.082f});
}

void dfBracer(const Rig *r) {
    draw(r, &turnedCuff);
}

static V average(V a, V b) { return scaleV(addV(a, b), .5f); }

// Each joint crease has its own ring shared by the two phalanges.
// The affine midpoint keeps its center on the real hinge.
static Joint blend(Joint a, Joint b) {
    return (Joint){average(a.pos, b.pos), average(a.x, b.x),
                   average(a.y, b.y), average(a.z, b.z)};
}

static void creases(Joint *j, int i) {
    j[KNUCKLE+i] = blend(j[FIST], j[FINGER+i]);
    j[MIDDLE+i] = blend(j[FINGER+i], j[CURL+i]);
    j[CREASE+i] = blend(j[CURL+i], j[PAD+i]);
}

void dfStringHand(Rig *r, float release) {
    Joint *j = r->pose;
    static const float offset[] = {0, 0, .013f, .027f};
    for (int i = 0; i < 4; ++i) {
        float t = clamp(release*1.35f - i*.116f, 0, 1);
        // The two padded tips finish opening as the string clears.
        V hinge = {offset[i]-.034f, 0, .010f};
        rotateJoint(j+PAD+i, j+CURL+i, hinge, 0, (.51f-.065f*i)*t*t, 0);
        creases(j, i);
    }
    draw(r, &stringTab);
}

void dfSpellHand(Rig *r, float open) {
    Joint *j = r->pose;
    static const float tip[] = {.17416f, .18601f, .17732f, .15915f};
    for (int i = 0; i < 4; ++i) {
        float flex = 1 - clamp(open*1.21f - i*.113f, 0, 1);
        rotateJoint(j+PAD+i, j+CURL+i, (V){0, tip[i], .006f}, .46f*flex, 0, 0);
        creases(j, i);
    }
    float tuck = 1-open;
    rotateJoint(j+THUMB, j+FIST, (V){.078f, .057f, .019f}, .42f*tuck, -.56f*tuck, .18f*tuck);
    j[THENAR] = blend(j[FIST], j[THUMB]);
    draw(r, &spellHand);
}
