#include "pilot.h"
#include "everywhere.h"
#include <ctype.h>
#include <string.h>

// Everybody, asked again and again after the ending, once for each vote.
// Prints who, which vote and the words.
static void ask(const Save *start, FILE *out) {
    static Game t;
    enum { ASKS = 8 };
    static const unsigned vote[2] = {SHARED_DAWN, RETURNED_HOURS};
    for (int i = 0; i < SITES; i++) {
        if (!strstr(sites[i].name, "  /  ") || strstr(sites[i].name, "Danger"))
            continue;
        for (int v = 0; v < 2; v++) {
            char heard[ASKS][160];
            int n = 0;
            Save p = *start;
            p.table = (p.table & ~DAWN_CAME) | vote[v];
            const Site at = sites[i];
            p.area = at.area, p.x = at.x, p.z = at.z - 1;
            p.riding = 0, p.pets &= ~(WALKIES | ON_SHOULDER);
            if (!valid(&p)) {
                fprintf(stderr, "No way to stand by %s\n", at.name);
                continue;
            }
            resume(&t, p);
            for (int k = 0; k < ASKS; k++) {
                t.page = PLAY;
                *t.msg = 0;
                if (!siteStands(&t, i))
                    break;
                interact(&t, i);
                if (t.page != TALK || !*t.msg)
                    continue;
                bool again = false;
                for (int j = 0; j < n; j++)
                    again |= !strcmp(heard[j], t.msg);
                if (!again)
                    fprintf(out, "%s\t%s\t%s\n", sites[i].name, v ? "returned" : "shared", strcpy(heard[n++], t.msg));
            }
        }
    }
}

// With the save in the folder, if there is one. The long journey leaves a good one.
void askEverybody(FILE *out) {
    static Save start;
    ask(load(0, &start) > 0 ? &start : &everywhere, out);
}

// Words in capitals that nobody is quoting. A sign or a reported shout is fine.
static bool shouts(const char *line) {
    char quote = 0;
    for (const char *c = line; *c; c++) {
        const bool inWord = c > line && isalpha((unsigned char)c[-1]);
        if ((*c == '\'' || *c == '"') && (quote ? *c == quote && !isalpha((unsigned char)c[1]) : !inWord)) {
            quote = quote ? 0 : *c;
            continue;
        }
        if (!quote && !inWord && isupper((unsigned char)c[0]) && isupper((unsigned char)c[1]) && strncmp(c, "XP", 2))
            return true;
    }
    return false;
}
void voiceChecks(void) {
    static const short calm[] = {KEEPER, SHEPHERD, SAGE, HEALER, GUARD, INNKEEPER, WICK, JORY, BESS, KIT, SEDGE, BROCK, NIM, STRANGER};
    assert(shouts("It was GREEN") && !shouts("A sign. 'PLEASE STOP. The turnips.' It's Bell's.") && !shouts("I'm A. B."));
    FILE *f = tmpfile();
    assert(f);
    ask(&everywhere, f);
    rewind(f);
    char row[400];
    int lines = 0, people = 0, introductions = 0;
    char last[80] = "";
    while (fgets(row, sizeof row, f)) {
        char *who = strtok(row, "\t"), *when = strtok(NULL, "\t"), *words = strtok(NULL, "\n");
        if (!when || !words) // The rest of a line that runs over
            continue;
        lines++;
        if (strcmp(who, last)) {
            people++;
            snprintf(last, sizeof last, "%s", who);
        }
        introductions += !strncmp(words, "I'm ", 4) && strstr(words, ". I ");
        for (int i = 0; i < COUNT(calm); i++)
            if (!strcmp(who, sites[calm[i]].name) && shouts(words)) {
                fprintf(stderr, "%s doesn't shout: %s\n", who, words);
                assert(!"A calm voice");
            }
    }
    fclose(f);
    fflush(stdout);
    printf("PASS %d people, %d answers after the ending, %d of them \"I'm so-and-so. I...\"\n", people, lines, introductions);
    fflush(stdout);
    assert(people >= 125 && lines >= 400 && introductions <= 24);
}
