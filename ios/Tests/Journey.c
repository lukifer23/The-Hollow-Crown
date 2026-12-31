// A reference for an opt-in, real-time Metal campaign capture. The player
// records commands on the host. No save, renderer state or clock is canned.
#include "platform.h"
#include <sys/stat.h>

static Game game;

int main(int argc,char **argv) {
    if (argc!=3 || mkdir(argv[2],0700) || !storage(argv[2])) return 1;
    FILE *commands=fopen(argv[1],"r");
    if (!commands) return 2;
    world();
    init(&game);
    Cmd c;
    unsigned count=0, strikes=0, vault=0;
    puts("static const DFJourneyStep dfJourney[] = {");
    while (readCommand(commands,&c)) {
        step(&game,c);
        if (game.save) finishSave(&game);
        ++count;
        if (game.page==PLAY && game.p.area==VAULT) {
            ++vault;
            if (game.attack) ++strikes;
        }
        printf("{{%a,%a,%a,%a,%u,%u},%d,%d,%d,%d,%d,%a,%a},\n",
            (double)c.x,(double)c.z,(double)c.turn,(double)c.tilt,c.held,c.hit,
            game.page,game.p.area,game.p.hp,game.p.puzzle,game.attack,
            (double)game.p.x,(double)game.p.z);
    }
    if (!feof(commands) || ferror(commands) || fclose(commands)) return 3;
    puts("};");
    if (fflush(stdout) || ferror(stdout)) return 4;
    fprintf(stderr,"Reference journey, %u ticks, %u in vault, %u attacking, final page %d area %d puzzle %d\n",
            count,vault,strikes,game.page,game.p.area,game.p.puzzle);
    return strikes && vault && count ? 0 : 5;
}
