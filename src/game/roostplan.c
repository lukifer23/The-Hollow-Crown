#include "game.h"

// Also used by the footpath survey, which has no running story.
bool roostBuilt(const Save *p) {
    return (p->roost & ROOST_BUILT) == ROOST_BUILT;
}
int roostTray(const Save *p) {
    return p->roost / ROOST_TRAY & 3;
}
int roostGuest(const Save *p) {
    return p->roost / ROOST_VISITOR & 7;
}
int roostStays(const Save *p) {
    return p->roost / ROOST_STAY & ROOST_STAYS;
}
int roostBed(const Save *p, int i) {
    return (unsigned)i < ROOST_GUESTS ? (p->roostRoom >> (i * 2)) & 3 : 0;
}
Site roostSite(const Save *p, int site, Site s) {
    if (site == ROOST_DOOR && (p->roost & ROOST_POSTS))
        s.name = roostBuilt(p) ? "The Dragon House" : "Check the building list";
    if (site == ROOST_TABLE && roostTray(p) == ROOST_BREAKFAST)
        s.name = "Put the tray back";
    if (site == ROOST_BASIN && roostTray(p) == SOFT_BRUSH)
        s.name = "Put the brush back";
    if (site == ROOST_BOOK && roostTray(p) == GOOD_BOOK)
        s.name = "Put the book back";
    if (site == ROOST_BED + roostGuest(p)) {
        s.color = 0x72ffe3;
        static const char *const service[] = {"Make up the bed", "Serve breakfast", "Brush the scales", "Read aloud"};
        s.name = p->roost & ROOST_READ ? "A sleeping dragon" : service[roostTray(p)];
    }
    if (site == ROOST_GUESTBOOK)
        s.name = p->roost & ROOST_READ ? "Invite the next guest" : "Check the guest book";
    return s;
}
