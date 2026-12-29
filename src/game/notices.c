#include "game.h"

// Scraps anyone could have copied by the bell. Keep the signer's words
// separate from the directions scribbled underneath by the traveler.
typedef struct {
    const char *paper, *action;
} Notice;
static const Notice notices[] = {
    [Q_STARS] = {"There's a bit of the night with NO STARS IN IT. Rime keeps staring at it. She's packed a lunch. Could somebody come up?   - Yara",
                 "On the White Spine, ask Yara about the gap in the stars."},
    [Q_TEETH] = {"An iron shepherd has been crying wolf all night. The sheep slept like lambs. I DIDN'T.   - Len",
                 "Red sign west of Reed's lamp. No sword needed."},
    [Q_LID] = {"Wanted. A new job for a very small duck. Must be able to sit still in steam.   - Pip",
               "Ask Pip in Brindlewick about the extra lid."},
    [Q_WHEEL] = {"Wanted. One wheel, fond of going downhill. Answers to nothing.   - Jemima",
                 "Go west to Windmere. Find the striped cart near the gate."},
    [Q_WATCHFIRE] = {"Wanted. Someone to get two very small people home. Both made of pine.   - Malka",
                     "Lower gear. Blue bench for sled, red rail for armor."},
    [Q_WINTER] = {"The tower has no front door. We built it from the bottom up. Come the way we did.   - Malka",
                  "First Furnace. Climb the chimney left of the shift board."},
    [Q_AUDIENCE] = {"I have a question for you. Come alone or bring a friend.   - Veska",
                    "First Furnace. Steps to the right of the east wheel."},
    [Q_FURNACE] = {"Come try my stove. It fits in a matchbox.   - Malka, furnace engineer",
                   "Take the iron stairs down from Kiln Yard in Ashbank."},
    [Q_DEBT] = {"I can account for every bell I rang. They say there were eleven more.   - Sivren",
                "Ashbank. Blue door opposite the bakery."},
    [Q_BELLOWS] = {"One letter uphill. One answer back. Your boots will be washed at either end.   - Pellen",
                   "Cinder Cut. Take the birch arch past Sennet."},
    [Q_ASHBANK] = {"WANTED. Someone good with chimneys. Mine has learnt to breathe in. White arch in Emberfall.   - Winnow",
                   "In the White Spine, follow the warmth into Emberfall."},
    [Q_SUPPER] = {"HOT MEAL WANTED. Must go round corners. Apply to the green door inside the Copper Kettle.   - Pip",
                  "Sail with Nettle. Go inside Marn's inn in Brindlewick."},
    [Q_SLEEVE] = {"FOUR INVITATIONS. All addressed to the person who has to stay behind. See my button tin in the Tangle.   - Nettle",
                  "Mark a trail in Farstep. Visit Saltwake's net loft."},
    [Q_FARSTEP] = {"HELP WANTED. I have counted the forest on both sides of the gap. One tree is missing.    - Hester",
                   "After naming the boat, try the horn on the Long Table."},
    [Q_TRESTLE] = {"MISSING. One roll of names. I know the house I put it in. Would someone please find the house?   - Netty",
                   "After either garden, find the blue pennant near the stern."},
    [Q_SUNDRIFT] = {"ONE MINUTE LOST. Both clocks agree to the second. Garden quite gone. Please bring someone who remembers flowers.   - Tavi",
                    "The left chart on the bow, after the ferry comes home."},
    [Q_TALLRAIN] = {"FERRY OVERDUE. A river has moved. The bells are still giving the old directions. Take the Long Table east.   - Pinda",
                    "The chart at the bow, after Plum's first crossing."},
    [Q_VOYAGE] = {"A SHIP WITH A KITCHEN. All the towns have sent us something. Except a sailor. Try the long road south of Saltwake.   - Plum",
                  "Find the tender by Saltwake's southern daymark."},
    [Q_THURSDAY] = {"THE TRAVELING FAIR. Fish on a line. Tea on a tray. One seat, very small, wanted for a person with eight legs and two claws.   - Nettle",
                     "Saltwake. Under the striped fish by the Tangle."},
    [Q_HAMMER] = {"PLEASE KEEP OFF the west tread. It hits back. Dot and I could use another pair of ears.   - Talla",
                   "Talla's forge at Brindlewick. Y for the bench."},
    [Q_SCHOOL] = {"WATER RUNNING BACKWARDS. Two thousand willow trees in danger. A hat would cover them all.   - Cress of Osier",
                   "Osier nursery. Green arch east of the purple boat."},
    [Q_CURTAIN] = {"DIVER WANTED. Every time we haul the nets someone under the water starts clapping.   - Rill, Osier",
                   "At Osier on the lake. The brass hood on the left bank."},
    [Q_THIRD] = {"MISSING. Maud, in a yellow apron. Last seen between the flying fish and the lamps at Saltwake.   - Kit",
                 "By the lantern loft. Look for a cold cup."},
    [Q_POCKETS] = {"LOST. A little red fox that keeps things in his tummy. Very good at hiding. Come to the Making Shed at the fair.   - Bobbin",
                   "Up the cottage lane. Try the little loom."},
    [Q_POSTSCRIPT] = {"Two parcels have gone backwards and forwards for years. Now the goose has them.   - Rufus",
                      "Look west of the surveyors at Hares' Turn."},
    [Q_TURN] = {"Will somebody come and measure this road? It gets longer in the rain.   - Olwen",
                "Try the post east of the three bowls."},
    [Q_RUFUS] = {"Two lamps want different faces. They both look like soup to me.   - Rufus",
                   "The lamp tied with wool, south of the Copper Kettle."},
    [Q_LAST_CART] = {"Three dinners gone cold. Avis will wait for the very last soul. I'd like someone to wait for her.   - Marn",
                     "Read the letter by three bowls, south of Brindlewick."},
    [Q_BUTTON] = {"Four passengers, one button. Wanted, a steady hand.   - Plimsoll, Cartographer",
                  "Look for a goose west of Willowwood School."},
    [Q_ADDRESS] = {"These bells aren't ours. The bees have a very good idea of supper time.   - Windmere Orchard",
                   "Look for a crate by the hives or at Bellwater inn."},
    [Q_DRIVER] = {"I need help on the watch walk. We've got to get supper across without spilling it.   - Dot",
                  "Find the soup cart in Owlhold's west yard."},
    [Q_TRIALS] = {"WANTED. Someone to take the other end. One lamp, one bad bridge and two of us. Practice at Owlhold.   - Dot",
                  "Try a bridge or a bout in Owlhold's west yard."},
    [Q_MINUTE] = {"TO LET. One west window, with room attached. Rent paid three hundred years in advance. Ask for the blue door.   - Quill",
                  "King's Rest. Find the blue door west of the clock."},
    [Q_CASE] = {"STOLEN. One river, two banks and a bridge. All three were in a box. The box is still here.   - Cobb",
                "Look in the glass case by Brindlewick bridge."},
    [Q_NIGHT] = {"TO THE RIDER. We have six replies for the night run. Please come up to the office. You know the way.   - Express",
                 "Speak to Express in the Sorting Office under Hop Hill."},
    [Q_ROOST] = {"SIX BEDS WANTED. Just the one room. They're old friends and they snore in parts. I'll bring the timber.   - Talla",
                 "Read the drawing east of the cottage. No money needed."},
    [Q_CROSS] = {"IF YOU SEE A MOUSE ON A KITE, she's not doing it on purpose. I'm holding the string but I could do with some help.   - Wobble",
                 "Ask Wobble on Hop Hill. Bring a friend for the flight."},
    [Q_PEAK] = {"THE STORM ON THE NORTHERN PEAK ISN'T MOVING, and it's growing. Bring in anything loose. I need a rider, and soon.   - Marn",
                "Find Marn in People. Danger above. Retreat any time."},
    [Q_WINDS] = {"IT SAYS STUCK. It has never said that before. I need somebody with wings, or somebody who knows somebody with wings.   - Izzy Barr",
                "Ask Izzy, by the weather station, northwest of the village."},
    [Q_KINDS] = {"WANTED: somebody who can sit VERY still. I have six empty pages, and they all say DRAGON. Bring a pencil.   - Ivi",
                "Ask Ivi, west of the road in Brindlewick."},
    [Q_WARM] = {"I'VE FINISHED MY LETTER. It's for whoever put those lamps on. Who's going that way? Mind the ink, it's a bit wet.   - Joss",
                "Ask Joss, by the ferry in Bellbough."},
    [Q_POST] = {"SIX LETTERS, SLIGHTLY LATE. Would anybody with a small dragon please come? I can hear a kettle under the tower.   - Auntie Billow",
                "Over the stile from your back yard, on Hop Hill."},
    [Q_SKYFUL] = {"NINE FOUND. SEVERAL THOUSAND TO GO. They won't come out till somebody says the last bit. It has to be loud.   - Nought",
                 "Fly with Rime from White Spine's lamp. Ask Nought."},
    [Q_UM] = {"THERE'S AN ARROW WITH NOTHING ON IT. I painted it. I know I did. It's on the tip of my tongue. Come and say 'um'.   - Nought",
             "Fly with Rime from White Spine's lamp. Ask Nought."},
    [Q_TOPSY] = {"NUMBER SEVEN IS HANGING BY ITS KNEES. It hasn't got knees. I think it's a clue. Hold on to your hat.   - Nought",
                "Fly with Rime from White Spine's lamp. Ask Nought."},
    [Q_PLAY] = {"NUMBER SEVEN CAN HEAR A BELL. It isn't ringing, and that's the trouble with it. Bring a snack.   - Nought",
               "Fly with Rime from White Spine's lamp. Ask Nought."},
    [Q_WAVE] = {"NUMBER SIX WENT SOMEWHERE WET. Number five won't stop going on about it. Bring a towel.   - Nought",
                "Fly with Rime from White Spine's lamp. Ask Nought."},
    [Q_TEAPOT] = {"HELLO DOWN THERE. The four that went up won't stop asking where the others are. I've had an idea. It's about my house.   - Nought",
                  "Fly with Rime from White Spine's lamp. Ask Nought."},
    [Q_WATERBELL] = {"Something under the water keeps ringing. It's very big and nobody is "
                     "pulling the rope. Would a warden take a look?   - Brock",
                     "In Owlhold, lift the bar on the east doors."},
    [Q_TRACKS] = {"Someone is borrowing road lamps and they never asked. I counted twice. Bring good "
                  "eyes. Boots optional.   - Dot",
                  "At Owlhold, read the lamp log on the desk by the bunks."},
    [Q_KEEPER] = {"Keel's dry. Seats are level. I could have a boat at the red steps by supper, if somebody will pay the fare. A tale will do.   - Joss",
                  "In Bellbough, tell Joss about the red steps."},
    [Q_EMBER] = {"My fire keeps going out and it isn't the draft. There's a town in the Spine with a warm door. Bring "
                 "patience. I've got the arms.   - Ondra",
                 "On the White Spine, take the path east of the lake."},
    [Q_DEEP] = {"(very small writing) Visitors welcome. Slippers provided. Please knock with one finger. We can hear you from here.   - Nod",
                "In the Listening Mine, knock on the round lid by the lift."},
    [Q_COAST] = {"FOUND, one beach. Bits of a very old window all over it. Help wanted picking up. Bring pockets.   - Marram",
                 "From the Pillow, go through the gap the sleeper left."},
    [Q_CITY] = {"RAFT TO KING'S REST! Six doors! TWO bathtubs! No charge! Bring a coat, and anything you've been meaning to POST!   - Uncle Boom",
                "The big raft is on the Glass Coast, near the big shell."},
    [Q_MEETING] = {"MEETING. The first one for three hundred years. Bring a chair, if you have one. If you haven't, come anyway.   - Quill, Palace Clerk (sorry)",
                 "Quill's desk is in the long hall at King's Rest."},
    [Q_LIGHT] = {"Help wanted at the old road fort. Must not mind wolves. Must not step on "
                 "them either. Soup provided.   - Dot",
                 "In Bellbough, take the path east from the Common Tree."},
    [Q_KNOCK] = {"My sister is on the other end of a copper pipe. She keeps saying the "
                 "same three words. So does everyone else.   - Tansy",
                 "Take both east arches, then head east again in Blackroot."},
    [Q_PRINTER] = {"That signal shook something loose in the old well. A shutter, I think. "
                   "Anyone missing a window?   - Fen",
                   "Look west of the well lift. Lift open? Start in the court."},
    [Q_LISTENER] = {"A split hoofprint as big as my hand. Beside it, two roots worn smooth. "
                    "Can anyone get a tune out of them?   - Ivi",
                    "In Blackroot go north from Wick. Look for moths."},
    [Q_BASKET] = {"Every time I need a length of rope I have to wake a beetle. "
                  "Any good ideas for a bed?   - Iris",
                  "Ask Iris by the wagon. Press R1 for Questions."},
    [Q_AMBER] = {"Lost my wheel. My daughter Iris went to see what spooked the team. "
                 "Red hair, rope over one shoulder.   - Hobb",
                 "At the south end of town look for an orange wagon."},
    [Q_VANISHED] = {"Who rubbed the name off the milestone? I tried charcoal. All I got was a "
                    "black thumb.   - Pip",
                    "South fork, left. Press A at the stone marked V."},
    [Q_WORKS] = {"The wheel east of the Toll House is dry. So why are my boots wet?   - Vico",
                 "At the split wheel press A, then Y to go below."},
    [Q_FLEET] = {"If the mill ever runs again I'll teach you how to make a fleet out of one "
                 "letter.   - Veil",
                 "First give the river a way through the mill."},
    [Q_WINDOW] =
        {"Seven pupils. Eight windows. Did the teacher want a whole window to herself?   - Una",
         "At the school northwest of town press A, then X."},
    [Q_GARLAND] = {"Mallow won't leave the honey reeds. She keeps shaking her wedding bell at "
                   "anyone who passes.   - Ama",
                   "Southwest at the humming reeds, press A then X."},
    [Q_SHEEP] = {"Three white sheep missing. Three pink ones found. Someone wake me up.   - Len",
                 "Press A near a sheep behind Gannet's red barn."},
    [Q_TABLE] = {"Has anyone seen my ladle? Pip, this is the very last time I'm asking.   - Marn",
                 "Talk to Pip or Marn. Press R1 and ask about it."},
    [Q_CABLE] = {"When the wire hums I hear singing down in Bellcut. If you can play it, I'll "
                 "listen up here.   - A cart driver",
                 "At the painted pipes below the wire press A, then Y."},
    [Q_TERN] = {"Bird wanted for night work. Last seen at the toll bowl on the steps to Saltwake.  "
                " - Bess",
                "Press A by the nest on the salt steps."},
    [Q_POTS] = {"My teapot walked into the salt pools. I was still drinking out of it.   - A "
                "thirsty sailor",
                "Hold L1 near a crab west of Saltwake to sketch it."},
    [Q_WINGS] = {"There's a cry in the birches by the east cart road. Small voice. Enormous "
                 "footprints.   - Len",
                 "Press A beside the goat. Mind the wire."},
    [Q_SHADOW] =
        {"The great gate on the eastern pass is open. I'd go myself, but who's on watch?   - Fen",
         "Press A at a brass ring on a door inside the fort."},
    [Q_VESPER] = {"There's a bird carved on that old fort. A heron, legs folded under it. "
                  "Who taught it to kneel?   - Fen",
                  "Study the great hall and the sky below it."},
    [Q_ORBITS] = {"There's a river in the mountain. Put your ear to the floor in the great hall. "
                  "You'll hear the water change its mind.   - Tarn",
                  "At the fort, find out who could stop the order."},
    [Q_CART] = {"Left a little cart outside the fort. Please don't oil the brakes! They sing, and "
                "I've forgotten the tune.   - Vico",
                "South of the fort gate press A at the red cart."},
    [Q_TOR] = {"Will you draw me something for my window? I've drawn that pear tree so often it "
               "has a name.   - Tor",
               "Hold L1 near a goose. Or ask Ivi for other ideas."}};
