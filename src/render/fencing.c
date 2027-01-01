#include "humanoid.h"
#if defined(__APPLE__)
#include "DFPoseClock.h"
#ifdef DF_IOS_PORT
#include "DFStride.h"
#endif
#endif

// Keys are at simulation ticks. The palm positions, shoulder turn, forward
// lean and lowering of the hips lead the orientation of the weapon.
typedef struct {
    int tick;
    GuardPose pose;
} Key;
#define IDLE {{.426, .866, .214}, {-.36, .72, .104}, -.04, 0, 0, .445, .468, -1.218, 0}
#define ASH {{.36, .72, .104}, {-.391, .904, .236}, .06, 0, 0, -.169, .01, .399, 0}
#define RILL {{.432, .96, .217}, {-.36, .72, .104}, -.06, 0, 0, 0, .096, -.189, 0}
// clang-format off
static const Key crosscut[] = {
    {0, IDLE},
    {5, {{.59,1.334,.124},{-.281,1.008,.51}, .61,-.095,.053, 1.93,-.714,-.468,0}},
    {7, {{.61,1.276,.367},{-.51,.862,.273}, .19,.057,.081, 1.112,-.204,-.316,0}},
    {9, {{.246,1.17,.649},{-.618,.963,-.179}, -.338,.186,.14, -.112,.026,-.25,0}},
    {12,{{-.208,.942,.469},{-.36,1.08,-.486}, -.967,.269,.147,-1.42,.244,-.2,0}},
    {16,{{-.154,.924,.42},{-.338,.847,-.328},-.621,.14,.095,-1.562,.365,-.8,0}},
    {22,IDLE}
};
static const Key backhand[] = {
    {0,IDLE},
    {4, {{-.123,.862,.456},{-.41,1.004,-.279},-.687,.224,.129,-1.675,.411,.416,0}},
    {6, {{-.067,.914,.591},{-.452,.918,-.261},-.549,.186,.117,-1.063,.216,.521,0}},
    {8, {{.228,1.101,.592},{-.62,.93,-.064},-.164,.122,.096,.014,-.287,.543,0}},
    {11,{{.683,1.341,.186},{-.388,.916,.356},.543,-.125,.041,1.463,-.732,.434,0}},
    {14,{{.612,1.303,.102},{-.352,.796,.319},.51,-.096,.012,1.863,-.87,-.226,0}},
    {19,IDLE}
};
static const Key overhead[] = {
    {0,IDLE},
    {6, {{.558,1.56,.194},{-.392,1.083,.374}, .452,-.092,.068,1.01,-1.596,-1.081,0}},
    {10,{{.37,1.728,.115},{-.472,1.344,.312}, .395,-.206,.057,.496,-2.224,-1.328,.5}},
    {12,{{.287,1.496,.507},{-.572,1.011,.03}, .154,.101,.119,.198,-1.12,-1.256,.74}},
    {14,{{.213,.819,.603},{-.58,.892,-.261},-.342,.432,.197,-.038,.255,-1.41,1}},
    {17,{{.185,.652,.59},{-.444,1.021,-.396},-.502,.556,.226,-.146,.288,-1.381,.37}},
    {22,{{.312,.73,.493},{-.44,.834,-.13},-.23,.266,.136,.051,.268,-1.206,0}},
    {29,IDLE}
};
// Draw over the shoulder, extend the leading leg, cut from high right
// to low left as the foot sets, then carry the edge clear of the boots.
static const Key kestrel[] = {
    {0,IDLE},
    {4,{{.62,1.161,.198},{-.411,1.227,.442},.251,-.032,.067,1.56,-.181,-.67,0}},
    {8,{{.596,1.51,-.142},{-.187,1.537,.529},.766,-.128,.081,1.733,-.741,-.949,.61}},
    {11,{{.556,1.613,-.124},{-.221,1.512,.542},.752,-.147,.061,1.717,-1.061,-.93,1}},
    {14,{{.734,1.397,.198},{-.583,1.182,.267},.512,.141,.113,1.566,-.58,-.64,1}},
    {16,{{.605,1.15,.43},{-.648,.966,-.253},.19,.268,.176,1.18,-.059,-.672,1}},
    {18,{{.279,.928,.689},{-.541,1.012,-.451},-.423,.433,.243,.236,.082,-.442,1}},
    {21,{{-.188,.888,.511},{-.291,1.126,-.519},-.955,.369,.226,-1.13,.061,-.33,.79}},
    {24,{{-.265,1.028,.398},{-.212,1.184,-.483},-1.045,.3,.189,-1.816,-.289,-.41,.12}},
    {29,{{-.118,1.17,.496},{-.337,1.075,-.292},-.68,.165,.121,-1.046,-.879,-.746,0}},
    {34,{{.302,1.103,.489},{-.411,.819,.045},-.29,.065,.061,.019,-.786,-1.032,0}},
    {40,IDLE}
};
// The counter covers most of an arm span. Extend the thrust into its
// follow-through on iOS. Contact at tick five is still two thirds of
// the way from the loaded wrist to full extension.
#if defined(__APPLE__)
enum { REPLY_DRAW=1, REPLY_EXTEND=7 };
#else
enum { REPLY_DRAW=3, REPLY_EXTEND=6 };
#endif
static const Key reply[] = {
    {0,{{.565,.913,.167},{-.116,1.118,.479},.245,.034,.046, .858,.024,-.98,0}},
    {REPLY_DRAW,{{.622,1.094,-.06},{-.034,1.111,.516},.554,-.07,.109,.252,-.09,-.568,0}},
    {REPLY_EXTEND,{{.086,1.164,.776},{-.574,1.064,-.266},-.924,.286,.169,-.032,.045,-.14,1}},
    {10,{{.012,1.16,.794},{-.4,1.12,-.551},-.993,.325,.19,.035,.056,-.32,.46}},
    {15,{{.228,.931,.486},{-.49,.816,-.2},-.37,.13,.093,.222,.087,-.743,0}},
    {23,IDLE}
};
static const Key archery[] = {
    {0,ASH},
    {4,{{.357,1.377,.086},{-.259,1.106,.408},.368,-.03,.015,.108,.052,.373,0}},
    {7,{{.136,1.336,.331},{-.127,1.291,.539},.604,-.011,.049,-.023,.085,.187,.075}},
    {13,{{.176,1.398,.216},{.049,1.336,.708},.841,.013,.081,-.079,.031,.115,1}},
    {15,{{.176,1.398,.216},{.049,1.336,.708},.841,.013,.081,-.079,.031,.115,1}},
    {17,{{.366,1.379,-.061},{.028,1.328,.68},.993,-.042,.073,-.12,.116,.183,.02}},
    {20,{{.435,1.235,-.184},{-.151,1.285,.576},.764,-.064,.064,-.248,.145,.291,0}},
    {27,ASH}
};
// Keep the draw hand at the cheek and open the elbow along the string.
// Extra tension comes from the held trigger, including early releases.
static const Key sunstring[] = {
    {0,ASH},
    {4,{{.428,1.389,-.188},{-.308,1.158,.404},.354,-.033,.015,.171,.051,.318,0}},
    {7,{{.117,1.358,.317},{-.135,1.326,.557},.582,-.056,.066,.039,.012,.186,.081}},
    {11,{{.139,1.456,.283},{-.045,1.384,.645},.723,-.017,.093,-.073,.03,.126,.379}},
    {16,{{.154,1.463,.198},{.056,1.399,.707},.928,.031,.078,-.041,.018,-.026,.792}},
    {38,{{.154,1.463,.198},{.056,1.399,.707},.928,.031,.078,-.041,.018,-.026,.792}},
    {41,{{.382,1.413,-.116},{.021,1.387,.718},1.06,-.058,.069,-.249,.133,.09,.017}},
    {47,{{.409,1.234,-.167},{-.134,1.227,.548},.676,-.031,.038,-.276,.227,.163,0}},
    {56,ASH}
};
// Gather a loop with the staff above the right shoulder, open the free
// palm to stretch it, then throw. Recoil and flick the wrist on each beat.
static const Key weave[] = {
    {0,RILL},
    {4, {{.562,.981,.316},{-.178,.941,.352},.083,.096,.107,.478,.359,-.471,.21}},
    {9, {{.612,1.354,.201},{-.112,1.144,.477},.401,-.054,.144,.559,-.248,-.352,.67}},
    {13,{{.432,1.538,-.113},{.021,1.413,.583},.712,-.168,.071,.13,-.592,.193,.927}},
    {15,{{.354,1.481,.138},{-.054,1.298,.552},.37,-.072,.048,.007,-.026,.347,1}},
    {17,{{.241,1.395,.449},{-.424,1.217,.216},-.343,.105,.086,-.014,.841,.237,1}},
    {18,{{.211,1.323,.606},{-.577,1.143,-.01},-.631,.222,.128,-.008,1.084,.133,1}},
    {21,{{.246,1.193,.641},{-.584,.97,-.147},-.731,.296,.181,.031,1.261,.151,.53}},
    {25,{{.258,1.375,.516},{-.512,1.141,-.029},-.48,.136,.104,-.042,1.057,.141,.97}},
    {28,{{.327,1.198,.581},{-.63,.996,-.06},-.585,.217,.157,.092,1.267,.119,.64}},
    {32,{{.304,1.348,.512},{-.444,1.222,.192},-.313,.156,.093,.023,1.011,.157,.913}},
    {36,{{.357,1.188,.487},{-.561,1.11,.024},-.462,.211,.118,.177,1.289,.106,.47}},
    {41,{{.567,1.289,.341},{-.421,1.029,.186},-.171,.059,.091,.399,.693,-.214,.19}},
    {47,{{.683,1.129,.176},{-.23,.866,.271},.143,-.096,.031,.314,-.099,-.393,.041}},
    {56,RILL}
};
static const Key spark[] = {
    {0,RILL},
    {4, {{.602,1.192,.186},{-.148,1.029,.412},.334,-.076,.064,.538,-.184,-.409,.46}},
    {7, {{.541,1.351,-.056},{-.043,1.279,.526},.627,-.134,.093,.228,-.662,-.274,.897}},
    {9, {{.468,1.387,.071},{-.105,1.256,.539},.386,-.111,.064,.176,-.236,-.132,1}},
    {11,{{.327,1.299,.281},{-.362,1.136,.127},-.134,.041,.078,.057,.534,.014,1}},
    {13,{{.149,1.184,.482},{-.519,.965,-.171},-.578,.241,.117,-.068,1.303,.072,1}},
    {16,{{.124,1.112,.716},{-.588,1.027,-.107},-.742,.37,.159,-.086,1.511,-.099,.37}},
    {21,{{.323,1.086,.566},{-.431,.833,.034},-.362,.23,.105,.17,.733,-.152,0}},
    {30,RILL}
};
static const Key slip[] = {
    {0,IDLE},
    {3,{{.471,.788,.187},{-.261,1.181,.464}, .58,.335,.215,1.442,.227,-.745,0}},
    {6,{{.591,.919,-.006},{-.286,1.132,.42},.682,.286,.106,1.949,.314,.316,.38}},
    {8,{{.571,.784,.479},{-.557,.933,.157}, .116,.237,.121,.94,.336,.528,.56}},
    {10,{{.27,1.091,.748},{-.614,.826,-.211},-.436,.212,.091,.052,-.373,.72,1}},
    {13,{{-.098,1.537,.43},{-.443,.877,-.362},-.941,-.114,.037,-1.46,-1.197,.269,.74}},
    {16,{{-.121,1.428,.376},{-.42,.927,-.305},-.817,-.091,.058,-1.76,-1.106,-.114,.18}},
    {21,{{.273,1.094,.522},{-.456,.932,-.007},-.231,.132,.091,-.381,-.39,-.56,0}},
    {26,IDLE}
};
static const Key mend[] = {
    {0,RILL},
    {5,{{.542,.889,.14},{-.131,1.082,.46},.368,.061,.093,.555,.274,-.026,.24}},
    {12,{{.327,1.079,.521},{-.124,1.114,.428},.157,.091,.128,.038,-.178,.24,.86}},
    {17,{{.402,1.396,.243},{-.031,1.242,.254},.067,-.137,.047,.043,-.043,.316,1}},
    {20,{{.51,1.482,.134},{-.028,1.159,.302},-.131,-.149,0,.133,.045,.286,.96}},
    {27,{{.62,1.175,.109},{-.442,1.108,.424},-.236,-.077,.019,.383,.099,-.271,.464}},
    {38,RILL}
};
// The left palm rides the shaft a handspan below the right. Its world
// position is solved from the front grip after the shoulder turn.
#define BELL_IDLE {{.25,1.064,.395},{0,0,0}, .064,.068,.017, 1.982,-.889,-.19,0}
#define BELL_START \
    {0,BELL_IDLE}, \
    {5,{{.364,1.018,.326},{0,0,0},.258,.163,.067,1.794,-.504,-.38,0}}, \
    {10,{{.498,1.306,.168},{0,0,0},.706,.025,.102,2.164,-.709,-.887,.12}}
