#include "level.h"
#include "DFPanels.h"
#include "rig.h"
#include "friends.h"
#include "animal.h"

// A fitting room keeps the left pane free for the live model. The
// compact version still offers every tab, including while trying on gear.
void dfBookTabs(const Game *g,const char *const names[],const int icons[]) {
    bool mirror = outfitView(g) || packView(g);
    int x = mirror ? 268 : 17, pitch = mirror ? 72 : 121;
    if (mirror) touchBox(269,76,359,331,12,INK,248);
    else if (g->bookTab!=FRIENDS) dfPanelPaper(640);
    for (int i=0; i<BOOK_TABS; ++i, x+=pitch) {
        bool hot = i==g->bookTab;
        Color tint = hot ? GOLD : CREAM;
        touchBox(x+2,11,pitch-4,58,9,hot ? SELECTED : 0x1f344c,253);
        if (mirror) {
            icon(x+pitch/2-11,14,22,icons[i],hot ? GOLD : TEAL);
            drawText(-x-pitch/2,38,0,tint,names[i],pitch-10);
        } else {
            icon(x+9,27,25,icons[i],hot ? GOLD : TEAL);
            drawText(x+39,28,0,tint,names[i],pitch-47);
        }
        if (hot) rect(x+14,66,pitch-28,3,GOLD,255);
        touchCell(x,9,pitch,62,TOUCH_TAB,i,0);
        touchName(names[i]);
    }
}

// The page turn, current selection and available deeds remain part of
// the story journal. Preserve its authored progress drawings below.
void dfChapters(Game *g,int slot,int count) {
    const Save *p = &g->p;
    int first = slot/2*2;
    appleDisplay.list.pitch = 62;
    for (int j=first; j<first+2 && j<count; ++j) {
        int i = journalId(p,j);
        int x = 23+(j-first)*247;
        bool done = completed(p,i), hot = g->row==i;
        touchBox(x,80,241,56,9,hot ? SELECTED : 0x1c2d43,255);
        icon(x+10,94,27,done ? I_CHECK : questIcon(i),done ? TEAL : GOLD);
        drawText(x+45,96,0,hot ? GOLD : CREAM,questRegion(i),165);
        if (p->tracked==i && !done) icon(x+211,96,22,I_PIN,TEAL);
        touchRegion(x,77,241,62,i,0,0);
        touchName(questTitle(i));
    }
    label(-563,96,0,TEAL,"%d / %d",slot+1,count);
    bool pending = anyPages(pendingStories(p)), done = completed(p,g->row);
    drawText(49,148,1,GOLD,questTitle(g->row),pending ? 346 : 447);
    if (done) {
        icon(52,188,28,I_CHECK,TEAL);
        drawText(87,193,0,TEAL,"Quest complete",278);
    } else nextDeed(g,g->row,53,193,335);
    if (pending) touchButton(404,151,113,61,"Notices",SPRINT);
    touchButton(523,151,86,61,"List",SHOT);
    char body[640];
    touchWording(questStory(g,g->row),body,sizeof body);
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s. %s",
             questTitle(g->row),done ? "Quest complete" : questRegion(g->row),body);
    appleDisplay.readingFrame = (DFPrompt){52,226,538,80};
}

static void wardrobeItem(int y,int pitch,int index,bool hot,int glyph,const char *name,
                         const char *note,Color tint) {
    int center = y+(pitch-24)/2;
    touchBox(277,y+2,333,pitch-4,8,hot ? SELECTED : 0x20324a,255);
    icon(285,center-1,25,glyph,tint);
    drawText(318,center,0,hot ? GOLD : CREAM,name,*note ? 192 : 281);
    drawText(-558,center,0,tint,note,84);
    touchRegion(277,y,333,pitch,index,0,0);
    touchName(name);
}

