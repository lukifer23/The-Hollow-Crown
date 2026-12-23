#pragma once
#include "game.h"

enum { MIX_HZ = 22050, MUSIC_VOICES = 14, VOICES = 24, ECHO = 4096 };
enum {
    M_TITLE,
    M_FIELDS,
    M_ORCHARD,
    M_FALLS,
    M_NIGHT,
    M_HEARTH,
    M_HUSH,
    M_CLOCK,
    M_CHASE,
    M_BOSS,
    M_POST,
    M_PARADE,
    M_FLIGHT,
    M_WICK,
    M_BRANCHES,
    M_WATCH,
    M_SKYWORKS,
    M_ECLIPSE,
    M_FAIR,
    M_EXCHANGE,
    M_HOLD,
    M_MARCH,
    M_CHOIR,
    M_CRYPT,
    M_BRIAR,
    M_THORNWILD,
    M_COURT,
    M_INN,
    M_EMBER,
    M_WORKINGS,
    M_DEEP,
    M_DIM,
    M_COAST,
    M_LOOKING,
    M_CITY,
    M_VOICE,
    M_ARMORY,
    M_ROUND,
    M_KING,
    M_WINTER,
    M_DAWN,
    THEMES
};

typedef struct {
    int theme;
    float volume, music, effects, wind, water, rain, room;
    float fire, mill, birds, owls, drips, crossing, bridle, pipes, horn;
} Soundscape;
typedef struct {
    const int16_t *samples;
    uint32_t phase, rate, left, release;
    float gain, decrement, last;
} Voice;
typedef struct {
    Soundscape scene, level;
    uint32_t random, event, position, nature, timber, spark, drip, gate;
    float air, rush, gust, drops;
    Voice voices[VOICES];
    float tail[2], delay[2][ECHO];
    unsigned echo, steps, tack, breath, signalNote, stolen[2], peakVoices, limited;
    int playing;
    bool hoof;
    int axle;
} Mixer;

Soundscape listenTo(const Game *g);
void mixInit(Mixer *m);
void mixGame(Mixer *m, const Game *g);
void mixFrames(Mixer *m, int16_t *out, unsigned frames);
unsigned songLength(int theme);
unsigned bankBytes(void);
