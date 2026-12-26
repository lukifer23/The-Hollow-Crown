// Visual diagnostic. Link the normal renderer and the same cameras in
// sights.c on both platforms. Keep the menu, real profiles and launcher
// out of the experiment. Never installed with the game.
#include <stdio.h>
#include <stdlib.h>

static const char views[] = "cellar 40 0 2.325 -10 0 .105 13150;"
                            "cooper 40 3 2 3 -.34 .056 13150;"
                            "shaft 42 4 2 -12 -.45 .13 13150;"
                            "mine 42 -.05 2.325 -10 0 .105 13150;"
                            "workings 43 -.05 2.325 -10 0 .105 13150;"
                            "rest 43 0 2.8 11 0 .025 19150;"
                            "street 46 -.05 2.325 -10 0 .105 13150;"
                            "deep 46 2 2.2 9 -.32 .045 10150;"
                            "caves 48 -.05 2.325 -10 0 .105 13150;"
                            "stars 49 -.05 2.325 -7.3 0 .105 13150;"
                            "court 38 -.05 2.325 -10 0 .105 13150;"
                            "dawn 0 3 11 -10 0 .038 0;"
                            "day 7 3 11 -10 0 .038 7800;"
                            "sunset 8 3 11 -10 0 .038 17900;"
                            "evening 10 3 11 -10 0 .038 24200;"
                            "night 0 3 11 -10 0 .038 34200;"
                            "snow 13 3 11 -10 0 .038 17900;"
                            "wind 31 14 37 -31 -.32 .09 7800;"
                            "road 33 3 11 -10 0 .038 34200";
static const char faces[] = "0 8 39 40 105 129 130 133 134 135 136";

int __real_main(int argc, char **argv);
int __wrap_main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Supply the path to a controller trace.\n");
        return 2;
    }
    char out[] = "/tmp/crown-gallery-XXXXXX", csv[96];
    if (!mkdtemp(out) || setenv("OUT", out, 1) || setenv("FACES", faces, 1) ||
        setenv("SIGHTS", views, 1)) {
        perror("Gallery");
        return 1;
    }
    snprintf(csv, sizeof csv, "%s/screen.csv", out);
    fprintf(stderr, "Gallery %s\n", out);
    char *args[] = {argv[0],   "--bench",     csv,        "--width", "480",
                    "--trace", argv[1],       "--frames", "2",
#ifdef TEKKO
                    "--tekko", "--card-test",
#else
                    "--hidden",
#endif
                    NULL};
    return __real_main((int)(sizeof args / sizeof args[0]) - 1, args);
}
