#include "conversations.h"

// Who's in the book, and how well you know them. Old travelers have met a lot
// of people already, so anything that proves it counts as well as the bit.
static bool bit(const uint32_t *words, int k) {
    return words[k / 32] >> k % 32 & 1;
}
bool hasFolkPage(int site) {
    for (int k = 0; k < FOLK_PAGES; k++)
        if (everybody[k].site == site)
            return true;
    return false;
}
bool folkMet(const Save *p, int k) {
    if ((unsigned)k >= FOLK_PAGES)
        return false;
    const FolkPage *f = everybody + k;
    if (bit(p->folkMet, k))
        return true;
    if ((unsigned)(f->site - JUNIPER) < NEWCOMERS && metNew(p, f->site - JUNIPER))
        return true;
    switch (f->site) {
    case JEMIMA_CART:
        return p->wheel & MET_JEMIMA;
    case VESKA:
        return p->audience & MET_VESKA;
    case MALKA:
        return p->furnace & MET_MALKA;
    case RUSK_PORTER:
        return p->furnace & MET_RUSK;
    case SIVREN:
        return p->debt & (CASE_NOTE << KEEPER_LEAF);
    case MINCE:
        return p->debt & (CASE_NOTE << MOUSE_LEAF);
    case PELLEN:
        return p->bellows & MET_PELLEN;
    case NERIS:
        return p->bellows & MET_NERIS;
    case WINNOW:
        return p->ashbank & MET_WINNOW;
    case LINT:
        return p->ashbank & MET_LINT;
    case SENNET:
        return p->ashbank & MET_SENNET;
    case HESTER:
        return p->farstep & HESTER_MET;
    case NETTY:
        return p->quay & (CASE_NOTE << POST_KNOCK);
    case VENN:
        return p->quay & (CASE_NOTE << FIRST_SHAVING);
    case TAVI:
        return p->sundrift & MET_TAVI;
    case PINDA:
        return p->tallrain & FERRY_SHEET;
    case CRESS:
        return p->school & MET_CRESS;
    case MAUD:
        return p->thirdCup & MAUD_SAID;
    case SHOW_JUDGE:
        return p->show >> (JUDGES_PLEASED + f->judge) & 1;
    case STELLUM:
        return p->pets & MET_PET << STELLUM_PET;
    case CLAUDE:
        return p->pets & MET_PET << CLAUDE_PET;
    case SASHA:
        return p->pets & MET_PET << SASHA_PET;
    case ANDARNA:
        return p->pets & MET_PET << ANDARNA_PET;
    case IZZY_BARR:
        return p->skies & MET_IZZY;
    case SNOW_HEAP:
        return snowmen(p);
    case BARLEY_KEEPER:
    case TUMBLE:
    case CRUMB_BAKER:
    case FRET:
    case GALOSH:
    case VELLUM:
    case BOSUN_PLUM:
    case TITTER:
        return sawParlor(p, f->site - BARLEY_KEEPER);
    case QUAVER:
        return p->band & BAND_MET;
    case FATHOM:
        return p->tackle & MET_FATHOM;
    case TIBB:
        return p->homes & MET_TIBB;
    case VELVET_MOLE:
        return p->arms & MET_VELVET;
    case POCKET:
        return p->gully & MET_POCKET;
    case NOUGHT:
        return p->isles & MET_NOUGHT;
    case BLUEBELL:
        return kindNoted(p, KIND_BLUEBELL);
    case RUSTY:
    case FIZZ:
    case SLEET:
        return kindNoted(p, KIND_RUSTY + f->site - RUSTY);
    case MUTTER_FOLK:
        return p->peak & EVERY_MUTTER;
    case BOOM_BOX:
        return p->peak & BOOM_CALM;
    default:
        return metBefore(p, f->site) || (!f->pet && newsFrom(p, f->site));
    }
}
bool folkKnown(const Save *p, int k) {
    if ((unsigned)k >= FOLK_PAGES)
        return false;
    int site = everybody[k].site;
    if ((unsigned)(site - JUNIPER) < NEWCOMERS && favorsDone(p, site - JUNIPER) == FAVORS)
        return true;
    return bit(p->folkKnown, k) || (folkMet(p, k) && storiesAsked(p, site));
}
bool folkTalker(int k) {
    if ((unsigned)k >= FOLK_PAGES)
        return false;
    return *speakerName(everybody[k].site) && !everybody[k].pet;
}
int folkCount(const Save *p) {
    int n = 0;
    for (int k = 0; k < FOLK_PAGES; k++)
        n += folkMet(p, k);
    return n;
}
// A page with nobody on it yet is only there once you've been to their town.
bool folkNear(const Save *p, int k) {
    if ((unsigned)k >= FOLK_PAGES)
        return false;
    return folkMet(p, k) || beenTo(p, farStopOf(sites[everybody[k].site].area));
}
// A page keeps the same identity on both days of a dragon's round.
// Only the direction changes. A gathering at the easel has no solo greeting.
int folkSite(const Save *p, int k) {
    if ((unsigned)k >= FOLK_PAGES)
        return -1;
    int home = everybody[k].site;
    if (home == JEMIMA_CART && (p->wheel & ON_AXLE))
        return BUCKET_STALL;
    int dragon = home == PARCEL ? KIND_PARCEL : home == SCORCH ? KIND_NAN
                 : home >= RUSTY && home <= SLEET ? KIND_RUSTY + home - RUSTY : -1;
    if (dragon >= 0 && kindSiteOpen(p, KIND_SIT + dragon))
        return KIND_SIT + dragon;
    return mateSite(p, home);
}
// Somebody new, for the needle: here first, then the next door along.
int nextFolk(const Save *p) {
    int best = -1;
    float nearest = 0;
    for (int k = 0; k < FOLK_PAGES; k++) {
        if (folkMet(p, k) || !folkNear(p, k) || !folkAbout(p, k))
            continue;
        const Site *s = sites + folkSite(p, k);
        float far = s->area == p->area ? dist(s->x - p->x, s->z - p->z) : farStopOf(s->area) == farStopOf(p->area) ? 3000 + k : 6000 + k;
        if (best < 0 || far < nearest)
            best = k, nearest = far;
    }
    return best;
}
// Can anybody say hello to them today?
bool folkAbout(const Save *p, int k) {
    if ((unsigned)k >= FOLK_PAGES)
        return false;
    int site = folkSite(p, k);
    if (site >= WIND_BOARD && site <= WIND_END) {
        if (sites[site].area == AIRING && !(p->winds & (LABEL_GOT << HANKY_LABEL)))
            return false;
        return windSiteOpen(p, site);
    }
    if (site >= KIND_SIT && site <= KIND_END)
        return kindSiteOpen(p, site);
    switch (site) {
    case UNCLE_LOFT:
        // Both sides share a page on the map. The rope only comes down
        // after supper, even if we've already met everybody else in town.
        return topsySiteOpen(p, TURN_OVER);
    case BILLOW:
        return hillOpen(p);
    case EXPRESS:
        return postSiteOpen(p, OFFICE_DOOR);
    case PARCEL:
    case SCORCH:
    case LITTLE_ONES:
        return warmSiteOpen(p, WARM_RIDE) && warmSiteOpen(p, site);
    case SHOW_JUDGE:
        return everybody[k].judge == judgeToday(p);
    case SNOW_HEAP:
        return snowAtHeap(p);
    case VESKA:
        return audienceOpen(p) &&
               (veskaAnswer(p->audience) != SEALED_REPLY || (p->audience & OATH_MADE));
    case MALKA:
    case RUSK_PORTER:
        return furnaceOpen(p);
    case SIVREN:
    case MINCE:
        return debtOpen(p);
    case PELLEN:
        return greyOpen(p);
    case NERIS:
        return greyOpen(p) && (p->bellows & PASS_FREE);
    case WINNOW:
    case LINT:
    case SENNET:
        return ashOpen(p);
    case HESTER:
        return farstepOpen(p);
    case NETTY:
    case VENN:
        return quayOpen(p);
    case TAVI:
        return sandOpen(p);
    case PINDA:
        return rainOpen(p);
    case CRESS:
        return schoolOpen(p);
    case MAUD:
        return thirdSite(p, MAUD);
    case DACE:
        return riverOpen(p);
    case STELLUM:
    case CLAUDE:
    case SASHA:
        return p->flags & DEED;
    case NELLS_WINDOW: // She isn't here yet, and then she is
        return p->lake & ALL_HOME;
    default:
        return isAbout(p, site);
    }
}
const char *folkAway(const Save *p, int k) {
    int site = folkSite(p, k);
    if (site >= KIND_SIT && site <= KIND_END)
        return kindsGather(p) ? "All six are at the easel on Hop Hill" :
               kindsOpen(p) ? "Ask Ivi about six blank pages first" : "First help at Warm Rock";
    if (site == SCORCH || site == LITTLE_ONES)
        return kindsGather(p) ? "Look by the easel on Hop Hill" : "Check the eggs at Warm Rock first";
    if (site == UNCLE_LOFT)
        return p->topsy & MET_OVERHEAD ? "Finish backwards supper in Topsy first" : "Meet Mrs. Overhead in Topsy first";
    if (site == EXPRESS)
        return "Ask Auntie Billow about the post first";
    if (site == FLANNEL || site == HANKY || site == WOBBLE || site == PICNICKERS) {
        if (!windsOpen(p))
            return "Ask Ivi about the six dragons first";
        if (!(p->winds & WINDS_ASKED))
            return "Ask Izzy about the weather dial first";
        return site == FLANNEL || site == HANKY ? "Find Hanky's label on the Weather Round" :
               site == WOBBLE ? "Find the goose label on the Weather Round" :
                                "Find the blanket label on the Weather Round";
    }
    if (site == MUTTER_FOLK || site == BOOM_BOX) {
        if (!peakOpen(p))
            return "First help Izzy with the weather dial";
        return p->peak & PEAK_ASKED ? "Finish the storm story with Marn" : "Ask Marn about the storm first";
    }
    if (site == SHOW_JUDGE)
        return "Not today. There's a new judge every morning";
    if ((site == PELLEN || site == NERIS) && !greyOpen(p))
        return "First help Winnow in Ashbank";
    return site == NERIS ? "First help Pellen clear the post road" : "They're not about just now";
}
static void greet(Game *g, int k) {
    Save *p = &g->p;
    if (!folkMet(p, k) || !bit(p->folkMet, k))
        p->folkMet[k / 32] |= 1u << k % 32;
    else if (!folkKnown(p, k) && !folkTalker(k) && g->lastHello != k + 1) // They're pleased you came back
        p->folkKnown[k / 32] |= 1u << k % 32;
}
// Everything you can say hello to comes through here first. It says nothing and
// changes nothing else. The next save picks it up.
void sayHello(Game *g, int site) {
    int first = -1;
    if (site == BUCKET_STALL && cartAge(g->p.wheel) == CART_TICKS)
        site = JEMIMA_CART;
    site = kindFolk(site); // It's the same dragon, wherever they've got to
    if ((site == GARDEN_MATE || site == INDOOR_MATE || site == WALK_MATE) && partnerOf(&g->p) >= 0)
        site = JUNIPER + partnerOf(&g->p);
    for (int k = 0; k < FOLK_PAGES; k++) {
        const FolkPage *f = everybody + k;
        if (f->site != site || (site == SHOW_JUDGE && f->judge != judgeToday(&g->p)) || (site == SNOW_HEAP && (g->p.skies >> SNOW_ROLLED & 3) != FULL_SNOWMAN))
            continue;
        if (site == NELLS_WINDOW && !(g->p.lake & ALL_HOME))
            continue;
        greet(g, k);
        first = first < 0 ? k : first;
    }
    if (first >= 0)
        g->lastHello = first + 1;
}
bool validFolk(const Save *p) {
    for (int i = 0; i < FOLK_WORDS; i++)
        if ((p->folkKnown[i] & ~p->folkMet[i]) || (p->folkMet[i] & ~catalogueMask(FOLK_PAGES, i)))
            return false;
    return true;
}