// The active member of each earned set has a row of its own. The other
// members are named actions, so reaching the third sword takes a single tap.
static void otherArms(const Save *p,int id,int y,int h) {
    Save option=*p;
    int count=1+(id==SWORD && ownsLongwatch(p) && ownsArm(p,BODKIN));
    for (int i=0;i<count;++i) {
        swapArm(&option,id);
        int choice=id==SWORD && longReady(&option) ? PACK_LONGWATCH :
                   holds(&option,id) ? PACK_TREASURE : PACK_ORIGINAL;
        int left=277+i*338/count,w=338/count-5;
        char label[80];
        snprintf(label,sizeof label,"Equip %s",gearName(&option,id));
        touchButton(left,y,w,h,label,A|choice);
    }
}

static void weaponHelp(const Save *p,int id,char *text,size_t capacity) {
    if (id==SWORD && longReady(p)) {
        snprintf(text,capacity,"Guard stores up to %d blows. Your next cut adds %d per blow.",KEPT_MOST,KEPT_BLOW);
    } else if (holds(p,id)) {
        if (id==MAUL)
            snprintf(text,capacity,"Stun small foes and bat shots back. Cook outside in Supplies.");
        else
            touchWording(armTrails[armOf(id)].trick,text,capacity);
    } else if (id==SWORD && (p->trials&FITTING_PAID)) {
        int fit=swordGrip(p);
        snprintf(text,capacity,"%s at Owlhold. Recovery %d. Guard %d.",gripName(fit),yardDelay(fit),yardParry(fit));
    } else if (id==SWORD) {
        snprintf(text,capacity,"%s",rank(p,BLADES)>=2 ? "Slide from Guard to Sunwheel and lift. Uses 32 stamina." :
                 mirrorShield(p) ? "A perfect Guard reflects shots." :
                 "Hold Attack for three hits. Guard before impact, then tap Attack to counter.");
    } else if (id==BOW && (p->hammer&(PAID_LIMBS|ARROW_GLASS))) {
        int limb=bowLimb(p);
        snprintf(text,capacity,"%s. %s. Hold Draw for %.2f sec to reach %.0f steps.",
                 limbName(limb),fireflyBow(p) ? "Firefly" : "No binding",
                 (NOCKED+pullTime(limb))*DT,weapon(id)->reach+stringExtra(limb));
    } else if (id==BOW) {
        snprintf(text,capacity,"%s",rank(p,ARCHERY)>=2 ?
                 "Hold Draw, drag to aim and lift. A full draw pierces two foes." :
                 "Hold Draw for a stronger shot. Drag to aim and lift to fire.");
    } else if (id==STAFF) {
        if (rank(p,SORCERY)>=2)
            snprintf(text,capacity,"Cast uses %d mana. Slide from Guard to Starweave to link three foes for %d.",
                     spellCost(p),spellCost(p)+WEAVE_EXTRA);
        else
            snprintf(text,capacity,"A spark uses %d mana. Wait for mana to recharge.",spellCost(p));
    } else {
        snprintf(text,capacity,"Hold Attack for a 24 stamina slam. Lift on the chime for a clear note.");
    }
}

