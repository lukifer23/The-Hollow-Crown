// Exercise real menu logic and Metal rendering against an isolated journey.
// A caller supplies a NEW disposable Scout directory, never a device path.
#include "DFGameHost.h"
#include "DFMetalGL.h"
#include "DFTouchInput.h"
#include "DFInput.h"
#include "render.h"
#include "items.h"
#include <assert.h>
#include <stdlib.h>

void meshChecks(void);

static Game *g;
static const char *gallery;

static void frameAt(double dt) {
    dfHostFrame(dt, NULL, 0, 0);
    if (*dfHostError()) fprintf(stderr, "Host error %s\n", dfHostError());
    assert(!*dfHostError());
}
static void draw(void) { frameAt(1./60.); }
static void saveFrame(const char *name) {
    char path[1024];
    snprintf(path, sizeof path, "%s/%s.bmp", gallery, name);
    capture(path);
    printf("%s page %d, %d targets, %d triangles, %d calls\n",
           name, g->page, appleDisplay.count, stats.tris, stats.calls);
    fflush(stdout);
}
static void action(unsigned button) {
    dfTouchTap(button);
    draw();
}
static void tap(int x, int y) {
    DFTouchLayout hud = dfHostLayout();
    if (!dfHostTap(hud.x + hud.scale*x, hud.y + hud.scale*y)) {
        fprintf(stderr, "No touch at %d,%d on page %d\n",x,y,g->page);
        abort();
    }
    draw();
}
static void activate(int button) {
    for (int i=0; i<appleDisplay.count; i++) {
        const TouchRegion *r = &appleDisplay.regions[i];
        if (r->target == TOUCH_ACTION && r->button == button) {
            tap(r->x+r->w/2,r->y+r->h/2);
            return;
        }
    }
    fprintf(stderr,"No action %d on page %d\n", button, g->page);
    abort();
}
static void navigation(void) {
    assert(g->page == PLAY && g->slot == 2 && g->p.area == HOME);
    assert(weaponCount(&g->p) == 3 && pageCount(finishedStories(&g->p)) == 3);
    saveFrame("cottage");
    action(START);
    saveFrame("pause");
    tap(108,326);
    assert(g->page == OPTIONS);
    saveFrame("options");
    int music = g->opt.music;
    tap(558,338);
    assert(g->opt.music == (music+1)%11);
    dfHostScroll(0, 12);
    for (int i=0; i<12; ++i) draw();
    assert(g->opt.music == (music+1)%11 && g->row == 14);
    saveFrame("options-scrolled");
    activate(B);
    assert(g->page == PAUSE);
    tap(111,368);
    assert(g->page == PAD_CHECK);
    saveFrame("controls");
    activate(B);
    tap(113,224);
    assert(g->page == HELP);
    dfHostScroll(1, 1);
    draw();
    assert(g->page == HELP && g->row == 1);
    saveFrame("notes");
    activate(B);
    tap(430,136);
    assert(g->page == CONTENTS);
    saveFrame("quests");
    activate(SPRINT);
    assert(g->index.leads && g->index.count);
    activate(SHOT);
    activate(B);
    assert(g->page == PAUSE);
    tap(118,132);
    action(SELECT);
    assert(g->page == BOOK);
    saveFrame("journal");
    tap(214,57);
    assert(g->bookTab == PACK);
    saveFrame("pack");
    tap(318,189);
    assert(g->row == 1 && g->p.weapon != BOW);
    activate(A);
    assert(g->p.weapon == BOW);
    if (g->page == PLAY) { action(SELECT); tap(212,56); }
    assert(g->page == BOOK && g->bookTab == PACK);
    dfHostScroll(1, 1);
    draw();
    assert(g->bookTab == SKILLS);
    tap(134,177);
    assert(g->row == 2);
    saveFrame("skills");
    tap(397,51);
    assert(g->bookTab == OUTFITS);
    saveFrame("outfits");
    action(B);
    assert(g->page == PLAY);
    action(START);
    tap(119,418);
    assert(g->page == TITLE);
    Save p;
    assert(load(2,&p) > 0 && valid(&p) && p.weapon == BOW);
}
static void village(void) {
    tap(201,174);
    assert(g->page == CREATE);
    saveFrame("create");
    action(START);
    assert(g->pen.open);
    saveFrame("name");
    tap(112,232);
    tap(165,232);
    assert(!strcmp(g->pen.text, "Ab"));
    activate(X);
    assert(!strcmp(g->pen.text, "A"));
    activate(Y);
    assert(!g->pen.open);
    action(A);
    assert(g->page == PLAY && g->slot == 0);
    saveFrame("village");
    dfHostMap();
    draw();
    assert(g->page == MAP && !g->desk.mode);
    saveFrame("local-map");
    activate(X);
    assert(g->regionChart);
    saveFrame("region");
    activate(SHOT);
    assert(g->desk.mode == MOVE_CURSOR);
    DFTouchLayout hud = dfHostLayout();
    assert(hud.atlasScale > 0);
    saveFrame("atlas");
    dfHostPoint(-14, 25);
    draw();
    assert(g->desk.cursor.x == -14 && g->desk.cursor.z == 25);
    int old = g->desk.zoom;
    dfHostZoom(old < 3 ? 1 : -1);
    draw();
    assert(g->desk.zoom != old);
    saveFrame("atlas-zoom");
    activate(B);
    assert(g->desk.mode == ATLAS_CLOSED);
    activate(B);
    assert(g->page == BOOK);
    activate(B);
    assert(g->page == PLAY);
    interact(g, NOTICEBOARD);
    draw();
    assert(g->page == CONTENTS && g->index.leads && g->index.count == 24);
    StoryPages before = g->p.leads;
    saveFrame("notices");
    tap(125,205);
    assert(g->index.cursor == 3 && appleDisplay.list.first == 0);
    dfHostScroll(0, 4);
    for (int i=0; i<4; i++) draw();
    assert(appleDisplay.list.first == 4);
    assert(g->index.cursor == 7 && !memcmp(&before,&g->p.leads,sizeof before));
    saveFrame("scrolled");
    activate(Y);
    assert(g->index.work);
    saveFrame("jobs");
    tap(144,188);
    assert(g->index.slip == 3 && !heldJob(&g->p,3));
    dfHostScroll(0,-2);
    draw(); draw();
    assert(g->index.slip == 1 && !heldJob(&g->p,1));
    activate(Y);
    assert(!g->index.work && g->index.leads);
    activate(B);
    assert(g->page == PLAY);
    action(WONDER);
    assert(g->page == WHAT_NEXT);
    saveFrame("ideas");
    tap(304,44);
    assert(g->next.tab == 1);
    activate(B);
    assert(g->page == PLAY);
    openShop(g, BUY);
    draw();
    saveFrame("shop");
    int purse = g->p.gold;
    tap(227,160);
    assert(g->row == 1 && g->p.gold == purse);
    dfHostScroll(0,1);
    draw();
    assert(g->p.gold == purse);
    activate(B);
    assert(g->page == PLAY);
}
static void controls(void) {
    dfTouchSetMove(.6f,.7f);
    dfTouchSetHeld(X);
    dfTouchSetHeld(0);
    Cmd tap = dfInputBuild(g,1);
    assert(tap.hit == X && tap.held == X && tap.x != 0 && tap.z != 0);
    assert(!dfInputBuild(g,1).hit);
    dfTouchSetHeld(A);
    dfInputContextChanged();
    assert(!dfInputBuild(g,1).held);
    dfTouchSetHeld(0);
    dfTouchSetHeld(A);
    assert(dfInputBuild(g,1).hit == A);
    dfHostPause();
    dfHostResume();
    Cmd neutral = dfInputBuild(g,1);
    assert(!neutral.held && !neutral.hit && !neutral.x && !neutral.z);
    dfHostSetController(1,B,0,0,0,0,0,0);
    assert(!appleDisplay.touch && dfInputBuild(g,1).hit == B);
    dfHostSetController(0,0,0,0,0,0,0,0);
    assert(appleDisplay.touch && !dfInputBuild(g,1).held);
}
int main(int argc, char **argv) {
    if (argc != 3) return 2;
    gallery = argv[2];
    if (!dfHostStart(argv[1],"ios/Generated/DawnforgeData")) {
        fprintf(stderr, "Cannot initialize test host %s\n", dfHostError());
        return 3;
    }
    g = (Game *)dfHostGame();
    assert(!g->slotState[0] && !g->slotState[1] && dfHostSelectScout());
    dfHostSetSurfaceSize(640,480,640,480,1,0,0,0,0);
    draw();
    saveFrame("title");
    tap(142,288);
    navigation();
    village();
    controls();
    dfGLDrain();
    dfHostStop();
    appleDisplay.wide = 1.f;
    meshChecks();
    puts("PASS touch navigation, inventory, map, notice board, settings, audio settings and save round trip");
    return 0;
}
