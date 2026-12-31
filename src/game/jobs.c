#include "barrow.h"
#include "game.h"
#include "hoofbeat.h"
#include "tackle.h"
#include "conversations.h"

#define GO(text) {0, JOB_TARGET, text}
static const Job jobs[JOB_END] = {
    [COUGH_POT] = {GATHER, 8, "A pot of blue", "Ivi",
                   "Half the lane has a cough. I need three starblooms for the pot. Pick them or "
                   "buy them, I won't ask which.",
                   "Lovely and fresh. The whole lane will sleep tonight, even the snorers.",
                   STARBLOOM, 3, .step = {GO("Gather 3 starblooms")}},
    [SWEET_LOAF] = {GATHER, 9, "Honey for the ovens", "Marn",
                    "I promised honey loaf and I've no honey. Two combs, please. The bees by the "
                    "orchards don't mind if you ask nicely.",
                    "That's the stuff! First slice is yours when it cools.", COMB, 2,
                    .step = {GO("Gather 2 honeycombs")}},
    [WATCH_SUPPER] = {GATHER, 12, "The night watch is hungry", "Fen",
                      "Two trout would feed the night watch. I'd catch them myself, but the fish "
                      "hear my boots.",
                      "Still wriggling! The night watch salutes you. With forks.", TROUT, 2,
                      .step = {GO("Catch 2 river trout")}},
    [MILL_HINGES] = {DELIVER, 11, "Hinges for Gannet Farm", "Talla",
                     "I've left a box of hinges beside the forge. Take it up to the windmill. "
                     "Their door has been singing all week.",
                     "Quiet as a mouse, they say. Now they miss the singing.", 0, 2,
                     {{5, 3.5f}, {80, -63.5f}},
                     {GO("Pick up the box by the forge"), GO("Take the hinges to the windmill")},
                     {"Hinges packed   /   Gannet Farm", "Hinges at the mill door"}, .where = {FIELD}},
    [LENT_BOOK] = {DELIVER, 12, "A book going home", "Una",
                   "I borrowed this book nine years ago. Leave it at the Three Woods sign and "
                   "its owner will find it. Please don't mention the nine years.",
                   "Not a word about nine years? You're a true friend of the library.", 0, 2,
                   {{2.5f, 16.5f}, {-92, -27.5f}},
                   {GO("Pick up the book near Una"), GO("Leave it at the Three Woods")},
                   {"Book packed   /   Three Woods", "Book left by the sign"}, .where = {FIELD}},
    [CAMP_FLEECE] = {DELIVER, 13, "A warm fleece for the hill", "Len",
                     "It blows cold at the surveyor's camp. There's a rolled fleece by my gate. "
                     "Carry it up for whoever sleeps there next.",
                     "Somebody will wake up warm and never know why. Best kind of job.", 0, 2,
                     {{-1, 20.5f}, {99, -46}},
                     {GO("Pick up the fleece by the green"), GO("Take the fleece to the camp")},
                     {"Fleece packed   /   Surveyor's camp", "Fleece left at the camp"}, .where = {FIELD}},
    [QUIET_CORNERS] = {LOOKOUT, 8, "Three quiet corners", "Fen",
                       "Stand a moment in three corners of the village and tell me what you see. "
                       "Nothing is a very good answer.",
                       "Nothing, nothing and a hen? I'll write down the hen.", 0, 3,
                       {{-1, -37}, {16, -6}, {12, 18}},
                       {GO("Look out from the south fork"), GO("Look out from the east side"),
                        GO("Look out below the orchard")},
                       {"All quiet at the fork", "All quiet to the east", "One hen. All quiet."}, .where = {FIELD}},
    [DRY_LANE] = {LOOKOUT, 9, "Is the back lane dry?", "Hobb",
                  "I won't take a wheel down the back lane until someone has looked at it. Stop "
                  "in three places and check the ruts.",
                  "Dry all the way? Then there's no excuse left. I'll grease the axle.", 0, 3,
                  {{-28, -46.5f}, {-58, -41.5f}, {-75, -30}},
                  {GO("Check the ruts on the back lane"), GO("Check the ruts at the bend"),
                   GO("Check the ruts by the woods")},
                  {"Dry here", "Dry at the bend", "Dry all the way"}, .where = {FIELD}},
    [SAIL_COUNT] = {LOOKOUT, 10, "Which way the wind goes", "Una",
                    "Watch the grass from the old stone, the oat road and the mill. I want to "
                    "know if the wind takes the road or cuts the corner.",
                    "It cuts the corner! I knew it. Everybody does.", 0, 3,
                    {{22, -51.5f}, {54, -55}, {80, -63.5f}},
                    {GO("Watch the wind by the stone"), GO("Watch the wind on the oat road"),
                     GO("Watch the wind at the mill")},
                    {"The grass leans east", "It leans over the hill", "The sails lean back"}, .where = {FIELD}},
    [GOOSE_BISCUIT] = {ESCORT, 10, "Biscuit went for a walk", "Gannet Farm",
                 "Our goose Biscuit went up the cart track. She'll follow boots, any boots. "
                 "Walk her home, and don't hurry her.",
                 "She's telling the others about it now. It gets longer every time.", 0, 1,
                 .step = {GO("Find Biscuit on the track"), GO("Walk Biscuit to the farm"),
                          GO("Go back for Biscuit")}},
    [GOOSE_PROFESSOR] = {ESCORT, 11, "The Professor is lost", "Pip",
                   "That's a goose. He stares at Stone V as if he can read it. The farm wants "
                   "him home for supper. He walks better with company.",
                   "Did he say anything? He looks like he's about to, every time.", 0, 1,
                   .step = {GO("Find the Professor at the stone"), GO("Walk the Professor home"),
                            GO("Go back for the Professor")}},
    [GOOSE_PUDDLE] = {ESCORT, 11, "Mrs. Puddle is late", "Marn",
                    "Mrs. Puddle comes for crusts at noon, and she's stuck on the back lane. "
                    "Walk with her. She's a goose of firm habits.",
                    "In she marched, straight past me to the crusts. Not even a nod.", 0, 1,
                    .step = {GO("Find Mrs. Puddle on the lane"), GO("Walk Mrs. Puddle to town"),
                             GO("Go back for Mrs. Puddle")}},
    [OAT_WOLVES] = {HUNT, 13, "Gray shapes in the oats", "Fen",
                    "Two ash wolves came down from the hills. Give them a fright and they'll run "
                    "home. Nobody needs to be hurt, them included.",
                    "I saw them go. Tails like flags! The farm can sleep.", 0, 0,
                    .step = {GO("Scare off the ash wolves"), GO("Step back. They're hiding.")}},
    [LANE_WOLVES] = {HUNT, 13, "Eyes by the back lane", "Hobb",
                     "The mules won't pass the back lane. There's two ash wolves in the grass "
                     "south of it. Send them back up the hill for me.",
                     "The mules walked by with their noses in the air. Much obliged.", 1, 0,
                     .step = {GO("Scare off the ash wolves"), GO("Step back. They're hiding.")}},
    [FOLD_WOLVES] = {HUNT, 14, "Something is watching", "Len",
                     "The flock won't settle. I found ash wolf prints out past the south lane. "
                     "Make some noise at them. They're shy, once you know.",
                     "All asleep in a heap. So was I, nearly. Thank you.", 2, 0,
                     .step = {GO("Scare off the ash wolves"), GO("Step back. They're hiding.")}},
    [LONG_NIGHT_TEA] = {GATHER, 13, "Tea for the long watch", "Brock",
                        "Two cups of sun tea would see me through to morning. I'd make it myself, "
                        "but I'd have to put my knitting down.",
                        "Still warm! I shall stay awake all night. Nearly all night.", SUN_TEA, 2,
                        .step = {GO("Cook 2 sun teas at the inn")}},
    [SOUP_EELS] = {GATHER, 14, "Two for the pot", "Pollard",
                   "I need two stair eels for the soup. They live by the red steps and they're "
                   "very good at not being soup.",
                   "Beauties! Hold on to your bowl. This is the kind that jumps.", STAIR_EEL, 2,
                   .step = {GO("Catch 2 stair eels")}},
    [JOSS_SOCKS] = {DELIVER, 12, "Dry socks for Joss", "Dot",
                    "Joss has wet feet all day. I've put socks by the little pegs. Leave them at "
                    "the dry dock. Don't say who they're from. Say it was an owl.",
                    "Did he laugh? He never laughs. I'm writing that down.", 0, 2,
                    {{7.9f, -2.2f}, {-17, -6.4f}},
                    {GO("Pick up the socks by the pegs"), GO("Take the socks to the dry dock")},
                    {"Socks packed   /   The dry dock", "Socks left for Joss"},
                    {OWLHOLD, BELLBOUGH}},
    [HOT_SUPPER] = {DELIVER, 13, "Soup before it jumps", "Pollard",
                    "Sedge forgets to eat when she's mending. There's a covered pot by my stall. "
                    "Get it over the boats to her before the bell rings.",
                    "Not a drop spilled? You'll make a cook. Or a boat.", 0, 2,
                    {{-6.6f, 19.2f}, {24.6f, 20.6f}},
                    {GO("Pick up the pot by the stall"), GO("Take the soup to Sedge")},
                    {"Pot packed   /   Sedge's landing", "Supper is on Sedge's step"},
                    {MARCH, MARCH}},
    [COUNT_LAMPS] = {LOOKOUT, 9, "Count the lamps for me", "Brock",
                     "I counted the road lamps twice and got two answers. Stand under each one and "
                     "tell me it's really there.",
                     "Three. Good. I got three once as well. We'll go with three.", 0, 3,
                     {{44.7f, 14.8f}, {38.4f, 14.8f}, {34.8f, 16.6f}},
                     {GO("Stand by the lamp near the fort"), GO("Stand by the middle lamp"),
                      GO("Stand by the last lamp")},
                     {"One lamp. Really there.", "Two lamps. The den is quiet.",
                      "Three lamps. All there."},
                     {BELLBOUGH, BELLBOUGH, BELLBOUGH}},
    [WATER_MARKS] = {LOOKOUT, 10, "How high is the water?", "Pollard",
                     "Watch the water for a moment in three places. If it's up to the weed, I "
                     "move the onions. If it's over the weed, I move me.",
                     "Under the weed all round. The onions can stay where they are.", 0, 3,
                     {{-36.5f, 15.4f}, {-3.6f, 3.4f}, {-14.6f, 45}},
                     {GO("Watch the water on the row"), GO("Watch the water by the market"),
                      GO("Watch the water by the cups")},
                     {"Under the weed", "Under the weed here too", "Under the weed all round"},
                     {MARCH, MARCH, MARCH}},
    [KEVIN_HOME] = {ESCORT, 11, "Kevin has gone exploring", "Dot",
                    "It's Kevin again. He got as far as the big tree and forgot which way is back. "
                    "He'll follow you. Walk him home to Dumpling.",
                    "He told Potato all about it. Potato went to sleep.", 0, 1,
                    .step = {GO("Find Kevin by the Common Tree"), GO("Walk Kevin home to his den"),
                             GO("Go back for Kevin")},
                    .where = {BELLBOUGH}},
    [BUTTON_HOME] = {ESCORT, 12, "Button went to see the cups", "Dot",
                     "The smallest otter is called Button. She goes to look at the cups and then "
                     "she's too tired to come home. Walk her back to the slipway.",
                     "Her mum counted them all twice. I would, too.", 0, 1,
                     .step = {GO("Find Button by the cups"), GO("Walk Button to the slipway"),
                              GO("Go back for Button")},
                     .where = {MARCH}},
    [PATH_WOLVES] = {HUNT, 13, "Not our wolves", "Brock",
                     "Two ash wolves are sitting by the west path. They aren't ours. Ours have "
                     "names. Give them a fright and they'll go home to the hills.",
                     "Off they went. Dumpling watched them go and yawned.", 3, 0,
                     .step = {GO("Scare off the ash wolves"), GO("Step back. They're hiding.")},
                     .where = {BELLBOUGH}},
    [FERN_WOLVES] = {HUNT, 14, "Noises in the ferns", "Tansy",
                     "Something keeps growling at my washing line. Two ash wolves, up in the north "
                     "ferns. Make a noise at them. A big one.",
                     "Quiet as anything. My socks and I are very grateful.", 4, 0,
                     .step = {GO("Scare off the ash wolves"), GO("Step back. They're hiding.")},
                     .where = {BELLBOUGH}},
    [SNAIL_SUPPER] = {GATHER, 9, "Supper for the snails", "River Warden",
                      "The wick snails have earned a treat. They like honeycomb. Two would do. "
                      "They eat very slowly, so there's no hurry at all.",
                      "They've noticed it. By Thursday they'll be delighted.", COMB, 2,
                      .step = {GO("Gather 2 honeycombs")}},
    [LOST_CUP] = {DELIVER, 14, "A cup that isn't mine", "River Warden",
                  "A blue cup came down with the tide. It's a lovely cup, but it isn't mine. It "
                  "belongs in the cup house, up in the March. It's by my left boot.",
                  "Is it back with its friends? Good. I did wash it.", 0, 2,
                  {{-3.4f, 11.2f}, {-15.4f, 43}},
                  {GO("Pick up the cup by the big boot"), GO("Take the cup to the cup house")},
                  {"Cup packed   /   The cup house", "The cup is home"},
                  {CHOIR, MARCH}},
    [GOOD_EVENINGS] = {LOOKOUT, 12, "Say good evening for me", "River Warden",
                       "I say good evening to the windows every night, but my knees are stiff. "
                       "Would you stand by three of them for a moment? They notice.",
                       "They looked brighter, didn't they? They like you.", 0, 3,
                       {{10.6f, -12.6f}, {-10.6f, -12.6f}, {10.6f, -4.5f}},
                       {GO("Say good evening to the bell"), GO("Say good evening to the fish"),
                        GO("Say good evening to the boat")},
                       {"Good evening, bell", "Good evening, fish", "Good evening, boat"},
                       {CHOIR, CHOIR, CHOIR}},
    [SPOON_HOME] = {ESCORT, 13, "Spoon missed the boat", "Joss",
                    "An otter cub rode down with me to look at the glass fish. Now she won't "
                    "cross the rafts alone. Walk her back to the red steps, would you?",
                    "She sat on my foot all the way home. I didn't dare move it.", 0, 1,
                    .step = {GO("Find Spoon near the big boots"), GO("Walk Spoon to the red steps"),
                             GO("Go back for Spoon")},
                    .where = {CHOIR}},
    [DOCK_WOLVES] = {HUNT, 14, "Somebody ate my rope", "Joss",
                     "Two ash wolves keep chewing my ropes, out past the dry dock. I need those. "
                     "Give them a fright and they'll run home to the hills.",
                     "Not one more bite. I've tied a bell to the rope, just in case.", 5, 0,
                     .step = {GO("Scare off the ash wolves"), GO("Step back. They're hiding.")},
                     .where = {BELLBOUGH}},
    [HEDGE_FLOWERS] = {GATHER, 10, "Flowers for a cross hedge", "Brock",
                    "I think the hedges at Briar Edge are only cross because nobody gives them "
                    "anything. Four starblooms, please. I'll plant them by the lamp.",
                    "All in a row. One hedge stopped growling and had a sniff.", STARBLOOM, 4,
                    .step = {GO("Gather 4 starblooms")}},
    [LAMP_OIL] = {DELIVER, 14, "Oil for the last lamp", "Brock",
                  "The lamp at Briar Edge burns a can a week. It's by the stove. Leave it at the "
                  "post. You don't have to go past the gold line. I never do.",
                  "That's another week of light. Thank you. I sleep better.", 0, 2,
                  {{-7.4f, -1.6f}, {-5.7f, -18.2f}},
                  {GO("Pick up the oil by the stove"), GO("Take the oil to the lamp post")},
                  {"Oil packed   /   Briar Edge", "The lamp is full"},
                  {OWLHOLD, BRIAR}},
    [COUNT_HATS] = {LOOKOUT, 12, "Count the pointed hats", "Dot",
                    "Brock says the straw wardens are clever in a gang. I need to know how many "
                    "hats there are. Count from the SAFE side. That's an order.",
                    "I've drawn them all. I gave them names. It makes them less scary.", 0, 3,
                    {{-6.8f, -16.4f}, {-.2f, -16}, {3.4f, -20.4f}},
                    {GO("Count hats from the bench"), GO("Count hats from the path"),
                     GO("Count hats from the pond")},
                    {"One hat. Maybe two.", "Three hats. One waved.", "Four, with the shy one."},
                    {BRIAR, BRIAR, BRIAR}},
    [HICCUP_HONEY] = {GATHER, 9, "Honey for a hiccup", "Thistle",
                      "Something in the mere hiccups all night. Honey's good for hiccups. Two combs, please. I'll "
                      "leave them near it. Not VERY near it.",
                      "It worked! For nearly a minute. That's a record.", COMB, 2,
                      .step = {GO("Gather 2 honeycombs")}},
    [CAMP_BLANKET] = {DELIVER, 14, "A blanket for a deputy", "Brock",
                      "Thistle has gone camping with one sock and a net. There's a blanket by the stove. Don't say "
                      "it's from me. Say it fell off a cart.",
                      "'It fell off a cart.' Good. Did they believe you? No, I wouldn't either.", 0, 2,
                      {{-7.4f, -1.6f}, {3.6f, -22}},
                      {GO("Pick up the blanket by the stove"), GO("Take the blanket to Thistle")},
                      {"Blanket packed   /   Thornwild", "It fell off a cart"},
                      {OWLHOLD, THORNWILD}},
    [FAR_LIGHTS] = {LOOKOUT, 12, "Lights past the line", "Dot",
                    "I need to know which lights in the Thornwild are lamps and which are only fireflies. Count from "
                    "the camp. The camp is as far as you go.",
                    "Two lamps, one mushroom and the rest are bugs. Perfect. That's going in the log.", 0, 3,
                    {{-10.6f, -21.4f}, {0, -21.8f}, {11.8f, -21.4f}},
                    {GO("Look for lights from the tent"), GO("Look for lights from the gate"),
                     GO("Look for lights from the east")},
                    {"Those are fireflies.", "Two lamps. Both ours.", "One of them hiccuped."},
                    {THORNWILD, THORNWILD, THORNWILD}},
    [PIES_TONIGHT] = {GATHER, 13, "Pie for a full house", "Bram",
                      "The inn's full and I've promised pie. Two trout, please. If they ask what's in it, say it's a "
                      "surprise. It's trout.",
                      "Nine clean plates and one very clean plate. That one was Biscuit's. He leaned in.", TROUT, 2,
                      .step = {GO("Catch 2 river trout")}},
    [FIDDLE_STRING] = {DELIVER, 13, "A string that is a string", "Fig",
                       "One of my four strings is string. Talla's drawn me a wire one. It's in a curl of paper by the "
                       "forge. Please don't twang it on the way.",
                       "You twanged it. It's all right. Everybody twangs it. Listen, though! Four!", 0, 2,
                       {{5, 3.5f}, {1.6f, 5.2f}},
                       {GO("Pick up the string by the forge"), GO("Take the string to the inn")},
                       {"String packed   /   Bellwater inn", "Four strings, all of them strings"},
                       {FIELD, ROADHOUSE}},
    [NAME_PLATE] = {LOOKOUT, 11, "Can you see our lamp?", "Hettie",
                    "A traveler should see the inn before their feet give up. Stand at the bridge, by the mill and "
                    "out on the east road, and tell me if you can.",
                    "All three? Forty years I wondered about that east one. Thank you, love.", 0, 3,
                    {{2, 12}, {19, 26}, {31, 12}},
                    {GO("Look for the inn from the bridge"), GO("Look for the inn by the mill"),
                     GO("Look back from the east road")},
                    {"There it is, with its lamp lit", "One window, and a pony", "Yes! Over the trees"},
                    {BELLWATER, BELLWATER, BELLWATER}},
    [TWO_LENSES] = {GATHER, 14, "Glass for two eyes", "Shale",
                    "Thirty-one years in the dark and I sat on my spectacles. Two bits of sky glass, please. One for each "
                    "side. I've counted.",
                    "Oh, there's Nub! Nub's got a FACE. Nobody told me it was such a nice one.", SKY_GLASS, 2,
                    .step = {GO("Find 2 pieces of sky glass")}},
    [WARM_HINGE] = {DELIVER, 14, "One hinge, still warm", "Ondra",
                    "Talla's oven door drops on people. This hinge won't. It's on the bench by my forge. Carry it in both "
                    "hands and it'll keep them warm the whole way.",
                    "It fits! Talla says it's a very good hinge. From Talla that's practically a song.", 0, 2,
                    {{-5.6f, 9.2f}, {5, 3.5f}},
                    {GO("Pick up the hinge in Emberfall"), GO("Take the hinge to Talla's forge")},
                    {"Hinge packed   /   Talla's forge", "It swings, and it doesn't drop"},
                    {EMBERFALL, FIELD}},
    [COUNT_BREATHS] = {LOOKOUT, 12, "Count three breaths", "Shale",
                       "I'd like to know it sounds the same everywhere. Stand by the gate, then by the spring, then down by "
                       "my wall. One breath each. No humming.",
                       "The same in all three? Then it's asleep all the way through. Lovely.", 0, 3,
                       {{1.6f, -11.6f}, {-6.6f, 4.6f}, {-9.2f, 3.4f}},
                       {GO("Listen by the gate in Emberfall"), GO("Listen by the hot spring"),
                        GO("Listen by Shale's wall")},
                       {"In. Out. One.", "In. Out. Two. Plop.", "In. Out. Three."},
                       {EMBERFALL, EMBERFALL, LISTENING_MINE}},
    [SOFT_FEET] = {GATHER, 11, "Something soft for slippers", "Nod",
                   "A visitor came in clogs. CLOGS. Four starblooms, please, to stuff some spare slippers. Quick as you can. Quietly as you can.",
                   "Lovely. I put them on and walked up behind Tuck. Tuck didn't hear me. Tuck did when I fell over.", STARBLOOM, 4,
                   .step = {GO("Find 4 starblooms")}},
    [QUIET_PIE] = {DELIVER, 14, "One pie, no crunch", "Tuck",
                   "Marn makes a pie with no crust, so it doesn't crunch. It's for Eider, for when Eider wakes up. Please carry it flat.",
                   "Eider woke up, ate the whole pie, said 'hm hmm' and went back to sleep. Tuck is so proud.", 0, 2,
                   {{2.6f, 18.4f}, {-2.2f, 2.4f}},
                   {GO("Pick up the pie at Marn's inn"), GO("Leave the pie by Eider")},
                   {"Pie packed   /   Keep it flat", "Shh. It's on the little table."},
                   {FIELD, PILLOW}},
    [THREE_NAPS] = {LOOKOUT, 12, "Who's asleep?", "Nod",
                    "I like to know everybody's all right. Look at the lake, then the street, then the sleeper. If they're asleep, don't tell them.",
                    "All three asleep? That's a full house. I might even sit down.", 0, 3,
                    {{-6.8f, -3.2f}, {6.8f, 9.6f}, {5.4f, 7}},
                    {GO("Look in on the lake"), GO("Look in on the street"), GO("Look in on the sleeper")},
                    {"One newt, upside down. Asleep.", "Somebody's snoring in B flat.", "In. Out. Very asleep."},
                    {UNDERDEEP, UNDERDEEP, PILLOW}},
    [FLASK_SOUP] = {GATHER, 11, "Something green for soup", "Marram",
                    "I've had nineteen years of plain soup. Four starblooms would make it taste of somewhere else. Leave them at the bell.",
                    "It tasted of a field! I've never been so far without getting up.", STARBLOOM, 4,
                    .step = {GO("Find 4 starblooms")}},
    [LOUD_LETTER] = {DELIVER, 14, "A LETTER! FOR NOD!", "Uncle Boom",
                     "IT'S A NICE ONE! Pick it up from my raft! Take it to Hushwater! Read it to Nod QUIETLY! I can't do that bit!",
                     "Nod held it to one ear first, just in case. Then Nod laughed without making any noise at all.", 0, 2,
                     {{11.4f, -1.6f}, {-1.6f, -11.2f}},
                     {GO("Pick up the letter by the raft"), GO("Take the letter to Nod")},
                     {"Letter packed   /   It's humming", "'Good morning.' Very softly."},
                     {GLASS_COAST, UNDERDEEP}},
    [THREE_VIEWS] = {LOOKOUT, 12, "Three good views", "Marram",
                     "I want a new picture for the hut. Stand by the post, then on the dune, then by the big shell. Tell me which is best.",
                     "All three? You can't pick all three. Fine. I'll need a bigger hut.", 0, 3,
                     {{-11.4f, -5.4f}, {10.8f, -13}, {-1.4f, -1.6f}},
                     {GO("Look out from the tide post"), GO("Look out from the dune"), GO("Look out by the big shell")},
                     {"Cliffs, and one cloud", "Everything, and a gull looking back", "Just sea. Lots of it."},
                     {GLASS_COAST, GLASS_COAST, GLASS_COAST}},
    [CORNER_BUNS] = {GATHER, 9, "Something for the corner bun", "Bettany",
                     "The corner bun is always the best one, and now anybody can have it. I want two honeycombs for the top. Leave them at the bell.",
                     "First bun out went to a very small person with a balloon. They said it was 'all right'. High praise.", COMB, 2,
                     .step = {GO("Find 2 honeycombs")}},
    [THE_ANSWER] = {DELIVER, 14, "An answer, at last", "Quill",
                    "I've written back to Hushwater. It took nine goes. It's on my desk. Please put it in Nod's hand. I'm told that's how it's done.",
                    "Nod read it twice, and folded it up very small, and put it in the pocket nearest the middle.", 0, 2,
                    {{-5.4f, -6.2f}, {-1.6f, -11.2f}},
                    {GO("Get the answer from Quill's desk"), GO("Take the answer to Nod")},
                    {"Letter packed   /   No stamp on it", "'Somebody wrote BACK.'"},
                    {LONG_HALL, UNDERDEEP}},
    [THREE_STRIPES] = {LOOKOUT, 14, "Where's the sun gone?", "Posy",
                       "The sun moves about, and I want a map of it. Look from the quay, then the clock, then the palace steps.",
                       "It goes ALL the way across! Every day! Did you know it did that? You did. Of course you did.", 0, 3,
                       {{3, -20}, {2.6f, -1.6f}, {-2, 18}},
                       {GO("Look out from the quay"), GO("Look out by the clock"), GO("Look out from the steps")},
                       {"On the water, all gold", "On the clock. Somebody's waving", "On the doors, warm as a bun"},
                       {KINGS_REST, KINGS_REST, KINGS_REST}},
    [TABLE_FLOWERS] = {GATHER, 11, "Flowers for the middle", "Quill",
                       "A table that size wants something in the middle. I'd like four starblooms, please. I've cleaned a pencil pot. Leave them at the bell.",
                       "Everybody leaned in to smell them at the same time. Somebody bumped noses with a baker. It was a very good meeting.", STARBLOOM, 4,
                       .step = {GO("Find 4 starblooms")}},
    [SPARE_JUMPER] = {DELIVER, 14, "A jumper for a smith", "Posy",
                      "I've knitted a jumper! For Ondra! It's never cold there, so I made it with holes. It's on the nail by my window.",
                      "Ondra wore it all day, and only a bit of it caught fire. 'Best coat I've got,' she said.", 0, 2,
                      {{-6.4f, -13.4f}, {-2.4f, 8.8f}},
                      {GO("Get the jumper from Posy"), GO("Take the jumper to Ondra")},
                      {"Jumper packed   /   It has three sleeves", "'It FITS! Sort of!'"},
                      {KINGS_REST, EMBERFALL}},
    [COUNT_SWIFTS] = {LOOKOUT, 14, "The birds are back", "Bettany",
                      "There are BIRDS over the palace! My gran used to talk about birds. Look from the quay, the bakery and the steps, and tell me how many.",
                      "Thirty-one! And you say they come every year? Without anybody asking them? Well. I'd better leave the window open.", 0, 3,
                      {{-3, -20.6f}, {8, -4}, {3, 18}},
                      {GO("Look out from the quay"), GO("Look out by the bakery"), GO("Look out from the steps")},
                      {"Nine, and very fast", "Fourteen! Or seven, twice", "Too many. All of them, probably"},
                      {KINGS_REST, KINGS_REST, KINGS_REST}},
    [CAT_SUPPER] = {GATHER, 12, "Supper for a cat", "Ebb",
                    "My cat's stopped eating biscuits. She'd like two river trout, please, and she'd like them looking the other way. Leave them at the bell.",
                    "She ate one and hid the other. We're all being very careful about where we sit.", TROUT, 2,
                    .step = {GO("Catch 2 river trout")}},
    [TUB_OF_WORMS] = {DELIVER, 13, "A tub with holes in the lid", "Fathom",
                      "There's a tub of worms by my stool. A friend at Bellwater wants them. They're good company, so leave the lid on, but do talk to them.",
                      "All forty got there. Forty-one, actually. Somebody made a friend on the way.", 0, 2,
                      {{-17.2f, 20.8f}, {9.6f, -6}},
                      {GO("Pick up the tub near Fathom"), GO("Take the worms to Bellwater")},
                      {"Worms packed   /   They're humming", "Worms delivered. They waved. All of them"},
                      {FIELD, BELLWATER}},
    [HOW_THE_WATER] = {LOOKOUT, 10, "Has the river moved?", "Fathom",
                       "I like to know it's all still there. Have a look at the river from three places, and tell me if any of it's missing.",
                       "All of it? Even the wet bit? That's a weight off my mind. I'll sleep tonight.", 0, 3,
                       {{-20, 23.5f}, {16, 22.6f}, {30, 22.6f}},
                       {GO("Look at the river past Fathom"), GO("Look at the river by the reeds"), GO("Look at the river further east")},
                       {"River's here. Very wet", "Still here. Going that way", "And here. It's kept going, then"}, .where = {FIELD}},
    [FUNNY_GOURDS] = {GATHER, 13, "Something to laugh at", "Fen",
                      "The night watch is a bit gloomy. Could you grow us three giggling gourds? We'll put them where the echo is. Bring them to the bell.",
                      "One of them snorted at midnight, and that was that. Nobody watched anything. Best night in years.", CROP_GOODS + GOURD, 3,
                      .step = {GO("Grow 3 giggling gourds")}},
    [BIG_MARROW] = {DELIVER, 13, "Too big for the barrow", "Burdock",
                    "I grew a marrow and now I can't see over it. It's by the club gate. Take it to the windmill for me. They've got a big door.",
                    "It didn't fit through the big door. They've had soup out of it, and now two of the geese live inside.", 0, 2,
                    {{16, -34}, {80, -63.5f}},
                    {GO("Pick up the marrow by the club"), GO("Take the marrow to the windmill")},
                    {"Marrow packed   /   Mostly", "Marrow delivered. The sails stopped to look"}, .where = {FIELD}},
    [WHO_ATE_IT] = {LOOKOUT, 10, "Who's eating my cabbages?", "Burdock",
                    "There's a bite out of my best cabbage. Have a look round the beds from three sides, and tell me who's chewing.",
                    "Cabbage on ALL their whiskers? Well. I expect they were hungry. I'll plant one more, with a sign.", 0, 3,
                    {{28, -31.5f}, {22.5f, -44}, {6.5f, -19.5f}},
                    {GO("Look out past the club beds"), GO("Look out behind the beds"), GO("Look out by the kitchen garden")},
                    {"A trail of very small crumbs", "Something hiccuped", "Four rabbits, whistling"}, .where = {FIELD}},
    [SOFT_PRINTS] = {HUNT, 10, "Thumpers and hooves", "Ivi",
                     "They've drawn the ears from your book. Now they want feet. Near the bell, face a hare and a cloud lamb. Hold L1 still for each.",
                     "Two great thumpers, four tiny hooves. I can hear them trying both out upstairs. There goes the washstand!",
                     .step = {GO("Hare and lamb   /   Hold L1"), GO("Lamb by Len   /   Hold L1"),
                              GO("Meadow hare   /   Hold L1")}, .where = {FIELD}},
    [TWO_SOUNDS] = {HUNT, 14, "Two sounds below", "River Warden",
                    "A clank and a hiss below the choir. Beat a drowned sentinel and a lantern wisp in the Low Crypt. Stay by the lamp to rest.",
                    "No more clanking. Still a faint hiss. Ah. That's my kettle. Thank you for going down there.",
                    .step = {GO("Beat a sentinel and a wisp"), GO("Put out a lantern wisp"),
                             GO("Beat a drowned sentinel")}, .where = {CRYPT}},
    [ROOK_CALL] = {HUNT, 13, "A loose screw", "Clack",
                   "Something rattles in the Grand Rook. Beat it again at the High Watch drum. Take your time. I'm listening for the screw.",
                   "Left knee. One more jump and we'd have had to give the front row shields. Here, for your trouble.",
                   .step = {{0, WATCH_DOOR, "To the High Watch drum"}, {0, PARADE_DRUM, "Win the Grand Rook act"}},
                   .where = {FIELD}},
    [YARD_CALL] = {HUNT, 11, "The short straw", "Dot",
                   "It's my turn to show the new ones. Join me in the west yard? Win Two at once, bridge or bout. I'll do the talking.",
                   "They wanted to know how you knew when I'd move. I told them about the eyes. Then I showed them my feet.",
                   .step = {{0, YARD_POST, "Two at once / Bridge or bout"}}, .where = {DRILL_YARD}},
    [RIGHT_BASKET] = {DELIVER, 16, "Which basket?", "Marn",
                      "The haymakers at the windmill want lunch. There's no shade, and nobody can sit down. Nothing that melts, and nothing that needs a spoon.",
                      "The basket came back empty, and somebody had washed it. That's how you know.", 0, 2,
                      {{2.5f, 16.5f}, {80, -63.5f}},
                      {GO("Pick up the basket at the inn"), GO("Take lunch to the windmill")},
                      {"Basket packed   /   Windmill", "They've put a cloth down"}, .where = {FIELD}},
    [FULL_JUG] = {DELIVER, 17, "A very full jug", "Ivi",
                  "Somebody on the farm road has a cough. I filled the jug right to the top, which was silly of me. Don't run, jump or ride with it, or you'll be wearing it.",
                  "Full to the brim! How did you open the gates? No, don't tell me. I'd only try it.", 0, 2,
                  {{5, 3.5f}, {22, -51.5f}},
                  {GO("Pick up the jug by the forge"), GO("Carry it gently to the farm road")},
                  {"It's very full   /   Walk", "Not a drop on the step"}, .where = {FIELD}},
    [LOOSE_RAILS] = {DELIVER, 17, "Three loose rails", "Len",
                     "There are three loose rails, and one of my sheep has told the others. Hold L1 to lift each rail. Let go when it's level. No rush.",
                     "All solid. She leaned on every one of them, and then she gave me a look.", 0, 3,
                     {{28, -31.5f}, {54, -55}, {80, -63.5f}},
                     {GO("Mend the rail by the garden"), GO("Mend the rail on the farm road"), GO("Mend the rail by the mill")},
                     {"One level rail", "Two. A sheep is watching", "Three. She's gone to tell the others"}, .where = {FIELD}},
    [WASHING_THIEF] = {LOOKOUT, 17, "Who had the washing?", "Fen",
                       "Three socks gone, off three different lines. Somebody's been past. Look in all three places, then come back and tell me who.",
                       "I thought so. I've put up a sign. I don't suppose they'll read it.", 0, 3,
                       {{-1, -37}, {16, -6}, {12, 18}},
                       {GO("Look behind the north lane"), GO("Look by the east cottages"), GO("Look near the inn")},
                       {"", "", ""}, .where = {FIELD}},
    [BELL_LAMB] = {LOOKOUT, 18, "One short", "Len",
                   "I counted them twice, fell asleep twice, and there's still one short. She's off the farm road somewhere. You'll hear her bell before you see her.",
                   "There you are. Did you have a nice time? She did. She's got a flower behind her ear.", 0, 2,
                   {{54, -55}, {22, -51.5f}},
                   {GO("Listen for a bell"), GO("Walk her to the farm road")},
                   {"There she is   /   She'll follow you", "She's gone in on her own"}, .where = {FIELD}},
    [THIN_GLASS] = {DELIVER, 19, "Thin glass", "Brock",
                    "This is new glass for the lamp past the long bridge. It's so thin it hums. Don't run, jump or ride. I've two spares, and I'd like to keep them.",
                    "Lit, and not a chip in it. I'll put the spares back in their socks.", 0, 2,
                    {{-7.4f, -1.6f}, {-.4f, 39.5f}},
                    {GO("Pick up the glass by the stove"), GO("Carry the glass past the bridge")},
                    {"It's humming   /   Walk", "The lamp's lit"}, {OWLHOLD, BELLBOUGH}},
    [NIGHT_BOX] = {DELIVER, 21, "One box for the night", "Dot",
                   "Two linemen are out by the copper trees till morning. You can carry ONE box. It's a dry night, very dark, and they've got blankets and pie.",
                   "They sent the box back with a note in it. 'Whoever packed this can come again.'", 0, 2,
                   {{7.9f, -2.2f}, {-28, 14}},
                   {GO("Pick up the box by Dot"), GO("Take the box to the copper trees")},
                   {"Box packed   /   Copper trees", "Two linemen, both waving"}, {OWLHOLD, BELLBOUGH}},
    [LOOSE_LINES] = {DELIVER, 21, "Three slack lines", "Tansy",
                     "Three lines have gone slack, and everybody's messages are arriving in the ferns. Hold L1 to wind each one up. Let go at the mark. Past that, it snaps.",
                     "Listen to that. All three, clear as anything. Somebody's asking about soup.", 0, 3,
                     {{34.8f, 16.6f}, {4, 3}, {-.4f, 39.5f}},
                     {GO("Wind the line on the east road"), GO("Wind the line below Tansy's"), GO("Wind the line past the bridge")},
                     {"One line singing", "Two. They're in tune", "Three. That's a chord"}, .where = {BELLBOUGH, BELLBOUGH, BELLBOUGH}},
    [WHO_WENT_BY] = {LOOKOUT, 21, "Somebody went by", "Dot",
                     "Somebody crossed Bellbough last night and didn't say hello. Follow it from the east road. Don't guess until you've seen all three. I guessed once.",
                     "That's what I've written down. In ink. I'm very pleased with both of us.", 0, 3,
                     {{44.7f, 14.8f}, {34.8f, 16.6f}, {-13.5f, -4.1f}},
                     {GO("Look at the mud by Owlhold"), GO("Look further down the road"), GO("Look by the landing")},
                     {"", "", ""}, .where = {BELLBOUGH, BELLBOUGH, BELLBOUGH}},
    [SMALL_WHISTLE] = {LOOKOUT, 20, "A very small whistle", "Joss",
                       "There's a cub whistling in the trees, and I can't find her. I've one good ear, and it's facing the wrong way. Bring her down to the landing.",
                       "Her mum was under the boat the whole time. She pretended she hadn't been worried.", 0, 2,
                       {{4, 3}, {-13.5f, -4.1f}},
                       {GO("Listen for a whistle in the trees"), GO("Walk the cub to the landing")},
                       {"There you are   /   She'll follow you", "Splash. She's home"}, .where = {BELLBOUGH, BELLBOUGH}},
    [OLD_NET] = {HUNT, 26, "Caught in the old net", "Brock",
                 "There's a cub stuck in the old net on the east bank, and two ash wolves know it. See them off before you touch the net. You'll need both hands.",
                 "Dot's got the cub in a towel. It bit Dot. Dot says that's a good sign.", 4, -1,
                 .stop = {{29.5f, 41}},
                 .step = {GO("Scare off the ash wolves"), GO("Step back. They're hiding."), GO("Untangle the cub")},
                 .where = {BELLBOUGH}},
    [CAPTAINS_ROUND] = {HUNT, 32, "The captain's round", "Brock",
                        "Two dens in one night, east bank and then the copper trees. There's a lineman up a post who can't come down until they've gone. I'd go. My knee won't.",
                        "All home. I counted them in myself. Sit down, Captain. That's an order. I know I can't.", 4, 3,
                        .stop = {{-23.5f, 24.9f}},
                        .step = {GO("Scare off the ash wolves"), GO("Step back. They're hiding."), GO("Help the lineman down")},
                        .where = {BELLBOUGH}}};
