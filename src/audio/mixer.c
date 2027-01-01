#include "mixer.h"
#include "sails.h"

// Samples are immutable and linked once, including one zero guard per clip.
// The host and target both use little-endian signed PCM.
typedef struct {
    unsigned start, frames;
    int root;
} Clip;
typedef struct {
    uint32_t at, duration;
    uint8_t sample, key, gain;
} ScoreNote;
typedef struct {
    unsigned start, count, length;
} Piece;
#include "bank.h"
#include "score.h"
#ifdef __APPLE__
#include "art.h"
#define PCM_BANK ((const int16_t *)recordings)
#else
extern const int16_t recordings[];
#define PCM_BANK recordings
#endif

unsigned songLength(int theme) {
    return pieces[theme].length;
}
unsigned bankBytes(void) {
    const Clip *last = &clips[CLIPS - 1];
    return (last->start + last->frames + 1) * sizeof(int16_t);
}

static uint32_t roll(Mixer *m) {
    m->random = m->random * 1664525u + 1013904223u;
    return m->random;
}
static float bipolar(Mixer *m) {
    return (roll(m) >> 8) * (2.f / 16777216.f) - 1.f;
}

void mixInit(Mixer *m) {
    memset(m, 0, sizeof *m);
    m->random = 452775;
    m->playing = -1;
    m->nature = MIX_HZ * 2;
    m->timber = 16243;
    m->drip = 11013;
}

static void release(Voice *v, unsigned n) {
    if (v->left && v->left > n) {
        v->left = v->release = n;
        v->decrement = v->gain / n;
    }
}
#ifdef DF_IOS_AUDIO
#define emitter(m, source) ((m)->stereo.emitter = (source))
#else
#define emitter(m, source) ((void)0)
#endif
static void cue(Mixer *m, int channel, int sample, int pitch, unsigned duration, float gain) {
    if (gain < .001f)
        return;
    int start = channel ? MUSIC_VOICES : 0, end = channel ? VOICES : MUSIC_VOICES;
    Voice *v = m->voices + start;
    // A footstep may steal another effect's fading tail, never a melody note.
    for (int i = start; i < end; i++) {
        Voice *other = &m->voices[i];
        if (!other->left) {
            v = other;
            break;
        }
        if (other->gain * other->left < v->gain * v->left)
            v = other;
    }
    if (v->left) {
        ++m->stolen[channel];
        m->tail[channel] += v->last;
    }
    Clip c = clips[sample];
    int offset = pitch - c.root;
    uint32_t step = pitchStep[(int)clamp(offset, -36, 36) + 36];
    uint32_t n = (c.frames << 16) / step;
    if (duration && n > duration)
        n = duration;
    if (!n)
        return;
    unsigned decay = n / 3 + 1;
    if (decay > MIX_HZ / 7)
        decay = MIX_HZ / 7;
#ifdef DF_IOS_AUDIO
    if (channel)
        dfStereoStart(&m->stereo, (int)(v - m->voices), v->left ? v->last : 0);
#endif
    *v = (Voice){.samples = PCM_BANK + c.start,
                 .rate = step,
                 .left = n,
                 .release = decay,
                 .gain = gain,
                 .decrement = gain / decay};
}