void dfEquipment(Game *g) {
    const Save *p=&g->p;
    int count=weaponCount(p),id=gear[g->row].id;
    int power=damage(g,id),diff=power-damage(g,p->weapon);
    bool pair=hasPair(p,id),ready=id==p->weapon;
    int bar=(int)fmax(61,appleDisplay.minTap),bottom=475-bar;
    int top=pair ? 80 : 109,options=pair ? bottom-bar-5 : bottom-5;
    int span=(int)fmin(184,options-top-81);
    int rows=(int)clamp(span/fmax(44,appleDisplay.minTap),1,4),pitch=span/rows;
    int first=touchList(g->row,count,rows,g->row-rows/2);
    appleDisplay.list.pitch=pitch;
    if (pair) {
        touchBox(21,366,233,37,12,INK,238);
        icon(28,373,23,I_CROWN,GOLD);
        label(56,373,0,CREAM,"Lv %d",travelerLevel(p));
        icon(132,373,23,I_COIN,GOLD);
        label(160,373,0,CREAM,"%d",p->gold);
    } else {
        icon(286,81,23,I_CROWN,GOLD);
        label(317,81,0,CREAM,"Lv %d    %d XP",travelerLevel(p),p->xp);
        icon(498,81,23,I_COIN,GOLD);
        label(530,81,0,CREAM,"%d",p->gold);
    }
    for (int i=first;i<count && i<first+rows;++i) {
        int tool=gear[i].id;
        bool used=tool==p->weapon,upgraded=improved(p,tool);
        const char *note=used ? upgraded ? "Ready +" : "Ready" : upgraded ? "+" : "";
        wardrobeItem(top+pitch*(i-first),pitch,i,i==g->row,discipline(tool),gearName(p,tool),
                     note,used ? TEAL : GOLD);
    }
    dfPanelTrack(616,top,pitch*rows,first,count,rows);
    int y=top+4+pitch*(count<rows ? count : rows);
    float reach=weaponReach(p,id);
    char damageText[96],reachText[64],detail[256];
    snprintf(damageText,sizeof damageText,ready ? "%d damage" : "%d damage (%+d)",power,diff);
    snprintf(reachText,sizeof reachText,reach==(int)reach ? "%.0f m reach" : "%.1f m reach",reach);
    drawText(283,y,0,ready ? GOLD : diff<0 ? RUST : TEAL,damageText,183);
    drawText(475,y,0,CREAM,reachText,139);
    weaponHelp(p,id,detail,sizeof detail);
    dfPanelWrap(283,y+26,327,(options-y-26)/25,detail,CREAM);
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s. %s. %s",
             gearName(p,id),damageText,reachText,detail);
    appleDisplay.readingFrame=(DFPrompt){281,y,331,options-y};
    if (pair) otherArms(p,id,options,bar);
    bool ledger=p->amber&AMBER_RETURN;
    int pitchX=ledger ? 103 : 124;
    if (!ready) touchButton(12,bottom,pitchX-5,bar,"Equip",A);
    else {
        icon(15,bottom+(bar-22)/2,22,I_CHECK,TEAL);
        drawText(41,bottom+(bar-24)/2,0,TEAL,"Ready",pitchX-37);
    }
    touchButton(12+pitchX,bottom,pitchX-5,bar,"Moves",X);
    touchButton(12+pitchX*2,bottom,pitchX-5,bar,"Supplies",Y);
    touchButton(12+pitchX*3,bottom,pitchX-5,bar,"Money",SPRINT);
    if (ledger) touchButton(12+pitchX*4,bottom,pitchX-5,bar,"Ledger",SHOT);
    touchButton(12+pitchX*(ledger ? 5 : 4),bottom,pitchX-5,bar,"Close",B);
}