static const Commission commissions[] = {
    [RIGHT_BASKET - RIGHT_BASKET] = {SORTING, 0,
        .ask = {"The haymakers at the windmill want lunch. There's no shade, and nobody can sit down. Nothing that melts, and nothing that needs a spoon.",
                "It's blowing hard up at the windmill, and they're all shivering. They've got spoons. What they haven't got is anything hot.",
                "Somebody's seven today, up at the windmill. They don't like cheese, and they don't like onions. They've been very clear."},
        .answer = {"Cheese rolls", "Cold custard", "Onion soup"}, .right = {0, 2, 1},
        .wrong = "They were very polite about it. The geese weren't. The geese had seconds."},
    [FULL_JUG - RIGHT_BASKET] = {CAREFUL, 0},
    [LOOSE_RAILS - RIGHT_BASKET] = {MENDING, 0},
    [WASHING_THIEF - RIGHT_BASKET] = {WITNESSING, 0,
        .clue = {{"No footprints. Not one.", "One sock, right at the top of a tree.", "All the dust has piled up on one side of the wall."},
                 {"Footprints, so it wasn't the wind.", "The prints go down to the water and straight in.", "A sock, chewed by somebody with no teeth."},
                 {"Footprints, so it wasn't the wind.", "The prints get to the water and go round.", "A sock, buried, and patted down flat."}},
        .answer = {"The geese", "A fox", "The wind"}, .right = {2, 0, 1},
        .wrong = "I had a word with them. They were asleep at the time, all of them. I feel awful."},
    [BELL_LAMB - RIGHT_BASKET] = {FINDING, 0, .hide = {{40, -70}, {66, -42}, {36, -40}}},
    [THIN_GLASS - RIGHT_BASKET] = {CAREFUL, 1},
    [NIGHT_BOX - RIGHT_BASKET] = {SORTING, 2,
        .ask = {"Two linemen are out by the copper trees till morning. You can carry ONE box. It's a dry night, very dark, and they've got blankets and pie.",
                "Two linemen are out by the copper trees till morning. You can carry ONE box. It's pouring. They've got lamps and pie, and they've stepped in the river.",
                "Two linemen are out by the copper trees till morning. You can carry ONE box. There's a good moon, their feet are dry, and they missed supper."},
        .answer = {"Lamp oil", "Dry socks", "Hot soup"}, .right = {0, 1, 2},
        .wrong = "They wrote to say 'Thank you?' It's got a question mark. I've never seen one there before."},
    [LOOSE_LINES - RIGHT_BASKET] = {MENDING, 2},
    [WHO_WENT_BY - RIGHT_BASKET] = {WITNESSING, 2,
        .clue = {{"Wet prints, going west.", "Far apart now. Whoever it was, they were running.", "Gray hairs on the rope, as high as my knee."},
                 {"Wet prints, going west.", "They stop at the bank, and there's one long groove.", "Fish bones, in a tidy heap."},
                 {"Wet prints, going west.", "Far apart now. Whoever it was, they were running.", "A button, and half a biscuit. A good biscuit."}},
        .answer = {"A person", "An otter", "A wolf"}, .right = {2, 1, 0},
        .wrong = "I wrote it in ink. Now I've had to stick a bit of paper over it. It's all right. I guessed once, too."},
    [SMALL_WHISTLE - RIGHT_BASKET] = {FINDING, 1, .hide = {{-24, 24}, {16.6f, -15.5f}, {13.1f, 30.5f}}},
    [OLD_NET - RIGHT_BASKET] = {TROUBLE, 3},
    [CAPTAINS_ROUND - RIGHT_BASKET] = {TROUBLE, 4}};
