#include "interface.h"

static int paperX(float x) {
    return 204 + (int)roundf(x * .6875f);
}
static int paperY(float z) {
    return 237 - (int)roundf((z - HEART_Z) * .6875f);
}

void regionMap(Game *g) {
    const Save *p = &g->p;
    int selected = markedPlace(p, g->row);
    panel(15, 11, 610, 456);
    drawPaper();
    label(34, 19, 1, GOLD, "Hearthvale");
    label(391, 27, 0, TEAL, "%d / %d recorded", __builtin_popcount((unsigned)p->placesRead),
          NMARKS);
    label(41, 72, 0, CREAM, "N");
    if (roadOpen(p)) {
        for (int i = 0; i < nlanes; i++) {
            if (!relitLane(i))
                continue;
            for (int j = 1; j < lanes[i].count; ++j) {
                Point a = lanes[i].path[j - 1], b = lanes[i].path[j];
                int n = (int)ceilf(dist(b.x - a.x, b.z - a.z) / 6.f);
                for (int t = 0; t < n; ++t) {
                    int x = paperX(a.x + (b.x - a.x) * t / n),
                        y = paperY(a.z + (b.z - a.z) * t / n);
                    rect(x - 1, y - 1, 3, 3, TEAL, 255);
                }
            }
        }
    }
    if(p->garland>=VOWS_ALIGHT) {
        for(int leg=0;leg<2;leg++)
            for(int at=0;at<SOUTH_FRACTION;at+=1024) {
                Point q=mailPoint(leg,at);
                rect(paperX(q.x)-2,paperY(q.z)-2,5,5,INK,186);
                rect(paperX(q.x)-1,paperY(q.z)-1,3,3,0xff92af,255);
            }
    }
    if(selected<0) mapTrail(g,paperX,paperY,false);
    for (int i = 0; i < NMARKS; ++i) {
        if (!(p->placesRead & (1 << i)))
            continue;
        int x = paperX(waymarks[i].x), y = paperY(waymarks[i].z);
        rect(x - 5, y - 5, 11, 11, INK, 255);
        rect(x - 3, y - 3, 7, 7, GOLD, 255);
    }
    if(p->garland>=VOWS_ALIGHT) {
        int x=paperX(g->hart.at.x),y=paperY(g->hart.at.z);
        icon(x-12,y-26,24,I_BLOOM,INK);
        icon(x-10,y-24,20,I_BLOOM,0xff92af);
    }
    int x = paperX(p->x), y = paperY(p->z);
    for (int j = 0; j <= 13; ++j)
        rect(x - 1 + sinf(p->yaw) * j, y - 1 - cosf(p->yaw) * j, 3, 3, CREAM, 255);
    rect(x - 5, y - 5, 11, 11, INK, 255);
    rect(x - 3, y - 3, 7, 7, 0xffffff, 255);
    if (selected >= 0) {
        const Waymark *m = waymarks + selected;
        icon(paperX(m->x) - 14, paperY(m->z) - 26, 28, I_PIN, GOLD);
        paragraph(m->name, 391, 73, 218, GOLD);
        const char *line = inscription(p,selected);
        if (selected == LINTEL && roadOpen(p))
            line = p->towpath & ROAD_PASS
                ? "Ride the market cart to Brindlewick. Tippet trades on the farm road."
                : "The lamps led to an order from the palace. Why seal a river?";
        paragraph(line, 391, 132, 218, CREAM);
        label(391, 305, 0, TEAL, "%.0f m from here", dist(m->x - p->x, m->z - p->z));
    } else {
        static const char *const names[] = {
            "Brindlewick", "The Golden Fields", "Willowwood",     "Greywater Valley",
            "The Ridge",   "Old King's Road",   "Sunken Orchard", "Blackroot Approach"};
        Point to;
        if(g->opt.guide && destination(g,&to)){
            icon(paperX(to.x)-14,paperY(to.z)-26,28,I_PIN,TEAL);
            paragraph(mapGoal(g),391,73,218,GOLD);
        } else paragraph(names[districtAt(p->x, p->z)], 391, 73, 218, GOLD);
        paragraph(
            p->garland>=VOWS_ALIGHT
                ? (roadOpen(p) ? "Pink dots trace the wedding post. The flower marks Mallow. Green dots trace the towpath."
                               : "Pink dots trace the wedding post. The flower marks Mallow. She visits all three stops every six hours.")
            : roadOpen(p)
                ? "The green dots trace the lamplit towpath. It runs past the Toll House to the "
                  "farm and the mill."
                : "White marks your spot. Stop at places that catch your eye and press A to put "
                  "them on your map.",
            391, 132, 218, CREAM);
        label(391, 305, 0, TEAL, "%.0f m from the bell", dist(p->x + 3, p->z - 1));
    }
    label(391, 337, 0, CREAM, "X    Village map");
    label(391, 364, 0, TEAL, "Y    People");
    label(391, 391, 0, CREAM, "Up / Down    Browse");
    label(-320, 426, 0, GOLD, "%s",
          selected >= 0 ? "A   Mark this place          B   Journal"
                        : mapAction(g));
}