void dfOutfits(const Game *g) {
    const Save *p = &g->p;
    int top=appleDisplay.minTap>66 ? 75:82;
    int span=top==75 ? 207:198;
    int count = noutfits+1, rows = dfPanelRows(span,5), pitch = span/rows;
    int first = touchList(g->row,count,rows,g->row-rows/2);
    appleDisplay.list.pitch = pitch;
    for (int i=first; i<first+rows && i<count; ++i) {
        int y = top+(i-first)*pitch;
        if (i==noutfits) {
            char tally[32];
            snprintf(tally,sizeof tally,"%d/%d",fineryOwned(p),FINERY_COUNT);
            wardrobeItem(y,pitch,i,g->row==i,I_CROWN,"Pretty things",tally,TEAL);
        } else {
            const Outfit *o = outfits+i;
            bool worn = p->outfit==o->id, owned = canWear(p,o->id);
            const char *state = worn ? "Worn" : owned ? "" : o->quest==BY_HAND ? "By hand" :
                                o->quest<0 ? "Dawn" : "Quest";
            wardrobeItem(y,pitch,i,g->row==i,owned ? I_SHIELD : I_PIN,o->name,state,
                         worn ? TEAL : owned ? GOLD : MUTED);
        }
    }
    dfPanelTrack(616,top,pitch*rows,first,count,rows);
    const char *title = "Hats, ribbons and blankets";
    const char *help = "Find Vico on the People map. Tap Pretty things in his market to try them on.";
    const char *action = "Open";
    if (g->row<noutfits) {
        const Outfit *o = outfits+g->row;
        bool earned = canWear(p,o->id);
        title = earned && o->quest==BY_HAND ? "You made this one" :
                earned && o->id!=WAYFARER ? "Earned in the field" : o->source;
        help = o->benefit;
        action = earned ? "Wear" : o->quest==BY_HAND ? "Show the way" : o->quest<0 ? "How?" : "Track quest";
    }
    drawText(284,286,0,TEAL,title,257);
    label(-582,286,0,MUTED,"%d/%d",g->row+1,count);
    char text[512];
    touchWording(help,text,sizeof text);
    dfPanelWrap(284,317,329,3,text,CREAM);
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s",title,text);
    appleDisplay.readingFrame = (DFPrompt){281,285,333,119};
    touchButton(12,414,188,61,action,A);
    touchButton(206,414,148,61,g->closeUp ? "Full view" : "Zoom",X);
    touchButton(360,414,128,61,"Turn",Y);
    touchButton(494,414,134,61,"Close",B);
}

float dfFriendZoom(const Game *g) {
    switch (g->row) {
    case HARE: return .94f;
    case BELLWING: return cinderGrown(&g->p) ? .78f : .855f;
    case FIRST_LODGER+STELLUM_PET: return dfFriendPortrait(g) ? 1.55f : 1.27f;
    case FIRST_LODGER+CLAUDE_PET: return 1.48f;
    case FIRST_LODGER+SASHA_PET: return dfFriendPortrait(g) ? 1.12f : 1.42f;
    default: return 1.22f;
    }
}

void dfFriendCamera(const Game *g) {
    eye=(V){-.46f,1.38f,-3.3f};
    float middle;
    switch (g->row) {
    case HARE: middle=.85f; break;
    case BELLWING: middle=.89f; break;
    case FIRST_LODGER+STELLUM_PET: middle=.96f; break;
    case FIRST_LODGER+CLAUDE_PET: middle=.48f; break;
    case FIRST_LODGER+SASHA_PET: middle=.67f; break;
    default: middle=.59f; break;
    }
    pitch=atan2f(eye.y-middle,-eye.z);
}

void dfFriendPages(const Game *g) {
    const Save *p = &g->p;
    static const char *const names[] = {"Reed","Cinder","Quilt","Stellum","Claude","Sasha","Andarna"};
    static const char *const hints[] = {"Rabbit","Bellwing","Quilt","Feather","Brush","Ball","Andarna"};
    static const int glyphs[] = {I_PAW,I_BELL,I_HEART,I_LEAF,I_PAW,I_PAW,I_SUN};
    _Static_assert(COUNT(names)==FRIEND_PAGES && COUNT(hints)==FRIEND_PAGES &&
                   COUNT(glyphs)==FRIEND_PAGES,"friend bookmarks");
    appleDisplay.list.pitch = 62;
    for (int tab=0; tab<FRIEND_PAGES; ++tab) {
        int k = tab==FRIEND_PAGES-1 ? PETS : tab>=PETS ? tab+1 : tab;
        bool hot = k==g->row, known = k==PETS || friendKnown(p,k);
        char nick[7] = {0};
        if (k<PETS && known) nameText(petName(p,k),nick);
        const char *label = *nick ? nick : known ? names[k] : hints[k];
        int x = 19+86*tab;
        touchBox(x+2,78,82,57,9,hot ? SELECTED : 0x223854,252);
        icon(x+32,80,22,glyphs[k],hot ? GOLD : known ? TEAL : MUTED);
        drawText(-x-43,104,0,hot ? GOLD : CREAM,label,76);
        touchRegion(x,75,86,62,k,0,0);
        touchName(label);
    }
}