_Static_assert(COUNT(commissions) == JOB_END - RIGHT_BASKET, "One for each new kind of job");
static const Task toBoard = GO("Collect your pay at the bell"), vico = GO("Vico has some to sell");
static const Task toWardens = GO("Collect your pay at Owlhold");

// The lanes follow the painted roads. The goose never leaves them.
typedef struct {
    int count;
    Point at[6];
} Lane;
static const Lane roadLanes[] = {
    {6, {{4, 16.6f}, {19, 16.4f}, {26, 20.5f}, {30.5f, 16.6f}, {37.6f, 15.8f}, {40.4f, 17.6f}}},
    {6, {{-16, 49.6f}, {-15.4f, 43}, {-9, 34}, {-6, 23}, {-2.2f, 1}, {-8.6f, -14.6f}}}};
static const Lane choirLane = {
    6, {{-7.6f, 11.4f}, {-1.2f, 10.2f}, {.3f, 7.8f}, {-.3f, 0}, {.3f, -7.8f}, {0, -14.2f}}};
static const Lane gooseLanes[] = {{4, {{98, -32}, {91, -54}, {80, -68}, {70, -67}}},
                             {4, {{23, -48}, {54, -57}, {80, -68}, {70, -67}}},
                             {5, {{-58, -43}, {-38, -51}, {-18, -45}, {0, -36}, {0, -27}}}};
