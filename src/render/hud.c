#include "level.h"
#include "fieldcraft.h"
#include "handbook.h"
#include "fieldmagic.h"
#include "dungeon.h"
#include "compass.h"
#include "interface.h"
#include "memories.h"
#include "conversations.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#endif
// On a spontaneous visit the unrelated story needle usually points
// straight back out. Use the existing arrival interval to name the host.
// A chosen direction, a local objective and the exit itself still win.
static int callingOn(const Game *g) {
    if (!g->notice || g->pin || g->arrived || !storyGuide(g))
        return -1;
    int room = g->p.area, call = callOf(room), host = visitHost(call);
    if (host < 0 || g->target == callOut(call) || strcmp(g->msg, places[room].name))
        return -1;
    return goal(g)->site == callOut(call) ? host : -1;
}

static void sitePanel(int x, int width) {
    if (TOUCH_UI) touchStartPrompt(411);
    else panel(x,401,width,44);
}

void panel(int x, int y, int w, int h) {
    rect(x + 3, y + 4, w, h, 0x0a1023, 110);
    rect(x, y, w, h, INK, 230);
    rect(x, y, w, 2, GOLD, 230);
    rect(x, y + h - 2, w, 2, 0x967957, 255);
}
void row(Game *g, int i, int x, int y, int w, const char *name) {
    bool hot = i == g->row;
    if (hot) {
        rect(x, y, w, 29, 0x336468, 255);
        rect(x, y, 4, 29, GOLD, 255);
    }
    label(x + 16, y + 3, 0, hot ? GOLD : CREAM, "%s", name);
}
static void wrap(const char *s, int x, int y, int len) {
    while (*s) {
        int n = strlen(s);
        if (n > len) {
            n = len;
            while (n && s[n] != ' ')
                n--;
            if (!n)
                n = len;
        }
        label(x, y, 0, CREAM, "%.*s", n, s);
        s += n;
        if (*s == ' ')
            s++;
        y += 25;
    }
}
static void title(Game *g) {
    if (g->page == TITLE) {
        coverPanel(g);
        return;
    }
    char who[NAME_LETTERS + 1];
    travelerName(&g->p, who);
    bool home = g->page == DRESSING;
    static const char *const styles[HAIRCUTS] = {"Knot",   "Windcut", "Hood", "Waves",
                                                 "Braids", "Curls",   "Crest"};
    static const char *const faces[FEATURES] = {"Lagoon", "Amber", "Tide",
                                                "Silver", "Berry", "Moss"};
    static const char *const marks[CLOAK_SIGNS] = {"Sun",  "Pine",      "Swallow",
                                                   "Reed", "Hatchling", "Old Bell"};
    static const char *const cuts[BODY_CUTS] = {"Regular", "Slim", "Broad"};
    Tailoring t = g->p.stitching;
    int active = lookRow(g, g->row);
    static const char *const keys[] = {"Cloak", "Style", "Hair",   "Skin",       "Face",
                                       "Build", "Trim",  "Streak", "Cloak sign", "Outfit"};
    const char *values[] = {"",
                            styles[g->p.style],
                            "",
                            "",
                            faces[g->p.features],
                            cuts[t.cut],
                            "",
                            "Natural",
                            marks[t.sign],
                            outfits[outfitRow(g->p.outfit)].name};
    Color picks[LOOK_CHOICES] = {[COAT_DYE] = coats[g->p.coat],
                                 [HAIR_DYE] = hairDyes[g->p.hair],
                                 [SKIN_TONE] = complexions[g->p.skin],
                                 [TRIM_DYE] = threads[t.trim],
                                 [STREAK_DYE] = t.streak ? threads[t.streak] : 0};
    _Static_assert(COUNT(keys) == LOOK_CHOICES && COUNT(values) == LOOK_CHOICES, "mirror");
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfMirror(g,who,keys,values,picks);
        return;
    }