void dfFriendTitle(const char *name,const char *kind) {
    touchBox(288,144,334,264,12,INK,247);
    drawText(303,146,1,GOLD,name,162);
    drawText(-539,152,0,TEAL,kind,139);
}

// Keep the live sitter completely clear of action targets, even with
// five footer links on a grown Bellwing's page.
static int friendButtonHeight(void) {
    return (int)fmax(61,appleDisplay.minTap);
}

void dfFriendLead(const Game *g,const char *name) {
    int h=friendButtonHeight(), y=475-h;
    touchButton(20,y,252,h,name,A);
    if (g->p.braid) touchButton(278,y,184,h,"Finders",SPRINT);
    touchButton(468,y,152,h,"Close",B);
}

static void companionLinks(const Game *g,bool rename,bool grown) {
    const Save *p=&g->p;
    int count = 2+!!p->braid+rename+grown;
    int h=friendButtonHeight(), y=475-h, pitch=606/count, x=20;
    if (rename) {
        touchButton(x,y,pitch-6,h,"Nickname",Y);
        x+=pitch;
    }
    if (grown) {
        touchButton(x,y,pitch-6,h,cinderGrown(p) ? "Be little" : "Be big",SHOT);
        x+=pitch;
    }
    touchButton(x,y,pitch-6,h,"Notes",START);
    x+=pitch;
    if (p->braid) {
        touchButton(x,y,pitch-6,h,"Finders",SPRINT);
        x+=pitch;
    }
    touchButton(x,y,620-x,h,"Close",B);
}

void dfPetNotes(const Game *g,int current,int next) {
    int h=friendButtonHeight(), y=475-h;
    int w = g->p.braid ? 192 : 298;
    if (next>=0)
        touchButton(20,y,w,h,current<0 ? "Show a trick" : current==next ? "Again" : "Next trick",X);
    if (g->p.braid) touchButton(218,y,198,h,"Finders",SPRINT);
    touchButton(626-w,y,w-6,h,"Back",B);
}

static void friendActions(const char *first,const char *second) {
    int h=friendButtonHeight(), y=471-h-h;
    if (first) touchButton(293,y,second ? 159 : 324,h,first,A);
    if (second) touchButton(first ? 458 : 293,y,first ? 159 : 324,h,second,X);
}

void dfLodgerCommands(const Game *g,int pet) {
    bool find=petFindable(&g->p,pet);
    if (find) drawText(-455,304,0,MUTED,"Drag to turn",290);
    friendActions(find ? "Show me the way" : NULL,"Say hello");
    companionLinks(g,false,false);
}

void dfPetCommands(const Game *g,const char *first) {
    const Save *p = &g->p;
    int k = g->row, treat = k==HARE ? STARBLOOM : TROUT;
    bool guard = k==BELLWING && watchesTown(p), grown = k==BELLWING && (p->hop&STOOD_TALL);
    char food[80];
    if (guard) drawText(303,first ? 291 : 304,0,TEAL,"Guards the bell",290);
    if (first) drawText(303,guard ? 313 : 304,0,MUTED,first,295);
    else if (bond(p,k)>=5) snprintf(food,sizeof food,"Play");
    else if (!stock(p,treat))
        snprintf(food,sizeof food,"Find %s",k==HARE ? "blooms" : "trout");
    else snprintf(food,sizeof food,"Give %s  %d",item(treat)->name,stock(p,treat));
    if (!guard && !first) drawText(-455,304,0,MUTED,"Drag to turn",290);
    const char *action = !following(p,k) ? "Come with me" : p->flags&DEED ? "Rest at home" :
                         k==HARE ? "Rest at the burrow" : "Rest by the bell";
    friendActions(guard ? NULL : action,first ? NULL : food);
    companionLinks(g,true,grown);
}

