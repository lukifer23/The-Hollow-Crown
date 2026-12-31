#include "DFPanels.h"
#include "fieldcraft.h"
#include "fieldmagic.h"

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