_Static_assert(COUNT(notices) == QUEST_COUNT, "Write the notice for the new lead");
const char *leadText(int id) {
    return (unsigned)id < QUEST_COUNT ? notices[id].paper : NULL;
}
const char *leadAction(const Save *p, int id) {
    if (id == Q_THURSDAY && !(p->calls & KNOT_DONE))
        return "Saltwake. Open the ropes inside the Tangle.";
    if (id == Q_HAMMER && !(p->flags & ARMED))
        return "Meet Talla at the forge for a free kit.";
    if (id == Q_TABLE && !(p->tales & PIPES))
        return "First help Pip make the pipes for the bell.";
    return (unsigned)id < QUEST_COUNT ? notices[id].action : NULL;
}

int leadFirst(const Save *p, int id) {
    if (id == Q_LIGHT && !(p->knock & RETURN_WIRE))
        return Q_KNOCK;
    if (id == Q_DEEP && !(p->ember & PULLED_SPLINTER))
        return leadFirst(p, Q_EMBER);
    if (id == Q_COAST && !(p->deep & SANG_LOW))
        return leadFirst(p, Q_DEEP);
    if (id == Q_CITY && !(p->coast & TOLD_MARRAM))
        return leadFirst(p, Q_COAST);
    if (id >= Q_POST) {
        int first = laterFirst(p, id);
        if (first != id)
            return leadFirst(p, first);
    }
    if (id == Q_SKYFUL && !skyfulOpen(p))
        return leadFirst(p, Q_UM);
    if (id == Q_UM && !umOpen(p))
        return leadFirst(p, Q_TOPSY);
    if (id == Q_TOPSY && !topsyOpen(p))
        return leadFirst(p, Q_PLAY);
    if (id == Q_PLAY && !playOpen(p))
        return leadFirst(p, Q_WAVE);
    if (id == Q_WAVE && !waveOpen(p))
        return leadFirst(p, Q_TEAPOT);
    if (id == Q_TEAPOT && !potOpen(p))
        return leadFirst(p, Q_STARS);
    if (id == Q_STARS && !journeyDone(p))
        return leadFirst(p, Q_MEETING);
    if (id == Q_STARS && !(p->snow & WOKE_RIME))
        return Q_RIME;
    if (id == Q_MEETING && !(p->city & TOLD_QUILL))
        return leadFirst(p, Q_CITY);
    if (id == Q_EMBER && !(p->choir & HEARD_BREATHER))
        return leadFirst(p, Q_KEEPER);
    if (id == Q_KEEPER && !(p->march & CARRIED_WORD))
        return leadFirst(p, Q_WATERBELL);
    if ((id == Q_WATERBELL || id == Q_TRACKS) && !(p->hold & OWL_BADGE))
        return leadFirst(p, Q_LIGHT);
    if (id == Q_PRINTER && !(p->keeper & COURT_SIGNAL))
        return leadFirst(p, Q_VESPER);
    if (id == Q_BASKET && !(p->amber & AMBER_RETURN))
        return Q_AMBER;
    if (id == Q_VESPER && !(p->skyworks & FIRED_POST))
        return p->watch & ORDER_STAYED ? Q_ORBITS : Q_SHADOW;
    if (id == Q_ORBITS && !(p->watch & ORDER_STAYED))
        return Q_SHADOW;
    if (id == Q_FLEET && !(p->works & MILL_FLOW))
        return Q_WORKS;
    if (id == Q_TABLE && !(p->tales & PIPES))
        return Q_SCORE;
    return id;
}