_Static_assert(COUNT(gooseLanes) == GOOSE_PROFESSOR - GOOSE_BISCUIT + 2, "One lane for each goose");
_Static_assert(COUNT(roadLanes) == ROAD_POOL && BUTTON_HOME == KEVIN_HOME + 1, "One lane each");
_Static_assert(RIGHT_BASKET == YARD_CALL + 1 && HUNT + 1 == JOB_SLOTS && LONG_NIGHT_TEA == 1 + JOB_SLOTS * JOB_POOL &&
                   SNAIL_SUPPER == LONG_NIGHT_TEA + JOB_SLOTS * ROAD_POOL &&
                   HEDGE_FLOWERS == SNAIL_SUPPER + JOB_SLOTS && HICCUP_HONEY == HEDGE_FLOWERS + ESCORT &&
                   PIES_TONIGHT == HICCUP_HONEY + ESCORT && TWO_LENSES == PIES_TONIGHT + ESCORT &&
                   SOFT_FEET == TWO_LENSES + ESCORT && FLASK_SOUP == SOFT_FEET + ESCORT && CORNER_BUNS == FLASK_SOUP + ESCORT && TABLE_FLOWERS == CORNER_BUNS + ESCORT && CAT_SUPPER == TABLE_FLOWERS + ESCORT && FUNNY_GOURDS == CAT_SUPPER + ESCORT && SOFT_PRINTS == FUNNY_GOURDS + ESCORT,
               "Fill each pool on both boards");
_Static_assert(CRYPT_FOES == ASH_WOLVES + 6 * WOLVES, "One den for each hunt");
_Static_assert(JOB_END <= 256 && JOB_TURNS <= 256 && LANE_END < (1 << 10),
               "Change job packing and migration before widening a slip");
_Static_assert(COUNT(((Save *)0)->jobs) == JOB_SLOTS, "One saved word for each slot");

const Job *jobAt(int id) {
    return id > NO_JOB && id < JOB_END ? jobs + id : NULL;
}