static void fx(Mixer *m, int clip, int key, float gain) {
    cue(m, 1, clip, key, 0, gain);
}
static void effect(Mixer *m, const Game *g) {
    const Save *p = &g->p;
    int id = g->sound;
    int v = (int)(roll(m) >> 30) - 1;
    if (g->p.area == UNDERFAIR && id == TONE_MIDDLE && g->caravan.carrying) {
        const int key[] = {0, 77, 74, 72, 69, 65, 62};
        fx(m, S_WOOD, 53 + v, .103f);
        fx(m, S_MALLET, key[g->caravan.carrying], .28f);
        return;
    }
    if (id >= TONE_LOW && id <= TONE_TOP) {
        if (g->page == BUTTON_PAGE) {
            // One end of the plank or the other, then a fifth when
            // the little blue spool is just where it should be.
            int key = id == TONE_LOW ? 57 : id == TONE_HIGH ? 66 : 62;
            cue(m, 1, S_MALLET, key, MIX_HZ / 5, .182f);
            if (id == TONE_MIDDLE)
                cue(m, 1, S_HARP, 69, MIX_HZ / 3, .122f);
            return;
        }
        const int notesByKey[] = {62, 66, 69, 74};
        if (g->page == CABLE && g->inspected == HUSH_CAVE) {
            // Sound all seven lengths. The three addresses are doubled
            // one octave down and echoed by the station glass.
            static const int pitch[REEDS] = {71, 64, 62, 66, 65, 69, 74};
            int key = pitch[g->line.reed];
            fx(m, S_REED, key, .324f);
            if (reedGlass[g->line.reed] >= 0) {
                fx(m, S_VIOL, key - 12, .114f);
                cue(m, 1, S_MALLET, key, 4189, .062f);
            }
            return;
        }
        if (g->cart.active || g->page == CART_BOOK || g->page == ARRANGE) {
            int n = notesByKey[id - TONE_LOW];
            fx(m, S_MALLET, n, .297f);
            fx(m, S_DULCIMER, n - 12, .163f);
            cue(m, 1, S_BELL, n + 12, 5068, .061f);
            return;
        }
        if (g->line.active) {
            fx(m, S_WOOD, 48 + v, .088f);
            cue(m, 1, S_HARP, id == TONE_LOW ? 50 : 57, 997, .144f);
            return;
        }
        fx(m, S_MALLET, notesByKey[id - TONE_LOW], .353f);
        fx(m, S_HARP, notesByKey[id - TONE_LOW] - 12, .054f);
        return;
    }
    if (id == BAND_NOTE) { // Two octaves of notes that all like each other
        static const uint8_t scale[NOTE_KEYS] = {62, 64, 66, 69, 71, 74, 76, 78};
        int key = scale[g->band.note & 7];
        switch (instrumentNow(p)) {
        case HAND_DRUM: // It has a high side and a low side, and the tune's in there somewhere
            fx(m, S_DRUM, key - 24, .5f);
            fx(m, S_WOOD, key - 7, .16f);
            break;
        case SMALL_HARP:
            fx(m, S_HARP, key, .36f);
            break;
        case FIDDLE:
            cue(m, 1, S_VIOL, key, MIX_HZ * 7 / 10, .32f);
            break;
        case HAND_BELLS:
            fx(m, S_BELL, key + 12, .22f);
            fx(m, S_MALLET, key + 12, .08f);
            break;
        case BRASS_HORN:
            cue(m, 1, S_REED, key - 12, MIX_HZ * 6 / 10, .34f);
            fx(m, S_BASS, key - 12, .14f);
            break;
        default:
            cue(m, 1, S_REED, key + 12, MIX_HZ / 2, .22f); // Tin, so it is mostly air
        }
        return;
    }
    switch (id) {
    case UI:
        fx(m, S_WOOD, 66, .124f);
        cue(m, 1, S_LUTE, 69, 3272, .062f);
        break;
    case BELL:
        fx(m, S_BELL, 62, g->page == TALK && g->dialog == NEST ? .134f : .326f);
        break;
    case STEEL:
        fx(m, S_STEEL, 71 + v, .259f);
        fx(m, S_STEP, 56 + v, .31f);
        break;
    case CHIME:
        fx(m, S_DULCIMER, 74, .202f);
        fx(m, S_MALLET, 69, .172f);
        fx(m, S_HARP, 62, .127f);
        break;
    case HURT:
        fx(m, S_DRUM, 56, .36f);
        fx(m, S_STEP, 52 + v, .32f);
        break;
    case MAGIC:
        fx(m, S_SPIRIT, 60 + v, .28f);
        fx(m, S_MALLET, 78, .125f);
        break;
    case FOOT: {
        int alt = (int)(m->steps++ % 2);
#ifdef DF_IOS_AUDIO
        if (g->page == PLAY)
            m->stereo.pan = alt ? .084f : -.084f;
#endif
        int key = 57 + alt + v;
        bool timber =
            (p->area == INN || p->area == HOME || p->area == SCHOOLROOM ||
             (p->area == FIELD && ((bridgeNear(p->x) >= 0 && fabsf(p->z - greyZ(p->x)) < 4.8f) ||
                                   dryBridge(p->x, p->z, 0))) ||
             (p->area == BELLWATER && fabsf(p->x) < 5 && fabsf(p->z - 12) < 2));
        if (m->scene.rain > .36f && !timber)
            fx(m, S_SPLASH, key + 13, m->scene.rain * .041f);
        if (p->riding) {
            fx(m, S_HOOF, key, .177f);
            fx(m, S_DRUM, 67 + alt, .074f);
        } else {
            // On a run the last two brushes of each grass sample were
            // still sounding when the other foot came down. Keep one
            // soft contact per foot. Leave the puzzle taps at full length.
            bool grass = !timber && outside(p->area);
            bool walking = grass && g->page == PLAY && g->moving;
            float weight = clamp(g->stride, 0, 1.19f);
            float step = walking ? .041f + weight * .025f : .069f + weight * .037f;
            fx(m, S_STEP, key, step);
            if (timber)
                fx(m, S_WOOD, key - 4, .088f);
            else if (walking)
                cue(m, 1, S_TURF, key - 3, MIX_HZ / 7, .032f + weight * .013f);
            else if (grass)
                fx(m, S_TURF, key - 3, .094f);
            else
                fx(m, S_TWIG, key, .079f);
        }
        break;
    }
    case ROAR: {
        int kind = HOUND;
        float range = 90;
        for (int i = 0; i < ENCOUNTERS; i++) {
            const Enemy *e = g->enemy + i;
            if (!hostile(g, i))
                continue;
            float d = dist(e->x - p->x, e->z - p->z);
            if (d < range) {
                range = d;
                kind = encounters[i].kind;
#ifdef DF_IOS_AUDIO
                m->stereo.pan = dfAzimuth(g, e->x, e->z);
#endif
            }
        }
        float amp = .19f + .152f * clamp(1 - range / 13, 0, 1);
        if (kind == LANTERN_MOTH)
            fx(m, S_HOOT, 65 + v, amp);
        else if (kind == WISP)
            fx(m, S_HOOT, 77 + v, amp * .7f);
        else if (kind == GLOAMCAP || kind == BIG_CAP)
            fx(m, S_CHUFF, 70 + v, amp * .8f);
        else if (kind >= POTLING && kind <= BIG_COPPER) {
            fx(m, S_STEEL, kind == BIG_COPPER ? 46 : kind == SKILLET ? 58 + v : 70 + v, amp * .7f);
        } else if (kind >= SNOWLING && kind <= BAD_WINTER_FOE) {
            fx(m, S_CHUFF, kind == BAD_WINTER_FOE ? 48 : kind == SNOWLING ? 72 + v : 80 + v, amp * .7f);
        } else if (kind == GRUMBLE) {
            fx(m, S_TURF, 45 + v, amp);
        } else if (kind >= SNAFFLER && kind <= MA_SNAFFLE) {
            fx(m, S_CHUFF, kind == MA_SNAFFLE ? 50 : 74 + v, amp * .8f);
        } else if (kind == PSST || kind == SHUSH) {
            fx(m, S_CHUFF, kind == SHUSH ? 58 : 82 + v, amp * .6f);
        } else if (kind == DUST_FLUFF || kind == DUST_BUNNY) {
            fx(m, S_WOOD, kind == DUST_BUNNY ? 52 : 70 + v, amp * .6f);
        } else if (kind == CANDLEWICK || kind == CHANDELIER) {
            fx(m, S_BELL, kind == CHANDELIER ? 74 : 88 + v, amp * .6f);
        } else if (kind == PAPER_DART || kind == HEADWIND) {
            fx(m, S_TURF, kind == HEADWIND ? 52 : 80 + v, amp * .7f);
        } else if (kind == SPLOT || kind == PLUG) {
            fx(m, S_TURF, kind == PLUG ? 46 : 68 + v, amp * .8f);
        } else if (kind >= HARROW && kind <= HARP) {
            fx(m, kind == HARROW ? S_STEEL : kind == SPOUT ? S_TURF : kind == DRAUGHT ? S_HOOT : S_BELL, kind == HARROW ? 49 : kind == SPOUT ? 52 : kind == DRAUGHT ? 60 : 67, amp * .8f);
        } else if (kind >= TIN_GUARD && kind <= EMPTY_ARMOR) {
            fx(m, S_BELL, kind == EMPTY_ARMOR ? 45 : kind == TIN_GUARD ? 64 + v : 88 + v, amp * .7f);
        } else if (kind >= BOTTLER && kind <= LOOKING) {
            fx(m, S_BELL, kind == LOOKING ? 52 : kind == BOTTLER ? 76 + v : 84 + v, amp * .7f);
        } else if (kind >= DIMLING && kind <= BIG_DIM) {
            fx(m, kind == SNUFFER ? S_CHUFF : S_DRUM, kind == BIG_DIM ? 36 : kind == DIMLING ? 64 + v : 70 + v, amp * .7f);
        } else if (kind >= CLINKER && kind <= COLOSSUS) {
            if (kind != HUFFER)
                fx(m, S_STEEL, kind == COLOSSUS ? 41 : 63 + v, amp * .7f);
            fx(m, S_CHUFF, kind == COLOSSUS ? 38 : kind == HUFFER ? 57 + v : 66 + v, amp * .8f);
        } else if (kind >= HEDGEBACK && kind <= BRIAR_KING) {
            if (kind == RATTLER) // Spoons
                fx(m, S_STEEL, 77 + v, amp * .5f);
            fx(m, S_TURF, kind == OLD_HEDGE || kind == BRIAR_KING ? 41 : 52 + v, amp * .8f);
            fx(m, S_CHUFF, kind == OLD_HEDGE || kind == BRIAR_KING ? 40 : kind == STRAW || kind == STILTS ? 61 : 50, amp * .8f);
        } else if (kind == SENTINEL || kind == DROWNED_CAPTAIN) {
            fx(m, S_STEEL, kind == SENTINEL ? 51 : 43, amp * .84f);
            fx(m, S_CHUFF, kind == SENTINEL ? 56 : 49, amp * .7f);
        } else if (kind == WARDEN || kind == COBBLE) {
            fx(m, S_STEEL, kind == WARDEN ? 47 : 58, amp * .81f);
            fx(m, S_CHUFF, kind == WARDEN ? 53 : 65, amp * .76f);
        } else
            fx(m, S_CHUFF, 60 + v, amp);
        break;
    }
    case SPLASH:
        fx(m, S_SPLASH, 58 + v, .281f);
        break;
    case SAILBACK_CALL:
        fx(m, S_SPIRIT, 51 + v, .272f);
        fx(m, S_IBEX, 43 + v, .134f);
        fx(m, S_LOCKET, 58 + v, .081f);
        break;
    case SHEPHERD_CALL:
        fx(m, S_BIRD, 46+v, .134f);
        fx(m, S_SPIRIT, 74, .127f);
        break;
    case GOOSE_CALL:
    case OWL_CALL:
    case IBEX_CALL:
    case KETTLE_CALL: {
        const int calls[] = {S_GOOSE, S_LOCKET, S_IBEX, S_POTS};
        _Static_assert(COUNT(calls) == KINDS - IVI_PAGES, "missing field call");
        float level=g->wild.range ? clamp(1-g->wild.range/29,.08f,.85f) : 1;
        fx(m,calls[id-GOOSE_CALL],(g->wild.range?57:60)+v,level*(id==IBEX_CALL?.123f:.167f));
        break;
    }
    case BIRD:
        fx(m, S_BIRD, 53 + v, .117f);
        break;
    case LOOSE:
        fx(m, S_STRING, 50 + v, .29f);
        fx(m, S_SWING, 69, .103f);
        break;
    case DOWNSTROKE: {
        float lift = clamp(.67f + g->flight.climb * .06f - g->flight.speed * .021f, .18f, 1);
        fx(m, S_SWING, 38 + v, lift * .143f);
        fx(m, S_TURF, 45 + v, lift * .046f);
        break;
    }
    case FROST_SOUND:
        // A breath, then five little cracks climbing out over the water.
        fx(m, S_SWING, 74, .12f);
        fx(m, S_MALLET, 81, .16f);
        fx(m, S_HARP, 86, .15f);
        fx(m, S_SPIRIT, 74, .12f);
        break;
    case SHATTER_SOUND:
        fx(m, S_STEEL, 77, .3f);
        fx(m, S_MALLET, 88, .2f);
        fx(m, S_DRUM, 57, .24f);
        break;
    case THREAD_ONE:
    case THREAD_TWO:
    case THREAD_THREE: {
        static const int chord[] = {57, 64, 72};
        int note = chord[id - THREAD_ONE];
        fx(m, S_SPIRIT, note, .191f);
        fx(m, S_HARP, note + 12, .206f);
        fx(m, S_MALLET, note + 7, .103f);
        break;
    }
    case KING_CALL:
        cue(m, 1, S_VIOL, 38, 19020, .216f);
        fx(m, S_BELL, 57, .174f);
        fx(m, S_MALLET, 64, .152f);
        break;
    case GUEST_CALL:
        fx(m, S_SPIRIT, 65, .177f);
        fx(m, S_HARP, 69, .179f);
        fx(m, S_BELL, 74, .194f);
        break;
    case OVEN_DOOR:
        // A kitchen remembered through two resonances in the wood.
        fx(m, S_WOOD, 48, .121f);
        cue(m, 1, S_REED, 70, 2920, .105f);
        cue(m, 1, S_VIOL, 49, 11903, .126f);
        break;
    case WOOD_LOW:
    case WOOD_HIGH: {
        int pitch = id == WOOD_LOW ? 47 : 56;
        fx(m, S_MALLET, pitch, .126f);
        fx(m, S_SPIRIT, pitch + 12, .094f);
        break;
    }
    case GLASS_CALL:
        fx(m, S_SPIRIT, 74, .181f);
        fx(m, S_DULCIMER, 81, .129f);
        fx(m, S_SWING, 62, .088f);
        break;
    case DIVE_CALL:
        fx(m, S_SWING, 69 + v, .154f);
        fx(m, S_STRING, 74, .138f);
        fx(m, S_SPIRIT, 81, .117f);
        break;
    case DIVE_TOUCH:
        fx(m, S_TURF, 41, .193f);
        fx(m, S_DULCIMER, 57, .156f);
        fx(m, S_SWING, 49 + v, .15f);
        break;
    case WHIRL:
        fx(m, S_SWING, 44 + v, .251f);
        fx(m, S_STRING, 67 + v, .105f);
        fx(m, S_DULCIMER, 81, .084f);
        break;
    case SWEEP:
        fx(m, S_SWING, 55 + v, .204f);
        break;
    case RUSTLE:
        fx(m, S_TURF, 51 + v, .179f);
        break;
    case WEIGHT:
        fx(m, S_SWING, 47 + v, .28f);
        fx(m, S_TURF, 42, .119f);
        break;
    case MOTH_TICK:
        fx(m, S_MOTH, 60, .16f);
        break;
    case OWL_WHIRR:
        fx(m, S_WHIRR, 60, .22f);
        break;
    case OTTER_CHIRP:
        fx(m, S_OTTERS, 60, .19f);
        break;
    case NIP_PORT:
    case NIP_STARBOARD:
        fx(m, id == NIP_PORT ? S_PORT : S_STARBOARD, 60, .159f);
        break;
    case CURTSEY_PIPE:
        fx(m, S_WADER, 60, .16f);
        break;
    case HORN_LOW:
    case HORN_MIDDLE:
    case HORN_NOTE: { // Far too much breath, down far too much pipe
        const int note = id == HORN_LOW ? 41 : id == HORN_MIDDLE ? 48 : 53;
        fx(m, S_REED, note, .24f);
        fx(m, S_BASS, note, .2f);
        fx(m, S_GOOSE, note + 7, .035f);
        break;
    }
    case RIBBIT:
        fx(m, S_REED, 43 + v, .12f);
        fx(m, S_PLOP, 52 + v, .1f);
        break;
    case SEAL_BARK:
        fx(m, S_GOOSE, 41 + v, .13f);
        fx(m, S_CHUFF, 50, .08f);
        break;
    case SQUEAK:
        fx(m, S_OTTERS, 74 + v, .1f);
        break;
    case SNUFFLE:
        fx(m, S_CHUFF, 44 + v, .13f);
        fx(m, S_TURF, 47, .1f);
        break;
    case SOFT_COO:
        fx(m, S_WADER, 46 + v, .13f);
        break;
    case HUSH_PLOP:
        fx(m, S_PLOP, 60, .2f);
        break;
    case PAN_DONG:
        // One frying pan, held by the handle, and very pleased with itself.
        fx(m, S_BELL, 67 + v, .2f);
        fx(m, S_BELL, 74 + v, .07f);
        fx(m, S_DRUM, 57, .16f);
        break;
    case FAR_THUNDER:
        // Somebody moving furniture, four valleys away.
        fx(m, S_DRUM, 34 + v, .15f);
        fx(m, S_DRUM, 29, .12f);
        cue(m, 1, S_VIOL, 29, MIX_HZ * 2, .05f);
        m->thunder = 1;
        break;
    case WAY_RING: {
        // A little brass bell on a rope. Up, down and up again, and no two
        // neighbors on the same note.
        static const int note[] = {86, 81, 88, 83, 90};
        int key = note[g->far.bell % 5] - (g->far.peal / 10 == 1 ? 4 : 0);
        fx(m, S_BELL, key, .21f);
        fx(m, S_MALLET, key, .07f);
        break;
    }
    case SQUAWK: // Stellum has only one volume.
        fx(m, S_GOOSE, 66 + v, .13f);
        fx(m, S_REED, 80 + v, .09f);
        break;
    case PURR:
        cue(m, 1, S_CHUFF, 31, MIX_HZ, .16f);
        cue(m, 1, S_DRUM, 30, MIX_HZ, .05f);
        break;
    case WOOF:
        fx(m, S_CHUFF, 38 + v, .27f);
        fx(m, S_DRUM, 41 + v, .15f);
        break;
    case CRUNCH:
        fx(m, S_TWIG, 60 + 2 * v, .22f);
        fx(m, S_TURF, 66 + v, .1f);
        break;
    case PLOP: // And the more there is in there, the lower it goes.
        fx(m, S_PLOP, 62 - 4 * g->stew.count + v, .2f);
        fx(m, S_TURF, 48 + v, .1f);
        break;
    case BLORP: // It's thinking about it.
        fx(m, S_CHUFF, 30 + v, .27f);
        fx(m, S_DRUM, 34, .2f);
        cue(m, 1, S_REED, 34, MIX_HZ / 3, .12f);
        break;
    case FOG_HORN:
        cue(m, 1, S_REED, 38, MIX_HZ * 2, .15f);
        cue(m, 1, S_VIOL, 33, MIX_HZ * 2, .06f);
        break;
    case DEEP_BELL:
        // Osier's bell, from under the water. More felt than heard.
        fx(m, S_DRUM, 38, .27f);
        fx(m, S_BELL, 43, .3f);
        fx(m, S_BELL, 50, .11f);
        break;
    case TRUE_NOTE:
    case BELL_DROP:
        fx(m, S_DRUM, 45, .337f);
        fx(m, S_BELL, id == TRUE_NOTE ? 62 : 50, id == TRUE_NOTE ? .272f : .218f);
        if (id == TRUE_NOTE)
            fx(m, S_DULCIMER, 81, .19f);
        break;
    case TONGS: {
        const Site *anvil = sites + SMITH;
        float k = clamp(1 - dist(p->x - anvil->x, p->z - anvil->z) * .079f, 0, 1);
        fx(m, S_STEEL, 61 + v, .169f * k);
        fx(m, S_MALLET, 57 + v, .143f * k);
        break;
    }
    case LAND:
        fx(m, S_STEP, 53 + v, .263f);
        fx(m, S_TURF, 58 + v, .101f);
        break;
    }
}
// Out of doors the tunes meet along lines that nobody can see. Wait to be sure
// before changing, or somebody walking up and down one would never get past the
// first bar.
static bool country(int theme) {
    return theme == M_FIELDS || theme == M_BLOSSOM || theme == M_FALLING ||
           theme == M_WILD || theme == M_SALT || theme == M_RAIN || theme == M_SNOWDAY ||
           theme == M_NIGHT || theme == M_ORCHARD || theme == M_FALLS || theme == M_PASS;
}
// Anywhere under the sky, where the birds or the water can hold it for a while.
// Never in a fight or a puzzle, and never in a room with nothing else to hear.
bool restful(int theme) {
    return country(theme) || theme == M_EXCHANGE || theme == M_MARCH || theme == M_WICK || theme == M_CITY ||
           theme == M_COAST || theme == M_OSIER || theme == M_ISLES;
}
// A dry pawl on the windmill. Bellwater already has a wet wheel.
// Remember only the last tooth heard nearby. Entering, leaving and
// pausing must not play all the missed beats.
static void windmillSound(Mixer *m, const Game *g) {
    float gain = 0;
    if (g->page == PLAY && g->p.area == WINDMERE) {
        float x = g->p.x + 16, z = g->p.z - 21;
        gain = .089f * clamp(1 - (x * x + z * z) / 324, 0, 1);
    } else if (g->page == PLAY && g->p.area == MILL_ROOM)
        gain = .054f;
    int tooth = gain > .004f ? windTooth(g->poseTime) : 0;
    if (m->millTooth && tooth == m->millTooth + 1 && !g->sound) {
        emitter(m, DFVanes);
        fx(m, S_WOOD, tooth & 1 ? 52 : 59, gain);
        if ((g->p.parlors & MOUSE_WOKEN) && !(tooth & 3))
            fx(m, S_SHAKER, 57, gain * .53f);
        emitter(m, DFMain);
    }
    m->millTooth = tooth;
}

