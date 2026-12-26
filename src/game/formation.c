#include "formation.h"

Point walkArrival(const Game *g, bool dog) {
    const Save *p=&g->p;
    bool together=walkingWithYou(p) && (p->pets & WALKIES);
    bool close=(p->braid & WALK_CLOSE)!=0;
    float size=dog ? .42f : .36f;
    float height=surface(p->area,p->x,p->z);
    // Begin just behind as usual. With company, keep a lane each.
    float width=dog ? (close ? 1.01f : 1.35f) : (close ? .86f : 1.05f);
    float back=dog ? .92f : .81f;
    float angle=together || close ? atan2f(width,back) : 0;
    float radius=together || close ? dist(width,back) : dog ? 1.4f : 1.2f;
    const float offset[]={0,.42f,-.42f,.86f,1.31f,-.74f,1.72f,2.2f,-1.21f,2.74f,-1.78f,-2.28f};
    for (int n=0;n<COUNT(offset);++n) {
        float yaw=p->yaw+(dog ? 1 : -1)*(angle+offset[n]);
        float dx=-radius*sinf(yaw), dz=-radius*cosf(yaw);
        Point at={p->x+dx,p->z+dz};
        if (solid(p->area,at.x,at.z,size) ||
            solid(p->area,p->x+.5f*dx,p->z+.5f*dz,.28f) ||
            fabsf(surface(p->area,at.x,at.z)-height)>.78f ||
            occupied(g,p->area,at.x,at.z,size))
            continue;
        if (!dog && together && g->pets.area==p->area &&
            dist(at.x-g->pets.dog.x,at.z-g->pets.dog.z)<.85f)
            continue;
        return at;
    }
    // An exceptionally tight landing. Let the team take the next step
    // from the traveler's safe footprint instead of behind a closed door.
    return (Point){p->x,p->z};
}
