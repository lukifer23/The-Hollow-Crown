// Take Number Nine from supper to the Grand Rook using the ordinary route.
#include "../../tests/pilot.h"
#include "../../tests/itinerary.h"
#include "platform.h"
#include "ReturnShot.h"
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char **argv) {
    if (argc!=2 || mkdir(argv[1],0700) || chdir(argv[1]) || !storage(".")) return 1;
    world();
    if (!startRecording("route") || !directTrip("treasures") || !verifyRun(&g,"treasures")) return 2;
    mark("beforeWatch");
    for (int i=0;i<weaponCount(&g.p) && g.p.weapon!=SWORD;++i) press(RIGHT);
    if (g.p.weapon!=SWORD) return 3;
    strollTo(WATCH_DOOR);
    use(WATCH_DOOR);
    if (g.page!=PLAY || g.p.area!=TRAINING) return 4;
    look(0,1.5f,.078f);
    passWatch();
    for (int i=0;i<weaponCount(&g.p) && g.p.weapon!=MAUL;++i) press(RIGHT);
    if (!panInHand(&g.p)) return 5;
    go(3.67f,-3.44f);
    go(5.42f,-6.4f);
    use(PARADE_DRUM);
    if (g.page!=PLAYBILL) return 6;
    for (int i=0;i<ACTS && g.parade.act!=ROOK_ACT;++i) press(RIGHT);
    press(A);
    bool swing=false,returned=false;
    for (int i=0; i<300 && g.page==PLAY && !g.fight.reflected; ++i) {
        Cmd c={0};
        for (int j=0;j<PROJECTILES;++j) {
            const Missile *m=g.fight.shots+j;
            if (m->left<=0) continue;
            if (!swing && m->owner==ROOK && dist(m->x-g.p.x,m->z-g.p.z)<3.86f) {
                swing=true;
                c.hit=X;
            }
            if (m->reflected && !returned) {
                if (!swing || m->damage!=24 || m->owner>=0 || m->weapon!=STAFF) return 7;
                mark("panReturn");
                returned=true;
            }
        }
        cmd(c);
    }
    mark("panLanding");
    if (!returned || !dfPanLanded(&g)) return 8;
    for (int i=0; i<52; ++i) cmd((Cmd){0});
    if (!dfPanLanded(&g)) return 9;
    printf("PASS Number Nine turned back a Rook shot, 24 to 12 through armor, %d ribbons\n",
           g.parade.ribbons);
    stopRecording();
    return 0;
}
