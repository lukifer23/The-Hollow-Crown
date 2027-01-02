#include "DFPanels.h"
#include "DFTouchInput.h"
#include "textflow.h"
#include "fieldcraft.h"
#include "fieldmagic.h"
#include "warning.h"
#include "rig.h"
#include "dungeon.h"
#ifdef DF_REPLAY_AUDIT
#include "DFUnlit.h"
#endif
#include <limits.h>
#include <stdlib.h>

// All three bars, the equipped weapon and every transient combat cue
// must fit above the floating Guide and Gear controls. Use the same
// bounds as the status readout, even when both thumbs are busy.
static void announce(const char *text) {
    char *s=appleDisplay.vitals;
    size_t used=strlen(s);
    if (used<sizeof appleDisplay.vitals)
        snprintf(s+used,sizeof appleDisplay.vitals-used,". %s",text);
}

void dfBattleStrip(const Game *g,int id,const char *equipment,const char *plus) {
    const Save *p=&g->p;
    const Fight *f=&g->fight;
    const Sequence *a=&f->action;
    const Casts *c=&g->magic;
    bool glide=f->glide && !g->y && !p->riding && !g->dodge && styleReady(p,GLASS_WALKER);
    char fallback[64];
    snprintf(fallback,sizeof fallback,"%s%s",equipment,plus);
    const char *text=fallback;
    int tint=CREAM,chain=0,hammer=-1;
    float progress=-1;
    if (a->counter>1 && p->weapon && !p->riding && !g->dodge && !g->attack) {
        text=glide ? "Counter or roll" : "Counter";
        tint=GOLD;
    } else if (drawing(g)) {
        bool full=a->tension==STRING_POWER;
        text=!full ? "Drag to aim" : rank(p,ARCHERY)>=2 ? "Lift to pierce" : "Lift to fire";
        int drop=dfTouchBowTarget();
        if (drop) text=drop==DFBowRoll ? "Lift to roll" : "Lift to lower";
        tint=drop ? GOLD : full ? TEAL : CREAM;
        progress=a->tension/(float)STRING_POWER;
    } else if (glide) {
        bool cut=a->slip>1 && !g->shield && !g->cool;
        text=cut ? "Roll or Slipcut" : "Free roll";
        tint=TEAL;
    } else if (g->shield) {
        bool brace=f->brace==BRACE_TICKS && styleReady(p,HEARTH_GUARD);
        text=f->parry>1 ? "Parry ready" : brace ? "Braced" : "Guarding";
        tint=f->parry>1 ? TEAL : GOLD;
    } else if (id==MAUL && g->attack && a->form==GREAT_TOLL) {
        hammer=forms[GREAT_TOLL].duration-g->attack;
        text=a->clearNote ? "Clear note!" : a->released || hammer>=NOTE_CLOSE ? "Great Toll" :
             hammer+1>=NOTE_OPEN ? "Lift now" : "Hold Attack";
        tint=a->clearNote ? TEAL : CREAM;
    } else if (g->attack && a->form==KESTREL) {
        text=a->dive.crest ? "Kestrel   +9" : "Kestrel";
        tint=a->dive.crest ? TEAL : GOLD;
    } else if (storyGuide(g) && canDive(g) && !g->notice) {
        bool ready=g->energy>=(float)DIVE_COST, crest=ready && atCrest(g);
        text=crest ? "Kestrel +" : ready ? "Kestrel" : "18 stamina";
        tint=crest ? TEAL : ready ? GOLD : CREAM;
    } else if (!p->riding && a->slip>1 && !g->cool) {
        text="Slipcut";
        tint=TEAL;
    } else if ((f->conflict || g->gait.queueDodge) && !p->riding &&
               !g->dodge && !g->attack && !g->y && g->energy<rollStamina(g)) {
        text="Low stamina";
        tint=RUST;
    } else if (p->weapon==SWORD && !p->riding && !g->shield &&
               ((g->attackId==SWORD && g->attack) || a->window)) {
        if (a->form==SLIPCUT) {
            text="Slipcut";
            tint=TEAL;
        }
        else chain=a->form>=SUNFALL ? 3 : a->form+1;
    }
    if (text!=fallback) announce(text);
    bool mirror=keepLight(g) && (!c->shelter || g->shield);
    int wait=mirror ? (f->glow<c->beacon ? f->glow : c->beacon) :
             c->shelter ? c->shelter : c->cooldown ? c->cooldown : c->roots;
    if (p->riding || g->parade.active) wait=0;
    bool glow=drawing(g) && fireflyBow(p);
    bool timeline=progress>=0 || hammer>=0 || chain;
    bool saved=g->saved && !g->card;
    int w=timeline || wait || glow ? 171 : (int)fminf(saved ? 139 : 171,textWidth(text,0)+14);
    if (saved) dfSaveBadge(w);
    touchBox(13,76,w,29,7,INK,218);
    int end=13+w-7;
    if (wait) {
        char message[52];
        const char *effect=mirror ? "Mirror" : keepRoots(g) ? "Stop one hit" :
                           c->shelter ? "Half hit" : c->cooldown ? "Cuff rests" : "Roots rest";
        int seconds=(wait+59)/60;
        snprintf(message,sizeof message,"%s, %d s",effect,seconds);
        announce(message);
        snprintf(message,sizeof message,"%d",seconds);
        int width=textWidth(message,0);
        if (width>26) width=26;
        drawText(end-width,79,0,mirror || c->shelter ? TEAL : MUTED,message,width);
        end-=width+19;
        icon(end,80,17,mirror ? I_SPARK : c->roots && !c->cooldown && !c->shelter ?
             I_LEAF : I_SHIELD,mirror || c->shelter ? TEAL : MUTED);
        end-=3;
    }
    if (glow) {
        char message[48];
        if (c->shaftDelay) {
            int seconds=(c->shaftDelay+59)/60;
            snprintf(message,sizeof message,"Glow in %d s",seconds);
            announce(message);
            snprintf(message,sizeof message,"%d",seconds);
            end-=textWidth(message,0);
            drawText(end,77,0,MUTED,message,24);
        } else announce("Glow ready at five steps");
        end-=19;
        icon(end,78,17,I_SUN,c->shaftDelay ? MUTED : GOLD);
        end-=3;
    }
    drawText(20,timeline ? 76 : 79,0,tint,text,end-20);
    if (progress>=0) {
        touchBox(21,99,155,4,2,0x526887,255);
        if (progress>0) touchBox(21,99,155*progress,4,2,progress>=1 ? TEAL : GOLD,255);
    } else if (hammer>=0) {
        touchBox(21,99,155,4,2,0x526887,255);
        rect(21+4*NOTE_OPEN,99,4*(NOTE_CLOSE-NOTE_OPEN+1),4,a->clearNote ? TEAL : 0x389bff,255);
        rect(21+4*(int)fminf(hammer+1,37),96,4,8,GOLD,255);
    } else if (chain) {
        for (int j=0;j<3;++j)
            touchBox(21+j*53,99,49,4,2,j>=chain ? 0x526887 : chain>=3 ? TEAL : GOLD,255);
    }
}