static const Key swing[] = {
    BELL_START,
    {12,{{.525,1.354,.229},{0,0,0},.69,.018,.089,2.059,-.531,-1.061,.23}},
    {14,{{.566,1.207,.435},{0,0,0},.362,.121,.108,1.394,-.204,-1.479,.48}},
    {17,{{.123,1.065,.618},{0,0,0},-.371,.27,.169,-.086,.031,-1.57,.82}},
    {20,{{-.216,.984,.458},{0,0,0},-.921,.311,.15,-1.509,.042,-1.694,1}},
    {23,{{-.362,1.042,.325},{0,0,0},-1.126,.278,.118,-2.281,-.202,-1.836,.43}},
    {27,{{-.346,1.036,.434},{0,0,0},-.773,.181,.062,-1.781,-.135,-1.02,.03}},
    {32,{{.078,.934,.56},{0,0,0},-.315,.172,.071,.023,.086,-.218,0}},
    {37,BELL_IDLE}
};
static const Key tolling[] = {
    BELL_START,
    {15,{{.45,1.514,.199},{0,0,0},.696,-.1,.064,2.055,-1.137,-.543,.31}},
    {20,{{.203,1.628,.391},{0,0,0},.379,-.171,.022,.68,-1.654,-.192,.609}},
    {25,{{.061,1.638,.437},{0,0,0},.149,-.287,.043,.171,-2.018,-.093,.87}},
    {28,{{.081,1.658,.416},{0,0,0},.126,-.243,.035,.088,-1.97,-.028,1}},
    {30,{{.107,1.64,.364},{0,0,0},.097,-.061,.097,.067,-1.41,-.025,1}},
    {32,{{.113,1.219,.614},{0,0,0},-.131,.217,.158,-.029,-.585,.017,1}},
    {34,{{.064,.776,.539},{0,0,0},-.221,.586,.187,-.084,.284,0,1}},
    {37,{{.053,.843,.561},{0,0,0},-.239,.553,.18,-.083,.175,.01,.732}},
    {41,{{.048,.786,.536},{0,0,0},-.211,.579,.188,-.081,.291,0,.362}},
    {46,{{.128,.793,.539},{0,0,0},-.144,.404,.134,.165,.303,-.038,.081}},
    {53,{{.402,.896,.421},{0,0,0},.104,.184,.072,.954,.101,-.158,0}},
    {60,BELL_IDLE}
};
// Gather the free hand in front of the heart. The sword follows the
// outside shoulder low to high as the ball of the left foot turns.
static const Key sunwheel[] = {
    {0, {{.565,.913,.167},{-.116,1.118,.479},.245,.034,.046, .858,.024,-.98,0}},
    {5, {{.491,.996,-.189},{-.119,1.251,.474},.652,.118,.135,1.784,.449,-.664,0}},
    {8, {{.647,1.039,.151},{.007,1.185,.416},.37,.137,.141,1.605,.317,-.248,.18}},
    {11,{{.618,1.123,.381},{-.263,1.158,.389},-.137,.118,.078,1.029,.161,-.281,.58}},
    {15,{{.616,1.311,.383},{-.489,1.091,.105},-.252,.131,.018,1.022,.013,-.208,.82}},
    {20,{{.628,1.283,.395},{-.534,.928,-.026},-.297,.163,.014,1.014,-.133,-.169,1}},
    {24,{{.611,1.132,.371},{-.461,.868,-.146},-.331,.191,.082,1.036,.136,-.356,.94}},
    {27,{{.616,1.042,.382},{-.357,.992,-.308},-.404,.233,.151,1.025,.163,-.472,.77}},
    {31,{{.178,.839,.641},{-.564,.901,-.207},-.675,.291,.187,-.093,.112,-.591,.47}},
    {35,{{-.131,.931,.437},{-.361,1.083,-.413},-.907,.163,.127,-1.42,-.138,-.489,.26}},
    {40,{{.109,.919,.534},{-.369,.864,-.088},-.454,.06,.058,-.603,.25,-.738,.12}},
    {44,IDLE}
};
// clang-format on

