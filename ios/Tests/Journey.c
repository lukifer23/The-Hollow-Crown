// A reference for an opt-in, real-time Metal campaign capture. The player
// records commands on the host. No save, renderer state or clock is canned.
#include "platform.h"
#include "DFInput.h"
#include "DFMotion.h"
#include "YardRun.h"
#include "DFWatchVisit.h"
#include "DFDeepVisit.h"
#include <stdlib.h>
#include <sys/stat.h>

static Game game;
// Offline only. Keep the reference table and measured binary unchanged.
static FILE *offers;
static unsigned count,strikes,vault,companions,crypt,anchor,summon;
static unsigned escort,arrived,wolfWind,departed;
static unsigned hollows,slam;
static bool book,yard,pass,underdeep;
static int payBefore=-1;
static unsigned movingGuard,restGuard,airborne,fastRun;
static unsigned visorTicks,walkGuard,swings,quick,fullDraw,loosed,bolts;

static bool shepherd;
static unsigned flights[SKY_DOWN+1], landings, discoveries;
static int previousXP;

// Require the complete crossings even if the reference and device both
// skip a leg. The whistle lesson must follow the rescue, once, at Low Call.
static bool watchFlight(void) {
    const HighWind *w=&game.wind;
    unsigned bits=game.p.sail;
    if ((bits & discoveries)!=discoveries || !validWind(&game.p)) return false;
    if ((bits & WING_CALL) && !(discoveries & WING_CALL)) {
        if (landings!=1 || !(discoveries & CUT_LOOSE) || game.page!=WIND_TALE ||
            game.inspected!=LOW_CALL || !w->first || game.p.xp!=previousXP+40) return false;
    }
    previousXP=game.p.xp;
    discoveries=bits;
    if (game.page==SKY_LIFT) {
        unsigned v=w->voyage;
        if (v<SKY_RESCUE || v>SKY_DOWN || v!=landings+1 ||
            flights[v]!=(unsigned)w->tick || game.p.area!=FIELD ||
            bits!=(v==SKY_RESCUE ? (SKY_BITS & ~WING_CALL) : SKY_BITS)) return false;
        flights[v]++;
    } else if (landings<SKY_DOWN && flights[landings+1]) {
        if (game.page!=PLAY || w->voyage || game.y ||
            flights[landings+1]!=(landings ? CROSS_TICKS : RESCUE_TICKS)) return false;
        if (landings) {
            bool up=landings==SKY_RESCUE;
            const Site *perch=sites+(up ? HIGH_CALL : LOW_CALL);
            if (!(fabsf(game.p.x-perch->x-(up ? 3.05f : -3.05f))<.001f &&
                  fabsf(game.p.z-perch->z)<.001f)) return false;
        }
        landings++;
    }
    return true;
}