static const char *moveTip(int form) {
    static const char *const words[] = {
        [SWEEP_OUT] = "Equip Sunsteel and tap Attack to sweep your path.",
        [SWEEP_BACK] = "Tap Attack as the first swing ends, or hold Attack.",
        [SUNFALL] = "Chain three swings to stun a small foe.",
        [RIPOSTE] = "Tap Guard before the hit. Tap Attack to counter.",
        [DRAW_BOW] = "Face a foe. Tap Shoot or use Attack with the bow.",
        [KINDLE] = "Tap Cast or use Attack with the staff. Mana refills.",
        [SLIPCUT] = "Wear Slipcut. Dodge, then tap Attack with Sunsteel.",
        [MEND] = "Wear Hearthfire. Hold Guard and tap Cast to heal.",
        [SWING_BELL] = "Forge a maul with Talla. Tap Attack to swing.",
        [GREAT_TOLL] = "Hold Attack. Release in blue for a stronger wave.",
        [SUNSTRING] = "Hold Draw. Drag to aim. Lift to fire or tap Dodge.",
        [SUNWHEEL] = "Blades 2. Hold Guard and tap Attack with Sunsteel.",
        [STARWEAVE] = "Magic 2. Hold Guard and tap Attack with the staff.",
        [KESTREL] = "Sunsteel. Jump and tap Attack at the top.",
        [FROST_FAN] = "Joss's Frost. Slide from Guard to Frost to slow foes.",
        [GLOW_RING] = "Tuck's Glow. Slide from Guard to Glow to light shadows.",
        [LULL_SONG] = "Dot's Lull. Tire a foe, then hold Guard and tap Action.",
        [FORMS] = "Hold Guard to block. Watch your stamina."
    };
    _Static_assert(COUNT(words)==FORMS+1,"Move explanations");
    return words[form];
}

void dfLesson(const Game *g,const char *name) {
    int w = touchWidth(), f = g->lesson.form;
    bool still = g->lesson.paused;
    touchBox(9,7,w-18,73,15,INK,238);
    touchButton(15,12,110,62,"Previous",LEFT);
    touchButton(w-125,12,110,62,"Next",RIGHT);
    drawText(-w/2,9,1,GOLD,name,w-264);
    label(-w/2,45,0,CREAM,"%d / %d     Drag to turn",f+1,FORMS+1);
    touchBox(9,335,w-18,140,15,INK,246);
    const char *tip = moveTip(f);
    drawText(-w/2,341,0,CREAM,tip,w-54);
    // Scrubbing stops on an exact third of a combat tick. The unlit
    // tail of the track lets the viewer follow the shot after release.
    int left = 38, span = w-76;
    float per = span*3.f/touchLessonEnd(g);
    const Technique *t = forms+(f==FORMS ? SWEEP_OUT : f);
    touchBox(left,380,span,9,4,0x334862,255);
    touchBox(left,380,(int)(t->duration*per),9,4,0x69829b,255);
    if (f==SUNSTRING) rect(left+per*(float)NOCKED,380,per*(float)STRING_POWER,9,GOLD,255);
    if (f==GREAT_TOLL) rect(left+per*(float)NOTE_OPEN,380,per*(NOTE_CLOSE-NOTE_OPEN+1),9,0x5dbbff,255);
    if (f!=FORMS) rect(left+per*t->contact,380,per*(t->through-t->contact+1),9,TEAL,255);
    int mark = left+(int)roundf(renderLesson(g)*per);
    touchBox(mark-10,371,20,27,8,INK,255);
    touchBox(mark-8,373,16,23,7,still ? CREAM : GOLD,255);
    touchCell(20,340,w-40,62,TOUCH_TRACE,18,0);
    touchName("Move timeline");
    int stride = (w-24)/5;
    touchButton(15,405,stride-6,62,"Back",B);
    touchButton(15+stride,405,stride-6,62,"Resume game",SELECT);
    touchButton(15+stride*2,405,stride-6,62,"Replay",A);
    touchButton(15+stride*3,405,stride-6,62,g->lesson.slow ? "Normal speed" : "Slow motion",Y);
    touchChoiceButton(15+stride*4,405,stride-6,62,still ? "Play" : "Pause",TOUCH_PLAYBACK,0,0);
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,
             "%s, move %d of %d. %s Drag the character to turn. Drag the timeline to pause.",
             name,f+1,FORMS+1,tip);
    appleDisplay.readingFrame = (DFPrompt){130,12,w-260,62};
}

