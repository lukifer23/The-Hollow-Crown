#pragma once
#include <stdbool.h>

// Whatever the weather. Seven skies for Izzy's weather book, a hen who is never
// wrong, a snowman, and a musical box that knows every tune you've heard.
enum { SKY_SHOWER, SKY_BOW, SKY_RUMBLE, SKY_FOG, SKY_BLOW, SKY_VILLAGE_SNOW, SKY_PASS_SNOW, SKIES };
enum {
    MET_IZZY = 1 << SKIES,
    OWNS_UMBRELLA = 1 << 8,
    SHUT_UMBRELLA = 1 << 9, // Some people like getting wet
    SNOW_ROLLED = 10,       // Two bits: how much of a snowman there is today
    SNOWMEN = 12,           // Four bits: how many there have been
    SKIES_BITS = (1 << 16) - 1
};
enum { NEVER_YET = 99, FULL_SNOWMAN = 3, DANCERS = 5, TUNES_ENOUGH = 40 };
// What the valley has in mind, beyond its ordinary showers.
enum { DAY_SHOWERY, DAY_WINDY, DAY_SNOWY, DAY_FOGGY };
extern const char *const skyNames[SKIES];

// Every tune there is. The numbers are kept by the musical box, so new ones go
// on the end.
// clang-format off
#define TUNES(T) \
    T(TITLE, "The Crown in the Hill") T(FIELDS, "Morning in Hearthvale") T(ORCHARD, "Nine Hundred Apples") \
    T(FALLS, "The Wheel Goes Round") T(NIGHT, "One Owl, Awake") T(HEARTH, "Put the Kettle On") \
    T(HUSH, "Drip") T(CLOCK, "A Quarter Past Something") T(CHASE, "Run!") T(BOSS, "Something Large") \
    T(POST, "The Nine O'Clock Post") T(PARADE, "Left, Right, Left, Left") T(FLIGHT, "Nothing Under Your Feet") \
    T(WICK, "The Wood With the Lights On") T(BRANCHES, "Down the Big Root") T(WATCH, "Boots in a Stone Hall") \
    T(SKYWORKS, "Where They Wind the Sky") T(ECLIPSE, "Somebody Stood on the Sun") T(FAIR, "The Fair Under the Road") \
    T(EXCHANGE, "Hello, Who's Calling?") T(HOLD, "Brock's Knitting") T(MARCH, "Boats, Asleep") \
    T(CHOIR, "The River Sings Low") T(CRYPT, "Mind the Step") T(BRIAR, "The Hedge Is Behind You") \
    T(THORNWILD, "Seven Spoons in a Bush") T(COURT, "A King Made of Twigs") T(INN, "The Slow Boat and the Fast One") \
    T(EMBER, "Two Hammers") T(WORKINGS, "Dig, Dig, Stop") T(DEEP, "Big Quiet Water") T(DIM, "Who Turned That Off?") \
    T(COAST, "A Gull Stole My Lunch") T(LOOKING, "Not Your Reflection") T(CITY, "One More Hour") \
    T(VOICE, "He Asked Nicely") T(ARMORY, "Dong") T(ROUND, "Six Chairs") T(KING, "Good Morning, Your Majesty") \
    T(WINTER, "The Bad Winter") T(DAWN, "The First New Day") T(PASS, "Crunch, Crunch") T(SALT, "Salt in Your Sandwiches") \
    T(WILD, "Past the Last Fence") T(RAIN, "Tin Roof") T(SNOWDAY, "Nobody's Trodden on It Yet") T(TIPTOE, "Shh") \
    T(GULLY, "Eight Cousins and a Bucket") T(TREASURE, "Very Old, Very Shiny") T(COTTAGE, "These Are My Curtains") \
    T(NEIGHBOR, "Knock, Knock") T(VISITS, "Come In, Mind the Stairs") T(SCHOOL, "Ten Minutes Till Home Time") \
    T(PILLOW, "Do Not Wake") T(STARS, "The Long Glass") T(CAVES, "Plink") \
    T(ISLES, "Ten Is Next to Nine") T(CONCERT, "A Song for Everyone") T(FALLING, "Crunchy Side Up") \
    T(BLOSSOM, "Everything Is Out") T(OSIER, "Everybody Had a Boat") T(SNOWFAIR, "Up the Lane with a Lantern") \
    T(TEAPOT, "One Lump or Two") T(HALFWAY, "Six Sheep, Seven Sheep") T(KETTLE, "It's Bigger on the Inside") \
    T(DRIPS, "Nine Out of Ten") T(UPSIDE, "The Bottom of the Top") T(HICCUPS, "Hic") \
    T(PLAYTIME, "Five More Minutes") T(INDOORS, "Walk, Don't Run") T(COMEIN, "Come In at Once") \
    T(BACKWARD, "Goodbye, Hello") T(LANTERNS, "Six Lanterns") T(ONETWOTHREE, "One Two Three") \
    T(FORGOTTEN, "What Was I Going to Say?") T(REMEMBERED, "Oh! THAT!") T(BUNNYHOP, "Under the Rug") \
    T(HIDEANDSEEK, "Keep Very Still") T(HEREICOME, "Here I Come") T(SHHH, "Somebody Knows Something") \
    T(TIPTOP, "Lesson One Is Up") T(FASTONES, "The Fast Ones") T(LONGROAD, "As Far as the Light Goes") \
    T(WARMROCK, "Warm as Toast") T(SMALLCLASS, "Up, Fetch, and Mind the Curtains") \
    T(SITSTILL, "Sit Very Still") T(ROUNDWEGO, "All the Way Round") \
    T(FOLDED, "You Can't Fold Fog") T(CROSS, "Storm Riders") \
    T(ELEPHANTS, "After the Thunder") T(REEDLOFT, "The String at This End") \
    T(OFFDUTY, "No Deliveries Tonight") \
    T(HANDS, "At the Height of a Hand") T(SNAPLOCK, "Turn the Key Twice") \
    T(BARLEYKEY, "Two Teeth Short") T(CROSSSTEP, "The Other Foot") \
    T(WESTLIGHT, "A Square of Sun") T(ISEL, "Five Minutes to Next Year") T(MOONBOARD, "Take the Other End") T(PADDED, "Hare and Hounds") \
    T(PULL, "Never Two Ends") T(ONEBOOT, "A Shoe in My Pocket") \
    T(WEIGHER, "Down Sixteen, Back Nine") T(FOURTHSEAT, "Room Above the Line") \
    T(BELOWGLASS, "Down on a String") T(RATTLEFIN, "Three Broken Teeth") T(BACKTOSHOW, "Count Them Out") \
    T(SEEDGLASS, "Rain on the Inside") T(NAUTILUS, "On the Turn") T(WILLOWS, "One More Every Time") \
    T(BUTTONROW, "The Best Seat in the Street") \
    T(OFFING, "Four Places at Dinner") \
    T(MOTHBEND, "Someone Drawing in the Rain") \
    T(TAMBOUR, "Tongue of Bronze") \
    T(TWOGLOVES, "A Sun on the Thumb") \
    T(FREETICK, "A Minute of Our Own") \
    T(TIDEHOUSE, "A Door on Runners") \
    T(ALLHANDS, "Every Hand Aboard") \
    T(LONGSTRIDE, "Stride of the Pines") \
    T(TWOKEEPERS, "Keepers of the Verge") \
    T(ONEBEHIND, "One Tree Behind") \
    T(TWOENDS, "Somebody Answered") \
    T(PEARLEAF, "The Last Place") \
    T(LARKLOAF, "Warm Brick") \
    T(INWARD, "A Street Goes Dark") \
    T(REDWAX, "The Ridge Post") \
    T(GREYMILE, "White Flags") \
    T(HALFTEETH, "High and Low") \
    T(SILENTREED, "Eleven Days") \
    T(TONGUETIED, "A Knot in the Rope") \
    T(SUNONLEAD, "Sun on Lead") \
    T(READOUT, "Here") \
    T(MATCHSTICK, "Six Coals") \
    T(SECONDARM, "His Other Hand") \
    T(LINETENDER, "Warm Enough to Dry") \
    T(WAITABELL, "Wait One Bell") \
    T(ONEGLOVE, "The Hand Without a Glove") \
    T(THROUGHLEAD, "The Table from Below") \
    T(LINENPART, "Three Parts on a Drum") \
    T(KNUCKLES, "Seven Catches") \
    T(HOTCUP, "The Other Heel")
#define TUNE_ID(id, name) M_##id,
enum { TUNES(TUNE_ID) THEMES };
_Static_assert(THEMES <= 32 * TUNE_WORDS, "One bit for every tune");
#undef TUNE_ID
// clang-format on
extern const char *const tuneNames[THEMES];
// The day you've been having. None of it is saved.
enum { STEPS_KEPT = 36 };
typedef struct {
    int hop;             // Barometer has something to say
    float shake;         // The last rumble, dying away
    int steps, turn;     // Footprints, newest last
    float walked;
    float wasX, wasZ;
    struct {
        float x, z, yaw;
        int area;
    } step[STEPS_KEPT];
} Skies;
