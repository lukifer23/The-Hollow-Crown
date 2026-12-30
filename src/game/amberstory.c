#include "game.h"
#include "conversations.h"

const Chapter *basketChapter(const Save *p) {
    static const Chapter steps[] = {
        {1,
         {0, HOBB, "Visit the wagon"},
         "A broken wheel outside Brindlewick.",
         "Ask Hobb about his missing passenger."},
        {1,
         {0, IRIS_WAIN, "Ask Iris about bedding"},
         "Iris can't finish an order. Someone is fast asleep on her best flax.",
         "Talk to Iris at the orange wagon. Press R1 for Questions. Ask what Penny sleeps on."},
        {1,
         {0, SHEPHERD, "Ask Len for short wool"},
         "Long threads catch in Penny's toes. The shepherd might have some short bits left over.",
         "Len walks with the sheep. Follow the arrow. Talk, then press R1 and ask about short "
         "wool."},
        {1,
         {0, IRIS_WAIN, "Take the wool to Iris"},
         "Len gave me a handful of soft wool for the basket. Iris will know how to tuck it in.",
         "At the south wagon, talk to Iris. Press R1 and choose Len sent this for Penny."},
        {1,
         {0, PENNY, "Visit Penny's new bed"},
         "Iris and I lined the basket with wool. Will Penny sleep in it?",
         "Try A by the beetle beside the wagon. Listen for the hum."},
        {0,
         {0, -1, "Penny is home"},
         "Six feet tucked in at last. Iris made me a little lamp so I could take the glow home.",
         "At the cottage loom choose a small shelf or window. Look for the beetle lantern."}};
    return &steps[(p->dispatch & PENNY_REST)  ? 5
                  : linedBasket(p)            ? 4
                  : spareWool(p)              ? 3
                  : needsWool(p)              ? 2
                  : (p->amber & AMBER_RETURN) ? 1
                                              : 0];
}

