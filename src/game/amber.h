#pragma once

// The Underfair is a side journey. Physical evidence, the weights actually
// left in each pan and who made it home belong to the world. A bundle off
// the rack returns to its hook when the traveler puts it down or leaves.
enum {
    MET_HOBB = 1,
    HUB_MARK = 2,
    SAW_CHALK = 4,
    BOOT_MARK = 8,
    SAW_FAIR = 16,
    HEARD_IRIS = 32,
    FAIR_SPAN = 64,
    MET_IRIS = 128,
    COAXED = 256,
    LED_ACROSS = 512,
    IN_YARD = 1024,
    AMBER_RETURN = 2048,
    WEST_LOAD = 12,
    EAST_LOAD = 18,
    HATCH_FREE = 1 << 24,
    READ_RULE = 1 << 25,
    AMBER_BITS = (1 << 26) - 1,
    GOODS_MASK = 63,
    SPAN_TICKS = 105
};
typedef struct {
    Point at;
    float bearing, step, speed;
    int carrying, lowering;
    bool moving, waiting;
} Caravan;

static inline unsigned panGoods(unsigned w, int side) {
    return (w >> (side ? EAST_LOAD : WEST_LOAD)) & GOODS_MASK;
}
static inline int panHooks(int side) {
    return side ? 3 : 2;
}
static inline int panNeed(int side) {
    return side ? 10 : 7;
}
static inline int goodAt(int id) {
    return id - FREIGHT_1 + 1;
}
static inline bool goodsHere(unsigned w, int weight) {
    return ((panGoods(w, 0) | panGoods(w, 1)) & (1u << (weight - 1))) == 0;
}
