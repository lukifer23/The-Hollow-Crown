// Stop an ordinary recorded journey at an interaction, save the
// traveler, and verify the real title screen can load them there.
// Both card directories must be new. This tool never runs in the app.
#include "platform.h"
#include "trove.h"
#include <sys/stat.h>

static Game game;

static int exportVisit(const char *folder,int target) {
    Save visitor=game.p, verify={0};
    if (!valid(&visitor) || mkdir(folder,0700) || !storage(folder)) return 4;
    if (!writeSave(0,&visitor) || !writeSave(0,&visitor) ||
        load(0,&verify)<=0 || !valid(&verify) || timesSaved(0)!=2) return 5;
    init(&game);
    step(&game,(Cmd){.hit=A,.held=A});
    for (int i=0;i<30;++i) step(&game,(Cmd){0});
    if (game.page!=PLAY || game.p.area!=visitor.area || game.target!=target) {
        fprintf(stderr,"After loading page %d area %d/%d target %d/%d\n",
                game.page,game.p.area,visitor.area,game.target,target);
        return 6;
    }
    printf("PASS visitor, %d stories, %d weapons, %s, target %d\n",
           pageCount(finishedStories(&verify)),verify.weapon ? weaponCount(&verify) : 0,
           places[verify.area].name,target);
    return 0;
}

// Face a prop using recorded-game turns, preserving its normal
// approach distance, reach, camera limits and idle steps.
static void faceProp(float x,float z) {
    for (int i=0;i<280;i++) {
        float angle=atan2f(x-game.p.x,z-game.p.z);
        float left=remainderf(angle-game.p.yaw,2*PI);
        if (fabsf(left)<.011f) break;
        step(&game,(Cmd){.turn=clamp(26*left,-.97f,.97f)});
    }
    for (int i=0;i<15;i++) step(&game,(Cmd){0});
}

// Leave the original campaign recording at the baskets, before
// adopting anyone. Walk the short distance to the pot and turn to
// face it. The title screen restores the normal pitch on reload.
static int toyVisit(const char *folder) {
    for (int i=0;i<90;i++) {
        float dx=-1.57f-game.p.x,dz=-1.95f-game.p.z;
        float d=dist(dx,dz);
        if (d<.082f) break;
        float c=cosf(game.p.yaw)*.8f/d,s=sinf(game.p.yaw)*.8f/d;
        step(&game,(Cmd){.x=dx*c-dz*s,.z=dx*s+dz*c});
    }
    faceProp(-2.08f,-3.55f);
    if (game.target!=HOMELY+CAT_HOUSE || houseCat(&game.p)>=0) return 7;
    return exportVisit(folder,game.target);
}