static void mixScene(Mixer *m, const Game *g) {
    int prior = m->scene.theme;
#ifdef DF_IOS_AUDIO
    m->scene = dfListenAt(g, &m->stereo.positions);
    dfLocate(&m->stereo, g);
#else
    m->scene = listenTo(g);
#endif
    int song = m->scene.theme;
    // Keep the current bar through a short excursion across a field boundary.
    // A sound effect can call mixGame twice in one frame. Count audio samples
    // instead. A third tune has to earn its own two and a half seconds.
    if (song == m->playing || !country(m->playing) || !country(song))
        m->crossingSamples = 0;
    else if (song != prior)
        m->crossingSamples = MIX_HZ * 5 / 2;
}

#ifdef DF_IOS_AUDIO
// Reopening a device can happen between ticks. Restore the current
// listener and settings without retriggering that tick's one-shot cue.
// Bring the new output up through the existing master gain ramp.
void dfReopenMix(Mixer *m, const Game *g) {
    mixScene(m,g);
    m->level.volume = 0;
}
#endif

void mixGame(Mixer *m, const Game *g) {
    mixScene(m,g);
    // Trigger the pair of hooves from the articulated gait. Cadence follows
    // the measured distance travelled rather than a second timer.
    bool foot = g->hart.step >= PI;
    float bridle=m->scene.bridle;
    if (foot!=m->hoof && bridle>.01f && g->hart.pace>.23f) {
        fx(m,S_HOOF,foot?59:54,bridle*g->hart.pace*.105f);
        if (++m->tack%7==1)
            fx(m,S_BELL,foot?78:81,.049f*bridle);
    }
    m->hoof=foot;
    windmillSound(m, g);
    if (g->page == PLAY && g->cart.active) {
        int revolution = (int)(g->cart.distance / (2 * PI * .381f));
        if (m->axle != revolution && g->cart.speed > .01f) {
            float rollGain = clamp(g->cart.speed * .0071f, .022f, .097f);
            fx(m, S_WOOD, 47 + ((roll(m) >> 30) & 3), rollGain);
            if (!(revolution % 3))
                fx(m, S_SHAKER, 51 + (revolution % 5), rollGain * .65f);
        }
        m->axle = revolution;
    }
    if (g->sound)
        effect(m, g);
#ifdef DF_IOS_AUDIO
    m->stereo.pan = 0;
#endif
}

