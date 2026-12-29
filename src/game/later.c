#include "game.h"
#include <stddef.h>

// clang-format off
static const Later stories[] = {
    [Q_POST - Q_POST] = {postOpen, postChapter, postTask, postHint, handLetter, offsetof(Save, post),
        "A very old envelope. It says 'PLEASE FORWARD', and there's a small hot pawprint on the back. 'Come up to the hill?   - Auntie Billow'"},
    [Q_WARM - Q_POST] = {warmOpen, warmChapter, warmTask, warmHint, warmLetter, offsetof(Save, warm),
        "An inky thumbprint, and under it: 'I've written back! Come to the ferry at Bellbough, and don't squash it.   - Joss'"},
    [Q_KINDS - Q_POST] = {kindsOpen, kindChapter, kindTask, kindHint, kindAsk, offsetof(Save, kinds),
        "A page with one word on it. 'DRAGON.' And on the back: 'There's more to it than that. Come and see me?   - Ivi'"},
    [Q_WINDS - Q_POST] = {windsOpen, windChapter, windTask, windHint, windAsk, offsetof(Save, winds),
        "A forecast, crossed out, and crossed out again. At the bottom it says, 'STUCK. Come and see me. Bring wings.   - Izzy'"},
    [Q_POSTSCRIPT - Q_POST] = {lettersOpen, letterChapter, letterTask, letterHint, letterAsk, offsetof(Save, postscript),
        "Two addresses. One webbed footprint on each. 'She has built a nest out of the undelivered post.   - Rufus'"},
    [Q_TURN - Q_POST] = {turnOpen, turnChapter, turnTask, turnHint, turnAsk, offsetof(Save, turn),
        "A map drawn on a flour sack. A goose has put her foot on the bit nobody can agree about."},
    [Q_RUFUS - Q_POST] = {lightOpen, lightChapter, lightTask, lightHint, lightAsk, offsetof(Save, roadLamps),
        "A piece of tin with a moon cut out. 'Try it against the sky. The inn windows all look the same to me after dark.   - Rufus'"},
    [Q_LAST_CART - Q_POST] = {droveOpen, slateChapter, slateTask, slateHint, slateAsk, offsetof(Save, lateCart),
        "The spoon is wrapped in a letter. 'Keep three dinners. Hold the door.   - Avis' It's dated tomorrow."},
    [Q_BUTTON - Q_POST] = {wheelOpen, buttonChapter, buttonTask, buttonHint, buttonAsk, offsetof(Save, picnic),
        "A damp piece of paper, very carefully folded. 'We would like a captain. The sea is very big. Bring a towel.   - Four mice'"},
    [Q_ADDRESS - Q_POST] = {wheelOpen, parcelChapter, parcelTask, parcelHint, parcelAsk, offsetof(Save, parcels),
        "A parcel tied in two different knots. 'Someone's sent us supper bells. Our bees know when to eat.   - Windmere Orchard'"},
    [Q_DRIVER - Q_POST] = {yardOpen, driverChapter, driverTask, driverHint, driverAsk, offsetof(Save, convoy),
        "There's a small wet flag in the envelope. 'Will you come and help with supper? Wear your thickest socks.   - Dot'"},
    [Q_TEETH - Q_POST] = {droveOpen, droveChapter, droveTask, droveHint, droveAsk, offsetof(Save, drove),
        "A blade of grass folded into a whistle. 'Please listen. Is that a wolf?   - Len'"},
    [Q_LID - Q_POST] = {lidOpen, lidChapter, lidTask, lidHint, lidAsk, offsetof(Save, lid),
        "A duck drawn on the back of a bill. 'It has to sit quite still. The whole supper depends on it.   - Pip'"},
    [Q_WHEEL - Q_POST] = {wheelOpen, wheelChapter, wheelTask, wheelHint, wheelAsk, offsetof(Save, wheel),
        "A bill for twelve buckets. 'If a wheel arrives before I do, please do not pay it.   - Jemima'"},
    [Q_WATCHFIRE - Q_POST] = {practiceOpen, practiceChapter, practiceTask, practiceHint, practiceAsk, offsetof(Save, watchfire),
        "A little wooden sled. Under it, in Malka's hand, 'I mean to have a day off. Could you teach the next watch?'"},
    [Q_WINTER - Q_POST] = {palaceOpen, palaceChapter, palaceTask, palaceHint, palaceAsk, offsetof(Save, palace),
        "A nail on the shift board holds a bit of brass. 'In case of fire, go UP the chimney.   - The first engineer'"},
    [Q_AUDIENCE - Q_POST] = {audienceOpen, audienceChapter, audienceTask, audienceHint, audienceAsk, offsetof(Save, audience),
        "A letter on a wire. The wax is still warm. Inside it, the mark of a thumb pressed hard enough to leave a hollow."},
    [Q_FURNACE - Q_POST] = {furnaceOpen, furnaceChapter, furnaceTask, furnaceHint, furnaceAsk, offsetof(Save, furnace),
        "Three very small houses. One has a pair of socks drying across the roof. 'Show me which one can go cold.   - Malka'"},
    [Q_DEBT - Q_POST] = {debtOpen, debtChapter, debtTask, debtHint, debtAsk, offsetof(Save, debt),
        "A bill for eleven days of fire. Below the sum, someone has written 'My son is four. He is on the list.'"},
    [Q_BELLOWS - Q_POST] = {greyOpen, greyChapter, greyTask, greyHint, greyAsk, offsetof(Save, bellows),
        "Small hand on very thin paper. 'We'll be along for your answer in the morning.   - Pellen, Grey Mile'"},
    [Q_ASHBANK - Q_POST] = {ashOpen, ashChapter, ashTask, ashHint, ashAsk, offsetof(Save, ashbank),
        "A little round of dough. Rock hard. 'Find me past Emberfall, by the oven with a bird cut into the door.   - Winnow'"},
    [Q_SUPPER - Q_POST] = {supperOpen, supperChapter, supperTask, supperHint, supperAsk, offsetof(Save, pearYard),
        "Four stamps on one pear leaf. 'Could you be home by supper? I need the loan of a ship. A very small ship.   - Pip'"},
    [Q_SLEEVE - Q_POST] = {sleeveOpen, sleeveChapter, sleeveTask, sleeveHint, sleeveAsk, offsetof(Save, sleeve),
        "Four people have invited me out. Would somebody mind this end of the rope?   - Nettle"},
    [Q_FARSTEP - Q_POST] = {farstepOpen, farstepChapter, farstepTask, farstepHint, farstepAsk, offsetof(Save, farstep),
        "A horn with a note in it. 'One short. I have counted three times. Bring your boots.   - Hester'"},
    [Q_TRESTLE - Q_POST] = {quayOpen, quayChapter, quayTask, quayHint, quayAsk, offsetof(Save, quay),
        "A blue paper boat. 'I have never in my life LOST a delivery. I can show you the very place the door was.   - Netty'"},
    [Q_SUNDRIFT - Q_POST] = {sandOpen, sandChapter, sandTask, sandHint, sandAsk, offsetof(Save, sundrift),
        "A clock with a tooth in its envelope. 'My clocks keep perfect time. Everyone wants them put back the way they were.   - Tavi'"},
    [Q_TALLRAIN - Q_POST] = {rainOpen, rainChapter, rainTask, rainHint, rainAsk, offsetof(Save, tallrain),
        "A folded map. The middle is blank. 'Our river moved in the night. Can you bring me a pencil?   - Pinda'"},
    [Q_VOYAGE - Q_POST] = {voyageOpen, voyageChapter, voyageTask, voyageHint, voyageAsk, offsetof(Save, passage),
        "An apron folded round a ship's nail. 'The Long Table. South of Saltwake. Four places at dinner. Can you steer?   - Bosun Plum'"},
    [Q_THURSDAY - Q_POST] = {thursdayOpen, thursdayChapter, thursdayTask, thursdayHint, thursdayAsk, offsetof(Save, thursday),
        "A ticket made out of a towel. 'Thursday. Saltwake. Ask at the Tangle. One of the knots would like a word.'"},
    [Q_HAMMER - Q_POST] = {yardOpen, hammerChapter, hammerTask, hammerHint, hammerAsk, offsetof(Save, hammer),
        "A paper packet of bent pins. 'I put these in straight. Could you come to the forge?   - Talla'"},
    [Q_SCHOOL - Q_POST] = {schoolOpen, schoolChapter, schoolTask, schoolHint, schoolAsk, offsetof(Save, school),
        "A paper packet with water coming out of it. 'URGENT. Please bring a cold hand and a little light. East bank, Osier.   - Cress'"},
    [Q_CURTAIN - Q_POST] = {curtainOpen, curtainChapter, curtainTask, curtainHint, curtainAsk, offsetof(Save, curtain),
        "A ticket, sopping wet. 'Somebody down there is clapping. Come to the brass hood by the water at Osier.   - Rill'"},
    [Q_THIRD - Q_POST] = {thirdOpen, thirdChapter, thirdTask, thirdHint, thirdAsk, offsetof(Save, thirdCup),
        "A scrap of a tea towel. 'Mum missed her tea. I know how that sounds. Please come anyway.   - Kit'"},
    [Q_POCKETS - Q_POST] = {braidOpen, braidChapter, braidTask, braidHint, braidAsk, offsetof(Save, braid),
        "A tail. 'He's pulled all his stitches out again. Please come up to the Making Shed.   - Bobbin'"},
    [Q_TRIALS - Q_POST] = {yardOpen, yardChapter, yardTask, yardHint, yardAsk, offsetof(Save, trials),
        "A strip of wool with a brass eye at each end. 'Takes two of us to get it home. Come to Owlhold.   - Dot'"},
    [Q_MINUTE - Q_POST] = {minuteOpen, minuteChapter, minuteTask, minuteHint, minuteAsk, offsetof(Save, minuteCase),
        "A latch key on blue ribbon. 'One room in King's Rest. Very good view. Comes with an unsolved case.   - Quill'"},
    [Q_CASE - Q_POST] = {riverOpen, caseChapter, riverTask, riverHint, riverAsk, offsetof(Save, riverCase),
        "A key on a stick. You can eat it. 'Trying out a theory. Please come to the bridge in Brindlewick.   - Dilly'"},
    [Q_NIGHT - Q_POST] = {nightOpen, nightChapter, nightTask, nightHint, nightAsk, offsetof(Save, night),
        "Six stamps, all on top of one another. 'Replies by return, please.   - Express, Sorting Office, Hop Hill'"},
    [Q_ROOST - Q_POST] = {roostOpen, roostChapter, roostTask, roostHint, roostAsk, offsetof(Save, roost),
        "A drawing on the back of a bill. Six beds, a door as high as a haystack and, in Talla's hand, 'Room by your cottage?'"},
    [Q_CROSS - Q_POST] = {crossOpen, crossChapter, crossTask, crossHint, crossAsk, offsetof(Save, loft),
        "There's a length of string in the envelope. 'I'm still holding the other end.   - Wobble'"},
    [Q_PEAK - Q_POST] = {peakOpen, peakChapter, peakTask, peakHint, peakAsk, offsetof(Save, peak),
        "A napkin from the inn, a bit damp. 'GRUMBLE,' it says. 'GRUMBLE. (That's what it sounds like.) Please come.   - Marn'"},
};
// clang-format on
_Static_assert(COUNT(stories) == QUEST_COUNT - Q_POST, "Write the row for the new story");

