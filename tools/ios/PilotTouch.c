// Run one tick on forked menu states in the disposable host only.
// The pilot, save writer, animation history and command stream never
// receive a probed result. Only the real pilot calls finishSave().
#include "PilotTouch.h"
#include "render.h"
#include "DFGameHost.h"
#include "DFInput.h"
#include "DFNavigation.h"
#include <string.h>

static AppleDisplay panel;
static Game expected, trial;

static void startTrial(const Game *g) {
    dfHostCancel();
    appleDisplay=panel;
    memcpy(&trial,g,sizeof trial);
}

static void advance(Game *g,Cmd c) {
    visitInput(g,c);
    step(g,c);
}

// Check *all* Game bytes, including the ledger, queued save, confirmations,
// item counts, camera and sound. Padding differences can only leave a case
// open. Report a dormant cursor separately so it cannot hide a live one.
static const char *result(const Game *g) {
    if (!memcmp(&trial,&expected,sizeof trial)) return "exact";
    if (g->page==PAUSE && expected.page==PLAY && trial.page==PLAY) {
        static Game button, tap;
        memcpy(&button,&expected,sizeof button);
        memcpy(&tap,&trial,sizeof tap);
        tap.row=button.row;
        tap.oldRow=button.oldRow;
        if (memcmp(&tap,&button,sizeof tap)) return NULL;
        // Opening Pause sets row zero. Choosing Settings records row
        // four as the return position, replacing both parked cursors.
        memcpy(&tap,&trial,sizeof tap);
        advance(&button,(Cmd){.hit=START,.held=START});
        advance(&tap,(Cmd){.hit=START,.held=START});
        if (button.page!=PAUSE || tap.page!=PAUSE || button.row || tap.row) return NULL;
        button.row=tap.row=4;
        advance(&button,(Cmd){.hit=A,.held=A});
        advance(&tap,(Cmd){.hit=A,.held=A});
        if (button.page==OPTIONS && !memcmp(&tap,&button,sizeof tap)) return "cursor";
    }
    return NULL;
}

static void record(FILE *out,unsigned missing,const char *status,int index,const char *gesture,Cmd c) {
    fprintf(out,"EDGE\t%u\t%s\t%d\t%s\t%u\t%u\t%d\t%d\n",
            missing,status,index,gesture,c.hit,c.held,expected.page,expected.row);
}

static bool tapRegion(int i) {
    DFMenuItem item;
    if (!dfHostMenuItem(i,&item)) return false;
    double x=item.x+item.w*.5,y=item.y+item.h*.5;
    if (dfHostHit(x,y)!=i+1) return false;
    return dfHostLift(dfHostTapTarget(i+1),x,y);
}

static Cmd dispatch(void) {
    Cmd c=dfInputBuild(&trial,1);
    dfNavApply(&trial,&c);
    advance(&trial,c);
    dfNavAfterStep(&trial);
    return c;
}

static bool checkReel(const Game *g,Cmd pilot,FILE *out) {
    if (g->rod.mode!=LANDED && g->rod.mode!=SLIPPED) return true;
    int target=-1;
    for (int i=0;i<panel.count;++i) {
        const TouchRegion *r=panel.regions+i;
        if (r->target==TOUCH_ACTION && r->button==A) target=i;
    }
    if (target<0) return false;
    // Continuing the reel and then lifting must not answer the result.
    // Only a new tap may return to play or cast again.
    memcpy(&expected,g,sizeof expected);
    advance(&expected,pilot);
    startTrial(g);
    advance(&trial,(Cmd){0});
    if (memcmp(&expected,&trial,sizeof trial) || trial.page!=ANGLING ||
        trial.rod.mode!=g->rod.mode) return false;
    advance(&trial,(Cmd){0});
    if (trial.page!=ANGLING || trial.rod.mode!=g->rod.mode || !tapRegion(target)) return false;
    Cmd c=dispatch();
    if (c.hit!=A || c.held!=A ||
        (g->rod.mode==LANDED ? trial.page!=PLAY :
            trial.page!=ANGLING || trial.rod.mode!=CASTING)) return false;
    memcpy(&expected,&trial,sizeof expected);
    record(out,0,"release",target,"tap",c);
    return true;
}