static float approach(float old, float next, float speed) {
    return fabsf(next - old) < .000003f ? next : old + (next - old) * speed;
}
static float ambience(Mixer *m) {
    float n = bipolar(m);
    m->air += .057f * (n - m->air);
    m->gust += .00018f * (m->air - m->gust);
    m->rush += .419f * (n - m->rush);
    float air = (m->air + .65f * m->gust) * (.102f + 2.12f * m->gust);
    // A short, random patter over a filtered wash. Use the existing
    // noise stream so the storm never acquires additional voices.
    m->drops += .56f * (n - m->drops);
    float shower = .058f * (m->drops - m->air) + (fabsf(n) > .997f ? .113f * m->drops : 0);
    // Thunder is the same noise with everything taken out except the bottom.
    m->low += .009f * (n - m->low);
    m->thunder *= .999972f;
    float roll = 1.5f * m->low * m->thunder * (1 - m->thunder) * 4;
    return roll + shower * m->level.rain + air * m->level.wind +
           (m->rush * .055f + m->air * .081f) * m->level.water + m->level.crossing * m->air * .196f;
}

static void surroundings(Mixer *m) {
    const Soundscape *s = &m->scene;
    // Three notes and then a long rest. Respect buffer boundaries, even
    // when the listener leaves the pass halfway through the call.
    if (s->horn < .12f) {
        m->signalNote = 0;
        m->gate = MIX_HZ / 4;
    } else if (!m->gate) {
        static const int notes[] = {50, 57, 62};
        int key = notes[m->signalNote];
        emitter(m, DFSignal);
        cue(m, 1, S_REED, key, 11620, s->horn * .181f);
        cue(m, 1, S_VIOL, key - 12, 13560, s->horn * .093f);
        emitter(m, DFMain);
        m->signalNote = (m->signalNote + 1) % COUNT(notes);
        m->gate = m->signalNote ? MIX_HZ * 3 / 5 : MIX_HZ * 21;
    }
    if (!m->nature) {
        if(s->bridle>.05f)
            fx(m,S_MALLET,m->tack%2?71:74,s->bridle*.096f);
        int key = 54 + (roll(m) >> 29);
        emitter(m, DFTrees);
        fx(m, S_BIRD, key, s->birds * (.063f + .024f * bipolar(m)));
        emitter(m, DFPerch);
        fx(m, S_HOOT, 55 + (roll(m) >> 30), s->owls * .093f);
        m->nature = MIX_HZ * 4 + roll(m) % (MIX_HZ * 8);
    }
    if (!m->timber) {
        emitter(m, DFMill);
        fx(m, S_HOOF, 47 + ((roll(m) >> 30) & 1), .097f * s->mill);
        fx(m, S_SPLASH, 48 + (roll(m) >> 30), .091f * s->mill);
        m->timber = 13383;
    }
    if (!m->spark) {
        emitter(m, DFHearth);
        int key = 38 + (roll(m) >> 27);
        fx(m, S_TWIG, key, s->fire * (.082f + .037f * bipolar(m)));
        m->spark = 961 + roll(m) % 9351;
    }
    if (!m->drip) {
        if (s->pipes > .02f) {
            // The same breath returns from the shorter pipes higher up.
            static const int call[] = {50, 57, 62, 0, 50, 57, 59, 0};
            emitter(m, DFChimes);
            int key = call[m->breath++ % COUNT(call)];
            if (key) {
                fx(m, S_REED, key, s->pipes * .135f);
                fx(m, S_VIOL, key - 12, s->pipes * .059f);
            }
        } else
            m->breath = 0;
        emitter(m, DFSpring);
        fx(m, S_MALLET, 77 + (roll(m) >> 30) * 3, s->drips * .039f);
        m->drip = MIX_HZ * 2 + roll(m) % (MIX_HZ * 3);
    }
    emitter(m, DFMain);
}