// Keep routine confirmations beside the equipment name. When a timing
// strip needs the full width, keep its ticks in place and show the check
// in the clearance between the two panels.
void dfSaveBadge(int usedWidth) {
    announce("Saved");
    int width=textWidth("Saved",0)+12;
    if (usedWidth+width+3<=171) {
        int x=13+usedWidth+3;
        touchBox(x,76,width,29,7,INK,218);
        drawText(x+6,79,0,TEAL,"Saved",width-12);
    } else {
        int x=usedWidth>140 ? 180 : 16+usedWidth;
        touchBox(x,78,usedWidth>140 ? 18 : 26,24,7,0x134046,250);
        icon(x+(usedWidth>140 ? 0 : 3),80,usedWidth>140 ? 18 : 20,I_CHECK,TEAL);
    }
}

void dfReserveMessage(int x,int y,int w,int h) {
    DFPlayOverlay *o=&appleDisplay.overlay;
    if (o->count<COUNT(o->occupied) && w>0 && h>0)
        o->occupied[o->count++]=(DFPrompt){x,y,w,h};
}

void dfBeginMessages(const Game *g) {
    DFPlayOverlay *o=&appleDisplay.overlay;
    o->count=o->controls;
    o->displayed=0;
    // In ordinary travel the strip below the quest is unused. Keep
    // discoveries here, away from the character and nearby faces.
    const Save *s=&g->p;
    o->header=0;
    // The underground simulation flag also covers homes and shops.
    // Only the puzzle meters drawn by lockPanel occupy a second row.
    int a=s->area, foe=frameOpponent(g);
    bool lock=places[a].underground && (a==UNDERFAIR || inMeridian(a) ||
        (g->opt.guide && (inSkyworks(a) || inCitadel(a) || a==LEDGER ||
                         a==RILL || a==HUSH || a==ARCHIVE)));
    bool occupied=combatBanner(g) ? foe<0 || foe==CAPTAIN || foe==VESPER : foe>=0;
    if (!lock && !occupied && !g->cart.active && !g->line.active &&
        s->area!=KITE_SEA && s->area!=TRAINING && !g->parade.active &&
        !runningCourse(s->riding) && !(s->area==FIELD && s->garland==WAKING_WOOD) &&
        !g->wind.carry)
        o->header=199;
    DFPrompt p=appleDisplay.prompt;
    dfReserveMessage(p.x,p.y,p.w,p.h);
}

