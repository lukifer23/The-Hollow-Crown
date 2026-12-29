#include "game.h"

// Day zero starts at six in the morning. Dialogue, menus and activities
// that have their own clock freeze travel time. Never consult wall time.
int localMinute(const Save *p) {
    return (p->clock / MINUTE_TICKS + 6 * 60) % (24 * 60);
}

void passTime(Save *p, int ticks) {
    // One tick for ordinary play or at most a day when resting.
    if (ticks <= 0 || ticks > DAY_TICKS)
        return;
    if (p->wheel & ON_AXLE)
        cartTime(p, ticks);
    p->clock += ticks;
    if (p->clock >= DAY_TICKS) {
        p->clock -= DAY_TICKS;
        p->sunrises = (p->sunrises + 1) % 100000;
        if (p->roadLamps && !(p->roadLamps & NIGHT_RUN))
            p->roadLamps |= LAMP_DAWN;
        if (p->lateCart && cartsHome(p->lateCart) < NIGHT_CARTS)
            p->lateCart |= AVIS_DAWN;
        p->postscript &= ~HOT_PLATE;
        p->picked = p->harvest = 0;
        innMorning(p);
        emberMorning(p);
        homesMorning(p);
        cottageMorning(p);
        roostMorning(p);
        troveMorning(p);
        skyMorning(p);
        petsMorning(p);
        hopMorning(p);
        shutDrawers(p);
        snugMorning(p);
        potMorning(p);
        showMorning(p);
        companyMorning(p);
        clubMorning(p);
        yearMorning(p);
        p->works &= ~BED_PICKED;
        if (p->fold & WOOL_GIFT)
            p->fold |= TURNOUT;
    }
    if (p->crop && p->crop < 3601) {
        p->crop += ticks;
        if (p->crop > 3601)
            p->crop = 3601;
    }
    p->catchWait = ticks >= p->catchWait ? 0 : p->catchWait - ticks;
}

static float ease(float x) {
    x = clamp(x, 0, 1);
    return x * x * (3 - 2 * x);
}

// Comes on between a and b, and goes off between c and d.
static float spell(float hour, float a, float b, float c, float d) {
    return ease((hour - a) / (b - a)) * ease((d - hour) / (d - c));
}
// The valley has a shower on four days out of five. The fifth is for something
// else, and they take turns.
int dayInMind(int sunrise) {
    return sunrise % 5 == 3 ? DAY_WINDY + sunrise / 5 % 3 : DAY_SHOWERY;
}
// Ground cover in Hearthvale is the same on both sides of the valley.
// The book can ask about it even when the traveler is indoors or far away.
static float valleySnow(int day, float since, int season, int sky) {
    if (season == WINTER || sky == SKY_SNOWY)
        return 1;
    return day == DAY_SNOWY ? spell(since, 6.2f, 8.2f, 26, 29.4f) : 0;
}
bool snowAtHeap(const Save *p) {
    float since = p->clock / (float)(MINUTE_TICKS * 60) + 6;
    return valleySnow(dayInMind(p->sunrises), since, seasonOf(p), skyPicked(p)) > .5f;
}
// Further off, every place has a habit of its own.
static void elsewhere(const Save *p, float since, Weather *w) {
    int d = p->sunrises;
    switch (p->area) {
    case MARCH: // The sea comes to have a look round before breakfast.
        w->fog = d % 3 == 1 ? spell(since, 6, 7, 10.5f, 13) : 0;
        w->rain = d % 3 == 2 ? .8f * spell(since, 14, 15, 17, 18.4f) : 0;
        w->wind = d % 3 ? .2f : .65f * spell(since, 8, 10, 18, 21);
        break;
    case BELLBOUGH: // What gets through the leaves
        w->rain = d % 3 == 0 ? .5f * spell(since, 11, 12.2f, 14, 15.6f) : 0;
        w->wind = d % 3 == 1 ? .6f * spell(since, 8, 10, 17, 20) : .15f;
        break;
    case BLACKROOT:
    case THORNWILD:
        w->fog = d % 2 ? .8f * spell(since, 16, 18.5f, 22, 24.5f) : 0;
        break;
    case DRAUGHTY_CORRIE: // It's in there with you
        w->wind = settledIt(p, THE_DRAUGHT) ? .1f : .7f;
        break;
    case SNOW_FAIR: // Only just
        w->snow = .35f + .15f * sinf(p->clock * .0004f);
        w->wind = .1f;
        break;
    case OSIER_TOWN: // Mist on the lake, first thing
        w->fog = d % 3 == 1 ? .5f * spell(since, 6, 7.5f, 9.5f, 11.5f) : 0;
        w->wind = .15f;
        break;
    case HARES_TURN:
    case TOLL_CUT:
    case TOOTH_GAP:
        w->wind = .56f;
        break;
    case GULLY:
        w->wind = d % 2 ? .75f * spell(since, 8, 10, 18, 21) : .2f;
        break;
    case GLASS_COAST:
        w->fog = d % 4 == 1 ? .7f * spell(since, 6, 8, 12, 15) : 0;
        w->wind = d % 4 == 3 ? .7f * spell(since, 8, 10, 18, 21) : .25f;
        break;
    case KINGS_REST: // It hadn't rained in here for a thousand years.
        w->rain = p->table & DAWN_CAME && d % 3 == 1 ? .7f * spell(since, 10, 11, 13.5f, 15) : 0;
        break;
    }
    w->cloud = fmaxf(.8f * w->rain, .3f * w->fog);
}