#endif
    panel(265, 14, 354, 101);
    label(-442, 21, 1, GOLD, "%s", home ? "Your wardrobe" : "A road in the light");
    label(-442, 56, 0, CREAM, "%s",
          home ? "A comb, a coat and a mirror." : "The first dawn in 300 years.");
    label(-442, 81, 0, TEAL, "%s",
          home ? "Come back any time." : "And a bell without a clapper.");
    panel(265, 121, 354, 296);
    label(-442, 133, 1, GOLD, "%s", g->trims ? "Finishing touches" : *who ? who : "Your traveler");
    label(-442, 168, 0, CREAM, "Select   %s",
          !g->trims             ? "Finishing touches"
          : g->page == DRESSING ? "Hair and clothing"
                                : "Face and clothing");
    if (g->page == DRESSING || g->trims) {
        const char *hint = active == CLOAK_SIGN      ? "Shown on the travel cloak"
                           : active == FRAME_CUT     ? "Same reach and stride"
                           : active == TRIM_DYE      ? "Scarf and stitching"
                           : active == STREAK_DYE    ? "A little color in your hair"
                           : active == CHANGE_OUTFIT ? "Outfits you have earned"
                                                     : "B   Undo changes and leave";
        label(-442, 342, 0, TEAL, "%s", hint);
    }
    for (int i = 0; i < lookRows(g); i++) {
        int y = 201 + i * 34, part = lookRow(g, i);
        row(g, i, 277, y, 330, keys[part]);
        label(400, y + 3, 0, TEAL, "<");
        label(584, y + 3, 0, TEAL, ">");
        if (picks[part]) {
            rect(450, y + 3, 90, 22, INK, 255);
            rect(452, y + 5, 86, 18, picks[part], 255);
        } else
            label(-495, y + 3, 0, CREAM, "%s", values[part]);
    }
    label(-442, 377, 0, GOLD, "X  %s     Y  Turn     A  %s", g->closeUp ? "Full view" : "Zoom",
          g->page == DRESSING ? "Keep" : "Begin");
    rect(39, 430, 562, 36, INK, 223);
    label(-320, 436, 0, CREAM, "%s",
          g->page == CREATE ? "Start   Your name       L1 / R1   Rotate       B   Back"
                            : "Arrows   Choose      L1 / R1   Rotate      B   Back");
}
// The needle is relative to the view, just like left stick movement.
// A downward point distinguishes a turn-around from a small correction.
static void needle(float angle) {
    float dx=sinf(angle),dy=-cosf(angle);
    Color c=fabsf(angle)<.18f ? TEAL : GOLD;
    for(int i=-9;i<=11;++i) {
        float x=535+dx*i,y=29+dy*i;
        rect((int)x-1,(int)y-1,3,3,c,255);
        if(i>=2){
            int f=11-i;
            rect(x-dy*f*.81f-1,y+dx*f*.81f-1,3,3,c,255);
            rect(x+dy*f*.81f-1,y-dx*f*.81f-1,3,3,c,255);
        }
    }
}
static void hudPlay(Game *g) {
    if (g->wild.progress || g->wild.glass || g->wild.road || neighborInView(g) || g->stag.glass) {
        sketchMeter(g);
        return;
    }
    Save p = g->p;
    touchBox(13,12,171,64,10,INK,207);
    icon(16, 15, 21, I_HEART, 0xf47563);
    icon(16, 35, 19, I_LEAF, 0xb8e478);
    icon(16, 53, 19, I_SPARK, 0x67e2fa);
    for (int j = 0; j < 3; j++)
        touchBox(42,20+18*j,131,10,5,0x435168,220);
    // Leave a short, pale tail behind the bar. The loss remains visible
    // with the sound off and the steady camera on.
    if (g->fight.hitTicks && g->fight.beforeHit > p.hp)
        rect(42, 22, g->fight.beforeHit * 1.31, 6, CREAM, 244);
    touchBox(42,20,p.hp*1.31,10,5,0xf47563,255);
    touchBox(42,38,g->energy*1.31,10,5,g->fight.broken ? RUST : 0xb8e478,255);
    if (!p.riding && p.weapon == MAUL)
        rect(42 + TOLL_COST * 1.31, 36, 2, 14, g->energy >= TOLL_COST ? CREAM : RUST, 255);
    if (!p.riding && p.weapon == SWORD && rank(&p, BLADES) >= 2)
        rect(42 + WHEEL_COST * 1.31, 36, 2, 14, g->energy >= WHEEL_COST ? CREAM : RUST, 255);
    touchBox(42,56,g->mana*1.31,10,5,0x67e2fa,255);
    if (!p.riding && p.weapon == STAFF && rank(&p, SORCERY) >= 2) {
        int cost = spellCost(&p) + WEAVE_EXTRA;
        rect(42 + cost * 1.31f, 54, 2, 14, g->mana >= cost ? CREAM : RUST, 255);
    }
    const Handling *h = &g->fight.hand;
    int id = g->attack ? g->attackId : h->id && h->length == UNFOLDED ? h->id : p.weapon;
    const char *equipment = g->gait.gliding ? "Leafwing"
                            : p.riding      ? "Rowan"
                            : id            ? gearName(&p, id)
                                            : "Traveler";
    const char *plus = !p.riding && !g->gait.gliding && improved(&p, id) ? " +" : "";
#if defined(__APPLE__)
    if (TOUCH_UI)
        snprintf(appleDisplay.vitals,sizeof appleDisplay.vitals,
                 "Health %d, stamina %.0f, mana %.0f. %s%s", (int)p.hp, g->energy, g->mana, equipment, plus);
#endif
#if defined(__APPLE__)
    // Keep touch timings inside the space reserved for the weapon name.
    if (TOUCH_UI && p.area!=HOME && p.area!=INN) dfBattleStrip(g,id,equipment,plus);
    else {
#endif
    if (p.area == HOME || p.area == INN) {
        int minute = localMinute(&p);
        touchBox(13,76,96,29,7,INK,207);
        icon(17, 79, 21, minute < 360 || minute >= 1140 ? I_MOON : I_SUN, GOLD);
        label(43, 78, 0, CREAM, "%02d:%02d", minute / 60, minute % 60);
#if defined(__APPLE__)
        if (TOUCH_UI && g->saved && !g->card) dfSaveBadge(96);
#endif
    } else {
        if (TOUCH_UI)
            touchBox(13,76,textWidth(equipment,0)+textWidth(plus,0)+14,29,7,INK,202);
        else
            label(15, 81, 0, INK, "%s%s", equipment, plus);
        label(TOUCH_UI ? 20 : 14, 80, 0, CREAM, "%s%s", equipment, plus);
    }
    // Name the contact in the notice strip. Offer the buttons only
    // during their live openings, in the same space as the guard.
    if (g->fight.action.counter > 1 && p.weapon && !p.riding && !g->dodge && !g->attack) {
        bool roll = g->fight.glide && !g->y && styleReady(&p, GLASS_WALKER);
        rect(15, 101, 139, roll ? 51 : 30, INK, 243);
        label(23, 104, 0, GOLD, "X   Counter");
        if (roll)
            label(23, 126, 0, TEAL, "B   Free roll");
    } else if (g->fight.glide && !g->dodge && !g->y && !p.riding && styleReady(&p, GLASS_WALKER)) {
        bool cut = g->fight.action.slip > 1 && !g->shield && !g->cool;
        rect(15, 101, 139, cut ? 51 : 30, INK, 243);
        label(23, 104, 0, GOLD, "B   Free roll");
        if (cut)
            label(23, 126, 0, TEAL, "X   Slipcut");
    } else if (g->shield) {
        bool timed = g->fight.parry > 1;
        bool held = g->fight.brace == BRACE_TICKS && styleReady(&p, HEARTH_GUARD);
        rect(15, 101, timed ? 136 : 103, 30, INK, 243);
        label(23, 104, 0, timed ? TEAL : GOLD, "%s", timed ? "Parry ready" : held ? "Braced" : "Guarding");
    } else if (drawing(g)) {
        int n = g->fight.action.tension;
        rect(14, 103, 163, 54, INK, 226);
        const char *action = n < STRING_POWER         ? "Draw  R2"
                             : rank(&p, ARCHERY) >= 2 ? "Pierce!  Let go"
                                                      : "Release  R2";
        label(-95, 108, 0, n == STRING_POWER ? TEAL : CREAM, "%s", action);
        rect(22, 139, 146, 8, 0x4f5c79, 255);
        rect(22, 139, 146 * n / STRING_POWER, 8, n == STRING_POWER ? TEAL : GOLD, 255);
        if (fireflyBow(&p)) {
            rect(14, 157, 163, 34, INK, 226);
            if (g->magic.shaftDelay)
                label(-95, 161, 0, MUTED, "Glow in %d s", (g->magic.shaftDelay + 59) / 60);
            else
                label(-95, 161, 0, GOLD, "Glow   5+ steps");
        }
    } else if (id == MAUL && g->attack && g->fight.action.form == GREAT_TOLL) {
        int age = forms[GREAT_TOLL].duration - g->attack;
        bool note = g->fight.action.clearNote, ring = age > NOTE_CLOSE;
        bool released = g->fight.action.released;
        rect(14, 104, 162, 50, INK, 219);
        label(21, 106, 0, note ? TEAL : CREAM, "%s",
              note               ? "Clear note!"
              : released || ring ? "Great Toll"
              : age >= NOTE_OPEN ? "Release X"
                                 : "Hold X");
        rect(22, 138, 144, 8, 0x4f5c79, 255);
        rect(22 + 4 * NOTE_OPEN, 138, 4 * (NOTE_CLOSE - NOTE_OPEN + 1), 8, note ? TEAL : 0x389bff,
             255);
        rect(22 + 4 * (int)fminf(age, 34), 135, 5, 14, GOLD, 255);
    } else if (g->attack && g->fight.action.form == KESTREL) {
        bool crest = g->fight.action.dive.crest;
        rect(14, 105, 156, 32, INK, 221);
        label(21, 108, 0, crest ? TEAL : GOLD, "%s", crest ? "Kestrel   +9" : "Kestrel");
    } else if (storyGuide(g) && canDive(g) && !g->notice) {
        bool ready = g->energy >= DIVE_COST, crest = ready && atCrest(g);
        rect(14, 105, 163, 32, crest ? 0x12615c : INK, 225);
        label(23, 108, 0,
              crest   ? TEAL
              : ready ? GOLD
                      : CREAM,
              "%s",
              crest   ? "X   Kestrel +"
              : ready ? "X   Kestrel"
                      : "18 stamina");
    } else if (!p.riding && g->fight.action.slip > 1 && !g->cool) {
        rect(14, 105, 126, 32, INK, 225);
        label(23, 108, 0, TEAL, "X   Slipcut");
    } else if ((g->fight.conflict || g->gait.queueDodge) && !p.riding && !g->dodge &&
               !g->attack && !g->y && g->energy < rollStamina(g)) {
        rect(14, 103, 163, 30, INK, 231);
        label(21, 106, 0, CREAM, "B   Low stamina");
    } else if (p.weapon == SWORD && !p.riding && !g->shield &&
               ((g->attackId == SWORD && g->attack) || g->fight.action.window)) {
        int form = g->fight.action.form;
        if (form == SLIPCUT)
            label(15, 104, 0, TEAL, "Slipcut");
        else
            for (int j = 0; j < 3; j++) {
                rect(16 + j * 43, 106, 39, 7, INK, 196);
                rect(18 + j * 43, 107, 35, 5, j <= form ? form >= SUNFALL ? TEAL : GOLD : 0x48516a,
                     255);
            }
    }
    if (!p.riding && !g->parade.active) {
        const Casts *c = &g->magic;
        bool mirror = keepLight(g) && (!c->shelter || g->shield);
        int wait = mirror ? (g->fight.glow < c->beacon ? g->fight.glow : c->beacon) :
                   c->shelter ? c->shelter : c->cooldown ? c->cooldown : c->roots;
        if (wait) {
            const char *effect = mirror ? "L1  Mirror" : keepRoots(g) ? "Stop 1 hit" :
                                 c->shelter ? "Half hit" : c->cooldown ? "Cuff rests" : "Roots rest";
            int y = drawing(g) && fireflyBow(&p) ? 193 : 154;
            rect(13, y, 165, 30, INK, 215);
            label(20, y + 3, 0, mirror || c->shelter ? TEAL : CREAM, "%s   %d s", effect, (wait + 59) / 60);
        }
    }
#if defined(__APPLE__)
    }
#endif
    int host = callingOn(g);
    if (g->parade.active)
        paradeHUD(g);
    else if (storyGuide(g) && (p.area == HOME || p.area == INN) && !g->pin && !g->arrived && g->p.guideChoice < GUIDE_PATHFINDER) {
        touchBox(199,12,428,36,10,INK,211);
#if defined(__APPLE__)
        if (TOUCH_UI)
            snprintf(appleDisplay.objective,sizeof appleDisplay.objective,"%s",
                     p.area == INN ? "Copper Kettle. Cook at the fire." : "Room decor. Use the loom for rugs.");
#endif
        label(-413, 18, 0, CREAM, "%s",
              p.area == INN ? "Copper Kettle   /   Cook at the fire"
                            : TOUCH_UI ? "Room decor   /   Use the loom for rugs"
                                       : "R1   Decorate       Loom   Rugs and colors");
    } else if (host >= 0) {
        touchBox(199,12,428,36,10,INK,211);
        label(210, 18, 0, TEAL, "Visiting");
        label(305, 18, 0, CREAM, "%s", sites[host].name);
#if defined(__APPLE__)
        if (TOUCH_UI)
            snprintf(appleDisplay.objective,sizeof appleDisplay.objective,"Visiting %s",sites[host].name);
#endif
    } else if ((showNeedle(g) || g->arrived) && !combatBanner(g) && !seekingDawn(&p) &&
               (g->pin || g->arrived || !outside(p.area) || runningCourse(p.riding) ||
                !completed(&p, p.tracked))) {
        const Task *q = goal(g);
#if defined(DF_IOS_PORT)
        // Once the visitor can speak, give the Warden the space
        // between the status and objective panels to look down.
        bool beside = TOUCH_UI && p.area==CHOIR && q->site==RIVER_WARDEN &&
                      atPrompt(g,RIVER_WARDEN) && !g->pin;
        if (beside)
            touchBox(382,12,245,60,10,INK,211);
        else
#endif
            touchBox(199,12,428,36,10,INK,211);
        int visit = visitingSite(g);
        const char *where = visit >= 0 && q->site == visit ? stationName(g, visit) : NULL;
        char visitLine[80];
        const char *direction = q->site == -4 ? mapGoal(g) : q->goal;
        if (where) {
            snprintf(visitLine, sizeof visitLine, "%s  /  %s", q->goal, where);
            if (textWidth(visitLine, 0) <= 303)
                direction = visitLine;
        } else if (p.area == TOOTH_GAP && q->site == DROVE_OUT && p.tracked != Q_TEETH &&
                   g->target != DROVE_OUT && !g->pin && !g->arrived && !completed(&p, p.tracked)) {
            // The watch is a detour. Explain why this arrow points
            // straight out while the striped gate is right here.
            snprintf(visitLine, sizeof visitLine, "Exit for %s", questTitle(p.tracked));
            direction = textWidth(visitLine, 0) <= 303 ? visitLine : "Exit for your quest";
        }
#if defined(__APPLE__)
        // The snare prompt itself belongs at the kid, not on the compass.
        if (TOUCH_UI && g->wind.carry && q->site==GILT_KID && !strncmp(direction,"A   ",4))
            direction+=4;
#endif
#if defined(__APPLE__)
        if (TOUCH_UI) {
            int key=touchCue(direction,appleDisplay.objective,sizeof appleDisplay.objective);
#if defined(DF_IOS_PORT)
            if (beside)
                paragraph(appleDisplay.objective,392,17,167,CREAM);
            else
#endif
                drawText(210,18,0,CREAM,appleDisplay.objective,303);
            if (key) {
                touchCell(199,0,322,60,TOUCH_PRESS,0,key);
                touchName(appleDisplay.objective);
            }
        } else
#endif
            label(210, 18, 0, CREAM, "%s", direction);
        Point pt;
        float d;
        int seconds = hidingSeconds(g, q);
        if (seconds)
            label(-571, 18, 0, TEAL, "%d s", seconds);
        else if (guideTurn(g, &pt, &d)) {
            bool ready = atPrompt(g, q->site);
            if (ready || atLandmark(g, q->site))
                label(-571, 18, 0, TEAL, "%s",
                      p.guideChoice == GUIDE_HAND && ready && canPrompt(g) ? "Press A" : "Here");
            else {
                float angle = remainderf(atan2f(pt.x - p.x, pt.z - p.z) - p.yaw, 2 * PI);
                needle(angle);
                static const char *const turns[] = {"", "Back", "Right", "Left"};
                int turn = whichTurn(angle);
#if defined(__APPLE__)
                if (TOUCH_UI) {
                    const char *bearing = turn == WALK_ON ? "Ahead" : turns[turn];
                    snprintf(appleDisplay.objective,sizeof appleDisplay.objective,"%s. %s, %.0f meters.",
                             direction,bearing,fmaxf(1,d));
                }
#endif
                if (p.guideChoice >= GUIDE_PATHFINDER && g->guide.found && turn != WALK_ON)
                    label(-584, 18, 0, GOLD, "%s", turns[turn]);
                else
                    label(-585, 18, 0, GOLD, "%.0fm", fmaxf(1, d));
            }
        }
    }
    if (p.area==FIELD && p.garland==WAKING_WOOD &&
        dist(p.x-waymarks[LONELY_BEECH].x,p.z-waymarks[LONELY_BEECH].z)<17) {
        touchBox(199,53,428,36,10,INK,211);
        for(int i=0;i<SPRIGS;++i) {
            bool open=p.wreath&(1<<i);
            icon(210+i*23,60,20,open?I_BLOOM:I_SUN,open?TEAL:0xc08936);
        }
        label(-552,59,0,GOLD,"%d / 12",sprigCount(&p));
    }
    if (runningCourse(p.riding)) {
        touchBox(199,53,428,36,10,INK,211);
        label(210, 59, 0, GOLD, "Gate %d / %d", p.riding - 1, GATES);
        if (!g->timed)
            label(357, 59, 0, TEAL, "Resumed   /   No clock");
        else if (p.bestLap)
            label(357, 59, 0, TEAL, "%.1fs    Best %.2fs", g->lapTicks / 60.f, p.bestLap / 60.f);
        else
            label(390, 59, 0, CREAM, "No time limit");
    }
    bool duel = g->fight.conflict || p.area == TRAINING;
    bool crowded = duel && g->target >= 0 && g->notice;
#if defined(__APPLE__)
    if (TOUCH_UI) {
        // Claim the timing and puzzle strips before fitting rewards.
        if (places[p.area].underground) lockPanel(g);
        danger(g);
        if (g->outfitTimer)
            dfPlayMessage(I_SHIELD,TEAL,"New outfit   /   Book",outfits[g->newOutfit].name,333);
        else if (g->storyTimer && !g->skillTimer && p.area!=VAULT)
            dfPlayMessage(I_CHECK,TEAL,"Quest complete",questTitle(g->lastStory),333);
        else if (g->skillTimer) {
            int skill=g->skillUp,level=rank(&p,skill);
            int style=level==FIELD_RANK ? fieldStyleFor(skill) : -1;
            char header[96],detail[128]="";
            snprintf(header,sizeof header,"%s   Rank %d",disciplines[skill].name,level);
            if (g->growthNotice)
                snprintf(detail,sizeof detail,"%s grew!  Skills",marks[skill].name);
            else if (level==2 && skill==SORCERY)
                snprintf(detail,sizeof detail,"Starweave   Slide Guard to center");
            else if (style>=0)
                snprintf(detail,sizeof detail,"%s   /   Skills",fieldStyles[style].name);
            else if (level==2 && skill==BLADES)
                snprintf(detail,sizeof detail,"Sunwheel   Slide Guard to center");
            else if (level==1)
                snprintf(detail,sizeof detail,"%s   /   Skills",marks[skill].name);
            dfPlayMessage(skill,GOLD,header,detail,333);
        } else if (g->foundTimer)
            dfPlayMessage(I_PIN,TEAL,landmarks[g->found].name,NULL,351);
    } else
#endif
    if (g->outfitTimer && !crowded) {
        rect(14, 320, 283, 57, INK, 229);
        icon(23, 335, 28, I_SHIELD, GOLD);
        label(60, 323, 0, TEAL, "New outfit   /   Select");
        label(60, 347, 0, GOLD, "%s", outfits[g->newOutfit].name);
    } else if (g->storyTimer && !g->skillTimer && !crowded && p.area != VAULT) {
        int x = duel ? 277 : 14;
        rect(x, 315, 349, 61, INK, 229);
        icon(x + 9, 330, 28, I_CHECK, TEAL);
        label(x + 47, 320, 0, TEAL, "Quest complete");
        label(x + 47, 346, 0, CREAM, "%s", questTitle(g->lastStory));
    } else if ((g->skillTimer || g->foundTimer) && !crowded) {
        bool up = g->skillTimer > 0;
        int x = duel && !g->bout.running ? 338 : 14;
        bool wheel = up && g->skillUp == BLADES && rank(&p, BLADES) == 2;
        bool weave = up && g->skillUp == SORCERY && rank(&p, SORCERY) == 2;
        int style = up && rank(&p, g->skillUp) == FIELD_RANK ? fieldStyleFor(g->skillUp) : -1;
        bool learned = up && (rank(&p, g->skillUp) == 1 || wheel || weave || style >= 0 || g->growthNotice);
        int y = learned ? 315 : 341;
        rect(x, y, 288, 377 - y, INK, 218);
        icon(x + 7, y + 5, 26, up ? g->skillUp : I_PIN, up ? GOLD : TEAL);
        if (up) {
            label(x + 40, y + 6, 0, GOLD, "%s   Rank %d", disciplines[g->skillUp].name,
                  rank(&p, g->skillUp));
            if (learned) {
                icon(x + 7, y + 31, 26, I_RUSH + g->skillUp, TEAL);
                if (g->growthNotice)
                    label(x + 40, y + 32, 0, TEAL, "%s grew!  Skills", marks[g->skillUp].name);
                else if (weave)
                    label(x + 40, y + 32, 0, TEAL, "Starweave   Staff  L1 + X");
                else if (style >= 0)
                    label(x + 40, y + 32, 0, TEAL, "%s  /  Skills", fieldStyles[style].name);
                else if (wheel)
                    label(x + 40, y + 32, 0, TEAL, "Sunwheel   Sword  L1 + X");
                else
                    label(x + 40, y + 32, 0, TEAL, "%s   /   Skills", marks[g->skillUp].name);
            }
        } else
            label(x + 40, y + 6, 0, TEAL, "%s", landmarks[g->found].name);
    }
#if defined(__APPLE__)
    if (!TOUCH_UI)
#endif
    {
        if (places[p.area].underground)
            lockPanel(g);
        danger(g);
    }
    sketchMeter(g);
    lookMeter(g);
    reticle(g, id);
    if (g->target >= 0) {
        bool friend = memoryIndex(g->target) >= 0;
        sitePanel(friend ? 68 : 124, friend ? 504 : 392);
        const char *action = g->target == ROWAN && p.sunhart & FED_ROWAN ? "Ride the post road"
                             : g->target == SNUG_GUEST ? snugName(&p)
                                                       : liveSite(g, g->target).name;
        if (g->target == DOG_BALL) {
            if (!metPet(&p, SASHA_PET))
                action = "Look at the ball";
            else if (g->pets.dog.ball)
                action = g->pets.dog.carrying ? "Praise Sasha" : "Cheer for Sasha";
        }
        if (g->target >= AMBER_WAGON && g->target <= TOLL_RULE)
            action = amberPrompt(g, g->target);
        if (g->target >= SALT_ROOST && g->target <= LOFT_BEACON) {
            int lamp = g->target - SALT_ROOST;
            if (p.lamps >= TERN_SENT + lamp)
                action = lamp == 3 ? "Look in the lamp" : "Inspect the lamp";
            else if (p.lamps < LAMP_RUMOR + lamp)
                action = "Read the post";
            if (g->tern.call)
                action = g->tern.call > 37 ? "Light!"
                         : g->tern.waiting ? "Listen for Brass"
                                           : "Stay close. Brass is coming.";
        }
        if (g->target >= GILT_KID && g->target <= HIGH_CALL)
            action = sailAction(g, g->target);
        if (g->target == PARADE_DRUM && g->parade.active)
            action = "End this act";
        if (g->target == READY_STAR && skyfulNow(g))
            action = "Whisper";
        if (g->target == HOURGLASS && g->bout.running)
            action = g->bout.remembers ? "Stop here" : "Stop rematch";
        if (g->target == BEST_CAP || g->target == ENSIGN_TICK)
            action = rivalAction(g, g->target);
        if (p.area == LEDGER && (p.ledger & WEIGHED) &&
            (g->target == WEST_BELL || g->target == EAST_BELL))
            action = "Listen to the bell";
        if (g->target == STEAM_VALVE && !(p.school & VALVE_GLASS)) {
            if (g->magic.vent == VENT_LIT)
                label(-320, 411, 0, TEAL, "A   Reach in     Ice holds");
            else if (g->magic.vent && (p.school & PAN_LESSON))
                label(-320, 411, 0, TEAL, "A   Reach in   %d s    L1 + Y   Hold", (g->magic.vent + 59) / 60);
            else if (g->magic.vent)
                label(-320, 411, 0, TEAL, "A   Reach in   /   %d s", (g->magic.vent + 59) / 60);
            else
                label(-320, 411, 0, GOLD, "A   Look     L1 + A   Cool");
        } else if (g->target == LAMP_STEPS && !(p.school & SAW_FOOTING))
            label(-320, 411, 0, GOLD,
                  g->magic.beacon || g->fight.glow ? "A   Read the prints"
                                                   : "A   Look     L1 + Y   Glow");
        else if (g->target == WILLOW_BANK && !(p.school & WILLOW_ROOTS) && runsOpen(p.school) == 3)
            label(-320, 411, 0, GOLD, "A   Look     L1 + stick click   Grow");
        else if (friend) {
            label(88, 411, 0, GOLD, "A   %s", action);
            label(406, 411, 0, !g->pin && p.tracked == Q_QUILT ? GOLD : TEAL, "L1 + A    Stories");
        }
#if defined(DF_IOS_PORT)
        else if (TOUCH_UI && g->target>=HORN_PEDAL && g->target<HORN_PEDAL+PEDALS)
            touchHornKeys(g);
#endif
        else
            label(-320, 411, 0, GOLD, g->tern.call ? "%s" : "A   %s", action);
    } else if (nearbyPlace(g)>=0) {
        const Waymark *m=waymarks+nearbyPlace(g);
        sitePanel(100,440);
        label(-320,411,0,GOLD,"A    %s",arrivedPlace(g) >= 0 ? "Look closer" : m->name);
    } else if (g->y<.3f && !g->gait.gliding && canTradeOutside(&p)) {
        sitePanel(100,440);
        label(-320,411,0,GOLD,"A    Trade with Tippet");
    } else if (callRange(g)) {
        int mask=callRange(g);
        const char *name = mask&(mask-1) ? "the flock" : gannetEwes[__builtin_ctz((unsigned)mask)].name;
        sitePanel(74,492);
        if (mask & ~p.fold)
            label(-320,411,0,GOLD,"A    Whistle for %s",name);
        else
            label(-320,411,0,TEAL,"Lead %s to the barn flags",name);
    } else if (nearbySign(g) >= 0) {
        sitePanel(86,468);
        label(-320, 411, 0, GOLD, "A    Road signs   /   %s", signs[nearbySign(g)].name);
    } else if (storyGuide(g) && !g->y && onLily(&p)) {
        sitePanel(79,482);
        label(-320, 411, 0, GOLD, "%s",
              g->opt.assist ? "Up   Line up      Hold forward and Y"
                            : "Face downhill    Hold forward and Y");
    } else if (storyGuide(g) && !g->y && p.area == FIELD && railBlocks(p.x, p.z, 1.39f, 0) &&
               !g->notice) {
        sitePanel(72,496);
        label(-320,411,0,TEAL,"%s",p.riding ? "Ride straight at the rail to jump"
                                              : "Y   Jump      L2   Run over the rail");
    } else if (p.riding || g->whistle) {
        if (TOUCH_UI) touchStartPrompt(434);
        else rect(144, 428, 352, 36, INK, 211);
        label(-320, 434, 0, CREAM, "%s",
              p.riding ? "L2   Gallop        B   Dismount" : "Hold Up to call Rowan");
    } else if (g->fight.ring && g->fight.newBow && !g->notice) {
        if (TOUCH_UI) touchStartPrompt(434);
        else rect(84, 428, 472, 36, INK, 225);
        label(-320, 434, 0, TEAL, "Kingfisher   /   Full draws can hit two foes!");
    } else if (p.area == FIELD && !(p.flags & WOOD) && p.weapon && !p.riding &&
               storyGuide(g) && !g->notice && frameOpponent(g) == ROAD_HOUND &&
               !g->fight.action.counter && !drawing(g) && !g->fight.broken) {
        if (!TOUCH_UI) {
            rect(118, 428, 404, 36, INK, 220);
            label(-320, 434, 0, CREAM, "X   Attack       L1   Guard       B   Dodge");
        }
    } else if (storyGuide(g) && onDisk(&p) && !g->notice && !g->fight.ring && !g->attack) {
        if (TOUCH_UI) touchStartPrompt(434);
        else rect(54, 428, 532, 36, INK, 211);
        const char *help = !p.weapon ? "Find Talla at the forge for a bow"
                           : g->opt.assist && !signalAim(g)
                               ? "Hold L1, tap Up to face the brass bird"
                               : "Hold L1 + R2   /   Let go of R2 at full draw";
        label(-320, 434, 0, CREAM, "%s", help);
    } else if (welcomeWords(g)) {
#if defined(__APPLE__)
        if (TOUCH_UI) {
            dfWelcome(g);
        } else
#endif
        {
            rect(76, 430, 488, 35, INK, 211);
            label(-320, 436, 0, CREAM, "%s", welcomeWords(g));
        }
    }
    if (g->fight.hitTicks > 32 && !g->opt.steady) {
        rect(0, 0, 640, 6, 0xe85a46, 200);
        rect(0, 474, 640, 6, 0xe85a46, 200);
    }
    if (g->saved) {
#if defined(__APPLE__)
        if (TOUCH_UI) return;
#endif
        int left = 542;
        int top = 377;
        rect(left, top, 82, 30, INK, 212);
        label(left + 9, top + 3, 0, TEAL, "Saved");
    }
}
void hud(Game *g) {
    Save p = g->p;
    switch (g->page) {
    case TITLE:
    case DRESSING:
    case CREATE:
        title(g);
        break;
    case SUNMARKS:
        marksPanel(g);
        break;
    case PLAYBILL:
        showAct(g);
        break;
    case MOVES:
        lessonPanel(g);
        break;
    case AIRMAIL:
        mailPanel(g);
        break;
    case CART_BOOK:
        cartHUD(g);
        break;
    case CABLE:
        lineHud(g);
        break;
    case PLAY:
#if defined(__APPLE__)
        if (TOUCH_UI) dfBeginMessages(g);
#endif
        if (g->cart.active)
            cartHUD(g);
        else if (g->line.active)
            lineHud(g);
        else if (p.area == KITE_SEA)
            skyHUD(g);
        else
            hudPlay(g);
        if (greyWalk(p.area))
            greyHUD(g);
        break;
    case ANGLING:
        fishingHud(g);
        break;
    case FOX_REPLY:
        letterPanel(g);
        break;
    case ROOT_RUN:
        leafPanel(g);
        break;
    case SKATING:
        icePanel(g);
        break;
    case FERRY:
        rect(174, 418, 292, 44, INK, 223);
        label(-320, 428, 0, GOLD, "A    Finish crossing");
        break;
    case SLUICE:
        sluicePanel(g);
        break;
    case REVEAL:
        revealPanel(g);
        break;
    case CARILLON:
        recitalPanel(g);
        break;
    case WIND_TALE:
    case SKY_LIFT:
        herdPanel(g);
        break;
    case POTTERY:
        potteryPanel(g);
        break;
    case READING:
        bedsidePanel(g);
        break;
    case SWITCHBOARD:
        switchPanel(g);
        break;
    case LAMP_TABLE:
        roadPanel(g);
        break;
    case TIDE_ROPES:
    case BLUE_SIGNAL:
        marchPanel(g);
        break;
    case TRACK_BOOK:
        trackPanel(g);
        break;
    case WATER_DOORS:
    case WINDOW_ROPES:
    case WATER_LIGHT:
    case BELL_CHOICE:
    case OAR_BOUT:
        choirPanel(g);
        break;
    case STAR_SCOPE:
        printPanel(g);
        break;
    case ARRANGE:
        roomPanel(g);
        break;
    case WEAVING:
        loomPanel(g);
        break;
    case PANTRY:
        pantryPanel(g);
        break;
    case WAYBILL:
        waybill(g);
        break;
    case DAWN_CHOICE:
        dawnPanel(g);
        break;
    case FINALE:
        finalePanel(g);
        break;
    case SHOW_TABLE:
        showPanel(g);
        break;
    case FAIR_GAME:
        stallPanel(g);
        break;
    case POT_FLIGHT:
        flightPanel(g);
        break;
    case COUNT_PAGE:
        countPanel(g);
        break;
    case ROUND_PAGE:
        roundPanel(g);
        break;
    case WING_PAGE:
        wingPanel(g);
        break;
    case LABEL_PAGE:
        labelPanel(g);
        break;
    case WATCH_PAGE:
        watchPanel(g);
        break;
    case CLASS_PAGE:
        classPanel(g);
        break;
    case NEST_PAGE:
        nestPanel(g);
        break;
    case SORT_PAGE:
        sortPanel(g);
        break;
    case HILL_GLIDE:
    case HILL_TALL:
        hillPanel(g);
        break;
    case BRAID_PAGE:
        braidPanel(g);
        break;
    case HAUL_PAGE:
        haulPanel(g);
        break;
    case PALACE_PAGE:
        palacePanel(g);
        break;
    case AUDIENCE_PAGE:
        audiencePanel(g);
        break;
    case FURNACE_PAGE:
        furnacePanel(g);
        break;
    case ABBEY_PAGE:
        abbeyPanel(g);
        break;
    case GREY_PAGE:
        greyPanel(g);
        break;
    case ASH_PAGE:
        ashPanel(g);
        break;
    case SUPPER_PAGE:
        supperPanel(g);
        break;
    case SLEEVE_PAGE:
        sleevePanel(g);
        break;
    case FARSTEP_PAGE:
        farstepPanel(g);
        break;
    case QUAY_PAGE:
        quayPanel(g);
        break;
    case SAND_PAGE:
        sandPanel(g);
        break;
    case RAIN_PAGE:
        rainPanel(g);
        break;
    case SHIP_PAGE:
        shipPanel(g);
        break;
    case THURSDAY:
        ticketPanel(g);
        break;
    case WORKSHOP:
        hammerPanel(g);
        break;
    case MILL_PAGE:
        millPanel(g);
        break;
    case GREEN_PAGE:
        greenPanel(g);
        break;
    case BUTTON_PAGE:
        buttonPanel(g);
        break;
    case PARCEL_PAGE:
        parcelPanel(g);
        break;
    case ESCORT_PAGE:
        escortPanel(g);
        break;
    case YARD_PAGE:
        yardPanel(g);
        break;
    case CASE_PAGE:
        filePanel(g);
        break;
    case STAR_PAGE:
        starPage(g);
        break;
    case POT_CHOICE:
        potChoicePanel(g);
        break;
    case MAKING_PAGE:
        benchPanel(g);
        break;
    case TRICKS_PAGE:
        tricksPanel(g);
        break;
    case BAND_PAGE:
        bandPanel(g);
        break;
    case FISH_BOOK:
        fishBook(g);
        break;
    case TABLE_GAMES:
        gamesPanel(g);
        break;
    case SWATCHES:
        swatchPanel(g);
        break;
    case STEWPOT:
        stewPanel(g);
        break;
    case MONEY:
        moneyPanel(g);
        break;
    case SWEET_COUNTER:
        sweetPanel(g);
        break;
    case MUDDY_KNEES:
        clubPanel(g);
        break;
    case BIG_QUESTION:
        questionPanel(g);
        break;
    case COTTAGE_BOOK:
        plansPanel(g);
        break;
    case INN_BOOK:
        innPanel(g);
        break;
    case FORGE_HEAT:
    case CART_SCALES:
    case SLOW_PULL:
        emberPanel(g);
        break;
    case PAN_STACK:
    case LAKE_LIGHTS:
    case LOW_SONG:
        deepPanel(g);
        break;
    case FAR_MAP:
        farMapPanel(g);
        break;
    case WHAT_NEXT:
        whatNextPanel(g);
        break;
    case FINERY_BOX:
        fineryPanel(g);
        break;
    case SHOP:
    case SUPPLIES:
        drawShop(g);
        break;
    case KEEPSAKES:
        keepsakePanel(g);
        break;
    case FIELD_GUIDE:
        guidePanel(g);
        break;
    case NAMING:
        friendPanel(g);
        break;
    case BOOK:
    case MAP:
        drawJournal(g);
        break;
    case ALBUM:
        albumPanel(g);
        break;
    case TRAVELS:
        travelsPanel(g);
        break;
    case PORTRAIT_PAGE:
        showPortrait(g);
        break;
    case MY_GUIDE:
        personalGuide(g);
        break;
    case MY_TRIP:
    case TRIP_CLUE:
    case TRIP_STEP:
        tripPanel(g);
        break;
    case RECAP:
        recapPanel(g);
        break;
    case CONTENTS:
        contentsPanel(g);
        break;
    case ROSE_WINDOW:
        rosePanel(g);
        break;
    case LOCK_PILOT:
        pilotPanel(g);
        break;
    case PAPER_FLEET:
        sailPanel(g);
        break;
    case WATER_CHOICE:
        chooseRiver(g);
        break;
    case SURVEY_GLASS:
        surveyPanel(g);
        break;
    case CLOCK_FACE:
        skyPlate(g);
        break;
    case SIGNPOST:
        signBoard(g);
        break;
    case WAYSIDE:
        if (g->inspected == RELAY || g->inspected == SHELL_KILN) {
            int print = g->inspected == SHELL_KILN ? WHEEL_PATTERN
                        : p.garland < HAWK_REST    ? SLEEPING_MAIL
                                                   : TREE_PATTERN;
            panel(432, 41, 185, 208);
            drawChapter(440, 49, print);
        }
        panel(23,288,594,173);
        icon(41,300,27,I_COMPASS,GOLD);
        label(79,295,1,GOLD,"%s",waymarks[g->inspected].name);
        paragraph(g->inspected == BARGE && g->school.keel ? keelNote(&p)
                                                          : inscription(&p,g->inspected),44,342,554,CREAM);
        if (g->inspected == FIRST_HIDE && !completed(&p, Q_WINGS))
            label(44, 425, 0, TEAL, "Y   Follow the shepherd");
        else if (g->inspected == HALF_HULL || g->inspected == SHELL_KILN) {
            label(44, 425, 0, TEAL, "Y   %s", potHint(g));
            if (potKnown(&p) && !(p.borrowers & HULL_LIT))
                label(272, 425, 0, CREAM, "X   Track pots");
        } else if (lineStation(g->inspected)) {
            label(44, 425, 0, TEAL, "Y   %s",
                  g->inspected == HUSH_CAVE    ? "Try the pipes"
                  : wireReady(&p)              ? "Copper post"
                  : g->inspected == LAMP_HOUSE ? "Signal glass"
                                               : "Hand brake");
            if (p.line && !(p.line & WIRE_LETTER))
                label(268, 425, 0, CREAM, "X   Track wire");
        } else if (g->inspected == BARGE) {
            label(44,425,0,TEAL,"%s",g->school.keel ? "Y   Read the stern" : "Y   Rub the brass");
            if (!(p.towpath & ROAD_PASS))
                label(286,425,0,CREAM,"X   Track road");
        } else if (g->inspected == LAMP_LOFT) {
            label(44, 425, 0, TEAL, "%s",
                  coastalTea(g) ? "Y   Join them for tea" : "Y   Wait for tea at 12:40");
        } else if (windowSeat(&p, g->inspected)) {
            label(44,425,0,TEAL,"%s",wayAction(&p,g->inspected));
            label(257,425,0,CREAM,"%s",windowSeat(&p,g->inspected));
        } else if (millEntrance(&p, g->inspected)) {
            label(44,425,0,TEAL,"%s",millEntrance(&p,g->inspected));
            if (cluePlace(g->inspected) && !(p.towpath & ROAD_PASS))
                label(285,425,0,CREAM,"X   Track road");
        } else
            label(44,425,0,TEAL,"%s",wayAction(&p,g->inspected));
        label(472,425,0,GOLD,"A   Close");
        break;
    case TALK:
#if defined(__APPLE__)
        if (TOUCH_UI) {
            dfConversation(g);
            break;
        }
#endif
        if (g->stories.mode >= QUESTIONS) {
            questionsPanel(g);
            break;
        }
        if (g->stories.mode) {
            talesPanel(g);
            break;
        }
        for (int i = 0; i < 8; i++)
            rect(0, 282 + i * 4, 640, 4, INK, 10 + 12 * i);
        rect(0, 314, 640, 166, INK, 255);
        rect(0, 313, 640, 2, GOLD, 191);
        rect(24, 293, 592, 46, INK, 250);
        rect(24, 292, 592, 2, GOLD, 245);
        rect(24, 293, 4, 44, GOLD, 240);
        rect(612, 293, 4, 44, GOLD, 240);
        char receipt[72];
        if (talkReceipt(g, receipt, sizeof receipt)) {
            int w = textWidth(receipt, 0);
            panel(591 - w, 16, w + 28, 41);
            label(605 - w, 25, 0, CREAM, "%s", receipt);
        }
        icon(41, 302, 28, I_SUN, GOLD);
        label(80, 298, 1, GOLD, "%s", talkHeading(g));
        // The arrow led here for a story or a question, and A only says hello
        const Task *sent = g->pin ? NULL : questStep(g, p.tracked);
        const bool cameFor = sent && sent->site == g->dialog;
        if (canDiscuss(&p, g->dialog)) {
            const bool ask = cameFor && (p.tracked == Q_TABLE || p.tracked == Q_BASKET);
            label(450, 303, 0, ask ? GOLD : TEAL, "R1   Questions");
            if (ask)
                rect(450, 327, textWidth("R1   Questions", 0), 2, GOLD, 255);
        }
        paragraph(g->msg, 40, 344, 560, CREAM);
        if (g->dialog == FOX_PERCH && p.skyInk) {
            icon(396, 302, 27, I_CHECK, TEAL);
            label(429, 303, 0, TEAL, "Quest complete");
            label(43, 444, 0, TEAL, "X   Quest list");
        } else if (memoryIndex(g->dialog) >= 0) {
            const bool story = cameFor && p.tracked == Q_QUILT;
            label(43, 444, 0, story ? GOLD : TEAL, "X   Stories");
            if (story)
                rect(43, 468, textWidth("X   Stories", 0), 2, GOLD, 255);
        }
        if (skyPass(g))
            label(200, 444, 0, TEAL,
                  p.area == HOURWELL      ? "Y  Send forever       A  Leave"
                  : g->dialog == SKY_DIAL ? "Y  To the Noon Cage      A  OK"
                  : g->dialog == SUN_DAIS ? "Y  Down the stair        A  OK"
                                          : "Y  Mail ladder           A  OK");
        else if (offerWatch(g))
            label(212, 444, 0, TEAL, "Y  Follow the Watch         A  OK");
        else if (g->dialog == WICK && p.secondFire)
            label(280, 444, 0, TEAL, "A  See the city      B  Step away");
        else if (g->dialog == HEALER) {
            if (g->wild.ivi != IVI_CHAT) {
                icon(43, 417, 25, g->wild.ivi == IVI_DRAGONS ? I_BOOK : I_CHECK, TEAL);
                if (g->wild.ivi == IVI_CLOAK)
                    label(76, 418, 0, TEAL, "Mosscloak    /    Select then Left twice");
                else if (g->wild.ivi == IVI_DRAGONS)
                    label(76, 418, 0, TEAL, "New story    /    Six Kinds of Dragon");
                else if (g->wild.ivi == IVI_STEPS)
                    label(76, 418, 0, TEAL, "Four Pages for Ivi    /    Soft step learned");
                else
                    label(76, 418, 0, TEAL, "%s    /    %s",
                          g->wild.ivi == IVI_LAMP ? "Tor's Window complete" : "Tor's lamp",
                          kinds[lampKind(&p)].name);
            }
            label(274, 444, 0, TEAL, "%s",
                  p.nightlight ? "Y   Change lamp     A   OK" : "Y   Tor's window     A   OK");
        } else if (g->dialog == INNKEEPER)
            label(258, 444, 0, TEAL, "Y  Wait for dawn     B  Step away");
        else if (g->dialog == TRADER && (p.towpath & ROAD_PASS))
            label(177, 444, 0, TEAL, "Y  East cart / 25 min     A  Trade     B  Leave");
        else if (g->dialog == TRADER)
            label(394, 444, 0, TEAL, "A  Trade      B  Leave");
        else if (canTakeTea(g))
            label(273, 444, 0, GOLD, "Y   Join them for tea       A   OK");
        else if (sharedPlace(g) >= 0) {
            label(180, 444, 0, GOLD, "Y  Inspect %s", waymarks[sharedPlace(g)].name);
            label(533, 444, 0, TEAL, "A  OK");
        } else if (counterOffer(g) >= 0)
            label(302, 444, 0, TEAL, "Y  Shop       A  OK");
        else
            label(533, 444, 0, TEAL, "A  OK");
        break;
    case PAUSE: {
        if (g->card && !TOUCH_UI) {
            panel(27, 7, 586, 70);
            label(-320, 13, 0, GOLD, "Save failed! %s", cardReason(g->card));
            label(-320, 42, 0, CREAM, "%s",
                  g->card == CARD_READ_ONLY ? "Plug in. Ask for help before you quit."
                                            : "Keep power on. Try Save now.");
        }
        char who[NAME_LETTERS + 1], time[32], journey[80];
        travelerName(&p, who);
        playedTime(&p, time, sizeof time);
        snprintf(journey, sizeof journey, "%s%sLv %d     %s", who, *who ? "     " : "",
                 travelerLevel(&p), time);
#if defined(__APPLE__)
        if (TOUCH_UI) { touchPause(g,journey); return; }
#endif
        int width = textWidth(journey, 0) + 28;
        if (width < 404)
            width = 404;
        panel(320 - width / 2, 78, width, 362);
        label(-320, 387, 0, GOLD, "L2  Portrait    R2  What was I doing?");
        label(-320, 411, 0, TEAL, "X  Quests   Y  Story   L1  World   R1  Trips");
        label(-320, 88, 1, GOLD, "%s", places[p.area].name);
        label(-320, 122, 0, TEAL, "%s", journey);
        const char *items[] = {"Resume",   "What shall I do next?", "Field notes",             "Save now",
                               "Settings", "Controller check",      "Save and return to title"};
        for (int j = 0; j < 7; j++)
            row(g, j, 145, 149 + j * 33, 350, items[j]);
        label(350, 284, 0, TEAL, "%s", g->opt.firstPerson ? "First person" : "Third person");
        if (g->saved)
            label(384, 251, 0, TEAL, "Saved");
        break;
    }
    case OPTIONS: {
#if defined(__APPLE__)
        if (TOUCH_UI) { touchSettings(g); break; }
#endif
        Settings s = g->opt;
        panel(88, 6, 464, 468);
        label(-320, 10, 1, GOLD, "Settings");
        const char *keys[] = {
            "Difficulty",      "Default guide",      "Aim assist", "Look speed", "Invert vertical",
            "Master volume",   "Music",         "Effects",    "3D width",   "Performance",
            "Stick dead zone", "Steady camera", "Camera view", "Running",
            "Camera turns itself"};
        const char *modes[] = {"Story", "Adventure", "Legend"};
#if defined(__APPLE__)
        keys[8] = "World detail";
#endif
        int vals[] = {0,
                      s.guide,
                      s.assist,
                      s.speed,
                      s.invert,
                      s.volume,
                      s.music,
                      s.effects,
                      resolution[s.res],
                      s.stats,
                      deadPercent(s.deadzone),
                      s.steady,
                      s.firstPerson,
                      s.running,
                      s.follow};
        static const char *const running[] = {"Hold L2", "Press L2 once", "Always"};
        for (int i = 0; i < COUNT(keys); i++) {
            row(g, i, 104, 46 + 26 * i, 432, keys[i]);
            char b[22];
            snprintf(b, sizeof b, "%d%s", vals[i], i == 10 ? "%" : "");
#if defined(__APPLE__)
            if (i == 8) snprintf(b, sizeof b, "%d%%", (int[]){50,67,85,100}[s.res]);
#endif
            label(364, 49 + 26 * i, 0, TEAL, "%s",
                  !i        ? modes[s.mode]
                  : i == 1 && s.guide && s.trail ? "On, with lights"
                  : i == 11 && s.steady ? "On, no hit flash"
                  : i == 13 ? running[s.running]
                  : i == 12 ? (s.firstPerson ? "First person" : "Third person")
                  : i == 1 || i == 2 || i == 4 || i == 9 || i == 11 || i == 14 ? vals[i] ? "On" : "Off"
                                                                    : b);
        }
        rect(104, 440, 432, 1, GOLD, 120);
        label(-320, 445, 0, CREAM, "%s", g->shelf.settings
              ? "Left / Right   Change       B   Save and back"
              : "Left / Right  Change   Y  My guide   B  Save and back");
        break;
    }
    case PAD_CHECK: {
#if defined(__APPLE__)
        if (TOUCH_UI) { touchHelp(g); break; }
#endif
        panel(44, 30, 552, 420);
        label(-320, 41, 1, GOLD, "Controller check");
        label(-320, 81, 0, g->pad.connected ? TEAL : GOLD, "%s",
              g->pad.connected ? "Press one control at a time"
                               : "Connect a controller to check it");
        const char *names[] = {"A",  "B",  "X",    "Y",    "L1",    "R1",    "L2",
                               "R2", "Up", "Down", "Left", "Right", "Start", "Select"};
        for (int i = 0; i < COUNT(names); i++) {
            int x = 69 + i % 7 * 73, y = 118 + i / 7 * 39;
            int down = g->pad.buttons & (1u << i);
            rect(x, y, 65, 32, down ? TEAL : 0x243752, 255);
            label(-x - 32, y + 4, 0, down ? INK : CREAM, "%s", names[i]);
        }
        for (int i = 0; i < 2; i++) {
            int x = 142 + i * 150, y = 270;
            rect(x - 54, y - 54, 109, 109, g->pad.buttons & WONDER ? 0x2f7472 : 0x243752, 255); // Clicked
            int dead = deadPercent(g->opt.deadzone) * 54 / 100;
            rect(x - dead, y - dead, dead * 2, dead * 2, 0x466070, 220);
            rect(x - 53, y, 107, 1, CREAM, 130);
            rect(x, y - 53, 1, 107, CREAM, 130);
            rect(x - 4 + g->pad.axes[i * 2] * 51, y - 4 + g->pad.axes[i * 2 + 1] * 51, 9, 9, GOLD,
                 255);
            label(-x, 331, 0, CREAM, "%s", i ? "Look" : "Move");
            label(399, 216 + i * 56, 0, CREAM, "%s   %.0f%%", i ? "R2" : "L2",
                  g->pad.axes[4 + i] * 100);
            rect(400, 245 + i * 56, 149, 13, 0x243752, 255);
            rect(400, 245 + i * 56, 149 * g->pad.axes[4 + i], 13, TEAL, 255);
        }
        label(-320, 367, 0, GOLD, "Start + Select together exits on Tekko");
        label(-320, 407, 0, CREAM, "B   Back to pause");
        break;
    }
    case HELP: {
        if (p.area == KITE_SEA) {
            flightControls();
            break;
        }
#if defined(__APPLE__)
        if (TOUCH_UI) { touchHelp(g); break; }
#endif
        FieldInk ink;
        FieldLeaf leaf = fieldLeaf(&p, g->row, &ink);
        panel(17, 16, 606, 448);
        icon(40, 38, 32, I_BOOK, GOLD);
        label(86, 29, 1, GOLD, "%s", leaf.title);
        label(506, 44, 0, TEAL, "%d  /  %d", g->row + 1, fieldLeaves(&p));
        rect(40, 85, 558, 2, 0x435370, 255);
        for (int i = 0; i < NOTE_ROWS; ++i) {
            FieldLine line = leaf.lines[i];
            if (!line.name)
                break;
            int y = 102 + i * 38;
            if (!(i & 1))
                rect(34, y - 5, 572, 34, 0x2d405e, 187);
            label(45, y, 0, TEAL, "%s", line.name);
            label(247, y, 0, CREAM, "%s", line.use);
        }
        rect(40, 408, 558, 2, 0x435370, 255);
        label(-320, 423, 0, GOLD, "L1   Back a page      R1   Next page      B   Pause");
        break;
    }
    case CHOICE:
        if (g->hatching) {
            rect(187, 426, 266, 35, INK, 214);
            label(-320, 431, 0, CREAM, "A   Skip      B   Step back");
            break;
        }
        panel(60, 248, 520, 217);
        label(-320, 267, 1, GOLD, "A dragon called Cinder");
        wrap("A voice like a tiny bell. 'Will you take me with you? Or shall I warm your village?'",
             82, 312, 45);
#if defined(__APPLE__)
        if (TOUCH_UI) {
            touchChoiceButton(73,384,208,66,"Travel with me",TOUCH_ROW,0,A);
            touchChoiceButton(287,384,280,66,"Watch over Brindlewick",TOUCH_ROW,1,A);
            break;
        }
#endif
        row(g, 0, 79, 373, 482, "Travel with me");
        row(g, 1, 79, 415, 482, "Watch over Brindlewick");
        break;
    }
    if (g->pen.open)
        penPanel(g);
    if (g->page == PLAY && g->wind.carry)
        herdPanel(g);
    if (g->lowPower && !g->card && !g->notice && g->page == PAUSE) {
        int y = 19;
        panel(96, y, 448, 46);
        label(-320, y + 11, 0, GOLD, "Battery %d%%    %s", g->battery,
              "Plug in and save now");
    }
    if (g->card && g->page == PLAY && !g->notice) {
#if defined(__APPLE__)
        if (TOUCH_UI) dfPlayMessage(-1,GOLD,"Unsaved   /   Pause",NULL,111);
        else
#endif
        {
            rect(196, 108, 248, 35, INK, 218);
            label(-320, 113, 0, GOLD, "Unsaved     /     Start");
        }
    } else if (g->lowPower && g->page == PLAY && !g->notice && !g->wild.progress) {
#if defined(__APPLE__)
        if (TOUCH_UI) {
            char status[64];
            snprintf(status,sizeof status,"%s   %d%%",g->battery<=5 ? "Plug in now" : "Low battery",g->battery);
            dfPlayMessage(-1,GOLD,status,NULL,111);
        } else
#endif
        {
            rect(432, 102, 195, 33, INK, 227);
            label(-529, 106, 0, GOLD, "%s   %d%%", g->battery <= 5 ? "Plug in now" : "Low battery",
                  g->battery);
        }
    }
    if (g->notice && !(g->page == PAUSE && g->card) &&
        ((g->page == PLAY && !g->wild.progress && !g->wild.glass && !g->wild.road && !neighborInView(g) && !g->stag.glass) ||
         g->page == PAUSE)) {
        int y = g->page == PLAY ? (p.area == VAULT && p.puzzle < 3 ? 302 : 110) : 144;
        if (g->page == PLAY &&
            (p.area == TRAINING || inMeridian(p.area) || (p.area == BLACKROOT && g->stag.active) ||
             (p.area == FIELD && (p.keeper & LIFT_OPEN) && p.x > 383) || g->fight.conflict ||
             drawing(g) || (g->attack && g->fight.action.form == GREAT_TOLL)))
            y = g->target < 0 ? 426 : g->saved ? 330 : 355;
        // Coming straight from the house next door, the town name
        // can still be up. Leave the painted sign above the door clear.
        if (g->page == PLAY && y == 110 && g->target >= 0 &&
            ((g->target >= CALL_DOOR && g->target < CALL_OUT) ||
             (g->target >= VISIT_DOOR && g->target < VISIT_OUT) || parlorAt(g->target) >= 0))
            y = 274;
        if (g->page == PLAY && p.area == KITE_SEA)
            y = 345;
        if (g->page == PLAY && y >= 280 && y < 377 && (g->skillTimer || g->storyTimer || g->outfitTimer || g->foundTimer))
            y = 270;
#if defined(__APPLE__)
        if (TOUCH_UI && g->page == PLAY) {
            char text[256];
            if (!dfRivalMessageShown(g)) {
                touchWording(g->msg,text,sizeof text);
                dfPlayMessage(-1,GOLD,text,NULL,111);
            }
        } else
#endif
        {
            rect(62, y, 516, 38, INK, 238);
            label(-320, y + 7, 0, GOLD, "%s", g->msg);
        }
    }
    if (g->opt.stats && (g->page == PLAY || (g->page == ROOT_RUN && g->leaf.state == CARVING))) {
        rect(6, 106, 346, g->p.area==FIELD ? 241 : 148, INK, 222);
        label(12, 111, 0, TEAL, "%.1f fps  %.2f ms   %d KiB", 1000 / fmaxf(.01, stats.frame),
              stats.frame, stats.rss);
        label(12, 134, 0, CREAM, "Sim %.2f    Draw %.2f", stats.sim, stats.render);
        label(12, 157, 0, CREAM, "Swap %.2f    %d actors", stats.present, stats.actors);
        label(12, 180, 0, CREAM, "%d tris   %d calls", stats.tris, stats.calls);
        label(12, 203, 0, CREAM, "%d cells   %d px   %d KiB", stats.cells,
#if defined(__APPLE__)
              appleDisplay.sceneWidth,
#else
              resolution[g->opt.res],
#endif
              stats.geometryKiB);
        if (stats.gatePending || stats.gateCells)
            label(12, 226, 0, TEAL, "Arch %d left  %d KiB  %.2f ms", stats.gatePending, stats.streamKiB, stats.streamMs);
        else
            label(12, 226, 0, TEAL, "Last arch step    %.2f ms", stats.lastStreamMs);
        if (g->p.area==FIELD) {
            label(12,249,0,CREAM,"%d near    %d far    %d cached",stats.nearCells,stats.farCells,stats.cachedCells);
            label(12,272,0,CREAM,"%d waiting    %d KiB terrain",stats.waitingCells,stats.terrainKiB);
            label(12,295,0,TEAL,"Prep %.2f    Upload %.2f",stats.cellCpuMs,stats.cellUploadMs);
            label(12,318,0,TEAL,"%d mid   %d wall   %d hill   %dK idx",stats.middleCells,
                  stats.wallCuts, stats.ridgeCuts, stats.horizonBytes/1024);
        }
    }
}