enum { BLOCK = 64 };
static void voices(Mixer *m, unsigned count, float buses[2][BLOCK]) {
    unsigned active = 0;
    for (int i = 0; i < VOICES; i++) {
        Voice *v = &m->voices[i];
        if (!v->left)
            continue;
        ++active;
        float *dest = buses[i >= MUSIC_VOICES];
#ifdef DF_IOS_AUDIO
        _Static_assert(BLOCK == (int)DFBlock, "one side sum per sample");
        DFPan *voice = &m->stereo.voices[i];
        bool stereo = i >= MUSIC_VOICES && m->stereo.destination;
        float aim = voice->follow ? m->stereo.aim[voice->follow] : voice->pan;
#endif
        unsigned n = v->left < count ? v->left : count;
        for (unsigned k = 0; k < n; k++) {
            const int16_t *sample = v->samples + (v->phase >> 16);
            float t = (v->phase & 65535) / 65536.f;
            float value = sample[0] + (sample[1] - sample[0]) * t;
            if (v->left <= v->release)
                v->gain -= v->decrement;
            v->last = value * (v->gain / 32768);
            dest[k] += v->last;
#ifdef DF_IOS_AUDIO
            if (stereo) {
                voice->pan += .0021f * (aim - voice->pan);
                m->stereo.side[k] += voice->pan * v->last;
            }
#endif
            --v->left;
            v->phase += v->rate;
        }
    }
    if (active > m->peakVoices)
        m->peakVoices = active;
}
static float room(Mixer *m, int channel, float value) {
    unsigned i = m->echo;
    float *t = m->delay[channel];
    float wet = .67f * t[(i - 1759) & (ECHO - 1)] + .45f * t[(i - 3593) & (ECHO - 1)];
    float dry = value + m->tail[channel];
    m->tail[channel] = approach(m->tail[channel], 0, .031f);
    float next = dry + .405f * wet;
    t[i] = fabsf(next) < .000001f ? 0 : next;
    return dry + wet * m->level.room;
}
static void fade(Soundscape *a, const Soundscape *b) {
    a->volume = approach(a->volume, b->volume, .006f);
    a->music = approach(a->music, b->music, .0028f);
    a->effects = approach(a->effects, b->effects, .006f);
    a->water = approach(a->water, b->water, .00052f);
    a->rain = approach(a->rain, b->rain, .00049f);
    a->wind = approach(a->wind, b->wind, .00052f);
    a->crossing = approach(a->crossing, b->crossing, .001f);
    a->room = approach(a->room, b->room, .00074f);
}