// Monotone cubic tangents keep the sword clear of the ground and let a
// contact or release key be passed at speed.
static float rate(float before, float after) {
    return before * after > 0 ? (2 * before * after) / (before + after) : 0;
}
typedef struct {
    float h, h0, h1, w, w0, w1;
} Curve;
static float tween(Curve k, float a, float b, float c, float d) {
    float m = (c - b) / k.h;
    return b + (c - b) * k.w + k.w0 * rate((b - a) / k.h0, m) + k.w1 * rate(m, (d - c) / k.h1);
}
GuardPose sampleStrike(int form, float t) {
    static const struct {
        const Key *keys;
        int count;
    } choices[] = {
        {crosscut, COUNT(crosscut)}, {backhand, COUNT(backhand)},   {overhead, COUNT(overhead)},
        {reply, COUNT(reply)},       {archery, COUNT(archery)},     {spark, COUNT(spark)},
        {slip, COUNT(slip)},         {mend, COUNT(mend)},           {swing, COUNT(swing)},
        {tolling, COUNT(tolling)},   {sunstring, COUNT(sunstring)}, {sunwheel, COUNT(sunwheel)},
        {weave, COUNT(weave)},       {kestrel, COUNT(kestrel)},   {spark, COUNT(spark)},
        {mend, COUNT(mend)},         {mend, COUNT(mend)}};
    _Static_assert(COUNT(choices) == FORMS, "one key set for each move");
    const Key *keys = choices[form].keys;
    int n = choices[form].count, i = 0;
    if (t <= 0)
        return keys[0].pose;
    if (t >= keys[n - 1].tick)
        return keys[n - 1].pose;
    while (keys[i + 1].tick < t)
        i++;
    const Key *b = keys + i, *a = i ? b - 1 : b, *c = b + 1, *d = i + 2 < n ? c + 1 : c;
    float h = c->tick - b->tick, u = (t - b->tick) / h;
    Curve k = {h,
               fmaxf(1, b->tick - a->tick),
               fmaxf(1, d->tick - c->tick),
               u * u * (3 - 2 * u),
               h * u * (1 - u) * (1 - u),
               h * u * u * (u - 1)};
#define CHANNEL(field) tween(k, a->pose.field, b->pose.field, c->pose.field, d->pose.field)
    GuardPose result = {{CHANNEL(right.x), CHANNEL(right.y), CHANNEL(right.z)},
                        {CHANNEL(left.x), CHANNEL(left.y), CHANNEL(left.z)},
                        CHANNEL(turn),
                        CHANNEL(lean),
                        CHANNEL(sink),
                        CHANNEL(yaw),
                        CHANNEL(bend),
                        CHANNEL(roll),
                        CHANNEL(charge)};
#undef CHANNEL
    return result;
}

