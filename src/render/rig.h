#pragma once
#include "render.h"

typedef struct {
    // Load a complete eight-byte point directly on the handheld.
    _Alignas(8) int16_t x;
    int16_t y, z;
    uint8_t joint;
} JointPoint;
typedef struct {
    uint16_t a, b, c;
    uint8_t paint, light;
} Facet;
enum { BACK_HIDDEN = 16 }; // Added to light by tools/backs.c
typedef struct {
    const JointPoint *points;
    const Facet *faces;
    int count, triangles;
} Model;
#define MODEL(name) {name##_points, name##_faces, COUNT(name##_points), COUNT(name##_faces)}
typedef struct {
    V pos, x, y, z;
} Joint;
enum { MAX_JOINTS = 32, MAX_PAINTS = 32 };
typedef struct {
    Joint pose[MAX_JOINTS];
    Color palette[MAX_PAINTS][16];
#if defined(__APPLE__)
    const uint8_t *finish; // per pigment, or NULL for ordinary opaque paint
#endif
#ifndef TEKKO
    // A face can be in bounds but outside the dyes supplied for its costume.
    uint32_t paints;
#endif
} Rig;

static inline V addV(V a, V b) {
    return (V){a.x + b.x, a.y + b.y, a.z + b.z};
}
static inline V scaleV(V v, float f) {
    return (V){v.x * f, v.y * f, v.z * f};
}
static inline V vector(const Joint *j, V v) {
    return addV(scaleV(j->x, v.x), addV(scaleV(j->y, v.y), scaleV(j->z, v.z)));
}
static inline V transform(const Joint *j, V v) {
    return addV(j->pos, vector(j, v));
}

void crossRider(const Game *g, const Joint *body);
void rootJoint(Joint *j, V base, float yaw, float scale);
void rotateJoint(Joint *j, const Joint *parent, V hinge, float bend, float twist, float roll);
void pigment(Rig *r, int index, Color tint);
void paintRig(Rig *r, const Color *palette, int n);
// To and fro at one speed, or another, or on the way from one to the other.
// Never multiply t by something that changes: t is a big number, and all of it jumps.
static inline float twoSpeeds(float t, float slow, float quick, float k, float phase) {
    return (1 - k) * sinf(t * slow + phase) + k * sinf(t * quick + phase);
}
void modelVertices(const Rig *r, const Model *m, V *out);
void drawModel(const Rig *r, const Model *m);
#if defined(DF_IOS_PORT)
void drawModelFrom(const Rig *r, const Model *m, V viewer);
#endif
void drawEmbers(const Rig *r, const Model *m, int remaining, float height);
void traveler(const Game *g, V feet, float angle);
void postRider(const Game *g, const Joint *saddle);
void skyRider(const Game *g, const Joint *saddle);
void windDragon(const Game *g);
void villager(const Game *g, int id, V feet, float angle, float distance);
void passingVillager(const Game *g, int id, V feet, float angle, float distance, bool draw);
// Use the same pose identities at the table and on the way home.
enum { BAKER_POSE = 53, CLERK_POSE = 57, GUEST_POSE = 71, NEWCOMER_POSE = 83, VISITOR_POSE = 400 };
void visitor(const Game *g, int id, V feet, float home, float reach, bool seated);
Point footing(int area, float x, float z, float yaw, float size);
typedef struct {
    V at;
    float weight;
} TineRest;
V listeningFork(int site);
typedef struct {
    float tuck, arc, land, turn, side, forward;
    const HoofTracks *tracks;
    const TineRest *rest;
#if defined(DF_IOS_PORT)
    const struct DFReins *ride;
    V *studs;
#endif
} HartSpring;
HartSpring hartSpring(const Game *g);
void drawSocks(const Joint *feet);
enum { WILD_HART, LETTER_POST, WEDDING_POST, HILL_BLANKET, LISTENING_STAG, CLOUD_POST, STAR_POST };
enum { SOCKED = 1 << 20 }; // Four, and none of them match
enum { POST_FINERY = 8 }; // What's on the antlers goes above the post, counted from one
void drawHat(const Joint *neck, int id, int style, float t);
void drawAntlers(const Joint *skull, int id, float t, float speed);
void drawBlanket(const Joint *body, int id, float t);
void drawRabbit(const Joint *pose, int id, float t);
void drawBellwing(const Joint *pose, int id, float t);
void wardenArmor(const Rig *r, float t); // See longwatch.c
void hillSheep(V at, float angle, float t, float phase, float pace, float size, Point grade, int id,
               float pink, float forage);
Joint sunhart(V origin, float angle, float t, float phase, float speed, float size, int post,
              float graze, Point grade, HartSpring spring);
void wildModel(int kind, V origin, float yaw, float time, float phase, float pace, float size,
               Point grade, float forage);
void roostOnTines(const Joint *head, float t, float speed);
void fireTern(V foot, const FlightPath *f, float t);
Joint sailback(SkyPose p, float t, bool far);
void restingDrake(V pillow, float angle, float t, float size, float call, float sleep);
void drake(V origin, float angle, float time, float size, float flight, float call, int worn);
void drakePitch(float angle); // Nose down, or right over the top
#if defined(__APPLE__)
void dfDrakeCruise(V origin,float angle,float t,float size,float flap,float bank,float climb,
                   float dive,float landing,int worn);
#endif
const Joint *drakeSaddle(void); // Of whoever was drawn last
void drakeCoat(const Color *coat); // Somebody else's. NULL puts Cinder's back
void bellwingGrown(bool on); // Cinder, the way she'd like to be
void drakeTouchdown(V origin, float angle, float t, float size, float bank, float settled);
void drakeAloft(V origin, float angle, float t, float size, float flap, float bank, float dive, int worn);
void perchedDrake(V at, float angle, float time, float size, int worn);
void trailDrake(const Buddy *b, int area, float height, float t, float size, bool bell, int worn);
void hare(V origin, float angle, float time, float size, float phase, float hop, int worn);
void restingFriend(V cushion, float angle, float t, float size, int kind, int worn);
void rook(const Enemy *e, V pos, float time);
void coach(const Enemy *e, V pos, float time);
void owl(const Enemy *e, V pos, float time, float scale, int cap); // No cap below zero
void bestCap(V at, V up, V side, V front, float size, int feathers);
typedef struct {
    float yaw, lie, sit, look, awake, joy, stride, pace;
} WolfPose;
void otterCub(V at, float turn, float t, float phase, float pace);
void denWolf(V at, const WolfPose *q, float t, float size, Point grade, int pup);
void opponent(const Enemy *e, int kind, V pos, float t, Point grade);