static void blend(Mixer *m, int16_t *out, unsigned count) {
    float buses[2][BLOCK] = {{0}};
    voices(m, count, buses);
    Soundscape *a = &m->level, *b = &m->scene;
    // Input levels are constant for this block. Use the actual first step
    // to detect a fixed point (some fades round to rest shy of the target).
    // Recheck every block, even after silence or a change of scene.
    Soundscape was = *a;
    if (count)
        fade(a, b);
    bool changing = a->volume != was.volume || a->music != was.music || a->effects != was.effects ||
                    a->water != was.water || a->rain != was.rain || a->wind != was.wind ||
                    a->crossing != was.crossing || a->room != was.room;
    for (unsigned j = 0; j < count; j++) {
        if (changing && j)
            fade(a, b);
        float song = room(m, 0, buses[0][j]) * a->music;
#ifdef DF_IOS_AUDIO
        float wash = ambience(m);
        float sounds = room(m, 1, buses[1][j] + wash) * a->effects;
#else
        float sounds = room(m, 1, buses[1][j] + ambience(m)) * a->effects;
#endif
        m->echo = (m->echo + 1) & (ECHO - 1);
        float sample = (song + sounds) * a->volume * 1.31f;
        // A continuous knee bounds even a crowd of simultaneous strikes.
        if (fabsf(sample) > .79f) {
            float e = fabsf(sample) - .79f;
            sample = copysignf(.79f + .205f * e / (.205f + e), sample);
            ++m->limited;
        }
        out[j] = (int16_t)(sample * 32767.f);
#ifdef DF_IOS_AUDIO
        if (m->stereo.destination) {
            float water = (m->rush * .055f + m->air * .081f) * a->water;
            dfStereoStep(&m->stereo, j, out[j], a->room, wash, water, a->effects * a->volume * 1.31f);
        }
#endif
    }
}