static void record(Cmd c) {
    step(&game,c);
    if (game.save) finishSave(&game);
    ++count;
    if (shepherd && !watchFlight()) {
        fprintf(stderr,"Sailback tick %u, page %d, leg %d at %d, flags %x, %u landings, %d XP\n",
                count,game.page,game.wind.voyage,game.wind.tick,game.p.sail,landings,game.p.xp);
        exit(15);
    }
    if (offers) fprintf(offers,"%u,%d,%d,%d\n",count,game.page,game.p.area,dfOfferedSite(&game));
    if (game.page==PLAY && game.p.area==FIELD && game.p.weapon==SWORD) {
        if (game.shield && game.moving) ++movingGuard;
        if (game.shield && !game.moving) ++restGuard;
        if (game.y>0) ++airborne;
        if (game.gait.speed>7) ++fastRun;
    }
    if (game.page==PLAY && game.p.area==VAULT) {
        ++vault;
        if (game.attack) ++strikes;
    }
    if (game.page==PLAY && game.p.area==FIELD && game.party.pet[HARE].active &&
        game.party.pet[BELLWING].active) ++companions;
    if (game.page==PLAY && game.p.area==FIELD && game.opt.firstPerson) {
        ++visorTicks;
        if (game.p.weapon==SWORD && game.shield && game.moving) ++walkGuard;
        if (game.p.weapon==SWORD && game.attack) ++swings;
        if (drawing(&game) && game.fight.action.tension>=STRING_POWER) ++fullDraw;
        for (int i=0;i<PROJECTILES;i++) {
            const Missile *shot=game.fight.shots+i;
            if (shot->owner>=0 || shot->left<=0) continue;
            if (shot->weapon==STAFF) ++bolts;
            if (shot->weapon==BOW) {
                if (shot->charged) ++loosed;
                else ++quick;
            }
        }
    }
    if (book && game.page==PLAY) {
        int k=hollowOf(game.p.area);
        if (k>=0) hollows|=1u<<k;
        if (k==THE_DRAUGHT && game.hollow.door[0]==DOOR_SHUT &&
            game.enemy[HOLLOW_FOES+THE_DRAUGHT].stun==DOOR_SHUT) ++slam;
    }
    const Enemy *captain=game.enemy+UNDERTOW;
    if (game.page==PLAY && game.p.area==CRYPT) {
        ++crypt;
        if (captain->wind) ++anchor;
        if (captain->hp>0 && captain->move) ++summon;
    }
    if (heldJob(&game.p,ESCORT)==KEVIN_HOME && game.p.area==BELLBOUGH) {
        if (payBefore<0) payBefore=game.p.gold;
        if (game.page==PLAY && game.labor.goosing==KEVIN_HOME && game.labor.pace>.1f) ++escort;
        if (jobReady(&game.p,ESCORT)) ++arrived;
    }
    if (game.page==PLAY && game.p.area==BELLBOUGH) {
        for (int i=ASH_WOLVES;i<CRYPT_FOES;i++) {
            if (game.enemy[i].wind) ++wolfWind;
            if (game.enemy[i].fading) ++departed;
        }
    }
    printf("{{%a,%a,%a,%a,%u,%u},%d,%d,%d,%d,%d,%a,%a,%u,%d,%d,%d,%d,%d,%d,{",
        (double)c.x,(double)c.z,(double)c.turn,(double)c.tilt,c.held,c.hit,
        game.page,game.p.area,game.p.hp,game.p.puzzle,game.attack,
        (double)game.p.x,(double)game.p.z,game.p.crypt,game.p.gold,game.p.xp,
        captain->hp,captain->wind,captain->attacks,captain->move);
    for (int j=0;j<JOB_SLOTS;j++) printf("%u,",game.p.jobs[j]);
    printf("},%d,%d,%d,%d,%d,%a,%a,%d",game.p.weapon,game.p.riding,game.moving,
           game.shield,game.fight.brace,(double)game.y,(double)game.gait.speed,game.opt.firstPerson);
    if (book) printf(",%u,%u,%d,%d",game.p.second,game.p.thanks,
                     game.hollow.door[0],game.enemy[HOLLOW_FOES+THE_DRAUGHT].stun);
    if (yard) {
        const Workshop *b=&game.bench;
        printf(",%u,%u",game.p.hammer,game.p.spare);
        if (game.page==WORKSHOP)
            printf(",{%a,%a,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d}",
                   (double)b->x,(double)b->z,b->time,b->mode,b->phase,b->clock,b->step,b->lane,b->lives,
                   b->cog,b->brake,b->draw,b->arrow,b->latch,b->guard,b->shield,b->wheel,b->stop,
                   b->hit,b->won,b->claimed,b->note);
        else printf(",{0}");
    }
    if (underdeep) {
        DFDeepVisit v=dfDeepVisit(&game);
        printf(",{%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d}",
               v.bits,v.glow,v.alive,v.hp,v.first,v.awake,v.dozing,
               v.splits,v.wave,v.puffs,v.blots,v.inhale,v.lit);
    }
    if (pass) {
        DFWatchVisit v=dfWatchVisit(&game);
        printf(",{%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d}",v.marks,v.pin,v.x,v.z,v.set,
               v.guard,v.trader,v.sage,v.bess,v.chart,v.pan);
    }
    if (shepherd) {
        const HighWind *w=&game.wind;
        printf(",{%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%a,%a}",game.p.sail,w->voyage,w->tick,
               w->race,w->brace,w->missed,w->pulse,w->carry,w->first,w->centering,
               completed(&game.p,Q_WINGS),(double)w->glance,(double)w->tilt);
    }
    puts("},");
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

// A tap occupies one tick, followed by one clean release tick.
static void tap(unsigned command) {
    dfTouchTap(command);
    hold(1);
    hold(1);
}

// Continue from the first earned clean catch. Use actual choice, rules
// and result pages between visits. Finish on the same result, so the
// original pilot can earn the one payment, save and see Dot again.
static void yardPress(int bit) { dfTouchSetContacts(bit,false); }
static void yardTap(int bit) { dfTouchTap(bit); }
static bool practiceYard(void) {
    const Workshop *b=&game.bench;
    int gold=game.p.gold,xp=game.p.xp,craft=game.p.crafting;
    unsigned roll=game.p.spare;
    if (!b->won || !b->fighting || !b->claimed || b->hit || !(game.p.hammer&CLEAN_HAMMER))
        return false;
    dfInputInit();
    // Keep every result legible even when one callback consumes
    // multiple steps. Leave enough time to sample the resting rate.
    hold(60);
    for (int i=0;i<24;i++) {
        bool fight=i%2;
        tap(A);
        if (b->mode!=FLOOR_CHOICE) return false;
        tap(DOWN);
        if (b->row!=fight) return false;
        tap(A);
        if (b->mode!=FLOOR_RULES) return false;
        yardTap(A);
        hold(1);
        if (b->mode!=(fight ? FLOOR_FIGHT : FLOOR_ROUTE) || b->time) return false;
        int duration=fight ? HammerTicks : InspectionTicks;
        for (int tick=0;tick<duration;tick++) {
            if (fight) hammerInput(tick,yardPress,yardTap);
            else inspectionInput(tick,yardPress,yardTap);
            hold(1);
            if (b->hit || b->lives!=3 || game.page!=WORKSHOP) return false;
        }
        hold(60);
        if (b->mode!=FLOOR_RESULT || !b->won || b->claimed ||
            game.p.gold!=gold || game.p.xp!=xp || game.p.crafting!=craft ||
            game.p.spare!=roll || !valid(&game.p)) return false;
    }
    return (game.p.hammer&MEND_HAMMER)==MEND_HAMMER;
}

static bool switchLens(void) {
    int was=game.opt.firstPerson;
    tap(START);
    if (game.page!=PAUSE) return false;
    for (int i=0;i<4;i++) tap(DOWN);
    tap(A);
    if (game.page!=OPTIONS) return false;
    for (int i=0;i<3;i++) tap(UP);
    tap(A);
    tap(B);
    tap(B);
    return game.page==PLAY && game.opt.firstPerson!=was;
}

// The homestead traveler has earned the first three weapons. Change
// camera in Settings and choose each tool by its absolute touch action.
// Both the pilot and the phone play the resulting commands in order.
static bool practice(void) {
    if (game.opt.firstPerson || !switchLens()) return false;
    int start=count;
    dfTouchSetCameraFollow(false);
    hold(60);
    tap(CHOOSE_BLADE);
    hold(40);
    if (game.p.weapon!=SWORD) return false;
    dfTouchSetStick(-.64f,0);
    dfTouchSetHeld(L);
    hold(88);
    dfTouchSetStick(0,0);
    hold(46);
    dfTouchSetStick(.64f,0);
    hold(88);
    dfTouchSetHeld(0);
    dfTouchSetStick(0,0);
    hold(30);
    dfTouchSetHeld(R);
    hold(154);
    dfTouchSetHeld(0);
    hold(86);
    tap(CHOOSE_BOW);
    hold(57);
    if (game.p.weapon!=BOW) return false;
    dfTouchSetHeld(SHOT);
    dfTouchSetStick(.56f,0);
    hold(99);
    dfTouchSetHeld(0);
    dfTouchSetStick(0,0);
    hold(62);
    dfTouchSetHeld(DF_DRAW_CHORD);
    dfTouchSetStick(-.56f,0);
    hold(70);
    dfTouchSetStick(0,0);
    hold(50);
    dfTouchSetHeld(0);
    hold(105);
    tap(CHOOSE_STAFF);
    hold(68);
    if (game.p.weapon!=STAFF) return false;
    dfTouchSetStickLook(.46f,0);
    dfTouchSetHeld(R);
    hold(123);
    dfTouchSetHeld(0);
    dfTouchSetStickLook(0,0);
    hold(86);
    tap(CHOOSE_BLADE);
    hold(52);
    dfTouchSetStick(0,.68f);
    hold(87);
    dfTouchSetStick(0,0);
    hold(35);
    dfTouchSetStick(0,-.68f);
    hold(87);
    dfTouchSetStick(0,0);
    hold(36);
    dfTouchCancel();
    if (!game.opt.firstPerson || !switchLens()) return false;
    hold(60);
    fprintf(stderr,"Practice, %u extra ticks, %d HP. Final page %d, area %d, tool %d.\n",
            count-start,game.p.hp,game.page,game.p.area,game.p.weapon);
    return game.page==PLAY && game.p.area==FIELD && game.p.hp>0 && game.p.weapon==SWORD &&
           !game.opt.firstPerson && following(&game.p,HARE) && following(&game.p,BELLWING) &&
           !game.attack && !game.shield && !game.moving && valid(&game.p);
}

int main(int argc,char **argv) {
    bool hands=argc==4 && !strcmp(argv[3],"hands");
    bool friends=hands || (argc==4 && !strcmp(argv[3],"companions"));
    bool tide=argc==4 && !strcmp(argv[3],"lowcrypt");
    bool wolves=argc==4 && !strcmp(argv[3],"wardens");
    book=argc==4 && !strcmp(argv[3],"dotsbook");
    shepherd=argc==4 && !strcmp(argv[3],"sail");
    pass=argc==4 && !strcmp(argv[3],"watch");
    underdeep=argc==4 && !strcmp(argv[3],"underdeep");
    yard=argc==4 && !strcmp(argv[3],"hammer");
    bool road=argc==4 && !strcmp(argv[3],"stride");
    if ((argc!=3 && !friends && !tide && !wolves && !book && !yard && !shepherd && !pass && !underdeep && !road && !(argc==4 && !strcmp(argv[3],"vault"))) ||
        mkdir(argv[2],0700) || !storage(argv[2])) return 1;
    FILE *commands=fopen(argv[1],"r");
    if (!commands) return 2;
    const char *path=getenv("DF_JOURNEY_OFFERS");
    if (path && *path) {
        offers=fopen(path,"wx");
        if (!offers) { perror(path); return 4; }
        fputs("journey_tick,page,area,site\n",offers);
    }
    world();
    init(&game);
    Cmd c;
    printf("static const char dfJourneyName[] = \"%s\";\n",tide ? "lowcrypt" :
           hands ? "hands" : friends ? "companions" : wolves ? "wardens" : book ? "dotsbook" :
           underdeep ? "underdeep" : yard ? "hammer" : shepherd ? "sail" : pass ? "watch" : road ? "stride" : "vault");
    puts("static const DFJourneyStep dfJourney[] = {");
    bool repeated=false;
    while (readCommand(commands,&c)) {
        record(c);
        if (yard && !repeated && game.page==WORKSHOP && game.bench.mode==FLOOR_RESULT) {
            if (!practiceYard()) {
                fprintf(stderr,"Yard failed after %u ticks, page %d mode %d step %d phase %d time %d lives %d\n",
                        count,game.page,game.bench.mode,game.bench.step,game.bench.phase,game.bench.time,game.bench.lives);
                return 13;
            }
            repeated=true;
        }
    }
    if (!feof(commands) || ferror(commands) || fclose(commands)) return 3;
    if (friends && !walkWithFriends()) {
        fprintf(stderr,"Failed companion walk on page %d in area %d, at %.2f, %.2f\n",
                game.page,game.p.area,game.p.x,game.p.z);
        return 6;
    }
    if (hands && !practice()) {
        fprintf(stderr,"Practice failed after %u ticks, page %d in area %d, tool %d, view %d, row %d\n",
                count,game.page,game.p.area,game.p.weapon,game.opt.firstPerson,game.row);
        return 11;
    }
    puts("};");
    if (fflush(stdout) || ferror(stdout)) return 4;
    if (offers && (ferror(offers) || fclose(offers))) return 4;
    fprintf(stderr,"Reference journey, %u ticks, %u in vault, %u attacking, final page %d area %d puzzle %d\n",
            count,vault,strikes,game.page,game.p.area,game.p.puzzle);
    if (hands) {
        fprintf(stderr,"Visor %u ticks, moving guard %u, cuts %u, quick %u, draw %u, loose %u, Bolt %u.\n",
                visorTicks,walkGuard,swings,quick,fullDraw,loosed,bolts);
        if (!visorTicks || !walkGuard || !swings || !quick || !fullDraw || !loosed || !bolts) return 12;
    }
    if (shepherd) {
        fprintf(stderr,"Sailback %u legs, %u rescue, %u up, %u down, flags %x, %d coins, %d XP, %d HP\n",
                landings,flights[SKY_RESCUE],flights[SKY_UP],flights[SKY_DOWN],
                game.p.sail,game.p.gold,game.p.xp,game.p.hp);
        if (count!=8666 || landings!=3 || flights[SKY_RESCUE]!=RESCUE_TICKS ||
            flights[SKY_UP]!=CROSS_TICKS || flights[SKY_DOWN]!=CROSS_TICKS ||
            game.p.hp!=100 || game.p.gold!=0 || game.p.xp!=43 ||
            game.page!=PLAY || game.p.area!=FIELD || game.p.sail!=SKY_BITS ||
            !completed(&game.p,Q_WINGS) || !valid(&game.p)) return 15;
        return 0;
    }

    if (road) {
        fprintf(stderr,"Bell road, %u moving guard ticks, %u at rest, %u airborne, %u sprint, %d coins, %d XP, %d HP\n",
                movingGuard,restGuard,airborne,fastRun,game.p.gold,game.p.xp,game.p.hp);
        if (count!=3264 || game.p.gold!=13 || game.p.xp!=5 || game.p.hp!=100 ||
            heldJob(&game.p,HUNT) || movingGuard<210 || restGuard<63 || airborne<38 || fastRun<50 ||
            game.page!=PLAY || game.p.area!=FIELD || game.p.weapon!=SWORD || game.p.riding ||
            game.moving || game.shield || game.y || game.gait.speed || fabsf(game.p.x)>.1f ||
            game.p.z<26 || game.p.z>26.5f || !valid(&game.p)) return 10;
        return 0;
    }
    if (yard) {
        fprintf(stderr,"Yard hammer %x roll %x, %d coins, %d XP, %d HP\n",
                game.p.hammer,game.p.spare,game.p.gold,game.p.xp,game.p.hp);
        if (!repeated || count!=111916 || game.page!=PLAY || game.p.area!=FIELD ||
            game.p.hammer!=0x1ffe || game.p.spare!=0x780001 || game.p.gold!=44 || game.p.xp!=686 ||
            !completed(&game.p,Q_HAMMER) || !valid(&game.p)) return 14;
        return 0;
    }
    if (underdeep) {
        fprintf(stderr,"Underdeep %u steps, flags %x, %d coins, %d XP, %d HP, page %d area %d\n",
                count,game.p.deep,game.p.gold,game.p.xp,game.p.hp,game.page,game.p.area);
        if (count!=89672 || game.page!=PLAY || game.p.area!=LISTENING_MINE ||
            game.p.deep!=DEEP_BITS || !valid(&game.p)) return 17;
        return 0;
    }
    if (pass) {
        DFWatchVisit v=dfWatchVisit(&game);
        fprintf(stderr,"Last Watch mark bits %x, %d/%d/%d/%d accounts, flag %d at %d,%d pin %d, %d XP, %d HP\n",
                v.marks,v.guard,v.trader,v.sage,v.bess,v.set,v.x,v.z,v.pin,game.p.xp,game.p.hp);
        if (count!=40192 || game.page!=PLAY || game.p.area!=FIELD || v.marks!=255 ||
            v.guard!=2 || v.trader!=1 || v.sage!=1 || v.bess!=2 || v.pin || !v.set ||
            v.x!=425 || v.z!=-34 || game.p.flags || game.p.xp!=24 || !valid(&game.p)) return 16;
        return 0;
    }
    if (book) {
        fprintf(stderr,"Dot, hollows %x, %u slams, book %x, thanks %x, %d coins, %d XP, %d HP\n",
                hollows,slam,game.p.second,game.p.thanks,game.p.gold,game.p.xp,game.p.hp);
        if (count!=75022 || hollows!=(1u<<HOLLOWS)-1 || slam!=1 ||
            game.page!=PLAY || game.p.area!=OWLHOLD || game.p.thanks!=THANKS_BITS ||
            nuisancesThanked(&game.p)!=HOLLOWS || !(game.p.second & ((unsigned)SANG_IT<<TANGLE_HARP)) ||
            !sideDone(&game.p,SIDE_SECOND) || !valid(&game.p)) return 12;
        return 0;
    }
    if (wolves) {
        fprintf(stderr,"Wardens, %u escort ticks, %u ready, %u warning and %u retreat, %d to %d coins, %d XP, %d HP\n",
                escort,arrived,wolfWind,departed,payBefore,game.p.gold,game.p.xp,game.p.hp);
        if (escort<120 || !arrived || !wolfWind || !departed || payBefore<0 || game.p.gold!=payBefore+45 ||
            game.page!=PLAY || game.p.area!=OWLHOLD || game.p.watched || game.p.cleared || !valid(&game.p)) return 8;
        for (int j=0;j<JOB_SLOTS;j++) if (heldJob(&game.p,j)) return 9;
        return 0;
    }
    if (tide) {
        fprintf(stderr,"Low Crypt play %u, wind-up %u, second phase %u, flags %u, %d coins, %d XP\n",
                crypt,anchor,summon,game.p.crypt,game.p.gold,game.p.xp);
        if (!crypt || !anchor || !summon || game.page!=PLAY || game.p.area!=CHOIR ||
            game.p.crypt!=CRYPT_BITS || !valid(&game.p) || !completed(&game.p,Q_KEEPER)) return 7;
        return 0;
    }
    return strikes && vault && count ? 0 : 5;
}
