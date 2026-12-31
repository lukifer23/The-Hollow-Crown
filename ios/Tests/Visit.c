// Stop an ordinary recorded journey at an interaction, save the
// traveler, and verify the real title screen can load them there.
// Both card directories must be new. This tool never runs in the app.
#include "platform.h"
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
           pageCount(finishedStories(&verify)),weaponCount(&verify),places[verify.area].name,target);
    return 0;
}

int main(int argc,char **argv) {
    if (argc!=5) return 1;
    bool post=!strcmp(argv[1],"nightpost"), vault=!strcmp(argv[1],"vault");
    bool lake=!strcmp(argv[1],"lake"), mirrors=!strcmp(argv[1],"mirrors");
    int site=!strcmp(argv[1],"river") ? CHANNEL_FORK : !strcmp(argv[1],"pot") ? STIR_POT :
             !strcmp(argv[1],"glass") ? COPY_BELL : -1;
    if ((!post && !vault && !lake && !mirrors && site<0) || mkdir(argv[3],0700) || !storage(argv[3])) return 1;
    FILE *commands=fopen(argv[2],"r");
    if (!commands) return 2;
    world();
    init(&game);
    Cmd c;
    while (readCommand(commands,&c)) {
        if (site>=0 && game.page==PLAY && game.target==site && (c.hit&A) &&
            (site!=CHANNEL_FORK || ((game.p.works&(ROLL_READ|MILL_FLOW))==ROLL_READ)) &&
            (site!=STIR_POT || (game.p.herbs==3 && game.p.honey>=2 &&
                               game.p.storedHerbs && wantedNow(&game.p,STAR_JAM)))) {
            fclose(commands);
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