// Find a clear interval between the live thumb controls and previous
// notices. A free interval can widen only at an obstacle edge. Test
// those edges and the preferred baseline instead of scanning pixels.
static DFPrompt messageSpace(int width,int h,int preferredY) {
    DFPlayOverlay *o=&appleDisplay.overlay;
    DFPrompt best={0};
    int cost=INT_MAX;
    enum { top=109, left=12, right=628, bottom=471, gap=4 };
    for (int k=-1;k<2*o->count;++k) {
        int y=preferredY;
        if (k>=0) {
            DFPrompt b=o->occupied[k/2];
            y=k%2 ? b.y+b.h+gap : b.y-h-gap;
        }
        y=(int)clamp(y,top,bottom-h);
        int order[COUNT(o->occupied)],n=0;
        for (int i=0;i<o->count;++i) {
            DFPrompt b=o->occupied[i];
            if (b.y>=y+h+gap || b.y+b.h+gap<=y) continue;
            int pos=n++;
            while (pos && o->occupied[order[pos-1]].x>b.x) {
                order[pos]=order[pos-1];
                --pos;
            }
            order[pos]=i;
        }
        int from=left;
        for (int i=0;i<=n;++i) {
            DFPrompt b=i<n ? o->occupied[order[i]] : (DFPrompt){right+gap,0,0,0};
            int to=(int)fmin(right,b.x-gap);
            int w=(int)fmin(to-from,width);
            if (w>=60) {
                int x=(int)clamp(320-w/2,from,to-w);
                // Keep the middle of a fight clear. Protect legibility
                // before optimizing a few points of horizontal symmetry.
                int middle=y<297 && y+h>206 ? 96 : 0;
                int score=3*(width-w)+2*abs(y-preferredY)+abs(x+w/2-320)/2+middle;
                if (score<cost) {
                    cost=score;
                    best=(DFPrompt){x,y,w,h};
                }
            }
            if (from<b.x+b.w+gap) from=b.x+b.w+gap;
        }
    }
    return best;
}

static void messageReadout(DFPrompt b,const char *text,const char *detail) {
    DFPlayOverlay *o=&appleDisplay.overlay;
    if (o->displayed>=COUNT(o->messages)) return;
    int i=o->displayed++;
    o->messages[i].frame=b;
    snprintf(o->messages[i].text,sizeof o->messages[i].text,"%s%s%s",text,
             detail && *detail ? ". " : "",detail ? detail : "");
}