const Chapter *amberChapter(const Save *p) {
    static const Chapter steps[] = {
        {1,
         {0, HOBB, "Find the orange wagon"},
         "A traveler in Brindlewick has lost a wheel and a passenger.",
         "At the south end of the village look west for the orange wagon. Talk to Hobb by the "
         "shafts."},
        {1,
         {0, AMBER_WAGON, "Inspect the axle"},
         "Hobb's daughter followed two flashes on the west road. Something "
         "struck the cart.",
         "Walk round to the broken wheel. Press A to look underneath."},
        {1,
         {0, HOOF_CHALK, "Look for chalk on the road"},
         "A little brass wheel hit the axle. Someone left a beetle mark on the cart, pointing to "
         "the road southwest.",
         "Go south. Take the right fork. At the bend look for white chalk on a stone."},
        {1,
         {0, FERRY_BOOTS, "Follow the chalk beetle"},
         "One long white feeler points west. I wonder who's been drawing on the stones.",
         "Go down the lane until you reach the river fork. Look for boots in the mud."},
        {1,
         {0, TOLL_STAIR, "Find the West Weighhouse"},
         "A trail of boots and six little feet leads to a stone tower on the old river road.",
         "Keep west on the south bank. Press A at the steps under the weighing scales."},
        {1,
         {0, FAIRE_VOICE, "Call across the channel"},
         "The market below the road is flooded. A light blinks twice across the water. I think "
         "someone is trying to talk.",
         "Look between the baskets for a brass horn. Press A there. You can leave either way."},
        {1,
         {0, SHORT_PAN, "Load the two baskets"},
         "Iris is on the far bank with someone called Penny. We have to lower both halves of the "
         "bridge together.",
         "A at a stall takes a load. A at a basket puts it in. B puts it back. Leave the honey "
         "behind."},
        {1,
         {0, IRIS_WAIN, "Cross to the rope maker"},
         "The two halves meet in the middle. I can see a coil of red rope on the far side.",
         "Go north over the planks. Talk to the woman with the coil of rope."},
        {1,
         {0, PENNY, "Show Penny the lamp"},
         "Iris cut a lamp beetle out of the ropes. Now she's asked me to guide her across the "
         "bridge.",
         "Find Penny on the north bank and press A."},
        {1,
         {0, FAIR_OUT, "Lead Penny south"},
         "Penny follows my lamp. If I lose her I can go back until she sees me again.",
         "Walk a little at a time straight down the bridge. Stop near the goods until Penny "
         "reaches dry land."},
        {1,
         {0, FAIR_OUT, "Take the stairs together"},
         "Six feet, two feelers, one very bright lamp. All safely across. We're ready to leave the "
         "market.",
         "Take the south stair to the road. The door west near the baskets opens another way out."},
        {1,
         {0, HOBB, "Meet at the orange wagon"},
         "Iris is leading Penny home to Brindlewick. Her father Hobb will want to meet his new "
         "passenger.",
         "Talk to Hobb by the wagon at the south end of town."}};
    // Two independent visits can change the account of the rescue.
    // A growing business says nothing about where the beetle sleeps.
    static const Chapter together[] = {
        {0, {0, -1, "Three at the wagon"},
         "Hobb has Iris back. There's a new sign under the orange wagon. Penny lives there too.",
         "Ask Iris about Penny in Brindlewick. The stair under the old weighhouse stays open."},
        {0, {0, -1, "Three at the wagon"},
         "Hobb has Iris back. Penny hums in her woolly basket. Iris made me a lamp just like her.",
         "Visit the orange wagon in Brindlewick to trade. The stair under the old weighhouse stays open."},
        {0, {0, -1, "Partners on the road"},
         "I'm a partner in the Amber Caravan. Iris ties the loads and Hobb drives. Penny keeps an eye on Hobb's pencil.",
         "Visit the orange wagon for our routes. Ask Iris about Penny. The old weighhouse stair stays open."},
        {0, {0, -1, "Partners on the road"},
         "I'm a partner in the Amber Caravan. When Hobb puts the ledger away, you can hear Penny humming in her basket.",
         "Visit the orange wagon in Brindlewick for our routes. The old weighhouse stair stays open."}};
    unsigned w = p->amber;
    if (w & AMBER_RETURN)
        return &together[(p->partnership ? 2 : 0) + !!(p->dispatch & PENNY_REST)];
    if (w & IN_YARD)
        return steps + 11;
    if (w & LED_ACROSS)
        return steps + 10;
    if (w & COAXED)
        return steps + 9;
    if (w & MET_IRIS)
        return steps + 8;
    if (w & FAIR_SPAN)
        return steps + 7;
    if (w & HEARD_IRIS)
        return steps + 6;
    if (w & SAW_FAIR)
        return steps + 5;
    if (w & BOOT_MARK)
        return steps + 4;
    if (w & SAW_CHALK)
        return steps + 3;
    if (w & HUB_MARK)
        return steps + 2;
    return steps + !!(w & MET_HOBB);
}

const Task *fairGoal(const Game *g, int quest) {
    const Save *p = &g->p;
    const Chapter *step = amberChapter(p);
    static const Task road = {0, TOLL_STAIR, "Back to the Underfair"};
    static const Task down = {0, FAIR_OUT, "Up to the road"};
    static const Task look = {0, PENNY, "Walk back to Penny"};
    static const Task solve[] = {{0, SHORT_PAN, "West   /   Two for seven"},
                                 {0, LONG_PAN, "East   /   Three for ten"}};
    if (p->area == FIELD)
        return (p->amber & (SAW_FAIR | IN_YARD)) == SAW_FAIR ? &road : &step->task;
    if (quest != Q_AMBER || (p->amber & IN_YARD))
        return &down;
    if ((p->amber & (COAXED | LED_ACROSS)) == COAXED && g->caravan.waiting)
        return &look;
    if (step->task.site == SHORT_PAN)
        return solve + correctLoad(p->amber, 0);
    return &step->task;
}

const char *fairHint(const Game *g, int quest) {
    const Save *p = &g->p;
    if (p->area == UNDERFAIR && (quest != Q_AMBER || (p->amber & IN_YARD)))
        return "The market opens onto the road from the south stairs. The west door leads to the "
               "old barge.";
    if (p->area == FIELD && (p->amber & (SAW_FAIR | IN_YARD)) == SAW_FAIR)
        return "That part of the journey is under the West Weighhouse. Go down the steps below the "
               "scales.";
    if ((p->amber & (HEARD_IRIS | FAIR_SPAN)) == HEARD_IRIS) {
        if (!g->opt.mode || panGoods(p->amber, 0) || panGoods(p->amber, 1))
            return "One way works like this. West takes 1 and 6. East takes 2, 3 and 5. To change "
                   "a load, press A at its empty stall.";
    }
    return amberChapter(p)->hint;
}
