#include "conversations.h"

bool lidOpen(const Save *p) {
    return p->wheel & GOODS_IN;
}
bool validLid(const Save *p) {
    unsigned k = p->lid;
    if (p->tracked == Q_LID && (!lidOpen(p) || (!k && !hasLead(p, Q_LID))))
        return false;
    if (!k)
        return true;
    if (!lidOpen(p) || (k & ~LID_RECORD))
        return false;
    if ((k & IVI_FELT) && !(k & PIP_DESIGN))
        return false;
    if ((k & LID_LEVEL) && (k & (PIP_DESIGN | EXTRA_LID)) != (PIP_DESIGN | EXTRA_LID))
        return false;
    if ((k & BILL_EAST) && !(k & IVI_FELT))
        return false;
    if ((k & (BILL_EAST | MARN_FED)) && !(k & LID_LEVEL))
        return false;
    return !(k & TAP_TWICE) || (k & MARN_FED);
}

bool lidStands(const Save *p, int site) {
    if (!lidOpen(p))
        return false;
    unsigned k = p->lid;
    if (site == DUCK_PRESS)
        return (k & (PIP_DESIGN | EXTRA_LID | LID_LEVEL)) == (PIP_DESIGN | EXTRA_LID);
    return site == ONION_BENCH && (k & LID_LEVEL);
}

const Chapter *lidChapter(const Save *p) {
    static const Chapter places[] = {
        {1, {0, PIP, "Find Pip in Brindlewick"},
         "Pip has a job for a very small brass duck. Something to do with supper.",
         "Find Pip on the People map. Try the loom south of the bell early in the day."},
        {1, {0, PIP, "Show Pip the loose lid"},
         "All twelve buckets had lids. I have a thirteenth. Pip drew a duck on it.",
         "Follow Pip on the People map. Look for goggles and a big apron."},
        {1, {0, BUCKET_STALL, "Lid from the striped stall"},
         "Pip wants to keep Marn's supper hot. A little brass duck will make a fine handle.",
         "Press A at Jemima's stall in Brindlewick. Press Y for the spare lid."},
        {1, {0, DUCK_PRESS, "Fit the duck by the forge"},
         "A patch of solder weighs down the lid. The handle has to lift it level.",
         "Press south of the anvil. Keep clear of steam. Track this story to ask Ivi."},
        {1, {0, DUCK_PRESS, "Try Ivi's felt on the lid"},
         "Ivi wrapped the bill in thick felt. Either way round will work if the lid is level.",
         "Use the press south of the anvil. Slide the handle towards the low side."},
        {1, {0, ONION_BENCH, "Set a place for Marn"},
         "With a cover on the pot, the cook can sit down while the soup is still hot.",
         "Look for the cloth beside the Copper Kettle. A there lets you wait for supper."},
        {0, {0, -1, "One more setting"},
         "An extra bowl on the table, every evening. Marn gets the first helping now.",
         "Come back between 6.42 and 7.35 in the evening. Look under the awning in rain."}
    };
    unsigned k = p->lid;
    if (!(k & PIP_DESIGN))
        return places + !!(k & EXTRA_LID);
    if (!(k & EXTRA_LID))
        return places + 2;
    if (!(k & LID_LEVEL))
        return places + (k & IVI_FELT ? 4 : 3);
    return places + (k & MARN_FED ? 6 : 5);
}
const Task *lidTask(const Save *p, int quest) {
    if (quest != Q_LID || !lidOpen(p) || (p->lid & MARN_FED))
        return NULL;
    return p->area == FIELD ? &lidChapter(p)->task : roadTo(p->area, FIELD);
}
const char *lidHint(const Save *p, int quest) {
    return quest == Q_LID ? lidChapter(p)->hint : NULL;
}

const char *lidAsk(Game *g, int site) {
    Save *p = &g->p;
    if (!lidOpen(p) || (site != PIP && site != HEALER) || (p->lid & LID_LEVEL))
        return NULL;
    if (site == HEALER) {
        // A visit for the pattern is optional. Keep earlier hand-ins first.
        if ((p->lid & (PIP_DESIGN | IVI_FELT)) != PIP_DESIGN || p->tracked != Q_LID ||
            (!p->softStep && p->sketches == 15) ||
            ((p->listener & WINTER_WORD) && !(p->listener & MOSS_GIFT)))
            return NULL;
        p->hp = 100;
        p->lid |= IVI_FELT;
        g->save = 1;
        return "Pip comes to read with me. We had a whole book on burns last week. Here. A little felt cap for the bill. Now it can face the steam.";
    }
    if ((p->lid & PIP_DESIGN) || ((p->tales & SCORE) && !(p->tales & PIPES)))
        return NULL;
    const Task *sent = questStep(g, p->tracked);
    if (p->tracked != Q_LID && (p->tracked == Q_SCORE || (sent && sent->site == PIP)))
        return NULL;
    p->lid |= PIP_DESIGN;
    suggestQuest(g, Q_LID);
    g->save = 1;
    if (p->lid & EXTRA_LID)
        return "That's it! A lid to keep Marn's soup hot. Try my brass duck for a handle at the press by Talla's forge. Ivi knows a trick with steam.";
    if (p->breakfast == TABLE_DUCK)
        return "The duck on Marn's ladle has a little sister. She can keep our cook's soup hot! Could you get the spare lid from Jemima's stall?";
    return "Marn feeds us all. Who keeps Marn's soup hot? I made a duck for the handle. Could you get the spare lid from Jemima's stall?";
}