// Both a quest and the selected enemy use the same 428 x 36 heading.
// A hit report shares the top line with the incoming move. Health and
// the time to impact have separate tracks during a windup.
void dfOpponentBar(const Game *g,int id,const char *message,const char *move) {
    // The Big Dim has one health bar. A newly selected copy has
    // one hit point of its own. Showing 1/1 here looks like a heal
    // and gives away the answer before the traveler makes light.
    // Keep the warning and its clock tied to the actual opponent.
    int owner=decoy(id) ? BIG_DIM_FOE : id;
    const Encounter *definition=encounters+owner;
    const Enemy *enemy=g->enemy+id,*life=g->enemy+owner;
    const Fight *f=&g->fight;
    int health=(int)clamp(ceilf(100.f*life->hp/definition->hp),0,100);
    bool impact=f->impactTime && f->lastTarget==owner;
    char cue[160],status[96];
    int button=touchCue(message,cue,sizeof cue);
    if (impact) snprintf(status,sizeof status,"%s   %d",move,f->amount);
    else snprintf(status,sizeof status,"%d%%",health);
    int width=(int)fminf(170,textWidth(status,0));
    int x=615-width;
    touchBox(199,12,428,38,10,INK,238);
    Color tone=enemy->wind ? GOLD : enemy->stun ? TEAL : CREAM;
    drawText(211,13,0,tone,cue,x-222);
    drawText(x,13,0,impact ? TEAL : CREAM,status,width);
    if (button) {
        int height=(int)fmax(50,appleDisplay.minTap);
        touchCell(199,0,428,height,TOUCH_PRESS,0,button);
        touchName(cue);
    }
    // Health keeps a fixed scale. The gold clock builds above it.
    int bar=404;
    touchBox(211,42,bar,5,2,0x5b384e,255);
    int live=(int)clamp(bar*(float)life->hp/definition->hp,0,bar);
#ifdef DF_REPLAY_AUDIT
    if (owner==BIG_DIM_FOE) {
        DFDimTrace *tr=dfDimTrace+(id-BIG_DIM_FOE);
        tr->health=health;
        tr->live=live;
        tr->impact=impact ? f->amount : 0;
    }
#endif
    if (live) touchBox(211,42,live,5,2,enemy->stun ? TEAL : 0xf47563,255);
    if (enemy->wind) {
        int filled=(int)clamp(warningStrip(g,id)*bar/218.f,0,bar);
        touchBox(211,36,bar,4,2,0x795634,255);
        if (filled) touchBox(211,36,filled,4,2,GOLD,255);
    }
    snprintf(appleDisplay.objective,sizeof appleDisplay.objective,"%.50s, %d%% health%s%.88s",
             definition->name,health,strcmp(definition->name,cue) ? ". " : "",
             strcmp(definition->name,cue) ? cue : "");
}

void dfOpponentCue(const char *cue,Color tint) {
    DFPlayOverlay *overlay=&appleDisplay.overlay;
    char text[160];
    int button=touchCue(cue,text,sizeof text);
    if (button) {
        // Tap the actual move. Keep the modifier even when the shield
        // happens to be up as the finger lands on a changing prompt.
        if (button==A && !strcmp(text,"Frost")) button|=L;
        if (button==Y && !strcmp(text,"Glow")) button|=L;
        int h=(int)fmax(39,appleDisplay.minTap);
        int w=(int)fmax(h+28,textWidth(text,0)+34);
        bool row=overlay->header && h<=52;
        DFPrompt b=row ? (DFPrompt){199,53,w,h} : messageSpace(w,h,109);
        if (b.w) {
            touchHoldButton(b.x,b.y,b.w,b.h,text,button);
            dfReserveMessage(b.x,b.y,b.w,b.h);
            if (row) overlay->header=b.x+b.w+6;
        }
        return;
    }
    // The puzzle can already own the right side of this row.
    if (!overlay->header) {
        dfPlayMessage(-1,tint,text,NULL,109);
        return;
    }
    int w=(int)fmin(428,textWidth(text,0)+26);
    int x=199;
    touchBox(x,54,w,34,9,INK,234);
    drawText(x+10,59,0,tint,text,w-20);
    messageReadout((DFPrompt){x,54,w,34},text,NULL);
    overlay->header=x+w+6;
}

void dfGustWarning(const char *message,Color tint,int ticks,int duration) {
    DFPrompt b={199,54,428,43};
    touchBox(b.x,b.y,b.w,b.h,10,INK,231);
    drawText(212,59,0,tint,message,402);
    if (duration>0) {
        touchBox(211,86,404,5,2,0x516779,255);
        int filled=(int)(404*clamp((float)ticks/duration,0,1));
        if (filled>2) touchBox(211,86,filled,5,2,tint,255);
    }
    messageReadout(b,message,NULL);
}

// Measure whole words on both lines. A place name and its direction
// have an authored divider. Prefer that break over a stranded last word.
typedef struct {
    char first[256];
    const char *second;
    int width;
} NoticeLines;