const Commission *commissionAt(int id) {
    return id >= RIGHT_BASKET && id < JOB_END ? commissions + id - RIGHT_BASKET : NULL;
}
Method jobMethod(int id) {
    const Commission *c = commissionAt(id);
    return c ? c->method : ERRAND;
}
// The word is job, progress and finished turns. Bit 18 is the saved needle
// and is only set while writing. See JOBS_BASE in the save file.
static uint32_t packed(int id, int progress, int turns) {
    return (uint32_t)(id | progress << 8 | turns << 19);
}
static uint32_t wordAt(const Save *p, int slot) {
    return (unsigned)slot < JOB_SLOTS ? p->jobs[slot] : 0;
}
static int turnsAt(const Save *p, int slot) {
    return wordAt(p, slot) >> 19 & 255;
}
int heldJob(const Save *p, int slot) {
    return wordAt(p, slot) & 255;
}
int jobProgress(const Save *p, int slot) {
    return wordAt(p, slot) >> 8 & 1023;
}
// A job asked again isn't the same job. The finished turns choose which, so
// it stays put while it's held and there's nothing more to save.
int jobVariant(const Save *p, int slot) {
    return turnsAt(p, slot) % VARIANTS;
}
const char *jobAsk(const Save *p, int slot, int id) {
    const Commission *c = commissionAt(id);
    const char *ask = c ? c->ask[jobVariant(p, slot)] : NULL;
    return ask ? ask : jobs[id].ask;
}
// Two bits for the stop you're on, two for what you packed.
int jobStage(const Save *p, int slot) {
    return slot == DELIVER || slot == LOOKOUT ? jobProgress(p, slot) & 3 : 0;
}
int jobAnswer(const Save *p, int slot) {
    return jobMethod(heldJob(p, slot)) == SORTING ? jobProgress(p, slot) >> 2 : 0;
}
bool goodAnswer(const Save *p, int slot, int id, int answer) {
    const Commission *c = commissionAt(id);
    return !c || !c->answer[0] || answer == c->right[jobVariant(p, slot)] + 1;
}
int jobPay(const Save *p, int slot, int id, int answer) {
    int pay = jobs[id].pay;
    return goodAnswer(p, slot, id, answer) ? pay : pay / 2;
}
static void setProgress(Save *p, int slot, int progress) {
    p->jobs[slot] = packed(heldJob(p, slot), progress, turnsAt(p, slot));
}

// Nothing is stored for a slip nobody took. Every slot changes each morning,
// but two of them drift so the same five jobs don't always hang together.
static int villageOffer(const Save *p, int slot, int turns) {
    static const unsigned char step[] = {1, 1, 2, 1, 2}, drift[] = {0, 1, 2, 0, 0};
    int day = p->sunrises;
    return 1 + slot * JOB_POOL + (day * step[slot] + day / 3 * drift[slot] + turns) % JOB_POOL;
}
// The second board. A slip only goes up when its road is open, so the shown
// one is always work that can be started now.
bool roadJob(int id) {
    const Commission *c = commissionAt(id);
    return c ? c->rank > 0 : id >= LONG_NIGHT_TEA && id < PIES_TONIGHT;
}
bool innJob(int id) {
    return id >= PIES_TONIGHT && id < TWO_LENSES;
}
bool emberJob(int id) {
    return id >= TWO_LENSES && id < SOFT_FEET;
}
bool deepJob(int id) {
    return id >= SOFT_FEET && id < FLASK_SOUP;
}
bool coastJob(int id) {
    return id >= FLASK_SOUP && id < CORNER_BUNS;
}
bool cityJob(int id) {
    return id >= CORNER_BUNS && id < TABLE_FLOWERS;
}
bool tableJob(int id) {
    return id >= TABLE_FLOWERS && id < CAT_SUPPER;
}
bool riverJob(int id) {
    return id >= CAT_SUPPER && id < FUNNY_GOURDS;
}
bool clubJob(int id) {
    return id >= FUNNY_GOURDS && id < SOFT_PRINTS;
}
int jobGoods(const Save *p, int good) {
    if (good > CROP_GOODS)
        return good - CROP_GOODS <= CROPS ? cropsHeld(p, good - CROP_GOODS) : 0;
    return stock(p, good);
}
bool giveGoods(Save *p, int good, int amount) {
    if (good <= CROP_GOODS)
        return changeStock(p, good, amount);
    return changeCrop(p, good - CROP_GOODS, amount);
}
bool jobOpen(const Save *p, int id) {
    const Commission *c = commissionAt(id);
    if (c)
        return c->rank ? wardenRank(p) >= c->rank : (p->flags & PAID) != 0;
    if (id == ROOK_CALL)
        return mirrorShield(p);
    if (id == YARD_CALL)
        return p->trials & HALL_SIGNED;
    if (id == SOFT_PRINTS)
        return p->softStep;
    if (id == TWO_SOUNDS)
        return (p->hold & OWL_BADGE) && (p->crypt & BEAT_SENTINEL) && (p->crypt & BEAT_WISP);
    if (innJob(id))
        return p->inn & (id == PIES_TONIGHT ? HIRED_BRAM : id == FIDDLE_STRING ? HIRED_FIG : INN_OPENED);
    if (emberJob(id))
        return p->ember & (id == WARM_HINGE ? LIT_FORGE : MET_SHALE);
    if (riverJob(id))
        return p->tackle & MET_FATHOM && (id != TUB_OF_WORMS || waterReached(p, BELL_WATER));
    if (clubJob(id))
        return p->club & IN_CLUB;
    if (tableJob(id))
        return p->table & RANG_HOME;
    if (cityJob(id))
        return p->city & TOLD_QUILL;
    if (coastJob(id))
        return p->coast & TOLD_MARRAM;
    if (deepJob(id))
        return p->deep & TOLD_NOD;
    if (!roadJob(id))
        return id > NO_JOB && id < JOB_END;
    if (!(p->hold & OWL_BADGE))
        return false;
    switch (id) {
    case SOUP_EELS:
    case HOT_SUPPER:
        return (p->march & (MARKET_SET | MET_POLLARD)) == (MARKET_SET | MET_POLLARD);
    case WATER_MARKS:
        return (p->march & (ROW_SET | MET_POLLARD)) == (ROW_SET | MET_POLLARD);
    case BUTTON_HOME:
        return p->tracks & JUNIOR;
    case SNAIL_SUPPER:
    case LOST_CUP:
    case GOOD_EVENINGS:
    case SPOON_HOME:
    case DOCK_WOLVES:
        return p->choir & MET_WARDEN;
    case HEDGE_FLOWERS:
    case LAMP_OIL:
    case COUNT_HATS:
        return p->briar & ENTERED_BRIAR;
    case HICCUP_HONEY:
    case CAMP_BLANKET:
    case FAR_LIGHTS:
        return p->wild & ENTERED_WILD;
    default:
        return true;
    }
}
bool eastward(const Save *p) {
    return (p->hold & OWL_BADGE) &&
           (p->area == BELLBOUGH || p->area == OWLHOLD || p->area == DRILL_YARD ||
            p->area == MARCH || p->area == CHOIR ||
            p->area == CRYPT || p->area == BRIAR || p->area == THORNWILD || p->area == THORN_COURT);
}
int boardSite(const Save *p) {
    return eastward(p) ? WARDEN_BOARD : NOTICEBOARD;
}
// The newest places send their work first. One slip in three comes from the
// latest chapter, one from the chapters before it and one from the village.
static int commissionOffer(const Save *p, int slot, int k) {
    int open[JOB_END - RIGHT_BASKET], n = 0;
    bool east = eastward(p);
    for (int id = RIGHT_BASKET; id < JOB_END; id++)
        if (jobs[id].kind == slot && !!commissionAt(id)->rank == east && jobOpen(p, id))
            open[n++] = id;
    return n ? open[k % n] : NO_JOB;
}
static int laterOffer(const Save *p, int slot, int turns) {
    static const int sets[] = {CAT_SUPPER, FUNNY_GOURDS, PIES_TONIGHT, TWO_LENSES, SOFT_FEET, FLASK_SOUP, CORNER_BUNS, TABLE_FLOWERS};
    int open[COUNT(sets)], n = 0, day = p->sunrises + turns, round = day / 3;
    for (int i = 0; i < COUNT(sets); i++)
        if (jobOpen(p, sets[i] + slot))
            open[n++] = sets[i] + slot;
    int asks = commissionOffer(p, slot, round);
    if (!n)
        return day % 3 == 2 ? asks : NO_JOB;
    switch ((day + slot) % 3) {
    case 0:
        return open[n - 1];
    case 1:
        return open[(round + slot) % n];
    default: // The village's own. Three in four of them ask for something new.
        return asks && round % 4 != 3 ? asks : 1 + slot * JOB_POOL + round % JOB_POOL;
    }
}
static int offerAfter(const Save *p, int slot, int turns) {
    // Leave every den in circulation. Before the dock opens there are
    // only two eastern dens, so Dot must leave an odd as well as an
    // even turn free. Giving a job back never rerolls it.
    if (slot == HUNT) {
        bool east = eastward(p);
        int day = p->sunrises + turns, k = day % 4;
        int hard = !k && day / 4 % 2 ? commissionOffer(p, slot, day / 8) : NO_JOB;
        if (hard)
            return hard;
        int extra = east && !jobOpen(p, DOCK_WOLVES) ? 2 : 1;
        int id = k == 3 ? (east ? TWO_SOUNDS : SOFT_PRINTS)
                        : k == extra ? (east ? YARD_CALL : ROOK_CALL) : NO_JOB;
        if (id && jobOpen(p, id))
            return id;
    }
    int later = !eastward(p) && slot < ESCORT ? laterOffer(p, slot, turns) : NO_JOB;
    if (later)
        return later;
    if (!eastward(p))
        return villageOffer(p, slot, turns);
    // The first slips here are how you meet the people who live here.
    int day = p->sunrises + turns, asks = slot < ESCORT && day && day % 4 == 0 ? commissionOffer(p, slot, day / 4) : NO_JOB;
    if (asks)
        return asks;
    // One more for anyone who has already been to the lamp post on their own.
    if (slot < ESCORT && jobOpen(p, HEDGE_FLOWERS + slot) && (p->sunrises + turns) % 4 == 3)
        return HEDGE_FLOWERS + slot;
    if (slot < ESCORT && jobOpen(p, HICCUP_HONEY + slot) && (p->sunrises + turns) % 4 == 1)
        return HICCUP_HONEY + slot;
    // Three to choose from once the River Warden sends work up as well.
    if (jobOpen(p, SNAIL_SUPPER + slot)) {
        int k = (p->sunrises + turns) % (ROAD_POOL + 1), far = LONG_NIGHT_TEA + slot * ROAD_POOL + k;
        if (k == ROAD_POOL)
            return SNAIL_SUPPER + slot;
        return jobOpen(p, far) ? far : LONG_NIGHT_TEA + slot * ROAD_POOL;
    }
    // The first of each pair never needs more than the owl.
    int first = LONG_NIGHT_TEA + slot * ROAD_POOL, id = first + (p->sunrises + turns) % ROAD_POOL;
    return jobOpen(p, id) ? id : first;
}
int offeredJob(const Save *p, int slot) {
    return offerAfter(p, slot, turnsAt(p, slot));
}
int shownJob(const Save *p, int slot) {
    int id = heldJob(p, slot);
    return id ? id : offeredJob(p, slot);
}