void dfFinery(const Game *g,const char *const who[],const int marks[]) {
    const Save *p = &g->p;
    int id = g->row, rows = dfPanelRows(244,5), pitch = 244/rows;
    int first = touchList(id,FINERY_COUNT,rows,id-rows/2);
    appleDisplay.list.pitch = pitch;
    touchBox(269,9,359,397,12,INK,249);
    drawText(283,16,1,GOLD,"Pretty things",208);
    icon(502,20,25,I_COIN,GOLD);
    char coins[20];
    snprintf(coins,sizeof coins,"%d",p->gold);
    drawText(536,21,0,CREAM,coins,78);
    for (int i=first; i<first+rows; ++i) {
        const Finery *f = finery+i;
        bool own = ownsFinery(p,i), worn = finerOn(p,f->place)==i;
        const char *source = i==STARRY_CAP ? "Counting" : i==PROPELLER_CAP ? "Cards" :
                             i==HEAD_BOOT ? "Supper" : i==PAPER_CROWN ? "Folding" :
                             i==BROLLY_HAT ? "Mending" : i==COZY_HAT ? "Knitting" : "By hand";
        char price[24];
        snprintf(price,sizeof price,"%d coins",f->price);
        const char *state = worn ? "On" : own ? "Yours" : f->price ? price : source;
        wardrobeItem(51+(i-first)*pitch,pitch,i,i==id,marks[f->place],f->name,state,
                     worn ? TEAL : own ? GOLD : f->price>p->gold ? RUST : MUTED);
    }
    dfPanelTrack(616,51,pitch*rows,first,FINERY_COUNT,rows);
    const Finery *f = finery+id;
    bool own = ownsFinery(p,id), worn = finerOn(p,f->place)==id;
    const char *why = own ? NULL : nobodyToWear(p,id);
    const char *title = g->box.sure ? "Buy and put on?" : who[f->place];
    const char *text = g->notice ? g->msg : g->box.sure ? f->name : why ? why : f->words;
    drawText(284,301,0,TEAL,title,213);
    label(-556,301,0,MUTED,"%d/%d owned",fineryOwned(p),FINERY_COUNT);
    dfPanelWrap(284,327,327,3,text,g->notice || g->box.sure ? GOLD : why ? RUST : CREAM);
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s. %s. %d coins.",
             f->name,title,text,p->gold);
    appleDisplay.readingFrame = (DFPrompt){281,298,337,106};
    char pay[32];
    snprintf(pay,sizeof pay,"Yes, pay %d",f->price);
    const char *action = own ? worn ? "Take off" : "Put on" : !f->price ? "Show the way" :
                         g->box.sure ? pay : g->box.stall ? "Buy" : "Where to buy";
    bool close = g->closeUp != (f->place==HAT_PLACE || f->place==ANTLER_PLACE);
    touchButton(12,414,188,61,action,A);
    touchButton(206,414,148,61,close ? "Full view" : "Zoom",X);
    touchButton(360,414,128,61,"Turn",Y);
    touchButton(494,414,134,61,g->box.sure ? "No, wait" : "Back",B);
}