static float ease(float u) {
    u = clamp(u, 0, 1);
    return u * u * (3 - 2 * u);
}

static GuardPose blend(GuardPose a, GuardPose b, float w) {
#define MIX(key) a.key + w *(b.key - a.key)
    return (GuardPose){{MIX(right.x), MIX(right.y), MIX(right.z)},
                       {MIX(left.x), MIX(left.y), MIX(left.z)},
                       MIX(turn),
                       MIX(lean),
                       MIX(sink),
                       MIX(yaw),
                       MIX(bend),
                       MIX(roll),
                       MIX(charge)};
#undef MIX
}

// Keep the tip on the side where the cut ended while the player decides
// what to do next. Ease home before the last few ticks of the input window.
static float poised(int remaining) {
    return ease((remaining - 3.f) / (CHAIN_TICKS - 9));
}

void carryWeapon(Pose *p, const Game *g) {
    // No combat in a house. Leave the wrist clasp visible, including on
    // Continue, when the saved loadout has already primed the hand.
    if (g->p.area == DRAGON_HOUSE || (g->page == PLAY && (g->p.area == HOME || g->p.area == INN)))
        return;
    const Sequence *a = &g->fight.action;
    p->form = a->form;
    if (p->form == STARWEAVE && g->attack)
        p->stars = &a->stars;
    p->released = a->released;
    p->clearNote = a->clearNote;
    p->dive = a->dive;
    p->age = forms[p->form].duration - g->attack;
#if defined(__APPLE__)
    if (g->page == PLAY && g->attack) p->age -= appleDisplay.strikeBack;
    if (g->page == MOVES && g->attack) p->age = renderLesson(g);
#endif
    p->tension = p->form == SUNSTRING && g->attack
                     ? a->tension / (float)STRING_POWER * clamp((TAUT + 4 - p->age) / 3.f, 0, 1)
                     : 0;
#if defined(__APPLE__)
    const Game *prior=dfPriorPlay(g);
    float back=prior ? appleDisplay.poseBack : 0;
    if (prior && prior->attack && g->attack && p->form==SUNSTRING &&
        prior->fight.action.form==SUNSTRING) {
        float tension=a->tension+(prior->fight.action.tension-a->tension)*back;
        p->tension=tension/STRING_POWER*clamp((TAUT+4-p->age)/3.f,0,1);
    }
    if (g->page==MOVES && g->attack && p->form==SUNSTRING)
        p->tension = clamp((p->age-NOCKED)/(float)STRING_POWER,0,1)*clamp((TAUT+4-p->age)/3.f,0,1);
#endif
    p->weapon = g->attack ? g->attackId : g->p.weapon;
#if defined(__APPLE__)
    float brace=g->fight.brace;
    if (prior && !g->attack && !g->dodge) brace+=(prior->fight.brace-brace)*back;
    p->brace=ease(brace/BRACE_TICKS);
    p->guardTransfer=dfGuardTransfer(g,&p->closeGuard);
#else
    p->brace = ease((float)g->fight.brace / BRACE_TICKS);
#endif
    p->guard = p->brace > 0;
    p->trail = ease(g->gait.trail);
    p->fisher = g->p.signals == KINGFISHER;
    p->mirror = mirrorShield(&g->p);
    p->fitting = swordGrip(&g->p);
    p->limb = bowLimb(&g->p);
    p->firefly = fireflyBow(&g->p);
    p->grips = gripsOn(&g->p);
    p->parrying = g->fight.parry > 0;
    if (p->guard && hostile(g, g->fight.focus)) {
        const Enemy *e = &g->enemy[g->fight.focus];
        float d = dist(e->x - g->p.x, e->z - g->p.z);
        p->closeGuard = ease((6.25f - d) * .32f);
    }
    p->ready = a->poised && p->weapon == SWORD ? poised(a->window) : 0;
    p->link = poised(a->fromWindow);
    p->gather = ease((CHAIN_TICKS + 7.f - a->window) / 11);
    p->previous = ease((CHAIN_TICKS + 7.f - a->fromWindow) / 11);
    p->attacking = g->attack || p->ready > 0;
    const Handling *h = &g->fight.hand;
#if defined(__APPLE__)
    float length=h->length, recovery=h->recovery;
    if (prior && prior->fight.hand.id && h->id) {
        const Handling *was=&prior->fight.hand;
        if (was->id==h->id) {
            length+=(was->length-length)*back;
            if (was->recovery==h->recovery+1) recovery+=back;
            else if (prior->attack && h->recovery && h->form==prior->fight.action.form)
                recovery+=(FOLLOW_THROUGH-recovery)*back;
        } else {
            // Unfold through a single closed clasp, even when the hand
            // changes tools in the middle of a display interval.
            length=length*(1-back)-was->length*back;
            if (length<0) { h=was; length=-length; recovery=was->recovery; }
        }
    }
#endif
    p->other = holds(&g->p, h->id ? h->id : p->weapon);
    p->longwatch = (h->id ? h->id : p->weapon) == SWORD && longReady(&g->p);
    p->kept = g->fight.kept;
    if (h->id) {
        if (h->id != p->weapon) {
            p->attacking = false;
            p->ready = p->link = 0;
        }
        p->weapon = h->id;
#if defined(__APPLE__)
        p->fold=1-ease(length/UNFOLDED);
        p->recover=ease(recovery/FOLLOW_THROUGH);
#else
        p->fold = 1 - ease((float)h->length / UNFOLDED);
        p->recover = ease((float)h->recovery / FOLLOW_THROUGH);
#endif
        p->carryForm = h->form;
        p->carryAge = h->age;
    }
    // A glide borrows both hands. Fold the grip into its clasp as the
    // wings open, then draw straight from that pose into the dive.
    bool foldIntoDive = g->attack && a->form == KESTREL && p->age < 6;
    if (g->y > 0 && g->gait.spread > 0 && !p->guard && (!g->attack || foldIntoDive)) {
        p->wing = ease(g->gait.spread);
        p->fold = fmaxf(p->fold, ease(g->gait.spread * 2.056f));
        p->ready = p->link = p->recover = 0;
        p->attacking = g->attack != 0;
    }
}