// Two bits for each den, then one for whoever was in trouble.
enum { OUT_OF_TROUBLE = 16 };
static bool goodProgress(const Save *p, int slot) {
    int id = heldJob(p, slot), got = jobProgress(p, slot), goal = jobGoal(id);
    switch (jobMethod(id)) {
    case SORTING:
        return (got & 3) <= jobs[id].count && got >> 2 >= 1 && got >> 2 <= REPLIES;
    case TROUBLE:
        return !(got & ~goal) && (!(got & 12) || (got & 3) == 3) &&
               (!(got & OUT_OF_TROUBLE) || got == goal);
    default:
        return got <= goal;
    }
}
int jobGoal(int id) {
    const Job *j = jobAt(id);
    if (!j || j->kind == GATHER)
        return 0;
    if (id == SOFT_PRINTS || id == TWO_SOUNDS)
        return 3; // One bit for each subject. Either can come first.
    if (id == ROOK_CALL || id == YARD_CALL)
        return 1;
    if (jobMethod(id) == TROUBLE)
        return OUT_OF_TROUBLE | 3 | (j->count >= 0 ? 12 : 0);
    return j->kind == ESCORT ? LANE_END : j->kind == HUNT ? (1 << WOLVES) - 1 : j->count;
}
bool jobReady(const Save *p, int slot) {
    const Job *j = jobAt(heldJob(p, slot));
    if (!j)
        return false;
    return j->kind == GATHER ? jobGoods(p, j->item) >= j->count
           : j->kind == DELIVER || j->kind == LOOKOUT ? jobStage(p, slot) == j->count
                             : jobProgress(p, slot) == jobGoal(heldJob(p, slot));
}

// The kind is written in the table and never worked out from the number.
bool validSlips(const Save *p) {
    for (int i = 0; i < JOB_SLOTS; i++) {
        int id = heldJob(p, i);
        if ((p->jobs[i] & ~0x7fbffffu) || turnsAt(p, i) >= JOB_TURNS)
            return false;
        if (id ? id >= JOB_END || jobs[id].kind != i || !goodProgress(p, i) : jobProgress(p, i) != 0)
            return false;
    }
    if (!p->followWork)
        return true;
    return (unsigned)p->followWork <= JOB_SLOTS && heldJob(p, p->followWork - 1) &&
           !p->followFlag && !p->followPlace;
}

bool validJobs(const Save *p) {
    if (!validSlips(p))
        return false;
    for (int i = 0; i < JOB_SLOTS; i++)
        if (heldJob(p, i) && !jobOpen(p, heldJob(p, i)))
            return false;
    return true;
}

// Either board pays for any job, so nobody walks back across the map.
bool atBellBoard(const Game *g) {
    static const int boards[] = {NOTICEBOARD, WARDEN_BOARD};
    for (int i = 0; i < COUNT(boards); i++) {
        const Site *s = sites + boards[i];
        if (g->p.area == s->area && dist(g->p.x - s->x, g->p.z - s->z) < TALK_RANGE)
            return true;
    }
    return false;
}

bool needsWeapon(int id) {
    const Job *j = jobAt(id);
    return j && j->kind == HUNT && id != SOFT_PRINTS && id != YARD_CALL;
}
static bool wolfJob(int id) {
    return (id >= OAT_WOLVES && id <= FOLD_WOLVES) || id == PATH_WOLVES ||
           id == FERN_WOLVES || id == DOCK_WOLVES || jobMethod(id) == TROUBLE;
}
// A captain's round goes on to a second den once the first is empty.
static bool secondDen(const Save *p) {
    int id = heldJob(p, HUNT);
    return jobMethod(id) == TROUBLE && jobs[id].count >= 0 && (jobProgress(p, HUNT) & 3) == 3;
}
static int wolvesGone(const Save *p) {
    return jobProgress(p, HUNT) >> (secondDen(p) ? 2 : 0) & 3;
}
static bool caught(const Save *p) {
    int id = heldJob(p, HUNT);
    return jobMethod(id) == TROUBLE && jobProgress(p, HUNT) == (jobGoal(id) & ~OUT_OF_TROUBLE);
}
static int firstWolf(const Save *p) {
    const Job *j = jobs + heldJob(p, HUNT);
    return ASH_WOLVES + (secondDen(p) ? j->count : j->item) * WOLVES;
}
static void hidePack(Game *g) {
    g->labor.pack = false;
    for (int n = ASH_WOLVES; n < CRYPT_FOES; n++)
        g->enemy[n] = (Enemy){.x = encounters[n].x, .z = encounters[n].z, .toy = n};
}
void callPack(Game *g) {
    hidePack(g);
    int id = heldJob(&g->p, HUNT);
    if (!wolfJob(id) || jobReady(&g->p, HUNT) || caught(&g->p))
        return;
    int n = firstWolf(&g->p), gone = wolvesGone(&g->p);
    for (int k = 0; k < WOLVES; k++)
        if (!(gone & (1 << k))) {
            g->enemy[n + k].hp = encounters[n + k].hp;
            g->enemy[n + k].yaw = PI;
        }
    g->labor.pack = true;
}

// The defeat only opens the way home. There is no body and no bounty here.
void routWolf(Game *g, int n) {
    int slot = HUNT, id = heldJob(&g->p, slot);
    if (!wolfJob(id) || caught(&g->p) || n < firstWolf(&g->p) || n >= firstWolf(&g->p) + WOLVES)
        return;
    bool first = !secondDen(&g->p);
    setProgress(&g->p, slot, jobProgress(&g->p, slot) | 1 << (n - firstWolf(&g->p) + (first ? 0 : 2)));
    bool done = jobReady(&g->p, slot) || caught(&g->p) || (first && secondDen(&g->p));
    if (first && secondDen(&g->p))
        g->labor.pack = false; // The other den wakes when you're nowhere near it.
    note(g, first && secondDen(&g->p) ? "One den empty   /   Now the copper trees" : done ? "Both wolves ran for the hills!" : "It ran for the hills   /   One more");
    g->sound = done ? CHIME : RUSTLE;
    g->save = 1;
}

// A commission uses the ordinary sketch or encounter. These two bits
// never respawn anything, spend equipment or award the original prize.
static int portraitBit(int kind) {
    return kind == MEADOW_HARE ? 1 : kind == FOLD_LAMB ? 2 : 0;
}
bool wantsPortrait(const Save *p, int kind) {
    return heldJob(p, HUNT) == SOFT_PRINTS && p->area == FIELD &&
           (portraitBit(kind) & ~jobProgress(p, HUNT));
}
bool deliverPortrait(Game *g, int kind) {
    Save *p = &g->p;
    if (!wantsPortrait(p, kind))
        return false;
    setProgress(p, HUNT, jobProgress(p, HUNT) | portraitBit(kind));
    note(g, jobReady(p, HUNT) ? "Both pictures ready!   /   Back to the board"
                              : kind == MEADOW_HARE ? "Hare drawn   /   A lamb next" : "Lamb drawn   /   A hare next");
    g->sound = CHIME;
    g->save = 1;
    return true;
}
static int patrolBit(int n) {
    if (n < CRYPT_FOES || n >= UNDERTOW)
        return 0;
    return encounters[n].kind == SENTINEL ? 1 : encounters[n].kind == WISP ? 2 : 0;
}
bool markPatrol(Game *g, int n) {
    Save *p = &g->p;
    if (heldJob(p, HUNT) != TWO_SOUNDS || p->area != CRYPT)
        return false;
    int got = jobProgress(p, HUNT), bit = patrolBit(n);
    if (!bit || (got & bit))
        return false;
    setProgress(p, HUNT, got | bit);
    return true; // cryptWon owns the reward, message and durable write.
}
// Only the two result screens call this, after an actual win. A repeat
// can be worth a signature even when it sets no record and adds no XP.
void stampRematch(Game *g, int id) {
    if ((id == ROOK_CALL || id == YARD_CALL) && heldJob(&g->p, HUNT) == id && !jobReady(&g->p, HUNT)) {
        setProgress(&g->p, HUNT, 1);
        g->save = 1;
    }
}
static int patrolTarget(const Game *g) {
    int target = -1, got = jobProgress(&g->p, HUNT);
    float best = 1e6f;
    for (int i = CRYPT_FOES; i < UNDERTOW; i++) {
        if (!(patrolBit(i) & ~got) || !hostile(g, i))
            continue;
        float d = dist(g->enemy[i].x - g->p.x, g->enemy[i].z - g->p.z);
        if (d < best) {
            best = d;
            target = i;
        }
    }
    return target;
}

const char *jobProblem(const Game *g, int slot) {
    const Save *p = &g->p;
    const Job *j = jobAt(heldJob(p, slot));
    if (!j)
        return slot == HUNT && !(p->flags & ARMED) && needsWeapon(offeredJob(p, slot)) ? "Ask Talla for equipment first" : NULL;
    if (!jobReady(p, slot))
        return j->kind == GATHER ? "Bring the goods in your pack" : "This job isn't done yet";
    if (!atBellBoard(g))
        return "Collect your pay at either job board";
    return p->gold > MAX_COINS - j->pay ? "Make room in your purse first" : NULL;
}

void followJob(Game *g, int slot) {
    if (heldJob(&g->p, slot))
        pinDirection(g, WORK_PIN - slot);
}
bool mayChooseWork(const Save *p) {
    return wardenRank(p) >= 2;
}
// Nobody hands a Road Warden a slip and walks off. The next one goes up, and
// the finished turns already remember which.
bool otherSlip(Game *g, int slot) {
    if ((unsigned)slot >= JOB_SLOTS || heldJob(&g->p, slot) || !mayChooseWork(&g->p))
        return false;
    int was = offeredJob(&g->p, slot), turns = turnsAt(&g->p, slot);
    for (int i = 0; i < JOB_POOL * 2 && offeredJob(&g->p, slot) == was; i++) {
        turns = (turns + 1) % JOB_TURNS;
        g->p.jobs[slot] = packed(NO_JOB, 0, turns);
    }
    g->save = 1;
    return offeredJob(&g->p, slot) != was;
}
bool acceptJob(Game *g, int slot) {
    if ((unsigned)slot >= JOB_SLOTS || heldJob(&g->p, slot) || jobProblem(g, slot))
        return false;
    int id = offeredJob(&g->p, slot), chosen = g->index.answer;
    bool sorts = jobMethod(id) == SORTING;
    if (sorts && (chosen < 1 || chosen > REPLIES))
        return false;
    g->p.jobs[slot] = packed(id, sorts ? chosen << 2 : 0, turnsAt(&g->p, slot));
    if (slot == DELIVER)
        g->labor.spill = g->labor.good = g->labor.hoist = 0;
    if (slot == HUNT)
        hidePack(g);
    if (slot == ESCORT)
        g->labor.goosing = 0;
    if (slot == LOOKOUT)
        g->labor.looking = 0;
    followJob(g, slot);
    g->save = 1;
    return true;
}
static void clearSlot(Game *g, int slot) {
    if (workSlot(g) == slot)
        pinDirection(g, 0);
    if (slot == HUNT)
        hidePack(g);
    if (slot == ESCORT)
        g->labor.goosing = 0;
    if (slot == LOOKOUT)
        g->labor.looking = 0;
    g->save = 1;
}
void dropJob(Game *g, int slot) {
    if (!heldJob(&g->p, slot))
        return;
    g->p.jobs[slot] = packed(NO_JOB, 0, turnsAt(&g->p, slot));
    clearSlot(g, slot);
}

// Goods, coins and the next slip move together, or not at all. The slip is
// gone from the same copy that holds the pay, so it can't be claimed twice.
bool finishJob(Game *g, int slot) {
    int id = heldJob(&g->p, slot);
    if (!id || jobProblem(g, slot))
        return false;
    const Job *j = jobs + id;
    int answer = jobMethod(id) == SORTING ? jobAnswer(&g->p, slot) : g->index.answer;
    if (jobMethod(id) == WITNESSING && (answer < 1 || answer > REPLIES))
        return false;
    Save next = g->p;
    if (j->kind == GATHER && !giveGoods(&next, j->item, -j->count))
        return false;
    next.gold += jobPay(&g->p, slot, id, answer);
    int turns = turnsAt(&next, slot), tries = 0;
    // Another slip goes up. When only one road is open the same one can return.
    do
        turns = (turns + 1) % JOB_TURNS;
    while (offerAfter(&next, slot, turns) == id && ++tries < JOB_POOL);
    next.jobs[slot] = packed(NO_JOB, 0, turns);
    g->p = next;
    clearSlot(g, slot);
    return true;
}

