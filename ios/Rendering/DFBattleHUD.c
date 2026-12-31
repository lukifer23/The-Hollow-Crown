#include "DFPanels.h"
#include "fieldcraft.h"
#include "fieldmagic.h"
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
        tint=full ? TEAL : CREAM;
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
    int w=timeline || wait || glow ? 171 : (int)fminf(171,textWidth(text,0)+14);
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
    if (!places[s->area].underground && !g->cart.active && !g->line.active &&
        s->area!=KITE_SEA && s->area!=TRAINING && !g->parade.active &&
        !runningCourse(s->riding) && !(s->area==FIELD && s->garland==WAKING_WOOD) &&
        !g->wind.carry && !g->fight.conflict && frameOpponent(g)<0 && !combatBanner(g))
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

void dfPlayMessage(int symbol,Color tint,const char *text,const char *detail,int preferredY) {
    DFPlayOverlay *o=&appleDisplay.overlay;
    int lead=symbol<0 ? 13 : 42;
    int width=textWidth(text,0),second=detail ? textWidth(detail,0) : 0;
    int desired=(int)fmax(70,fmax(width,second)+lead+13);
    bool two=detail && *detail;
    int available=o->header ? 627-o->header : 0;
    bool compact=desired<=available || (available>=260 && !two && desired<=available*1.65f);
    bool wrap=compact && desired>available;
    int height=two || wrap ? 51 : 34;
    DFPrompt b=compact ? (DFPrompt){o->header,54,(int)fmin(available,desired),height} :
                           messageSpace(desired,two ? 60 : 34,preferredY);
    if (compact) o->header+=b.w+6;
    if (!compact && !two && width>1.08f*(b.w-lead-13)) {
        DFPrompt wide=messageSpace((width+1)/2+lead+51,60,preferredY);
        if (wide.w-lead-13>.65f*(b.w-lead-13)) {
            b=wide;
            wrap=true;
        }
    }
    if (!b.w) return;
    dfReserveMessage(b.x,b.y,b.w,b.h);
    messageReadout(b,text,detail);
    if (b.w<lead+80) lead=13;
    touchBox(b.x,b.y,b.w,b.h,11,INK,231);
    if (lead>13) icon(b.x+9,b.y+(b.h-26)/2,26,symbol,tint);
    int x=b.x+lead,room=b.w-lead-13;
    int y=b.y+(b.h==51 ? 1 : 5);
    if (wrap) dfPanelWrap(x,y,room,2,text,tint);
    else {
        drawText(x,y,0,tint,text,room);
        if (two) drawText(x,y+25,0,tint==GOLD ? TEAL : CREAM,detail,room);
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