static GuardPose finish(int form, float u) {
    // Rotate the wrist into the reverse grip on the way down. On the
    // return, draw the elbow back and gather the blade over the shoulder.
    const GuardPose low = {{-.056f, .801f, .436f},
                           {-.358f, .803f, -.131f},
                           -.443f,
                           .053f,
                           .066f,
                           -1.302f,
                           .332f,
                           .236f,
                           0};
    const GuardPose high = {{.574f, 1.414f, .078f},
                            {-.366f, .91f, .233f},
                            .397f,
                            -.033f,
                            .045f,
                            1.406f,
                            -1.118f,
                            -.702f,
                            0};
    return form == SWEEP_OUT ? blend(crosscut[COUNT(crosscut) - 2].pose, low, u)
                             : blend(backhand[COUNT(backhand) - 2].pose, high, u);
}

// At your side when you walk: low, a little out, with the edge down. When you
// run, the arm goes back and the blade streams out behind, clear of the cape,
// the boots and the road.
static GuardPose carriedBlade(const Pose *p, GuardPose a, float swing, float effort) {
    GuardPose side = a, run = a;
    side.right.z -= .2f * swing;
    side.right.x += .052f * effort;
    side.right.y += .06f * effort - .05f * swing;
    side.yaw += .06f * effort + .09f * swing;
    // Lift the point as soon as the first foot comes forward.
    side.bend += .06f * swing - .165f * effort - .078f * clamp(4 * effort, 0, 1);
    side.roll -= .22f * effort - .1f * swing;
    run.right = (V){.529f, .853f + .03f * swing, -.113f - .11f * swing};
    run.left.y += .04f;
    run.yaw = 2.62f - .1f * swing;
    run.bend = .19f + .06f * swing;
    run.roll = -1.36f + .12f * swing;
#ifdef DF_IOS_PORT
    if (p->walk && !p->firstPerson && !p->attacking) {
        // Carry the hilt beside the hip. At a jog the point opens
        // away from the advancing boot. Tuck the elbow and let the
        // point follow the hips through a turn, edge still down.
        float pace=clamp(p->walk->effort,0,1);
        float arc=pace*pace;
        float turn=p->walk->turn;
        side.right.x=.426f+.029f*pace+.034f*fabsf(turn);
        side.right.y=.866f+.016f*p->breath+.036f*pace-.039f*swing;
        side.right.z=.214f-.049f*pace-.138f*swing;
        side.yaw=.445f+.418f*arc+.081f*swing-.42f*turn;
        side.yaw=fmaxf(.17f,side.yaw);
        side.bend=.468f+.016f*p->breath-.216f*pace-.05f*arc+.058f*swing+.17f*fabsf(turn);
        side.roll=-1.218f-.147f*pace+.116f*swing;
        run.right=(V){.48f,.922f+.036f*swing,-.079f-.084f*swing};
        run.yaw=2.745f-.128f*swing-.33f*turn;
        run.bend=.153f+.071f*swing;
    }
#endif
    float trail = p->trail;
#ifdef DF_IOS_PORT
    if (p->walk && !p->attacking) trail=p->walk->trail;
#endif
    a = blend(side, run, trail);
    // On the way round it swings out wide and low, not through your knees
    float across = sinf(PI * trail);
#ifdef DF_IOS_PORT
    if (p->walk && !p->attacking) {
        a.right.x += .037f * across;
        a.right.y += .019f * across;
    } else
#endif
        a.right.x += .09f * across;
    a.bend -= .1f * across;
    a.right.x += .072f * p->land;
    a.right.y += .087f * p->land;
    a.bend -= .11f * p->land;
    return a;
}