static const Lane *laneOf(int id) {
    if (id == SPOON_HOME)
        return &choirLane;
    return id >= KEVIN_HOME ? roadLanes + id - KEVIN_HOME : gooseLanes + id - GOOSE_BISCUIT;
}
int laneArea(int id) {
    return jobs[id].where[0];
}
float laneLength(int id) {
    const Lane *l = laneOf(id);
    float d = 0;
    for (int i = 1; i < l->count; i++)
        d += dist(l->at[i].x - l->at[i - 1].x, l->at[i].z - l->at[i - 1].z);
    return d;
}
Point lanePoint(int id, float at) {
    const Lane *l = laneOf(id);
    float left = clamp(at / LANE_END, 0, 1) * laneLength(id);
    for (int i = 1; i < l->count; i++) {
        Point a = l->at[i - 1], b = l->at[i];
        float d = dist(b.x - a.x, b.z - a.z);
        if (left <= d || i == l->count - 1) {
            float t = clamp(left / d, 0, 1);
            return (Point){a.x + t * (b.x - a.x), a.z + t * (b.z - a.z)};
        }
        left -= d;
    }
    return l->at[0];
}

int nearestSource(const Save *p, int item) {
    int id = -1;
    float best = 1e6f;
    if (item > CROP_GOODS)
        return PLOT;
    if (item == TROUT)
        return FISH;
    if (item == STAIR_EEL)
        return STEP_LINE;
    if (item == SUN_TEA)
        return DOOR; // Two starblooms a cup. Vico's would cost more than the pay.
    for (int i = 0; i < SITES; i++) {
        const Forage *f = sourceAt(i);
        bool herb = i >= HERB1 && i <= HERB4;
        if (sites[i].area != FIELD ||
            (item == STARBLOOM ? !herb || (p->picked & (1 << (i - HERB1)))
                               : !f || f->item != item || (p->harvest & f->bit)))
            continue;
        float d = dist(p->x - sites[i].x, p->z - sites[i].z);
        if (d < best) {
            best = d;
            id = i;
        }
    }
    return id;
}
static bool strayed(const Game *g, int id) {
    Point at = lanePoint(id, jobProgress(&g->p, ESCORT));
    return g->p.area != laneArea(id) || dist(g->p.x - at.x, g->p.z - at.z) > 9;
}
const Task *jobTask(const Game *g, int slot) {
    const Save *p = &g->p;
    int id = heldJob(p, slot);
    if (!id || jobReady(p, slot))
        return eastward(p) ? &toWardens : &toBoard;
    const Job *j = jobs + id;
    int progress = jobProgress(p, slot), step = 0;
    if (caught(p) && slot == HUNT)
        return j->step + 2;
    if (j->kind == GATHER && nearestSource(p, j->item) < 0)
        return &vico;
    if (j->kind == DELIVER || j->kind == LOOKOUT)
        step = jobStage(p, slot);
    else if (j->kind == ESCORT)
        step = strayed(g, id) ? progress ? 2 : 0 : 1;
    else if (id == SOFT_PRINTS || id == TWO_SOUNDS) {
        static const Task boots = GO("B   Dismount to draw");
        static const Task returnLater = {0, CRYPT_OUT, "Go upstairs and come back"};
        if (id == SOFT_PRINTS && p->area == FIELD && p->riding)
            return &boots;
        if (id == TWO_SOUNDS && p->area == CRYPT && patrolTarget(g) < 0)
            return &returnLater;
        step = progress;
    } else if (id == ROOK_CALL)
        step = p->area == TRAINING;
    else if (wolfJob(id))
        step = !g->labor.pack;
    return j->step + step;
}
// A job can start in one region and end in another. This is the region where
// its next step happens, and the needle finds the doors in between.
int workArea(const Game *g, int slot) {
    const Save *p = &g->p;
    int id = heldJob(p, slot);
    if (!id)
        return p->area;
    if (jobReady(p, slot))
        return sites[boardSite(p)].area;
    if (id == ROOK_CALL && p->area == TRAINING)
        return TRAINING;
    const Job *j = jobs + id;
    if (j->kind == GATHER)
        return j->item == STAIR_EEL ? MARCH : FIELD;
    return j->where[j->kind == DELIVER || j->kind == LOOKOUT ? jobStage(p, slot) : 0];
}
bool jobPoint(const Game *g, int slot, Point *to) {
    const Save *p = &g->p;
    int id = heldJob(p, slot);
    if (!id)
        return false;
    const Job *j = jobs + id;
    int progress = jobProgress(p, slot);
    if (jobReady(p, slot)) {
        const Site *board = sites + boardSite(p);
        *to = (Point){board->x, board->z};
    } else if (j->kind == GATHER) {
        int source = nearestSource(p, j->item);
        Site s = liveSite(g, source < 0 ? TRADER : source);
        *to = (Point){s.x, s.z};
    } else if (j->kind == ESCORT) {
        // Lead along the lane, just past her beak. The farm itself would pull
        // a traveler off across the field and leave the goose behind.
        *to = lanePoint(id, strayed(g, id) ? progress : progress + 6 * LANE_END / laneLength(id));
    } else if (id == SOFT_PRINTS) {
        *to = animalTrail(g, progress & 1 ? FOLD_LAMB : MEADOW_HARE);
    } else if (id == TWO_SOUNDS) {
        int n = patrolTarget(g);
        if (n < 0)
            return false;
        *to = (Point){g->enemy[n].x, g->enemy[n].z};
    } else if (id == ROOK_CALL || id == YARD_CALL) {
        const Site *s = sites + jobTask(g, slot)->site;
        *to = (Point){s->x, s->z};
    } else if (j->kind == HUNT && caught(p)) {
        *to = j->stop[0];
    } else if (j->kind == HUNT) {
        int n = firstWolf(p) + (wolvesGone(p) & 1);
        *to = (Point){g->enemy[n].x, g->enemy[n].z};
    } else
        *to = j->stop[jobStage(p, slot)];
    return true;
}

static void walkGoose(Game *g) {
    Save *p = &g->p;
    Labor *w = &g->labor;
    int id = heldJob(p, ESCORT);
    if (!id || laneArea(id) != p->area)
        return;
    if (w->goosing != id) {
        w->goosing = id;
        w->travel = jobProgress(p, ESCORT);
        w->goose = lanePoint(id, w->travel);
        Point next = lanePoint(id, w->travel + 9);
        w->yaw = atan2f(next.x - w->goose.x, next.z - w->goose.z);
        w->phase = w->pace = 0;
    }
    float dx = p->x - w->goose.x, dz = p->z - w->goose.z, gap = dist(dx, dz), speed = 0;
    float aim = atan2f(dx, dz);
    if (!jobReady(p, ESCORT) && gap < 9 && !g->gait.gliding) {
        Point next = lanePoint(id, w->travel + 9);
        aim = atan2f(next.x - w->goose.x, next.z - w->goose.z);
        float ahead = dx * sinf(aim) + dz * cosf(aim);
        // She likes to be a few steps in front, where she can be watched, and
        // looks back when nobody follows. Leave her room to pass on the lane.
        if (gap > .9f || ahead < 0)
            speed = clamp(g->gait.speed + .8f * (ahead + 2.6f), 0, 7) * clamp((9 - gap) * .7f, 0, 1);
        if (speed < .2f) {
            speed = 0;
            aim = atan2f(dx, dz);
        }
    }
    if (speed > 0) {
        int before = jobProgress(p, ESCORT);
        w->travel = fminf(LANE_END, w->travel + speed * DT * LANE_END / laneLength(id));
        int now = (int)w->travel;
        // Close enough is home, or somebody waiting on the very last step
        // would hold her there for ever.
        if ((LANE_END - w->travel) * laneLength(id) < 1.5f * LANE_END)
            now = LANE_END;
        if (now != before)
            setProgress(p, ESCORT, now);
        Point at = lanePoint(id, w->travel);
        w->phase = fmodf(w->phase + 5.4f * dist(at.x - w->goose.x, at.z - w->goose.z), 2 * PI);
        w->goose = at;
        if (now == LANE_END) {
            note(g, eastward(p) ? "Home safe!   Collect your pay at Owlhold"
                             : "Home safe!   Collect your pay at the bell");
            g->sound = CHIME;
            g->save = 1;
        } else if (before / 250 != now / 250)
            g->save = 1;
    }
    w->pace += .15f * (clamp(speed / 3.2f, 0, 1) - w->pace);
    if (gap < 24)
        w->yaw = remainderf(w->yaw + clamp(remainderf(aim - w->yaw, 2 * PI), -.09f, .09f), 2 * PI);
}

// One stop at a time. Walking there on foot, on Rowan or down from a glide
// all count, but a leap over the marker does not.
static void reachStop(Game *g, int slot) {
    Save *p = &g->p;
    int id = heldJob(p, slot);
    if (!id || jobReady(p, slot))
        return;
    const Job *j = jobs + id;
    int progress = jobProgress(p, slot), stage = jobStage(p, slot), method = jobMethod(id);
    if (j->where[stage] != p->area || method == MENDING || (method == FINDING && !stage))
        return;
    Point at = j->stop[stage];
    if (method == FINDING && dist(g->labor.pal.x - at.x, g->labor.pal.z - at.z) > 5)
        return; // Both of you
    bool here = dist(p->x - at.x, p->z - at.z) < (slot == LOOKOUT ? 3 : 2.3f) && g->y < .4f &&
                !g->gait.gliding && !g->gait.over;
    if (slot == LOOKOUT && method != FINDING) {
        g->labor.looking = here ? g->labor.looking + 1 : 0;
        if (g->labor.looking < LOOK_TICKS)
            return;
        g->labor.looking = 0;
    } else if (!here)
        return;
    setProgress(p, slot, progress + 1);
    if (slot == DELIVER)
        g->labor.spill = 0;
    note(g, method == WITNESSING ? commissionAt(id)->clue[jobVariant(p, slot)][stage] : j->done[stage]);
    g->sound = CHIME;
    g->save = 1;
}