static NoticeLines breakNotice(const char *text,int width,int room) {
    NoticeLines lines={0};
    int left=0, best=INT_MAX, end=0;
    if (strlen(text)>=sizeof lines.first || strchr(text,'\n')) return lines;
    for (int i=0;text[i];) {
        if (text[i]!=' ') {
            left+=advance((unsigned char)text[i++],0);
            continue;
        }
        int j=i;
        while (text[j]==' ') j++;
        bool divider=j-i>=2 && text[j]=='/' && text[j+1]==' ';
        if (divider) {
            j++;
            while (text[j]==' ') j++;
        }
        int before=left;
        for (int k=i;k<j;k++) left+=advance((unsigned char)text[k],0);
        int right=width-left;
        if (before && right) {
            int span=before>right ? before : right;
            int score=divider && span<=room ? 0 : span;
            if (score<best) {
                best=score;
                end=i;
                lines.second=text+j;
                lines.width=span;
            }
        }
        i=j;
    }
    if (end) memcpy(lines.first,text,end);
    return lines;
}

// A warning may arrive alongside both a skill gain and the Switch
// target. Use free space below the vitals or beside the far edge
// instead of covering a tall opponent's face. Respect edited grips.
static DFPrompt edgeMessage(int w,int h) {
    const DFPlayOverlay *o=&appleDisplay.overlay;
    if (w>221) return (DFPrompt){0};
    DFPrompt best={0};
    for (int side=0;side<2;++side) {
        int x=side ? 628-w : 12, y=109;
        // A single row of Guide buttons commonly sits below the
        // vitals. Move down to its edge, including a mirrored grip.
        for (int i=0;i<o->count && y+h<=260;++i) {
            DFPrompt b=o->occupied[i];
            if (x+w+4<=b.x || x>=b.x+b.w+4 || y+h+4<=b.y || y>=b.y+b.h+4) continue;
            y=b.y+b.h+4;
            i=-1;
        }
        if (y+h<=260 && (!best.w || y<best.y)) best=(DFPrompt){x,y,w,h};
    }
    return best;
}

void dfPlayMessage(int symbol,Color tint,const char *text,const char *detail,int preferredY) {
    DFPlayOverlay *o=&appleDisplay.overlay;
    int lead=symbol<0 ? 13 : 42;
    int width=textWidth(text,0),second=detail ? textWidth(detail,0) : 0;
    int desired=(int)fmax(70,fmax(width,second)+lead+13);
    bool two=detail && *detail;
    int available=o->header ? (int)fmax(0,627-o->header) : 0;
    bool compact=desired<=available || (available>=260 && !two && desired<=available*1.65f);
    // A skill gain and a target switch can leave a narrow strip beside
    // the rank. Fit both whole lines there before covering a tall foe's
    // attack. Keep the same type size and the full touch target.
    if (!compact && !two && available>=120 && preferredY<150 && o->header>199) {
        int room=available-lead-13;
        NoticeLines split=breakNotice(text,width,room);
        compact=split.width && split.width<=room;
    }
    bool wrap=compact && desired>available;
    int height=two || wrap ? 51 : 34;
    DFPrompt b=compact ? (DFPrompt){o->header,54,(int)fmin(available,desired),height} :
                           messageSpace(desired,two ? 60 : 34,preferredY);
    if (!compact && !two && width>1.08f*(b.w-lead-13)) {
        DFPrompt wide=messageSpace((width+1)/2+lead+51,60,preferredY);
        if (wide.w-lead-13>.65f*(b.w-lead-13)) {
            b=wide;
            wrap=true;
        }
    }
    bool atEdge=false;
    if (!compact && !two && preferredY<150 && appleDisplay.battleShift<-.02f) {
        DFPrompt side=edgeMessage(desired,34);
        if (!side.w) {
            NoticeLines split=breakNotice(text,width,221-lead-13);
            if (split.width) side=edgeMessage(split.width+lead+13,60);
        }
        if (side.w) {
            b=side;
            atEdge=true;
            wrap=b.h==60;
        }
    }
    if (!b.w) return;
    NoticeLines lines={0};
    bool nearSight=!atEdge && preferredY<150 && b.y+b.h>174 && b.y<295 && !two;
    if (wrap || nearSight) {
        lines=breakNotice(text,width,b.w-lead-13);
        if (nearSight && lines.width) {
            DFPrompt above=messageSpace(lines.width+lead+13,60,preferredY);
            if (above.y+above.h<=174 && above.w-lead-13>=.8f*lines.width) {
                b=above;
                wrap=true;
            }
        }
    }
    if (compact) {
        if (wrap && lines.width && lines.width+lead+13<b.w)
            b.w=lines.width+lead+13;
        o->header+=b.w+6;
    }
    dfReserveMessage(b.x,b.y,b.w,b.h);
    messageReadout(b,text,detail);
    if (b.w<lead+80) lead=13;
    touchBox(b.x,b.y,b.w,b.h,11,INK,231);
    if (lead>13) icon(b.x+9,b.y+(b.h-26)/2,26,symbol,tint);
    int x=b.x+lead,room=b.w-lead-13;
    int y=b.y+(b.h==51 ? 1 : 5);
    if (wrap && lines.width && lines.width<=room*1.25f) {
        drawText(x,y,0,tint,lines.first,room);
        drawText(x,y+25,0,tint,lines.second,room);
    } else if (wrap) dfPanelWrap(x,y,room,2,text,tint);
    else {
        drawText(x,y,0,tint,text,room);
        if (two) drawText(x,y+25,0,tint==GOLD ? TEAL : CREAM,detail,room);
    }
}