static GuardPose attackPose(Pose *p) {
    const Technique *move = forms + p->form;
    float t = p->age;
    GuardPose a = sampleStrike(p->form, t);
    float set = fminf(8, move->contact - 1);
    if (p->form == SUNSTRING) {
        float pull = p->tension;
        a.right.z -= .119f * pull;
        a.left.z += .042f * pull;
        a.turn += .14f * pull;
        a.charge += .208f * pull;
        p->nod += .098f * pull;
        p->lean -= .051f * pull;
        a.roll += .014f * p->breath * pull;
    }
    if (p->form == STARWEAVE) {
        float cast = ease(t / 13) * ease((WEAVE_LAND + 5 - t) / 14);
        p->tilt += .158f * cast;
        p->nod -= .153f * a.charge;
        p->roll += .21f * cast * clamp((t - 15) / 4.f, -1, 1);
        p->drape.z += .81f * cast;
        p->drape.x += .36f * sin(t * .43f) * cast;
    }
    if (p->form == SUNWHEEL) {
        float spin = ease((t - 6) / 6) * ease((36 - t) / 10);
        p->look -= 1.29f * spin;
        p->roll -= .218f * spin;
        p->tilt += .157f * spin;
        p->lift += .065f * spin;
        p->drape.x -= .851f * spin;
        p->drape.z += 1.362f * spin;
    }
    if (p->form == KESTREL) {
        float gather = ease(t / 7) * ease((17 - t) / 7);
        float slash = ease((t - 12) / 6) * ease((32 - t) / 10);
        p->lean *= 1 - .92f * ease(t / 5);
        p->roll += .263f * gather - .237f * slash;
        p->tilt -= .137f * gather - .095f * slash;
        p->drape.z += 1.141f * gather + .457f * slash;
        p->drape.x += .757f * gather - .837f * slash;
        p->nod += .109f * gather - .314f * slash;
        p->land *= .39f;
    }
    if (p->form == SLIPCUT) {
        p->spring = sinf(PI * clamp((t - 2) / 7, 0, 1));
        p->roll -= .244f * p->spring;
        p->lift += .219f * p->spring;
        p->nod -= .082f * p->spring;
    }
    if (p->form == SWING_BELL || (p->form == GREAT_TOLL && t < RAISE_MAUL)) {
        p->roll += (.164f * sinf(t * .254f) - .039f) * ease(t / 7) * ease((37 - t) / 8);
    } else if (p->form == GREAT_TOLL) {
        float impact = ease((t - 27) / 7) * ease((53 - t) / 13);
        p->nod += .264f * impact;
        p->roll -= .069f * impact;
        p->look += .126f * impact;
    }
    if (p->link && (p->form == SWEEP_BACK || p->form == SUNFALL)) {
        const Key *next = p->form == SWEEP_BACK ? backhand + 1 : overhead + 1;
        if (t < next->tick) {
            GuardPose last = finish(p->form == SWEEP_BACK ? SWEEP_OUT : SWEEP_BACK, p->previous);
            a = blend(a, blend(last, next->pose, ease(t / next->tick)), p->link);
        }
    }
    if (p->ready && t > (p->form == SWEEP_OUT ? 16 : 14))
        a = blend(a, finish(p->form, p->gather), p->ready);
    // Foot arrives before the cutting edge, stays fixed through contact
    // and only steps back when the shoulders have begun to unwind.
    float out = ease(t / set);
    float back = ease((move->duration - t) / fminf(9, move->duration - move->through - 2));
    if (p->form == SUNWHEEL) {
        p->plant = ease(t / 10) * ease((37 - t) / 10);
        return a;
    }
    p->plant = (out + p->link * (1 - out)) * (back + p->ready * (1 - back));
    return a;
}