bool fullHands(const Game *g) {
    return g->page == PLAY && jobMethod(heldJob(&g->p, DELIVER)) == CAREFUL && jobStage(&g->p, DELIVER) == 1 &&
           !g->p.riding && !g->y && !g->gait.gliding && !g->dodge && !g->attack && !g->shield && !g->fight.conflict && !drawing(g);
}
// Walk and it's fine. A few running steps are fine too, if you walk after.
static void carryStep(Game *g) {
    Save *p = &g->p;
    Labor *w = &g->labor;
    if (jobMethod(heldJob(p, DELIVER)) != CAREFUL || jobStage(p, DELIVER) != 1) {
        w->spill = 0;
        return;
    }
    float hurry = g->gait.gliding || g->gait.over || g->y > .4f ? 1.1f
                  : g->dodge ? 1.6f : .22f * fmaxf(0, g->gait.speed - 5);
    w->spill = clamp(w->spill + (hurry > 0 ? hurry : -.1f), 0, 100);
    if (w->spill < 100)
        return;
    w->spill = 0;
    setProgress(p, DELIVER, 0);
    note(g, "Oh dear   /   Go back for another");
    g->sound = SPLASH;
    g->save = 1;
}
float mendMark(const Game *g) {
    static const float marks[] = {.7f, .52f, .84f};
    return marks[(jobStage(&g->p, DELIVER) + jobVariant(&g->p, DELIVER)) % COUNT(marks)];
}
float mendRoom(const Game *g) {
    return g->opt.assist ? .17f : .11f;
}
// Hold L1 to lift. It goes up, and if nobody lets go it comes down again.
static void mendStep(Game *g, Cmd c) {
    Save *p = &g->p;
    Labor *w = &g->labor;
    int id = heldJob(p, DELIVER), stage = jobStage(p, DELIVER);
    const Job *j = jobAt(id);
    if (jobMethod(id) != MENDING || jobReady(p, DELIVER) || j->where[stage] != p->area ||
        dist(p->x - j->stop[stage].x, p->z - j->stop[stage].z) > 2.3f || g->y > .4f ||
        g->gait.gliding || p->riding || g->fight.conflict) {
        w->hoist = w->good = 0;
        w->lift = 0;
        return;
    }
    if (c.held & L) {
        int round = 210 - 20 * stage;
        w->hoist++;
        w->lift = .5f - .5f * cosf(w->hoist * 2 * PI / round);
        return;
    }
    if (!w->hoist)
        return;
    bool level = w->hoist > 12 && fabsf(w->lift - mendMark(g)) < mendRoom(g);
    bool low = w->lift < mendMark(g);
    w->hoist = 0;
    w->lift = 0;
    if (!level) {
        note(g, low ? "Too soon   /   A bit higher" : "Too high   /   Let go sooner");
        g->sound = WOOD_LOW;
        return;
    }
    if (++w->good < 2) {
        note(g, "One end's in   /   Now the other");
        g->sound = WOOD_HIGH;
        return;
    }
    w->good = 0;
    setProgress(p, DELIVER, stage + 1);
    note(g, j->done[stage]);
    g->sound = CHIME;
    g->save = 1;
}
bool lostNear(const Game *g, Point *at, float *distance) {
    const Save *p = &g->p;
    int id = heldJob(p, LOOKOUT);
    if (jobMethod(id) != FINDING || jobStage(p, LOOKOUT) || jobs[id].where[0] != p->area)
        return false;
    *at = commissionAt(id)->hide[jobVariant(p, LOOKOUT)];
    *distance = dist(p->x - at->x, p->z - at->z);
    return *distance < 46;
}
static void findStep(Game *g) {
    Save *p = &g->p;
    Labor *w = &g->labor;
    int id = heldJob(p, LOOKOUT);
    if (jobMethod(id) != FINDING || jobReady(p, LOOKOUT))
        return;
    Point at;
    float d;
    if (!jobStage(p, LOOKOUT)) {
        if (!lostNear(g, &at, &d))
            return;
        // Quicker as you get closer, for anybody who'd rather not look.
        if (g->tick % (24 + (int)(d * 3.2f)) == 0 && !g->sound)
            g->sound = id == BELL_LAMB ? TONE_TOP : TONE_HIGH;
        w->pal = at;
        w->palArea = p->area;
        w->palYaw = atan2f(p->x - at.x, p->z - at.z);
        w->palPace = 0;
        if (d > 2.6f || g->y > .4f || g->gait.gliding || g->gait.over)
            return;
        setProgress(p, LOOKOUT, 1);
        note(g, jobs[id].done[0]);
        g->sound = CHIME;
        g->save = 1;
        return;
    }
    // A place you've only just walked into, or a reload.
    if (w->palArea != p->area || dist(p->x - w->pal.x, p->z - w->pal.z) > 26) {
        w->palArea = p->area;
        w->pal = (Point){p->x, p->z};
    }
    float dx = p->x - w->pal.x, dz = p->z - w->pal.z, gap = dist(dx, dz);
    float speed = gap > 1.9f ? clamp((gap - 1.4f) * 2.2f, 0, 9) : 0;
    if (gap > .2f)
        w->palYaw = remainderf(w->palYaw + clamp(remainderf(atan2f(dx, dz) - w->palYaw, 2 * PI), -.12f, .12f), 2 * PI);
    if (speed > 0) {
        w->pal.x += dx / gap * speed * DT;
        w->pal.z += dz / gap * speed * DT;
        w->palPhase = fmodf(w->palPhase + 5.4f * speed * DT, 2 * PI);
    }
    w->palPace += .15f * (clamp(speed / 3.2f, 0, 1) - w->palPace);
}
static void helpStep(Game *g) {
    Save *p = &g->p;
    int id = heldJob(p, HUNT);
    if (!caught(p) || p->area != jobs[id].where[0] || g->fight.conflict || g->y > .4f || g->gait.gliding ||
        dist(p->x - jobs[id].stop[0].x, p->z - jobs[id].stop[0].z) > 2.3f)
        return;
    setProgress(p, HUNT, jobGoal(id));
    note(g, id == OLD_NET ? "She's out   /   She's going to Dot" : "He's down   /   He's shaking your hand");
    g->sound = CHIME;
    g->save = 1;
}

void workStep(Game *g, Cmd c) {
    carryStep(g);
    mendStep(g, c);
    findStep(g);
    helpStep(g);
    // Every stop knows which place it's in, so these two work anywhere.
    reachStop(g, DELIVER);
    reachStop(g, LOOKOUT);
    if (g->p.area != FIELD && !eastward(&g->p))
        return;
    walkGoose(g);
    // A pack never appears around somebody already standing in its den.
    int id = heldJob(&g->p, HUNT);
    if (wolfJob(id) && !g->labor.pack && !jobReady(&g->p, HUNT) && !caught(&g->p)) {
        const Encounter *den = encounters + firstWolf(&g->p);
        if (den->area != g->p.area || dist(g->p.x - den->x, g->p.z - den->z) > 26)
            callPack(g);
    }
}

void jobStatus(const Game *g, int slot, char *line, int size) {
    const Save *p = &g->p;
    int id = heldJob(p, slot), progress = jobProgress(p, slot);
    static const char *const kinds[] = {[SORTING] = "Choose what to take", [CAREFUL] = "Careful carrying",
        [MENDING] = "Mending   /   Hold L1", [WITNESSING] = "Look, then say who", [FINDING] = "Somebody's lost",
        [TROUBLE] = "Danger   /   Bring a weapon"};
    if (!id) {
        int offer = shownJob(p, slot);
        const Commission *c = commissionAt(offer);
        if (c) {
            static const char *const ranks[] = {"", "Lamp Warden", "Road Warden", "Thorn Warden", "Captain"};
            snprintf(line, size, c->rank ? "%s   /   %s" : "%s%s", c->rank ? ranks[c->rank] : "", kinds[c->method]);
            return;
        }
        snprintf(line, size, "%s", offer == ROOK_CALL ? "Veteran   /   Tin Parade"
                                   : offer == YARD_CALL ? "Bridge or bout   /   West yard"
                                   : offer == TWO_SOUNDS ? "Danger   /   Low Crypt"
                                   : offer == SOFT_PRINTS ? "Peaceful   /   Hold L1 to draw"
                                   : needsWeapon(offer) ? "Action   /   Bring a weapon" : "Peaceful work");
        return;
    }
    const Job *j = jobs + id;
    if (jobReady(p, slot))
        snprintf(line, size, atBellBoard(g) ? jobMethod(id) == WITNESSING ? "Who was it?" : "Ready to pay" : eastward(p) ? "Done   /   Pay is at Owlhold"
                                                              : "Done   /   Pay is at the bell");
    else if (j->kind == GATHER)
        snprintf(line, size, "%s   %d / %d", j->item > CROP_GOODS ? crops[j->item - CROP_GOODS].name : item(j->item)->name,
                 jobGoods(p, j->item), j->count);
    else if (j->kind == ESCORT)
        snprintf(line, size, progress ? "%d%% of the way home" : "Waiting on the road",
                 progress * 100 / LANE_END);
    else if (id == ROOK_CALL || id == YARD_CALL)
        snprintf(line, size, "%s", id == ROOK_CALL ? "Choose the Grand Rook at the drum" : "Choose Two at once at the post");
    else if (id == SOFT_PRINTS || id == TWO_SOUNDS)
        snprintf(line, size, "%d / 2 %s", __builtin_popcount(progress), id == SOFT_PRINTS ? "pictures for Ivi" : "on patrol");
    else if (caught(p) && slot == HUNT)
        snprintf(line, size, "The wolves have gone");
    else if (j->kind == HUNT)
        snprintf(line, size, "%d / %d wolves gone", __builtin_popcount(progress), jobMethod(id) == TROUBLE && j->count >= 0 ? 4 : WOLVES);
    else if (jobMethod(id) == SORTING)
        snprintf(line, size, "You're taking   %s", commissionAt(id)->answer[jobAnswer(p, slot) - 1]);
    else if (jobMethod(id) && jobMethod(id) != MENDING && jobMethod(id) != WITNESSING)
        snprintf(line, size, "%s", kinds[jobMethod(id)]);
    else
        snprintf(line, size, "Stop   %d / %d", jobStage(p, slot), j->count);
}

void jobInput(Game *g, unsigned h) {
    QuestList *list = &g->index;
    Save *p = &g->p;
    int slot = list->slip;
    if (list->choosing) {
        if (h & (UP | DOWN | L | R | LEFT | RIGHT)) {
            list->answer = 1 + (list->answer - 1 + (h & (UP | L | LEFT) ? REPLIES - 1 : 1)) % REPLIES;
            g->sound = RUSTLE;
            return;
        }
        if (h & (B | X | Y)) {
            list->choosing = list->answer = 0;
            g->sound = RUSTLE;
            return;
        }
        if (!(h & A))
            return;
        int id = heldJob(p, slot), chosen = list->answer;
        const char *why = jobProblem(g, slot);
        if (why)
            note(g, why);
        else if (!id && acceptJob(g, slot)) {
            note(g, "The needle knows the way");
            g->sound = CHIME;
        } else if (id) {
            bool good = goodAnswer(p, slot, id, chosen);
            if (finishJob(g, slot)) {
                list->reply = id;
                list->wrong = !good;
                g->notice = 0;
                g->sound = good ? CHIME : RUSTLE;
            }
        }
        list->choosing = list->answer = 0;
        return;
    }
    if (h & Y) {
        list->work = false;
        list->reply = list->letGo = 0;
        g->notice = 0;
        g->sound = RUSTLE;
        return;
    }
    if (h & (UP | DOWN | L | R | LEFT | RIGHT)) {
        int d = h & (UP | L | LEFT) ? JOB_SLOTS - 1 : 1;
        list->slip = (slot + d) % JOB_SLOTS;
        list->reply = list->letGo = 0;
        g->notice = 0;
        g->sound = RUSTLE;
        return;
    }
    if ((h & X) && heldJob(p, slot)) {
        // Ask once. The second X takes the slip off your list.
        if (!list->letGo) {
            list->letGo = 1;
            g->notice = 0;
            g->sound = UI;
            return;
        }
        dropJob(g, slot);
        list->letGo = 0;
        note(g, "Back on the board");
        g->sound = RUSTLE;
        return;
    }
    if ((h & X) && !list->reply && otherSlip(g, slot)) {
        g->notice = 0;
        g->sound = RUSTLE;
        return;
    }
    if (!(h & A))
        return;
    list->letGo = 0;
    int id = heldJob(p, slot);
    if (list->reply) {
        // Show the next offer before allowing A to sign for it.
        list->reply = 0;
        g->notice = 0;
        g->sound = RUSTLE;
        return;
    }
    if (!jobProblem(g, slot) && (id ? jobMethod(id) == WITNESSING && jobReady(p, slot)
                                    : jobMethod(offeredJob(p, slot)) == SORTING)) {
        list->choosing = list->answer = 1;
        g->notice = 0;
        g->sound = RUSTLE;
        return;
    }
    if (!id) {
        const char *why = jobProblem(g, slot);
        if (why)
            note(g, why);
        else if (acceptJob(g, slot)) {
            note(g, "The needle knows the way");
            g->sound = CHIME;
        }
    } else if (jobReady(p, slot) && atBellBoard(g)) {
        const char *why = jobProblem(g, slot);
        if (why)
            note(g, why);
        else {
            bool good = goodAnswer(p, slot, id, jobAnswer(p, slot));
            if (!finishJob(g, slot))
                return;
            list->reply = id;
            list->wrong = !good;
            g->notice = 0;
            g->sound = CHIME;
        }
    } else {
        followJob(g, slot);
        g->mapChapter = 0;
        g->bookTab = QUESTS;
        g->row = 0;
        g->notice = 0;
        g->page = MAP;
        g->regionChart = g->peopleChart = false;
        if (!showJourney(g))
            g->page = PLAY;
        g->sound = RUSTLE;
    }
}
