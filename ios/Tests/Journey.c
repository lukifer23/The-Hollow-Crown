// A reference for an opt-in, real-time Metal campaign capture. The player
// records commands on the host. No save, renderer state or clock is canned.
#include "platform.h"
#include "DFInput.h"
#include "DFTouchInput.h"
#include <sys/stat.h>

static Game game;
static unsigned count,strikes,vault,companions,crypt,anchor,summon;

static void record(Cmd c) {
    step(&game,c);
    if (game.save) finishSave(&game);
    ++count;
    if (game.page==PLAY && game.p.area==VAULT) {
        ++vault;
        if (game.attack) ++strikes;
    }
    if (game.page==PLAY && game.p.area==FIELD && game.party.pet[HARE].active &&
        game.party.pet[BELLWING].active) ++companions;
    const Enemy *captain=game.enemy+UNDERTOW;
    if (game.page==PLAY && game.p.area==CRYPT) {
        ++crypt;
        if (captain->wind) ++anchor;
        if (captain->hp>0 && captain->move) ++summon;
    }
    printf("{{%a,%a,%a,%a,%u,%u},%d,%d,%d,%d,%d,%a,%a,%u,%d,%d,%d,%d,%d,%d},\n",
        (double)c.x,(double)c.z,(double)c.turn,(double)c.tilt,c.held,c.hit,
        game.page,game.p.area,game.p.hp,game.p.puzzle,game.attack,
        (double)game.p.x,(double)game.p.z,game.p.crypt,game.p.gold,game.p.xp,
        captain->hp,captain->wind,captain->attacks,captain->move);
}

static void hold(int ticks) {
    for (int i=0;i<ticks;++i) record(dfInputBuild(&game,1));
}

// Extend the real homestead command stream from the last step indoors.
// Resolve the stick using the same adapter as the field tests, then
// record those actual engine commands for the signed measurement build.
static bool walkWithFriends(void) {
    if (game.page!=PLAY || game.p.area!=HOME || weaponCount(&game.p)<3 ||
        !following(&game.p,HARE) || !following(&game.p,BELLWING)) return false;
    dfInputInit();
    dfTouchSetCameraFollow(true);
    dfTouchSetStick(0,-1);
    for (int i=0;i<240 && game.target!=LEAVE;++i) hold(1);
    if (game.target!=LEAVE) return false;
    dfTouchCancel();
    record((Cmd){.held=A,.hit=A});
    hold(45);
    if (game.p.area!=FIELD || game.page!=PLAY) return false;
    unsigned before=companions;
    for (int side=-1;side<=1;side+=2) {
        dfTouchSetStickLook(side*.81f,0);
        hold(223);
        dfTouchCancel();
        hold(45);
        for (int turn=0;turn<4;++turn) {
            dfTouchSetStick(side,0);
            if (turn==2) dfTouchSetHeld(SPRINT);
            hold(84);
            dfTouchSetStick(0,.91f);
            hold(21);
            dfTouchCancel();
            hold(13);
        }
        dfTouchSetHeld(L);
        dfTouchSetStick(-side,0);
        hold(63);
        dfTouchCancel();
        hold(42);
    }
    hold(120);
    fprintf(stderr,"Field with both companions, %u total ticks and %u on the last walk\n",
            companions,companions-before);
    return game.page==PLAY && game.p.area==FIELD && game.p.hp>0 && companions-before>=1600;
}

int main(int argc,char **argv) {
    bool friends=argc==4 && !strcmp(argv[3],"companions");
    bool tide=argc==4 && !strcmp(argv[3],"lowcrypt");
    if ((argc!=3 && !friends && !tide && !(argc==4 && !strcmp(argv[3],"vault"))) ||
        mkdir(argv[2],0700) || !storage(argv[2])) return 1;
    FILE *commands=fopen(argv[1],"r");
    if (!commands) return 2;
    world();
    init(&game);
    Cmd c;
    printf("static const char dfJourneyName[] = \"%s\";\n",tide ? "lowcrypt" :
           friends ? "companions" : "vault");
    puts("static const DFJourneyStep dfJourney[] = {");
    while (readCommand(commands,&c)) record(c);
    if (!feof(commands) || ferror(commands) || fclose(commands)) return 3;
    if (friends && !walkWithFriends()) {
        fprintf(stderr,"Failed companion walk on page %d in area %d, at %.2f, %.2f\n",
                game.page,game.p.area,game.p.x,game.p.z);
        return 6;
    }
    puts("};");
    if (fflush(stdout) || ferror(stdout)) return 4;
    fprintf(stderr,"Reference journey, %u ticks, %u in vault, %u attacking, final page %d area %d puzzle %d\n",
            count,vault,strikes,game.page,game.p.area,game.p.puzzle);
    if (tide) {
        fprintf(stderr,"Low Crypt play %u, wind-up %u, second phase %u, flags %u, %d coins, %d XP\n",
                crypt,anchor,summon,game.p.crypt,game.p.gold,game.p.xp);
        if (!crypt || !anchor || !summon || game.page!=PLAY || game.p.area!=CHOIR ||
            game.p.crypt!=CRYPT_BITS || !valid(&game.p) || !completed(&game.p,Q_KEEPER)) return 7;
        return 0;
    }
    return strikes && vault && count ? 0 : 5;
}