static bool pointerFits(int x,int y) {
    const DFPlayOverlay *o=&appleDisplay.overlay;
    if (x<14 || x>626 || y<116 || y>391) return false;
    for (int i=0;i<o->count;++i) {
        DFPrompt b=o->occupied[i];
        if (x+13>b.x && x-13<b.x+b.w && y+13>b.y && y-13<b.y+b.h) return false;
    }
    return true;
}

// A low ceiling can put a helmet behind the battle header. Keep the
// arrow clear of the face and point inward from beside the upper arm.
void dfFoePointer(int kind,int x,int top,float scale,Color tint) {
    float width=fmaxf(.32f,species[kind].radius);
    float crest=kind==DROWNED_CAPTAIN ? .72f : kind==SENTINEL ? .113f : .057f;
    int above=top-13-(int)roundf(scale*crest);
    int cx=x,cy=above,side=0;
    if (!pointerFits(cx,cy)) {
        int gap=12+(int)roundf(scale*width*1.32f);
        int height=(int)roundf(scale*targetHeight(kind));
        int first=x>320 ? 1 : -1;
        for (int k=0;k<4 && !side;++k) {
            int row=(int)clamp(top+height*(.41f+.23f*k),117,386);
            for (int j=0;j<2;++j) {
                int dir=j ? -first : first;
                int u=x+gap*dir;
                if (!pointerFits(u,row)) continue;
                cx=u; cy=row; side=dir;
                break;
            }
        }
        if (!side) {
            // The foe can span both edges when pressed against a wall.
            // Look for open space below the helmet along its outline.
            cx=x;
            cy=(int)clamp(top+height*1.29f,122,376);
            if (!pointerFits(cx,cy)) return;
        }
    }
    dfReserveMessage(cx-11,cy-11,22,22);
    for (int pass=0;pass<2;++pass) {
        int r=pass ? 6 : 9;
        Color c=pass ? tint : INK;
        for (int i=-r;i<=r;++i) {
            int tip=r-abs(i)-3;
            int wide=pass ? 4 : 7;
            if (!side) rect(cx+i,cy+tip-wide/2,1,wide,c,255);
            else rect(cx-side*tip-wide/2,cy+i,wide,1,c,255);
        }
    }
}

// Move only an auxiliary chain number, never the aiming sight or
// the spell target. Anchor the number next to the covered creature.
bool dfLinkNumber(int *x,int *y) {
    const DFPlayOverlay *o=&appleDisplay.overlay;
    int cx=*x,cy=*y,score=96*96;
    for (int dy=-90;dy<=90;dy+=6) {
        for (int dx=-90;dx<=90;dx+=6) {
            int u=*x+dx,v=*y+dy;
            int cost=dx*dx+dy*dy;
            if (cost>=score || u<20 || u>620 || v<120 || v>388) continue;
            bool clear=true;
            for (int i=0;i<o->count && clear;++i) {
                DFPrompt b=o->occupied[i];
                clear=(u+14<=b.x || u-14>=b.x+b.w || v+15<=b.y || v-15>=b.y+b.h);
            }
            if (clear) { cx=u; cy=v; score=cost; }
        }
    }
    if (score==96*96) return false;
    *x=cx; *y=cy;
    dfReserveMessage(cx-11,cy-12,22,24);
    return true;
}