static unsigned minimum(unsigned a, unsigned b) {
    return a < b ? a : b;
}
static void playSong(Mixer *m, int16_t *out, unsigned frames, int song) {
    const Piece *p = pieces + song;
    if (m->playing != song) {
        for (int i = 0; i < MUSIC_VOICES; i++)
            release(&m->voices[i], MIX_HZ / 3);
        m->playing = song;
        m->position = m->event = m->rounds = m->rest = 0;
    }
    while (frames) {
        if (m->position == p->length) {
            m->event = m->position = 0;
            if (restful(song) && ++m->rounds == REST_ROUNDS) {
                m->rounds = 0;
                m->rest = REST_SECONDS * MIX_HZ;
            }
        }
        const ScoreNote *score = notes + p->start;
        while (!m->rest && m->event < p->count && score[m->event].at == m->position) {
            const ScoreNote *e = &score[m->event++];
            cue(m, 0, e->sample, e->key, e->duration, e->gain / 255.f);
        }
        surroundings(m);
        unsigned next = m->event == p->count ? p->length : score[m->event].at;
        unsigned count = minimum(minimum(BLOCK, frames), m->rest ? m->rest : next - m->position);
        count = minimum(count, minimum(m->timber, m->nature));
        count = minimum(count, minimum(m->spark, m->drip));
        count = minimum(count, m->gate);
        blend(m, out, count);
        frames -= count;
        if (m->rest)
            m->rest -= count;
        else
            m->position += count;
        m->timber -= count;
        m->nature -= count;
        m->spark -= count;
        m->drip -= count;
        m->gate -= count;
        out += count;
    }
}

void mixFrames(Mixer *m, int16_t *out, unsigned frames) {
    if (m->crossingSamples) {
        unsigned n = minimum(m->crossingSamples, frames);
        playSong(m, out, n, m->playing);
        m->crossingSamples -= n;
        out += n;
        frames -= n;
    }
    if (frames)
        playSong(m, out, frames, m->scene.theme);
}