static GuardPose raisedGuard(const Pose *p) {
    GuardPose high = reply[0].pose;
    // Keep the disk out to the side at range. In close quarters
    // turn the chest, cover the center and lower the back knee.
    float close = p->closeGuard;
    high.left.x = -.571f + .644f * close;
    high.left.z = .406f + .31f * close;
    high.left.y += .111f + .066f * close;
    high.turn += .609f * close;
    high.lean += .106f * close;
    high.sink += .112f * close;
    high.right.y += .071f * close;
    high.right.z -= .185f * close;
    high.bend -= .313f * close;
    high.left.y += .018f * p->breath;
    if (p->weapon == MAUL) {
        high.yaw = 1.216f;
        high.bend = -.884f;
        high.roll = -.271f;
    }
    if (p->weapon == STAFF)
        high.bend = .152f;
    return high;
}

void wield(Pose *p) {
    GuardPose a = p->weapon == MAUL    ? (GuardPose)BELL_IDLE
                  : p->weapon == BOW   ? (GuardPose)ASH
                  : p->weapon == STAFF ? (GuardPose)RILL
                                       : (GuardPose)IDLE;
    float step = armDrive(p);
    if (p->attacking) {
        a = attackPose(p);
        if (p->weapon == SWORD && p->trail > 0 && !p->firstPerson) // Straight from the run into the first cut
            a = blend(a, carriedBlade(p, (GuardPose)IDLE, 0, 0), p->trail);
        p->look *= .36f;
        p->lean *= .37f;
        p->turnSpeed *= .56f;
    } else if (p->guard) {
        GuardPose high = raisedGuard(p);
#ifdef DF_IOS_PORT
        if (p->walk && p->weapon==SWORD && !p->firstPerson) {
            // Meet the raised position from the current walking grip.
            // The forearm moves out around the ribcage through the lift.
            a=carriedBlade(p,a,step,p->stride);
            a=blend(a,high,p->brace);
            // liftShield interpolates the other hand in shoulder space.
            if (!p->fold && !p->recover) a.left=high.left;
        } else
#endif
            a = blend(a, high, p->brace);
        p->plant = p->brace;
    } else {
        // Carry tools clear of the advancing knee. A loaded arm has less
        // travel than a free one. Keep the two-handed maul across the chest.
        float weight = p->firstPerson ? .33f : 1;
        float swing = step * weight;
        float effort = p->stride * weight;
        a.right.y += .016f * p->breath;
        a.left.y -= .016f * p->breath;
        a.bend += .016f * p->breath;
        if (p->weapon == SWORD) {
            a = carriedBlade(p, a, swing, effort);
        } else if (p->weapon == BOW) {
            a.left.x -= .126f * effort;
            a.left.z += .181f * swing;
            a.left.y += .036f * effort + .085f * swing;
            a.roll += .227f * effort + .067f * swing;
        } else if (p->weapon == STAFF) {
            a.right.x += .131f * effort; // Clear of your boots
            a.right.z -= .096f * swing;
            a.right.y += .063f * effort - .073f * swing;
            a.bend -= .263f * effort + .094f * swing;
        } else {
            a.right.y += .044f * swing;
            a.turn += .086f * swing;
            a.yaw += .13f * swing;
        }
        if (p->soar) {
            a.right.x += .301f * p->soar;
            a.left.x -= .213f * p->soar;
            a.right.y += .382f * p->soar;
            a.left.y += .304f * p->soar;
            if (p->weapon == SWORD)
                a.bend -= .621f * p->soar * (1 - p->trail);
        }
        if (p->display) {
            // Lift the blade beside the face to read its edge, inlay and guard.
            if (p->weapon == SWORD) {
                a.right = (V){.446f, .911f, .32f};
                a.yaw = 1.011f;
                a.bend = -1.288f + .025f * p->breath;
                a.roll = -.626f;
            } else if (p->weapon == MAUL && p->other) {
                // Turn Gran Tottle's stamp toward the reader. Edge-on,
                // the round pan could pass for a second blade.
                a.right = (V){.35f, 1.033f, .357f};
                a.yaw = 1.573f;
                a.bend = -1.123f + .018f * p->breath;
                a.roll = -1.48f;
            } else if (p->weapon == MAUL) {
                a.right = (V){.402f, 1.076f, .349f};
                a.yaw = 1.573f;
                a.bend = -1.121f + .018f * p->breath;
                a.roll = .331f;
            } else if (p->weapon == BOW) {
                a.left = (V){-.462f, .951f, .242f};
                a.bend = .025f;
                a.roll = .146f;
                a.yaw = -.934f;
            } else {
                a.right = (V){.501f, 1.041f, .188f};
                a.bend = .019f;
            }
        }
        if (p->evading) {
            float t = p->evadeAge / EVADE_TICKS;
            float arc = sinf(PI * t), s = sinf(p->direction);
            a.right.y += (.313f + .07f * s) * arc;
            a.left.y += (.257f - .077f * s) * arc;
            a.right.x += .219f * arc;
            a.left.x -= .221f * arc;
            a.right.z -= .257f * arc * cosf(p->direction);
            a.left.z += .236f * arc;
            float held = p->weapon == SWORD ? 1 - p->trail : 1;
            a.yaw += .582f * arc * held;
            a.bend += (p->weapon == SWORD ? -.615f * held : .17f) * arc;
            a.roll -= s * .43f * arc;
        }
    }
    // Cant the long limb out past the shoulder. A slight lean lets the
    // viewer see the drawn string running back to the cheek.
    if (!p->firstPerson && p->weapon == BOW && p->attacking &&
        (p->form == DRAW_BOW || p->form == SUNSTRING)) {
        float v = p->plant;
        a.roll -= (p->form == SUNSTRING ? .402f : .815f) * v;
        a.left.x += (p->form == SUNSTRING ? .046f : .144f) * v;
        a.right.x += (p->form == SUNSTRING ? .032f : .141f) * v;
        a.right.y += .062f * v;
        a.turn += .16f * v;
        p->roll += .138f * v;
        p->look -= .131f * v;
    }
#if defined(__APPLE__)
    if (p->guardTransfer>0) {
        // An immediate counter retains the high shield and loaded back
        // knee through anticipation. Damage still uses the original keys.
        a=blend(a,raisedGuard(p),p->guardTransfer);
        p->plant+=(1-p->plant)*p->guardTransfer;
        p->brace=p->guardTransfer;
    }
#endif
    if (p->recover) {
        // Let the blade finish travelling as the shield rises, with
        // no delay to guard or dodge protection.
        GuardPose last = sampleStrike(p->carryForm, p->carryAge + .5f * (1 - p->recover));
        a = blend(a, last, p->recover);
        p->plant = fmaxf(p->plant, p->recover);
    }
    if (p->fold) {
        // Both palms meet over the brass clasps in the middle of the
        // exchange. The hand moving in takes over at that shared pose.
        GuardPose clasp = {{.207f, 1.058f, .372f},
                           {-.179f, 1.072f, .398f},
                           -.092f,
                           .105f,
                           .023f,
                           .17f,
                           -.096f,
                           -.38f,
                           0};
        if (p->wing > 0) {
            float w = ease(1.96f * p->wing);
            clasp.right = (V){.502f + .346f * w, 1.061f + .212f * w, .263f - .182f * w};
            clasp.left = clasp.right;
            clasp.left.x *= -1;
            clasp.turn = 0;
        }
        if (p->guard)
            clasp.left = a.left;
        a = blend(a, clasp, p->fold);
        a.roll += .416f * p->fold * (p->weapon == BOW ? 1 : -1);
    }
    if (p->weapon == MAUL) {
        float loose = fmaxf(p->fold, p->brace);
        V both = addV(a.right, scaleV(shaft(a), -MAUL_SPACING));
        a.left = addV(scaleV(both, 1 - loose), scaleV(a.left, loose));
    }
    p->turn += a.turn;
    p->lean += a.lean;
    p->lift -= a.sink;
    p->arms = a;
}