void dfStudyMeter(const char *name,const char *status,int ticks,int duration,Color tint,bool pulses) {
    DFPrompt b=appleDisplay.prompt;
    if (!b.w || !b.h) return;
    char text[160];
    snprintf(text,sizeof text,"%s%s%s",name,status ? "   /   " : "",status ? status : "");
    int center=b.x+b.w/2;
    // Keep the original press alive as the cue becomes a progress
    // meter. Shifted text must never cancel a held sketch.
    touchCell(b.x,b.y,b.w,b.h,TOUCH_PRESS,0,L);
    touchName(text);
    b.w=(int)fmin(b.w,fmax(246,textWidth(text,0)+34));
    b.x=center-b.w/2;
    touchBox(b.x,b.y,b.w,b.h,12,INK,231);
    int y=b.y+b.h-11;
    drawText(-center,b.y+(b.h-34)/2,0,CREAM,text,b.w-22);
    if (pulses) {
        for (int i=0;i<3;++i) {
            int x=center+(i-1)*53;
            touchBox(x-20,y+(i ? -3 : 2),40,5,2,ticks>=59+i*23 ? GOLD : 0x6a7386,255);
        }
    } else {
        int w=b.w-40;
        touchBox(b.x+20,y,w,5,2,0x536075,255);
        touchBox(b.x+20,y,(int)(w*clamp((float)ticks/duration,0,1)),5,2,tint,255);
    }
}

void dfWelcome(const Game *g) {
    if (frameOpponent(g)>=0 || g->cart.active || g->line.active) return;
    const Save *p=&g->p;
    bool first=brandNew(p);
    if (first && (p->travels[LEDGER_WALKED]<8 || g->tick<840)) {
        bool right=TOUCH_MOVE_RIGHT;
        dfPlayMessage(-1,CREAM,p->travels[LEDGER_WALKED]<8 ?
                      (right ? "Drag right side to walk" : "Drag left side to walk") :
                      (right ? "Drag left side to look" : "Drag right side to look"),NULL,420);
        return;
    }
    bool back=!first && g->welcome.back;
    const char *text=back ? "What was I doing?" : "What next?";
    touchSuggestion(text,back ? START|VIEW_TRIP : WONDER);
}

// The Captain spends feathers and the pupil spends breaths. Keep the
// current warning in the same place as other opponents' incoming moves.
void dfRivalBar(const Game *g) {
    const Bout *b=&g->bout;
    const Enemy *e=g->enemy+CAPTAIN;
    const char *message=b->rail && b->flurry ? "Call Guard now" : rivalBanner(g);
    char cue[96], breath[48], next[72];
    bool won=b->feathers<CAP_FEATHERS && b->lull && g->notice && !strncmp(g->msg,"A feather!",10);
    if (won && !e->wind && !b->flurry) message="Feather won!";
    touchWording(message,cue,sizeof cue);
    snprintf(breath,sizeof breath,"%s   %d",b->rail ? "Tick's breath" : "Breath",b->breaths);
    snprintf(next,sizeof next,b->watching ? "Avoid %s" : "Any move",
             b->watching==BY_ANSWER ? "a counter" : habitWord(b->watching));
    touchBox(199,12,428,77,10,INK,238);
    drawText(211,13,0,e->wind ? GOLD : e->stun ? TEAL : CREAM,cue,250);
    drawText(468,13,0,b->breaths==1 ? RUST : CREAM,breath,147);
    int row=404;
    touchBox(211,40,row,4,2,0x643549,255);
    if (e->wind) {
        int filled=(int)clamp(warningStrip(g,CAPTAIN)*row/218.f,0,row);
        if (filled) touchBox(211,40,filled,4,2,GOLD,255);
    }
    for (int j=0;j<CAP_FEATHERS;j++)
        touchBox(211+j*34,58,28,11,5,j<b->feathers ? GOLD : 0x485469,255);
    if (won)
        touchBox(211+b->feathers*34,58,(b->lull*28+47)/48,11,5,TEAL,255);
    drawText(430,51,0,TEAL,next,183);
    dfReserveMessage(199,12,428,77);
    snprintf(appleDisplay.objective,sizeof appleDisplay.objective,
             "Captain Clack. %s. %d feathers. %s. %s.",cue,b->feathers,breath,next);
}