const Later *laterStory(int quest) {
    if (quest < Q_POST || quest >= QUEST_COUNT)
        return NULL;
    return &stories[quest - Q_POST];
}
// Crosswinds and the Peak branch off from Wings and Weather. A rider
// who has helped Furl still needs the storm before starting the house.
int laterFirst(const Save *p, int id) {
    while (id > Q_POST && !laterStory(id)->open(p)) {
        switch (id) {
        case Q_ROOST:
            if (!(p->flags & DEED) && completed(p, Q_PEAK))
                return Q_BELL; // Orrin may still have the cottage key.
            id = Q_PEAK;
            break;
        case Q_POSTSCRIPT: id = Q_TURN; break;
        case Q_TURN: id = Q_RUFUS; break;
        case Q_RUFUS: id = Q_LAST_CART; break;
        case Q_LID: id = Q_WHEEL; break;
        case Q_WATCHFIRE: id = Q_WINTER; break;
        case Q_WINTER: id = Q_AUDIENCE; break;
        case Q_AUDIENCE: id = Q_FURNACE; break;
        case Q_FURNACE: id = Q_DEBT; break;
        case Q_DEBT: id = Q_BELLOWS; break;
        case Q_BELLOWS: id = Q_ASHBANK; break;
        case Q_ASHBANK: return Q_EMBER;
        case Q_SUPPER: id = Q_SLEEVE; break;
        case Q_SLEEVE: id = Q_FARSTEP; break;
        case Q_FARSTEP: id = Q_TRESTLE; break;
        case Q_TRESTLE: id = Q_SUNDRIFT; break;
        case Q_SUNDRIFT: id = Q_TALLRAIN; break;
        case Q_TALLRAIN: id = Q_VOYAGE; break;
        case Q_VOYAGE:
        case Q_THURSDAY: return Q_TERN;
        case Q_HAMMER:
            // The cottage deed is not proof the traveler visited the smith.
            if (!(p->flags & ARMED) && !completed(p, Q_BELL))
                return Q_BELL;
            return Q_LIGHT;
        case Q_SCHOOL: return curtainOpen(p) ? Q_DEEP : Q_KEEPER;
        case Q_CURTAIN: return Q_KEEPER;
        case Q_THIRD: return Q_TERN;
        case Q_POCKETS: return Q_BELL;
        case Q_DRIVER:
        case Q_TRIALS: return Q_LIGHT;
        case Q_MINUTE: return Q_CITY;
        case Q_CASE: return Q_BELL;
        case Q_NIGHT: id = Q_PEAK; break;
        case Q_CROSS: id = Q_WINDS; break;
        default: --id; break;
        }
    }
    return id == Q_POST ? postFirst(p) : id;
}
bool laterBegun(const Save *p, int quest) {
    if (quest == Q_DRIVER) // A paper lesson need not start the supper walk.
        return p->convoy & DRIVER_NOTE;
    if (quest == Q_WHEEL) // Listening to the hedge needn't give away the cart.
        return p->wheel & (MET_JEMIMA | BENT_RUSH | HEARD_SPIN | RIM_KIND);
    if (quest == Q_WATCHFIRE)
        return p->watchfire || p->whiteTrip;
    if (quest == Q_HAMMER)
        return p->hammer & (TALLA_SENT | HEARD_HAMMER);
    return *(const unsigned *)((const char *)p + laterStory(quest)->bits) != 0;
}