static void compareActions(const Game *g,Cmd pilot,unsigned missing,FILE *out) {
    memcpy(&expected,g,sizeof expected);
    advance(&expected,pilot);
    startTrial(g);
    advance(&trial,(Cmd){0});
    if (!memcmp(&expected,&trial,sizeof trial)) {
        record(out,missing,"idle",-1,"none",(Cmd){0});
        return;
    }
    trial.sound=expected.sound;
    bool soundOnly=!memcmp(&expected,&trial,sizeof trial);
    for (int i=0;i<panel.count;++i) {
        const TouchRegion *r=panel.regions+i;
        // Host preferences and sustained contacts have their own tests.
        if (r->target==TOUCH_ADJUST || r->target==TOUCH_PRESS || r->target==TOUCH_HOLD) continue;
        // Never leave settings (which writes preferences) on a branch.
        // The missing action here is a toggle of the active camera row.
        if (g->page==OPTIONS && (r->target!=TOUCH_ROW || r->value!=12 || r->button!=RIGHT)) continue;
        if (g->page==PAUSE && (r->target!=TOUCH_ROW || r->value!=0 || r->button!=A)) continue;
        startTrial(g);
        if (!tapRegion(i) || appleDisplay.nearby.count>0) continue;
        Cmd c=dispatch();
        const char *match=result(g);
        if (match) {
            record(out,missing,match,i,"tap",c);
            return;
        }
    }
    DFTouchLayout layout=dfHostLayout();
    // Use the model drag path for a keepsake, even if another control
    // happens to have a similar label. Match the angular distance of
    // one steady step. No button or camera displacement is synthesized.
    if (g->page==KEEPSAKES && layout.rotatable && layout.preview) {
        for (int dir=-1;dir<=1;dir+=2) {
            startTrial(g);
            dfHostTurn(dir*.037);
            Cmd c=dispatch();
            const char *match=result(g);
            if (!match) continue;
            record(out,missing,match,-1,dir>0 ? "turn-right" : "turn-left",c);
            return;
        }
    }
    if (g->page!=OPTIONS && g->page!=PAUSE && layout.screen==DFMenu) {
        for (int dir=-1;dir<=1;dir+=2) {
            for (int axis=0;axis<(layout.zoom ? 3 : 2);++axis) {
                startTrial(g);
                if (axis==2) dfHostZoom(dir);
                else dfHostScroll(axis,dir);
                Cmd c=dispatch();
                const char *match=result(g);
                if (!match) continue;
                const char *move=axis==2 ? (dir<0 ? "zoom-out" : "zoom-in") :
                                 axis==1 ? (dir<0 ? "right" : "left") :
                                           (dir<0 ? "down" : "up");
                record(out,missing,match,-1,move,c);
                return;
            }
        }
    }
    record(out,missing,soundOnly ? "sound" : "open",-1,"none",(Cmd){0});
}

bool dfPilotTouch(const Game *g,Cmd pilot,unsigned sustained,FILE *out) {
    // Keep the same raw command accounting as audit.py, including all
    // observations for which a different gesture reaches the same result.
    if (g->page==PLAY || g->page==CREATE || g->page==DRESSING || g->page==TALK) return true;
    unsigned available=UP|DOWN|LEFT|RIGHT;
    for (int i=0;i<appleDisplay.count;++i) available|=appleDisplay.regions[i].button;
    unsigned missing=(pilot.hit|pilot.held)&~available;
    bool reel=g->page==ANGLING && (sustained&A) && !(pilot.hit&A);
    if (!missing && !reel) return true;
    panel=appleDisplay;
    bool ok=!reel || checkReel(g,pilot,out);
    if (missing) {
        if (g->page==TITLE || (g->page==OPTIONS && (g->row!=12 || pilot.hit!=A || pilot.held!=A)))
            ok=false;
        else compareActions(g,pilot,missing,out);
    }
    dfHostCancel();
    appleDisplay=panel;
    return ok;
}