// A slow band of cloud crosses the valley from the sea, arriving at
// Bellwater before town. At the same time snow reaches the high pass.
// No RNG state or real-world timestamps enter the forecast.
static float weatherFront(const Save *p) {
    static const float peak[5] = {13.25f, 16.8f, 9.68f, 0, 19.05f};
    return peak[p->sunrises % COUNT(peak)];
}
// Set the table once for the evening. Walking the player out of the rain
// cannot move the meal back into the yard.
bool supperShower(const Save *p) {
    float storm = weatherFront(p);
    return storm > 17.5f && storm < 20.5f;
}
Weather weatherAt(const Save *p) {
    float hour = p->clock / (float)(MINUTE_TICKS * 60) + 6;
    if (hour >= 24)
        hour -= 24;
    Weather w = {.sun = ease((hour - 4.64f) / 1.57f) * ease((20.31f - hour) / 3.26f)};
    // One slow count from this sunrise to the next, 6 to 30.
    float since = p->clock / (float)(MINUTE_TICKS * 60) + 6;
    if (p->area != FIELD && p->area != WINDMERE && p->area != BELLWATER && p->area != SPINE) {
        elsewhere(p, since, &w);
        return w;
    }
    w.mist = ease((hour - 4.3f) / .82f) * ease((7.02f - hour) / 1.84f);
    float front = weatherFront(p);
    float zone = p->area == WINDMERE ? -1.15f : p->area == BELLWATER ? 1.15f : 0;
    float t = hour + p->x * .0037f + zone - front;
    float wet = front ? ease((1.02f - fabsf(t)) / .635f) : 0;
    w.cloud = front ? ease((1.87f - fabsf(t)) / .967f) : 0;
    w.wind = .17f + .25f * ease((hour - 6) / 5) * ease((21 - hour) / 6) + .58f * w.cloud;
    if (p->area == SPINE)
        w.snow = wet;
    else {
        w.rain = wet;
        w.bow = front ? ease((t - .55f) / .4f) * ease((2.3f - t) / .6f) * ease((w.sun - .45f) / .3f) : 0;
        if (p->sunrises % 5 == 1 || p->sunrises % 5 == 4)
            w.rumble = w.cloud; // Always over the hills. Never overhead.
    }
    int day = dayInMind(p->sunrises);
    switch (day) {
    case DAY_WINDY: {
        float blow = spell(since, 7, 9, 18, 20.5f);
        w.wind += .5f * blow;
        w.cloud = fmaxf(w.cloud, .24f * blow);
        break;
    }
    case DAY_SNOWY: {
        float falls = spell(since, 6.6f, 8.4f, 17, 20);
        w.snow = fmaxf(w.snow, (p->area == SPINE ? 1 : .8f) * falls);
        w.cloud = fmaxf(w.cloud, .62f * falls);
        w.wind *= 1 - .7f * falls; // Straight down, and very quiet
        break;
    }
    case DAY_FOGGY:
        w.fog = spell(since, 6, 7.5f, 13, 15.5f);
        w.mist = fmaxf(w.mist, w.fog);
        w.wind *= 1 - .6f * w.fog;
        break;
    }
    if (p->area == FIELD && p->peak & PEAK_ASKED && !(p->peak & BOOM_CALM)) { // It's not here yet
        w.cloud = fmaxf(w.cloud, .7f);
        w.wind = fmaxf(w.wind, .85f);
        w.rumble = fmaxf(w.rumble, .8f);
    }
    int season = seasonOf(p), sky = skyPicked(p);
    if (p->area != SPINE)
        w.lying = valleySnow(day, since, season, sky);
    if (season == WINTER && p->area != SPINE) { // Snow for as long as it's at the top, and no rain
        w.snow = fmaxf(w.snow, fmaxf(w.rain, .16f));
        w.rain = w.bow = w.rumble = 0;
    }
    if (sky && p->area != SPINE) { // Somebody's opened a drawer
        w.cloud = w.rain = w.snow = w.fog = w.rumble = w.bow = 0;
        w.wind = .22f;
        if (sky == SKY_FOGGY)
            w.fog = .85f, w.mist = .85f, w.wind = .08f;
        else if (sky == SKY_SNOWY)
            w.snow = .85f, w.cloud = .55f, w.wind = .1f;
        else if (sky == SKY_RAINY)
            w.rain = .85f, w.cloud = .8f, w.wind = .4f;
        else if (sky == SKY_STORMY)
            w.rain = .9f, w.cloud = 1, w.rumble = 1, w.wind = .7f;
        else if (sky == SKY_RAINBOW)
            w.rain = .22f, w.cloud = .2f, w.bow = ease((w.sun - .3f) / .4f);
    }
    w.wind = fminf(w.wind, 1);
    return w;
}