int main(int argc,char **argv) {
    if (argc!=5) return 1;
    bool rowan=!strcmp(argv[1],"rowan"),harrow=!strcmp(argv[1],"harrow");
    bool pump=!strcmp(argv[1],"pump");
    bool cargo=!strcmp(argv[1],"cargo"),captain=!strcmp(argv[1],"captain");
    bool pay=!strcmp(argv[1],"washing") || !strcmp(argv[1],"mistake");
    bool needle=!strcmp(argv[1],"needle"), orchard=!strcmp(argv[1],"orchard");
    bool crown=!strcmp(argv[1],"crown"),crabs=!strcmp(argv[1],"crabs");
    int path=!strcmp(argv[1],"fieldpath") ? OLD_HARROW : !strcmp(argv[1],"poolpath") ? THE_SPOUT :
             !strcmp(argv[1],"snowpath") ? THE_DRAUGHT : !strcmp(argv[1],"harppath") ? TANGLE_HARP : -1;
    if (harrow || pump) path=harrow ? OLD_HARROW : THE_SPOUT;
    bool post=!strcmp(argv[1],"nightpost"), vault=!strcmp(argv[1],"vault");
    bool lake=!strcmp(argv[1],"lake"), mirrors=!strcmp(argv[1],"mirrors");
    bool forge=!strcmp(argv[1],"forge"), tick=!strcmp(argv[1],"tick");
    bool lamp=!strcmp(argv[1],"lamp"), opponents=!strcmp(argv[1],"opponents");
    bool roots=!strcmp(argv[1],"roots"), pip=!strcmp(argv[1],"pip");
    bool pipe=!strcmp(argv[1],"valve");
    int site=!strcmp(argv[1],"fitting") ? SMITH : !strcmp(argv[1],"tread") ? HAMMER_TREAD :
             (!strcmp(argv[1],"nursery") || !strcmp(argv[1],"feather")) ? CAT_BASKETS :
             !strcmp(argv[1],"Stew") ? HOMELY+TALLA_HOUSE :
             !strcmp(argv[1],"sugardoor") ? HOUSE_DOOR+SWEET_HOUSE :
             !strcmp(argv[1],"fieldout") ? HOLLOW_OUT+OLD_HARROW :
             !strcmp(argv[1],"poolout") ? HOLLOW_OUT+THE_SPOUT :
             !strcmp(argv[1],"snowout") ? HOLLOW_OUT+THE_DRAUGHT :
             !strcmp(argv[1],"harpout") ? HOLLOW_OUT+TANGLE_HARP :
             !strcmp(argv[1],"corrie") ? HOLLOW_DOOR :
             !strcmp(argv[1],"lunch") ? HOLLOW_FIND+OLD_HARROW :
             !strcmp(argv[1],"wishes") ? HOLLOW_FIND+THE_SPOUT :
             !strcmp(argv[1],"bucket") ? HOLLOW_REST+THE_SPOUT :
             !strcmp(argv[1],"basket") ? HOLLOW_FIND+THE_DRAUGHT :
             !strcmp(argv[1],"stool") ? HOLLOW_FIND+TANGLE_HARP :
             !strcmp(argv[1],"pans") ? PAN_SHELF :
             !strcmp(argv[1],"crystals") ? LAKE_STONE :
             !strcmp(argv[1],"hum") ? LOW_SEAT :
             !strcmp(argv[1],"wave") ? UNLIT_WALL :
             !strcmp(argv[1],"coffer") ? CHEST :
             !strcmp(argv[1],"shutters") ? PROMPT_BOX :
             !strcmp(argv[1],"stage") ? FOOTLIGHTS :
             !strcmp(argv[1],"seat") ? FINAL_SEAT :
             !strcmp(argv[1],"clockdoor") ? HOUSE_DOOR+CLOCK_HOUSE :
             !strcmp(argv[1],"clockexit") ? HOUSE_OUT+CLOCK_HOUSE :
             !strcmp(argv[1],"hop") ? WIND_BOARD : !strcmp(argv[1],"rime") ? AERIE :
             !strcmp(argv[1],"river") ? CHANNEL_FORK : !strcmp(argv[1],"pot") ? STIR_POT :
             !strcmp(argv[1],"glass") ? COPY_BELL : !strcmp(argv[1],"keeper") ? KEEPER :
             !strcmp(argv[1],"pedal") ? HORN_PEDAL+2 : !strcmp(argv[1],"perch") ? LOW_CALL :
             cargo || pay || !strcmp(argv[1],"board") ? NOTICEBOARD :
             captain || !strcmp(argv[1],"wardens") ? WARDEN_BOARD : -1;
    for (int i=0;i<KITTENS;++i)
        if (!strcmp(argv[1],kittenNames[i])) site=KITTEN+i;
    if ((!needle && !orchard && !crown && !crabs && !rowan && !post && !vault && !lake && !mirrors && !forge && !tick && !lamp && !opponents && !roots && !pip && !pipe && path<0 && site<0) || mkdir(argv[3],0700) || !storage(argv[3])) return 1;
    FILE *commands=fopen(argv[2],"r");
    if (!commands) return 2;
    world();
    init(&game);
    Cmd c;
    while (readCommand(commands,&c)) {
        if (pipe && game.page==PLAY && game.target==STEAM_VALVE &&
            (game.p.school&(PAN_LESSON|TUB_LESSON|VALVE_GLASS))==(PAN_LESSON|TUB_LESSON) &&
            !game.fight.glow && !game.magic.vent && !game.magic.beacon) {
            fclose(commands);
            return exportVisit(argv[4],game.target);
        }
        if (pip && game.page==PLAY && game.target==APPLE_PIP &&
            (game.p.school&(FOUND_PIP|APPLE_TREE))==FOUND_PIP && !game.fight.glow &&
            !game.magic.beacon && game.mana>=ROOT_COST+GLOW_COST) {
            fclose(commands);
            return exportVisit(argv[4],game.target);
        }
        // After earning Cress's lesson take a quiet moment on the
        // way home. No enhanced reach or nearby foe needed for Shelter.
        if (roots && game.page==PLAY && game.p.area==FIELD && game.p.weapon &&
            (game.p.school & (BED_LESSON|ROOT_REACH))==BED_LESSON && !game.p.riding &&
            game.target<0 && !game.moving && !game.attack && !game.cool && !game.dodge &&
            !game.y && !game.gait.over && !game.magic.roots && game.mana>=ROOT_COST) {
            fclose(commands);
            return exportVisit(argv[4],game.target);
        }
        // Both runs of the post are complete. The traveler gets
        // down by the orchard before trying the earned whistle.
        if (rowan && game.page==PLAY && game.p.area==WINDMERE &&
            (game.p.sunhart&COURIER) && game.p.bestLap>0 && !game.p.riding &&
            game.target<0 && (c.hit&UP)) {
            fclose(commands);
            return exportVisit(argv[4],game.target);
        }
        if (path>=0 && game.page==PLAY && hollowOf(game.p.area)==path &&
            game.p.z<-11 && game.target<0 && !game.y &&
            game.enemy[HOLLOW_FOES+path].hp>0) {
            fclose(commands);
            return exportVisit(argv[4],game.target);
        }
        if (opponents && game.page==PLAY && foesNear(&game,SIGHT_FOE)>=2 &&
            game.target<0 && game.p.hp>65 && !game.y && !game.attack && !game.dodge) {
            fclose(commands);
            return exportVisit(argv[4],game.target);
        }
        if (((needle && kept(&game.p,SILVER_THREAD) && kept(&game.p,VAULT_NOTE)) ||
             (orchard && kept(&game.p,RETURN_COIL) && kept(&game.p,ORCHARD_GATE)) ||
             (crown && kept(&game.p,GOLD_BAND) && keepsakes(&game.p)>=4)) &&
            game.page==PLAY &&
            !game.y && game.target<0 && !game.attack && !game.dodge) {
            fclose(commands);
            return exportVisit(argv[4],game.target);
        }
        if (crabs && game.page==PLAY && potGlaze(&game.p) && !tradedPots(&game.p) &&
            (c.hit&A) && nearbyPlace(&game)==HALF_HULL) {
            fclose(commands);
            return exportVisit(argv[4],game.target);
        }
        // Use a quiet moment after the lamp story. The recap prompt
        // waits for an unoccupied spot in the play HUD.
        if (lamp && game.page==PLAY && game.p.outfit==WARDEN_PLATE &&
            holdsLongwatch(&game.p) && game.target<0) {
            fclose(commands);
            return exportVisit(argv[4],game.target);
        }
        // The traveler has beaten the Captain on foot and met Tick.
        if (tick && game.page==PLAY && game.target==ENSIGN_TICK &&
            (game.p.rival&(TICK_READ|HELD_FLOOR))==(TICK_READ|HELD_FLOOR) &&
            !game.bout.running && (c.hit&A)) {
            fclose(commands);
            return exportVisit(argv[4],game.target);
        }
        // Stop at the rock by the river on the first Number Nine trail.
        // The recorded player has already bought and equipped Talla's maul.
        if (forge && game.page==PLAY && game.p.maul && game.p.weapon==MAUL &&
            weaponCount(&game.p)==4 && (c.hit & X) &&
            game.target==ODD_PLACE+armTrails[NUMBER_NINE].steps[0]) {
            fclose(commands);
            return exportVisit(argv[4],game.target);
        }
        if (site==HOMELY+TALLA_HOUSE && game.page==PLAY && game.target==site) {
            fclose(commands);
            faceProp(3.7f,-3.4f);
            return exportVisit(argv[4],site);
        }
        if (site>=0 && game.page==PLAY && game.target==site && (c.hit&A) &&
            (site!=PAN_SHELF || (game.p.deep&(MET_TUCK|HUNG_PANS))==MET_TUCK) &&
            (site!=LAKE_STONE || (game.p.deep&(KNOWS_GLOW|LIT_LAKE))==KNOWS_GLOW) &&
            (site!=LOW_SEAT || !(game.p.deep&SANG_LOW)) &&
            (site!=SMITH || (rollEarned(&game.p) && game.p.glass>=2 && !game.p.hammer)) &&
            (!cargo || (!heldJob(&game.p,DELIVER) && offeredJob(&game.p,DELIVER)==RIGHT_BASKET &&
                        offeredJob(&game.p,LOOKOUT)==WASHING_THIEF)) &&
            (!pay || (heldJob(&game.p,LOOKOUT)==WASHING_THIEF && jobReady(&game.p,LOOKOUT) &&
                      heldJob(&game.p,DELIVER)==RIGHT_BASKET && jobReady(&game.p,DELIVER))) &&
            (!captain || (wardenRank(&game.p)==4 && !heldJob(&game.p,HUNT) &&
                          offeredJob(&game.p,HUNT)!=CAPTAINS_ROUND)) &&
            (site!=LOW_CALL || (game.p.sail&(CUT_LOOSE|WING_CALL))==CUT_LOOSE) &&
            (site!=CHANNEL_FORK || ((game.p.works&(ROLL_READ|MILL_FLOW))==ROLL_READ)) &&
            (site!=STIR_POT || (game.p.herbs==3 && game.p.honey>=2 &&
                               game.p.storedHerbs && wantedNow(&game.p,STAR_JAM)))) {
            fclose(commands);
            if (!strcmp(argv[1],"feather")) return toyVisit(argv[4]);
            return exportVisit(argv[4],site);
        }
        // Stop before activating the stone. The test must wake the
        // keeper with a touch and complete the fight using normal input.
        if (vault && game.page==PLAY && game.p.area==VAULT && game.p.puzzle==2 &&
            game.target==SUN && game.p.weapon && (c.hit & A)) {
            fclose(commands);
            return exportVisit(argv[4],SUN);
        }
        if (mirrors && game.page==PLAY && game.target==TUCK_GLASS && (c.hit&A) &&
            !handLearned(game.p.school,BRIGHT_HAND)) {
            fclose(commands);
            return exportVisit(argv[4],TUCK_GLASS);
        }
        if (lake && game.page==PLAY && game.target==SKATES && (game.p.snow&MET_YARA) &&
            !game.p.suns && !game.p.iceStop && (c.hit&A)) {
            fclose(commands);
            return exportVisit(argv[4],SKATES);
        }
        if (post && game.page==PLAY && game.p.area==SORTING_ROOM && game.target==ROUND_MAP &&
            (game.p.night & NIGHT_ASKED) && (c.hit & A)) {
            fclose(commands);
            return exportVisit(argv[4],ROUND_MAP);
        }
        step(&game,c);
        if (game.save) finishSave(&game);
    }
    fclose(commands);
    fprintf(stderr,"No visit for %s in this recording\n",argv[1]);
    return 3;
}