bool dfRivalMessageShown(const Game *g) {
    if (!g->bout.running || !g->bout.remembers || frameOpponent(g)!=CAPTAIN) return false;
    // These events have a persistent readout in the fight header. Keep
    // the transient space for new advice such as closing the distance.
    const char *m=g->msg;
    return !strncmp(m,"A feather!",10) || !strncmp(m,"She remembers ",14) ||
           !strncmp(m,"Six feathers   /",16) || !strncmp(m,"One breath left",15) ||
           !strcmp(m,"Two breaths left") || !strcmp(m,"Three breaths left");
}

// The same reach and forward test used when the blow actually lands.
// The short return arc matters when a player rolls behind the shield.
static V sweepPoint(int area,const Enemy *e,float a,float reach) {
    float x=e->x+sinf(a)*reach,z=e->z+cosf(a)*reach;
    return (V){x,surface(area,x,z)+.052f,z};
}

static void sweptRim(int area,const Enemy *e,float radius,float middle,float half,
                     int n,float width,Color tone,Color lip) {
    float delta=2*half/n,start=middle-half;
    for (int k=0;k<n;++k) {
        float a=start+k*delta,b=a+delta;
        V end=sweepPoint(area,e,(a+b)*.5f,radius);
        if (!clear(area,e->x,e->z,end.x,end.z)) continue;
        V v=sweepPoint(area,e,a,radius-width*.31f);
        V w=sweepPoint(area,e,b,radius-width*.31f);
        quad(sweepPoint(area,e,a,radius),sweepPoint(area,e,b,radius),w,v,lip);
        quad(v,w,sweepPoint(area,e,b,radius-width),sweepPoint(area,e,a,radius-width),tone);
        if ((k%8)==3) {
            // Points turn inward from the limit. The heavier final
            // marks are also visible without a change in hue.
            float mark=width*(e->wind<13 ? 2.44f : 1.78f);
            tri(sweepPoint(area,e,a,radius-width),sweepPoint(area,e,b,radius-width),
                sweepPoint(area,e,(a+b)*.5f,radius-mark),lip);
        }
    }
}

void dfBlowMark(int area,const Enemy *e,float reach,Color tone) {
    int first=nv;
    float half=acosf(BLOW_MIN_COS),close=fminf(BLOW_NEAR,reach);
    float width=e->wind<13 ? .105f : .077f;
    Color lip=e->wind<13 ? 0xfff2d0 : 0xffd485;
    sweptRim(area,e,reach,e->aim,half,40,width,tone,lip);
    sweptRim(area,e,close,e->aim+PI,PI-half,24,width,tone,lip);
    for (int side=-1;side<=1;side+=2) {
        float a=e->aim+side*half;
        for (int j=0;j<8;++j) {
            float r=close+(reach-close)*j/8;
            float d=close+(reach-close)*(j+.83f)/8;
            V end=sweepPoint(area,e,a,d);
            if (!clear(area,e->x,e->z,end.x,end.z)) break;
            quad(sweepPoint(area,e,a,r),end,sweepPoint(area,e,a-side*width/d,d),
                 sweepPoint(area,e,a-side*width/r,r),j%3 ? tone : lip);
        }
    }
    // Keep a stable warning color under both warm and cold lamps.
    for (int i=first;i<nv;++i) verts[i].a=0;
}

// A sequence of low fletched arrows follows the actual shot plan.
// Both stroke and tip end at the same collision-tested segment.
void dfShotMark(V a,V b,float angle,float width,int piece,Color tone) {
    V side={width*cosf(angle),0,-width*sinf(angle)};
    V d=addV(b,scaleV(a,-1));
    int first=nv;
    if (piece%3==1)
        quad(addV(a,scaleV(side,.27f)),addV(b,scaleV(side,.42f)),
             addV(b,scaleV(side,-.42f)),addV(a,scaleV(side,-.27f)),tone);
    else {
        V waist=addV(a,scaleV(d,.25f));
        for (int s=-1;s<=1;s+=2) {
            V point=addV(a,scaleV(side,1.32f*s));
            quad(a,addV(a,scaleV(side,.42f*s)),addV(waist,scaleV(side,.42f*s)),waist,tone);
            tri(point,waist,b,tone);
            tri(point,b,addV(a,scaleV(side,1.71f*s)),0xffedbc);
        }
    }
    for (int i=first;i<nv;++i) verts[i].a=0;
}
