#pragma once
#include "conversations.h"

// Only the Last Watch measurement builds this record. The ordinary
// game already owns the traveler's notes and the flag in the save.
typedef struct {
    unsigned marks;
    int pin;
    int16_t x,z;
    uint8_t set,guard,trader,sage,bess,chart;
    int16_t pan;
} DFWatchVisit;

static inline DFWatchVisit dfWatchVisit(const Game *g) {
    const Save *p=&g->p;
    const MapFlag *flag=p->flagsOnMap;
    bool open=g->page==MAP && g->regionChart;
    return (DFWatchVisit){
        p->passRead,g->pin,flag->set ? flag->x : 0,flag->set ? flag->z : 0,flag->set,
        storiesAsked(p,GUARD),storiesAsked(p,TRADER),storiesAsked(p,SAGE),storiesAsked(p,BESS),
        open,open ? g->chartPan : 0
    };
}
