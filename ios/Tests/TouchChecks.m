// Exercise real menu logic and Metal rendering against an isolated journey.
// A caller supplies a NEW disposable Scout directory, never a device path.
#include "DFGameHost.h"
#include "DFAudio.h"
#include "fieldcraft.h"
#include "fieldmagic.h"
#include "DFMetalGL.h"
#include "DFFigures.h"
#include "DFCompanions.h"
#include "DFGroom.h"
#include "DFKite.h"
#include "DFMaterials.h"
#include "DFLighting.h"
#include "DFMeadow.h"
#include "DFJoinery.h"
#include "DFHearth.h"
#include "DFSweetShop.h"
#include "DFKitchen.h"
#include "dungeon.h"
#include "DFHarrow.h"
#include "DFYard.h"
#include "YardRun.h"
#include "DFSpout.h"
#include "DFUnlit.h"
#include "DFKettles.h"
#include "warning.h"
#include "DFHollows.h"
#include "DFCloth.h"
#include "DFWorldTap.h"
#include "DFKittens.h"
#include "DFTouchInput.h"
#include "DFInput.h"
#include "DFMotion.h"
#include "DFPoseClock.h"
#include "DFStride.h"
#include "render.h"
#include "items.h"
#include "memories.h"
#include "manners.h"
#include <limits.h>
#include <assert.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#include "art.h"
#include "gl.h"
#include "DFSight.h"

void meshChecks(void);
bool writeFrame(const char *directory, const char *name, unsigned char *pixels, int width, int height);

static Game *g;
static const char *gallery;

static int entryIndex=-1;

// Optional evidence after a real command failure. Keep the original
// test red even if a fresh queue recovers exactly the same game.
static void examineInterruption(void) {
    if (!g || !dfHostGraphicsInterrupted() || !getenv("DF_PROBE_INTERRUPTION")) return;
    static Game frozen;
    frozen=*g;
    int w=appleDisplay.width,h=appleDisplay.height;
    unsigned char *pixels=malloc((size_t)w*h*4);
    if (!pixels) return;
    for (int i=0;i<4;i++) {
        @autoreleasepool {
            dfHostReleaseRenderer();
            dfHostFrame(.1,NULL,NULL,0);
            assert(!memcmp(&frozen,g,sizeof frozen));
            usleep(200000U<<i);
            if (!dfHostRestoreRenderer()) continue;
            static Game sample;
            sample=*g;
            if (!dfGLBeginFrame(w,h,NULL) || !dfMotionDraw(&sample,g) ||
                !dfMetalReadBGRA(pixels,w,h)) continue;
            assert(!memcmp(&frozen,g,sizeof frozen));
            if (gallery) {
                char file[80];
                snprintf(file,sizeof file,"recovered-%d-%d",getpid(),g->tick);
                if (!writeFrame(gallery,file,pixels,w,h))
                    fprintf(stderr,"Unable to save the recovered frame at tick %d\n",g->tick);
            }
            fprintf(stderr,"Recovered interrupted frame after %d attempt(s), tick %d, %d draws. "
                    "Original check failed.\n",i+1,g->tick,dfMetalMetrics().draws);
            break;
        }
    }
    free(pixels);
}

static void frameAt(double dt) {
    // The app and replay runner have a pool per frame. Keep Metal's
    // temporary descriptors from accumulating across an entire journey.
    @autoreleasepool {
        dfHostFrame(dt, NULL, NULL, 0);
    }
    bool ok=!*dfHostError();
    if (!ok) {
        fprintf(stderr, "Host error %s\n", dfHostError());
        if (entryIndex>=0)
            fprintf(stderr,"Interrupted entry %02d page %d tick %d\n",entryIndex,g->page,g->tick);
        examineInterruption();
    }
    assert(ok);
}
static void draw(void) { frameAt(1./60.); }
static void saveFrame(const char *name) {
    char path[1024];
    snprintf(path, sizeof path, "%s/%s.bmp", gallery, name);
    if (appleDisplay.width == 640 && appleDisplay.height == 480)
        capture(path);
    else {
        int w = appleDisplay.width, h = appleDisplay.height;
        unsigned char *pixels = malloc((size_t)w*h*4);
        assert(pixels && writeFrame(gallery,name,pixels,w,h));
        free(pixels);
    }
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
// Check the physical tap targets emitted by each actual menu, including
// both directions of the asymmetrical camera cutout. Use the normal
// presentation and input transforms for every center.
static void checkPanel(const char *name) {
    const int layouts[][7] = {
        {812,375,50,50,0,21,3}, {678,466,93,0,0,20,3}, {678,466,0,93,0,20,3},
        {1133,744,0,0,24,20,2}, {667,375,0,0,0,0,2}, {640,310,0,0,0,0,2}, {640,480,0,0,0,0,1}
    };
    int checked=0;
    for (int k=0; k<COUNT(layouts); ++k) {
        if (layouts[k][1]==310 && g->page!=GREEN_PAGE && g->page!=POTTERY &&
            g->page!=RECAP && g->page!=KEEPSAKES && g->page!=CONTENTS &&
            g->page!=MONEY && g->page!=SUPPLIES && g->page!=MOVES &&
            g->page!=WORKSHOP && g->page!=ALBUM && g->page!=PAN_STACK &&
            g->page!=LAKE_LIGHTS && g->page!=LOW_SONG) continue;
        ++checked;
        const int *p = layouts[k];
        dfHostSetSurfaceSize(p[0],p[1],p[0]*p[6],p[1]*p[6],p[6],p[2],p[3],p[4],p[5]);
        draw();
        assert(appleDisplay.count>0);
        if (dfHostLayout().portrait) {
            for (int i=0; i<appleDisplay.count; ++i) {
                TouchRegion r=appleDisplay.regions[i];
                assert(r.y+r.h<=144 || r.y>=405 || r.x>=285);
            }
        }
        for (int i=0; i<appleDisplay.count; ++i) {
            DFMenuItem item;
            assert(dfHostMenuItem(i,&item) && item.name[0]);
            assert(item.x+1e-5>=p[2] && item.y+1e-5>=p[4]);
            assert(item.x+item.w<=p[0]-p[3]+1e-5 && item.y+item.h<=p[1]-p[5]+1e-5);
            if (item.w<43.99 || item.h<43.99)
                fprintf(stderr,"Small %s %d x %d %s %.2f x %.2f\n",name,p[0],p[1],item.name,item.w,item.h);
            assert(item.w>=43.99 && item.h>=43.99);
            // A dense cluster intentionally opens a picker. Every map
            // point has to hit its own layer, never an adjacent command.
            enum TouchTarget type = appleDisplay.regions[i].target;
            int hit = dfHostHit(item.x+item.w*.5,item.y+item.h*.5);
            if (type==TOUCH_MARK || type==TOUCH_REGION || type==TOUCH_FAR) {
                assert(hit>0 && appleDisplay.regions[hit-1].target==type);
                continue;
            }
            assert(hit==i+1);
            for (int j=0; j<i; ++j) {
                DFMenuItem other;
                assert(dfHostMenuItem(j,&other));
                assert(item.x+item.w<=other.x+.001 || other.x+other.w<=item.x+.001 ||
                       item.y+item.h<=other.y+.001 || other.y+other.h<=item.y+.001);
            }
        }
        if (g->page==MAP) {
            DFTouchLayout map = dfHostLayout();
            if (g->desk.mode==MOVE_CURSOR || g->desk.mode==TRACE_PATH) {
                assert(map.atlasScale>0 && map.atlasRight>=380);
                if (!k) assert(map.atlasRight>500);
                const int sizes[] = {1152,512,256,128};
                assert(fabs(map.atlasScale*sizes[g->desk.zoom]-352)<.01);
                DFMenuItem chart;
                assert(dfHostReadout(DFChart,&chart) && chart.w>0 && chart.h>0);
                assert(fabs(chart.w/map.scale-(map.atlasRight-28))<.01);
            }
            if (g->desk.mode==TRACE_PATH) {
                for (int i=0; i<appleDisplay.count; ++i) {
                    if (appleDisplay.regions[i].target!=TOUCH_TRACE) continue;
                    DFMenuItem slider;
                    assert(dfHostMenuItem(i,&slider));
                    assert(dfHostScrub(i+1,slider.x+slider.w*.5));
                    draw();
                    assert(dfHostSliderPercent(i+1)==50);
                }
            }
        }
        if (g->page==SHOP || g->page==SUPPLIES || g->page==FINERY_BOX ||
            g->page==MONEY || g->page==PANTRY) {
            DFMenuItem description;
            assert(dfHostReadout(DFReading,&description) && strlen(description.name)>20);
            assert(description.w>145 && description.h>75 && description.x+.001>=p[2]);
            assert(description.x+description.w<=p[0]-p[3]+.001);
            assert(description.y+description.h<=p[1]-p[5]+.001);
        }
        if (g->page==CONTENTS) {
            DFMenuItem card;
            assert(dfHostReadout(DFReading,&card) && strlen(card.name)>25);
            int value = g->index.choosing ? g->index.answer :
                        g->index.work ? g->index.slip : g->index.cursor;
            int choices=0;
            int selected = 0;
            for (int i=0; i<appleDisplay.count; ++i) {
                TouchRegion *r = appleDisplay.regions+i;
                if (g->index.choosing) {
                    assert(r->target==TOUCH_JOB_ANSWER || r->target==TOUCH_ACTION);
                    if (r->target!=TOUCH_JOB_ANSWER) continue;
                    const Commission *c=commissionAt(shownJob(&g->p,g->index.slip));
                    assert(choices<REPLIES && !strcmp(r->name,c->answer[choices]));
                    ++choices;
                    assert(r->selected==(r->value==value));
                    selected+=r->selected;
                } else if (r->target==(g->index.work ? TOUCH_JOB : TOUCH_NOTICE) && r->value==value) {
                    assert(strstr(card.name,r->name)==card.name);
                    selected++;
                }
            }
            assert(selected==1);
            if (g->index.choosing) assert(choices==REPLIES);
        }
        if (!k || k==1) {
            char path[64];
            snprintf(path,sizeof path,"%s-%s",k ? "duo" : "compact",name);
            saveFrame(path);
        }
    }
    printf("PASS %s, %d safe areas, unobstructed 44-point menu targets\n",name,checked);
}
static void chooseRow(enum TouchTarget kind,int value,int key) {
    for (int i=0; i<appleDisplay.count; ++i) {
        const TouchRegion *r = appleDisplay.regions+i;
        if (r->target==kind && r->value==value && r->button==key) {
            tap(r->x+r->w/2,r->y+r->h/2);
            return;
        }
    }
    fprintf(stderr,"Missing row type %d index %d action %d on page %d\n",kind,value,key,g->page);
    abort();
}
// Center the 128 m window near each physical texture join. Along these
// two corridors the country continues on both sides of the seam. An
// omitted tile, wrong origin or one-pixel gap shows the sea-colored paper.
static void chartJoin(bool east) {
    dfHostPoint(east ? 232 : 0,east ? -55 : -208);
    draw();
    DFTouchLayout hud = dfHostLayout();
    assert(hud.atlasScale==352./128.);
    DFMenuItem chart;
    assert(dfHostReadout(DFChart,&chart));
    int w = appleDisplay.width, h = appleDisplay.height;
    unsigned char *image = malloc((size_t)w*h*4);
    assert(image && dfMetalReadBGRA(image,w,h));
    const double scale = hud.scale*3*hud.atlasScale;
    double u = chart.x*3+((east ? 256 : 0)-hud.atlasX)*scale;
    double v = chart.y*3+(hud.atlasZ-(east ? -55 : -232))*scale;
    int span = (int)(18*scale);
    for (int j=-8; j<=8; ++j) {
        int ink = 0;
        for (int i=-span; i<=span; ++i) {
            int x = (int)round(u)+(east ? j : i), y = (int)round(v)+(east ? i : j);
            assert(x>0 && y>0 && x<w && y<h);
            unsigned char *bgr = image+(y*w+x)*4;
            if (bgr[2]>75 || bgr[1]>100) ++ink;
        }
        assert(ink>span*1.85);
    }
    free(image);
    saveFrame(east ? "east-join" : "south-join");
}
static void checkWardrobe(void) {
    int res = g->opt.res, steady = g->opt.steady;
    g->opt.res = 3;
    g->opt.steady = 1;
    Save before = g->p;
    double remainder = g->visit.remainder;
    int high = 0, peak = 0, garments = 0;
    dfHostSetSurfaceSize(678,466,2034,1398,3,93,0,0,20);
    activate(Y);
    for (int i=0; i<noutfits; ++i) {
        if (i) dfHostScroll(0,1);
        dfHostConfigureDisplay(60,0);
        draw();
        assert(g->page==BOOK && g->bookTab==OUTFITS && g->row==i && !appleDisplay.quality);
        // Keep identical joints, blinking, camera and contact shadows
        // when comparing triangle counts across the four presets.
        int low = 0;
        for (int preset=1; preset<=3; ++preset) {
            dfHostConfigureDisplay(60,preset);
            @autoreleasepool {
                assert(dfGLBeginFrame(2034,1398,NULL) && dfMotionDraw(g,g));
            }
            dfGLDrain();
            assert(!*dfGLLastError() && appleDisplay.quality==preset);
            DFMetalMetrics frame = dfMetalMetrics();
            assert(frame.shadowLevels==(preset>=2 ? 2 : 0));
            assert((frame.shadowDraws>0)==(preset>=2));
            if (preset<2) assert(!frame.figureTriangles && !frame.figureRigs);
            else {
                assert(frame.figureTriangles>1000 && frame.figureTriangles%4==0 && frame.figureRigs);
                assert(frame.figureUploadBytes<frame.figureTriangles*3);
                int remaining=stats.movingTris-(int)frame.figureTriangles;
                assert(remaining>0);
                if (remaining>garments) garments=remaining;
            }
            if (preset==2) low = stats.movingTris;
        }
        if (high<low) high = low;
        assert(stats.movingTris>=low);
        if (peak<stats.movingTris) peak = stats.movingTris;
        char name[64];
        snprintf(name,sizeof name,"cloak-%02d",i);
        saveFrame(name);
    }
    assert(peak>high && garments<high && peak<18000);
    printf("PASS %d original outfits at four presets, High and Ultra actor peaks %d and %d triangles\n",
           noutfits,high,peak);
    // The journal counts time spent reading. Account for exactly one
    // turn and one tick per outfit, including the remainder.
    double ms = (1+noutfits)*1000./60.;
    unsigned tenths = g->p.here-before.here;
    assert(fabs(tenths*100.+g->visit.remainder-remainder-ms)<1.e-6);
    before.here += tenths;
    before.active += tenths;
    assert(!memcmp(&before,&g->p,sizeof before));
    activate(Y);
    g->opt.res = res;
    g->opt.steady = steady;
    dfHostSetSurfaceSize(640,480,640,480,1,0,0,0,0);
    draw();
}

static int seekLesson(float t) {
    for (int i=0; i<appleDisplay.count; ++i) {
        const TouchRegion *r = appleDisplay.regions+i;
        if (r->target!=TOUCH_TRACE) continue;
        DFMenuItem bar;
        assert(dfHostMenuItem(i,&bar));
        float inset = r->value*bar.w/r->w;
        assert(dfHostScrub(i+1,bar.x+inset+t*(bar.w-inset*2)));
        return i+1;
    }
    abort();
}
static void lessonChecks(void) {
    Save before = g->p;
    int attack = g->attack, weapon = g->p.weapon;
    float mana = g->mana, energy = g->energy;
    activate(X);
    assert(g->page==MOVES && dfHostLayout().lesson && dfHostFastMotion());
    int first = g->lesson.form;
    checkPanel("moves");
    dfHostTurn(.72);
    draw();
    assert(fabsf(g->spin-.72f)<.001f);
    dfHostTurn(-.72);
    activate(A);
    assert(!g->lesson.time && fabsf(g->spin)<.001f);
    dfHostConfigureDisplay(120,3);
    for (int slow=0; slow<=1; ++slow) {
        if (g->lesson.slow!=slow) activate(Y);
        activate(A);
        float prev = 0, step = (slow ? 1/6.f : .5f);
        int samples = 0;
        for (int k=0; k<36; ++k) {
            frameAt(1./120.);
            float value = renderLesson(g);
            if (k>1) assert(fabsf(value-prev-step)<.001f);
            if (appleDisplay.lessonBack>0) samples++;
            prev = value;
        }
        assert(samples>=17);
    }
    dfHostConfigureDisplay(60,3);
    activate(Y);
    for (int i=0; i<=FORMS; i++) {
        int f = (first+i)%(FORMS+1);
        assert(g->lesson.form==f && dfHostFastMotion());
        int end = touchLessonEnd(g);
        int contact = 3*forms[f==FORMS ? SWEEP_OUT : f].contact;
        seekLesson(1);
        int slider = seekLesson((float)contact/end);
        draw();
        assert(g->lesson.paused && g->lesson.time==contact && !dfHostFastMotion());
        assert(dfHostSliderPercent(slider)==(int)lround(100.*contact/end));
        assert(appleDisplay.reading[0] && !strstr(appleDisplay.reading,"L1"));
        dfHostSetSurfaceSize(678,466,2034,1398,3,93,0,0,20);
        draw();
        assert(g->lesson.time==contact);
        char name[32];
        snprintf(name,sizeof name,"lesson-%02d",f);
        saveFrame(name);
        dfHostSetSurfaceSize(640,480,640,480,1,0,0,0,0);
        draw();
        dfHostAdjustSlider(slider,1);
        draw();
        assert(g->lesson.time==contact+3);
        static unsigned char hold[2][640*480*4];
        assert(dfMetalReadBGRA(hold[0],640,480));
        int stage = g->lesson.stageTime;
        draw(); draw();
        assert(g->lesson.stageTime==stage && g->lesson.time==contact+3);
        assert(dfMetalReadBGRA(hold[1],640,480));
        if (memcmp(hold[0],hold[1],sizeof hold[0])) {
            int n=0, minX=640, minY=480, maxX=0, maxY=0, delta=0;
            for (int j=0; j<640*480*4; ++j) if (hold[0][j]!=hold[1][j]) {
                int x=j/4%640, y=j/4/640;
                if (x<minX) minX=x;
                if (x>maxX) maxX=x;
                if (y<minY) minY=y;
                if (y>maxY) maxY=y;
                ++n;
                int d=abs(hold[0][j]-hold[1][j]);
                if (delta<d) delta=d;
            }
            fprintf(stderr,"Move %d changed while paused at %d, %d values within (%d, %d) to (%d, %d), peak delta %d\n",
                    f,g->lesson.time,n,minX,minY,maxX,maxY,delta);
            abort();
        }
        dfHostAdjustSlider(slider,-1);
        draw();
        assert(g->lesson.time==contact);
        chooseRow(TOUCH_PLAYBACK,0,0);
        assert(!g->lesson.paused && g->lesson.time>contact);
        activate(RIGHT);
        assert(!g->lesson.time);
    }
    assert(g->lesson.form==first);
    activate(LEFT);
    assert(g->lesson.form==(first+FORMS)%(FORMS+1));
    chooseRow(TOUCH_PLAYBACK,0,0);
    checkPanel("paused-move");
    activate(A);
    assert(!g->lesson.time && !g->lesson.paused);
    activate(B);
    assert(g->page==BOOK && g->bookTab==PACK && g->p.weapon==weapon);
    assert(g->attack==attack && g->mana==mana && g->energy==energy);
    before.here = g->p.here;
    before.active = g->p.active;
    assert(!memcmp(&before,&g->p,sizeof before));
    puts("PASS move rotation, 18 contacts, normal and slow fractional time, seeking and replay");
}

static void fineryChecks(void) {
    activate(A);
    assert(g->page==FINERY_BOX && !g->box.stall && !g->box.sure && !g->row);
    Save before = g->p;
    assert(dfHostLayout().preview && dfHostLayout().scrollable);
    checkPanel("red-bow");
    chooseRow(TOUCH_ROW,DAISY_CROWN,0);
    activate(A);
    assert(g->notice && strstr(appleDisplay.reading,"Vico"));
    chooseRow(TOUCH_ROW,STRAW_HAT,0);
    assert(!g->notice);
    chooseRow(TOUCH_ROW,RED_BOW,0);
    dfHostScroll(0,-1);
    draw();
    assert(!g->row);
    for (int i=0; i<FINERY_COUNT; ++i) {
        if (i) { dfHostScroll(0,1); draw(); }
        assert(g->page==FINERY_BOX && g->row==i && !g->box.sure);
        char name[40];
        snprintf(name,sizeof name,"finery-%02d",i);
        checkPanel(name);
        assert(strstr(appleDisplay.reading,finery[i].name));
        if (i==DAISY_CROWN || i==CLOUD_BLANKET || i==ANTLER_RIBBONS ||
            i==RABBIT_HAT || i==BELLWING_CROWN) {
            activate(X);
            float initial = appleDisplay.mirror.zoom;
            assert(initial>0 && initial<.1f && dfHostFastMotion());
            for (int n=0; n<13; ++n) draw();
            assert(appleDisplay.mirror.zoom==1);
            snprintf(name,sizeof name,"lens-%02d",i);
            checkPanel(name);
            dfHostTurn(-.42);
            draw();
            assert(fabsf(g->spin+.42f)<.001f);
            dfHostTurn(.42);
            activate(X);
            for (int n=0; n<13; ++n) draw();
            assert(appleDisplay.mirror.zoom==0 && fabsf(g->spin)<.001f);
        }
    }
    dfHostScroll(0,1);
    draw();
    assert(g->row==FINERY_COUNT-1);
    activate(B);
    assert(g->page==BOOK && g->bookTab==OUTFITS && g->row==noutfits);
    assert(before.here<g->p.here && g->p.here-before.here==g->p.active-before.active);
    before.here = g->p.here;
    before.active = g->p.active;
    assert(!memcmp(&before,&g->p,sizeof before));
    puts("PASS all accessories, five fitting views and return without purchase");
}

static void stallChecks(void) {
    int purse = g->p.gold, old = g->row;
    activate(Y);
    assert(g->page==FINERY_BOX && g->box.stall && !g->row && !g->box.sure);
    activate(A);
    assert(g->box.sure && !ownsFinery(&g->p,RED_BOW) && g->p.gold==purse);
    checkPanel("confirm-bow");
    chooseRow(TOUCH_ROW,DAISY_CROWN,0);
    assert(!g->box.sure && g->row==DAISY_CROWN);
    activate(A);
    assert(g->box.sure && !ownsFinery(&g->p,DAISY_CROWN) && g->p.gold==purse);
    activate(B);
    assert(!g->box.sure && g->page==FINERY_BOX && g->p.gold==purse);
    activate(A);
    dfHostScroll(0,-1);
    draw();
    assert(!g->box.sure && g->row==RED_BOW && g->p.gold==purse);
    activate(A);
    activate(A);
    assert(!g->box.sure && ownsFinery(&g->p,RED_BOW) && g->p.gold==purse-20);
    assert(finerOn(&g->p,HAT_PLACE)==RED_BOW);
    activate(A);
    assert(finerOn(&g->p,HAT_PLACE)==-1 && g->p.gold==purse-20);
    activate(A);
    assert(finerOn(&g->p,HAT_PLACE)==RED_BOW && g->p.gold==purse-20);
    checkPanel("worn-bow");
    activate(B);
    assert(g->page==SHOP && g->shop==BUY && g->row==old && validFinery(&g->p));
}

static void checkMoney(void) {
    int selected = g->row, pin = g->pin, purse = g->p.gold;
    activate(SPRINT);
    assert(g->page==MONEY && !g->money.details && !g->row);
    checkPanel("accounts");
    chooseRow(TOUCH_ROW,INN_TRADE,0);
    assert(g->row==INN_TRADE && pin==g->pin);
    activate(Y);
    assert(g->money.details && !(g->p.inn&OWN_INN));
    checkPanel("inn-quote");
    chooseRow(TOUCH_REPAIR,MEND_STABLE,0);
    assert(g->money.repair==MEND_STABLE && pin==g->pin);
    checkPanel("inn-stable");
    activate(B);
    assert(!g->money.details && g->page==MONEY && g->row==INN_TRADE);
    dfHostScroll(0,10);
    for (int i=0; i<10; ++i) draw();
    assert(g->row==BUSINESSES-1 && g->pin==pin && purse==g->p.gold);
    checkPanel("distant-shop");
    activate(B);
    assert(g->page==BOOK && g->bookTab==PACK && g->row==selected);
}

static void checkPantry(void) {
    int packed = stock(&g->p,SUN_TEA), stored = inPantry(&g->p,SUN_TEA);
    openPantry(g);
    draw();
    assert(g->page==PANTRY && !g->take && !g->row && packed==2 && !stored);
    checkPanel("pantry");
    chooseRow(TOUCH_ROW,1,0);
    activate(A);
    assert(g->notice && !stock(&g->p,NECTAR) && !inPantry(&g->p,NECTAR));
    chooseRow(TOUCH_ROW,0,0);
    assert(!g->notice);
    activate(A);
    assert(inPantry(&g->p,SUN_TEA)==1 && stock(&g->p,SUN_TEA)==1);
    activate(X);
    assert(inPantry(&g->p,SUN_TEA)==2 && !stock(&g->p,SUN_TEA));
    activate(RIGHT);
    assert(g->take && !g->notice);
    checkPanel("from-pantry");
    activate(X);
    assert(inPantry(&g->p,SUN_TEA)==stored && stock(&g->p,SUN_TEA)==packed);
    dfHostScroll(0,12);
    for (int i=0; i<12; ++i) draw();
    assert(g->row==bagRows(&g->p)-1 && !g->notice);
    activate(LEFT);
    assert(!g->take);
    activate(B);
    assert(g->page==PLAY);
    puts("PASS inn quotes, inventory, refused and successful pantry transfers");
}

static void darkPorcelain(Game *room,int w,int h,unsigned char *pixels) {
    DFPaint paint[256];
    assert(dfMetalReadPaint(paint) && paint[DFGlaze].count>500);
    size_t bytes=(size_t)w*h*4;
    unsigned char *unlit=malloc(bytes);
    unsigned count=dfMetalMetrics().localLights;
    assert(unlit && count>0);
    size_t bright=0;
    // Leave the room, meshes, window light and particles in place.
    // A zero-energy lamp should leave no visible highlight at all.
    for (int keep=0;keep<=1;keep++) {
        @autoreleasepool {
            assert(dfGLBeginFrame(w,h,NULL));
            dfMetalDarkLamps(keep);
            assert(dfMotionDraw(room,g) && dfMetalReadBGRA(keep ? pixels : unlit,w,h));
            assert(dfMetalMetrics().localLights==(keep ? count : 0));
        }
        if (!keep) {
            // The ordinary, powered lamps must actually light this view.
            for (size_t i=0;i<bytes;i+=4) if (pixels[i+2]>unlit[i+2]+5) bright++;
            assert(bright>1000);
        }
    }
    int changed=0,maxDelta=0;
    for (size_t i=0;i<bytes;i+=4) {
        int delta=0;
        for (int k=0;k<3;k++) {
            int d=abs(unlit[i+k]-pixels[i+k]);
            if (d>delta) delta=d;
        }
        if (delta>maxDelta) maxDelta=delta;
        if (delta) changed++;
    }
    printf("Cottage lamp test, %u lamps, %zu lit, %u glaze pixels, %d changed, peak %d\n",
           count,bright,paint[DFGlaze].count,changed,maxDelta);
    fflush(stdout);
    assert(!changed);
    free(unlit);
}

// Advance only a copy of the actual earned journey. Keep the camera,
// furnishings and animation identical, and use the real day/season rules.
static void sunlight(void) {
    static Game room;
    const int hours[] = {9,12,16,19,23};
    const char *names[] = {"morning","noon","afternoon","dusk","night"};
    const int w = 2034, h = 1398;
    dfHostSetSurfaceSize(678,466,w,h,3,93,0,0,20);
    dfHostConfigureDisplay(60,2);
    Save save = g->p;
    unsigned char *pixels = malloc((size_t)w*h*4);
    assert(pixels);
    unsigned long total[5] = {0};
    for (int i=0; i<COUNT(hours); ++i) {
        room = *g;
        int tick = (hours[i]-6)*60*MINUTE_TICKS;
        passTime(&room.p,(tick+DAY_TICKS-room.p.clock)%DAY_TICKS);
        assert(localMinute(&room.p)==hours[i]*60);
        @autoreleasepool {
            assert(dfGLBeginFrame(w,h,NULL) && dfMotionDraw(&room,g));
        }
        dfGLDrain();
        DFMetalMetrics m = dfMetalMetrics();
        assert(!m.skyDraws && !m.precipitation);
        if (hours[i]==23)
            assert(!m.shadowLevels && !m.shadowDraws && !m.shadowSize && m.particles<=4);
        if (hours[i]==12)
            assert(m.shadowLevels==2 && m.shadowDraws && m.shadowSize==1024 && m.particles>4);
        assert(dfMetalReadBGRA(pixels,w,h));
        for (int y=h/5; y<4*h/5; ++y) for (int x=0; x<w; ++x)
            total[i] += pixels[4*(y*w+x)+1];
        char file[32];
        snprintf(file,sizeof file,"cottage-%s",names[i]);
        saveFrame(file);
        if (hours[i]==23) darkPorcelain(&room,w,h,pixels);
        printf("Indoor %s, %u layers, %u particles, green sum %lu\n",names[i],m.shadowLevels,m.particles,total[i]);
    }
    assert(total[1] > total[4] + total[4]/10);
    free(pixels);
    assert(!memcmp(&save,&g->p,sizeof save));
    dfHostSetSurfaceSize(640,480,640,480,1,0,0,0,0);
    dfHostConfigureDisplay(60,3);
    puts("PASS indoor light over five hours, thermal limits, night cut and unchanged save");
}

// One 60 Hz frame on an active menu. Reading time is part of the save
// and can advance on this very frame. Predict it from the old remainder
// so the comparison covers the counters too, even at the 100 ms edge.
static Save afterMenuTick(void) {
    Save expected=g->p;
    assert(g->visit.idle<3000 && g->visit.remainder>=0 && g->visit.remainder<100);
    unsigned tenth=(g->visit.remainder+(1./60.)*1000.)>=100.;
    expected.here+=tenth;
    expected.active+=tenth;
    return expected;
}

static void navigation(void) {
    assert(g->page == PLAY && g->slot == 2 && g->p.area == HOME);
    assert(weaponCount(&g->p) == 3 && pageCount(finishedStories(&g->p)) == 3);
    saveFrame("cottage");
    // The four actual hanging lamps are collected from the room every
    // frame. Check thermal limits without persisting a settings change.
    int previous = g->opt.res;
    g->opt.res = 3;
    for (int quality = 0; quality <= 3; ++quality) {
        dfHostConfigureDisplay(60,quality);
        draw();
        DFMetalMetrics m = dfMetalMetrics();
        printf("Cottage preset %d lights %u particles %u\n",quality,m.localLights,m.particles);
        assert(m.shadowLevels==(quality>=2 ? 2 : 0));
        assert(m.shadowSize==(quality==3 ? 1536 : quality==2 ? 1024 : 0));
        assert((m.shadowDraws>0)==(quality>=2));
        assert(!m.precipitation && !m.skyDraws);
        assert(m.localLights <= 2u*quality && m.localLights <= DFLightLimit);
        assert((quality > 0) == (m.localLights > 0));
        assert(m.particles > 0 && m.particles <= DFEffectCapacity);
        assert(quality>=2 ? m.particles>4 : m.particles<=4);
    }
    sunlight();
    g->opt.res = previous;
    draw();
    action(START);
    checkPanel("pause");
    saveFrame("pause");
    chooseRow(TOUCH_ACTION,0,L);
    assert(g->page==FAR_MAP);
    checkPanel("world");
    assert(g->far.at==MAP_VALE);
    activate(X);
    assert(g->page==MAP && g->far.look==FIELD+1);
    checkPanel("closer");
    chooseRow(TOUCH_SITE_LIST,0,0);
    assert(appleDisplay.nearby.count>=3);
    checkPanel("closer-stops");
    chooseRow(TOUCH_CHOICE,1,0);
    assert(g->row==1 && g->page==MAP && g->far.look==FIELD+1);
    checkPanel("closer-spot");
    dfHostScroll(0,-1);
    draw();
    assert(!g->row);
    activate(B);
    assert(g->page==FAR_MAP && !g->far.look);
    int focus = g->far.at, destinations = 0;
    for (int i=0; i<appleDisplay.count; ++i)
        destinations += appleDisplay.regions[i].target==TOUCH_FAR;
    assert(destinations>=3);
    chooseRow(TOUCH_FAR_LIST,focus,0);
    assert(appleDisplay.nearby.count==destinations);
    checkPanel("world-index");
    chooseRow(TOUCH_DISMISS,0,0);
    assert(!appleDisplay.nearby.count && g->far.at==focus);
    chooseRow(TOUCH_FAR_LIST,focus,0);
    int n = appleDisplay.nearby.first;
    if (appleDisplay.nearby.points[n].value==focus) ++n;
    int place = appleDisplay.nearby.points[n].value;
    chooseRow(TOUCH_CHOICE,n,0);
    assert(g->page==FAR_MAP && g->far.at==place && !appleDisplay.nearby.count);
    activate(R);
    assert(g->far.at!=place);
    activate(L);
    assert(g->far.at==place);
    activate(B);
    assert(g->page==PAUSE);
    draw();
    chooseRow(TOUCH_ROW,4,A);
    assert(g->page == OPTIONS);
    checkPanel("options");
    saveFrame("options");
    int music = g->opt.music;
    chooseRow(TOUCH_ROW,6,RIGHT);
    assert(g->opt.music == (music+1)%11);
    dfHostScroll(0, 12);
    for (int i=0; i<12; ++i) draw();
    assert(g->opt.music == (music+1)%11 && g->row == 14);
    saveFrame("options-scrolled");
    activate(B);
    assert(g->page == PAUSE);
    chooseRow(TOUCH_ROW,5,A);
    assert(g->page == PAD_CHECK && dfHostFeedback());
    checkPanel("touch-feedback");
    saveFrame("controls");
    for (int i=0;i<2;i++) {
        int at=0;
        while (at<appleDisplay.count && strcmp(appleDisplay.regions[at].name,i ? "Haptics off" : "Haptics on"))
            ++at;
        assert(at<appleDisplay.count);
        TouchRegion r=appleDisplay.regions[at];
        assert(r.target==TOUCH_ADJUST && r.value==TOUCH_FEEDBACK);
        tap(r.x+r.w/2,r.y+r.h/2);
        assert(!dfHostTakeLayoutRequest() && dfHostFeedback()==(i!=0) && g->page==PAD_CHECK);
    }
    puts("PASS haptics switch stays in Touch controls and never opens the layout editor");
    assert(dfTouchCameraFollow());
    for (int state=0;state<=1;state++) {
        chooseRow(TOUCH_ADJUST,TOUCH_CAMERA,0);
        assert(g->page==PAD_CHECK && dfTouchCameraFollow()==state);
        assert(!dfHostTakeLayoutRequest() && dfHostFeedback());
    }
    puts("PASS switching between Follow and Free camera without changing grip or feedback");
    activate(B);
    chooseRow(TOUCH_ROW,2,A);
    assert(g->page == HELP);
    dfHostScroll(1, 1);
    draw();
    assert(g->page == HELP && g->row == 1);
    saveFrame("notes");
    activate(B);
    activate(X);
    assert(g->page == CONTENTS);
    checkPanel("quests");
    saveFrame("quests");
    activate(SPRINT);
    assert(g->index.leads && g->index.count);
    activate(SHOT);
    activate(B);
    assert(g->page == PAUSE);
    chooseRow(TOUCH_ROW,0,A);
    action(SELECT);
    assert(g->page == BOOK);
    checkPanel("journal");
    saveFrame("journal");
    chooseRow(TOUCH_TAB,PACK,0);
    assert(g->bookTab == PACK);
    checkPanel("pack");
    saveFrame("pack");
    chooseRow(TOUCH_ROW,1,0);
    assert(g->row == 1 && g->p.weapon != BOW);
    activate(A);
    assert(g->p.weapon == BOW);
    if (g->page == PLAY) { action(SELECT); chooseRow(TOUCH_TAB,PACK,0); }
    assert(g->page == BOOK && g->bookTab == PACK);
    lessonChecks();
    checkMoney();
    activate(Y);
    assert(g->page==SUPPLIES);
    int quick = quickItem(&g->p);
    chooseRow(TOUCH_ROW,1,0);
    assert(quickItem(&g->p)==quick && g->row==1);
    checkPanel("supplies");
    activate(X);
    assert(quickItem(&g->p)==NECTAR && g->notice && !strstr(appleDisplay.reading,"Down"));
    chooseRow(TOUCH_ROW,0,0);
    assert(!g->notice);
    if (quick==SUN_TEA) activate(X);
    dfHostScroll(0,12);
    for (int i=0; i<12; ++i) draw();
    assert(g->row==bagRows(&g->p)-1 && !g->notice);
    checkPanel("supplies-end");
    activate(B);
    assert(g->page == BOOK && g->bookTab == PACK);
    dfHostScroll(1, 1);
    draw();
    assert(g->bookTab == SKILLS);
    checkPanel("skills");
    chooseRow(TOUCH_ROW,2,0);
    assert(g->row == 2);
    saveFrame("skills");
    chooseRow(TOUCH_TAB,OUTFITS,0);
    assert(g->bookTab == OUTFITS);
    checkPanel("outfits");
    saveFrame("outfits");
    checkWardrobe();
    for (int i=0; i<noutfits+3; ++i) {
        dfHostScroll(0,1);
        draw();
    }
    assert(g->row==noutfits);
    checkPanel("pretty-things");
    fineryChecks();
    chooseRow(TOUCH_TAB,FRIENDS,0);
    assert(g->bookTab==FRIENDS);
    checkPanel("friends");
    assert(dfHostLayout().portrait && !g->spin);
    Save beforeTurn=afterMenuTick();
    uint32_t previousTime=g->p.here;
    double turnRemainder=g->visit.remainder;
    dfHostTurn(-1.38);
    draw();
    assert(fabsf(g->spin+1.38f)<.001f && dfHostFastMotion());
    assert(!memcmp(&beforeTurn,&g->p,sizeof beforeTurn));
    printf("Friends clock %u to %u tenths, remainder %.6f to %.6f ms\n",
           previousTime,g->p.here,turnRemainder,g->visit.remainder);
    saveFrame("reed-turn");
    chooseRow(TOUCH_ROW,BELLWING,0);
    assert(g->row==BELLWING && !g->spin);
    checkPanel("bellwing");
    if (adopted(&g->p,BELLWING)) {
        int name = g->p.drakeName;
        assert(dfHostLayout().portrait);
        dfHostTurn(1.56);
        draw();
        assert(fabsf(g->spin-1.56f)<.001f && dfHostFastMotion());
        saveFrame("bellwing-turn");
        activate(Y);
        assert(g->page==NAMING);
        checkPanel("nickname");
        for (int i=0; i<6; ++i) activate(X);
        chooseRow(TOUCH_LETTER,12,A);
        chooseRow(TOUCH_LETTER,8,A);
        assert(g->nickname==13*26+9);
        activate(B);
        assert(g->page==BOOK && g->p.drakeName==name);
        activate(START);
        checkPanel("pet-notes");
        activate(B);
    }
    for (int i=0; i<ALL_PETS; ++i) {
        dfHostScroll(0,1);
        draw();
        assert(g->row==FIRST_LODGER+i);
        assert(!g->spin);
        const char *names[]={"perch","cushion","ball","andarna"};
        saveFrame(names[i]);
    }
    checkPanel("lodger");
    chooseRow(TOUCH_ROW,PETS,0);
    assert(g->row==PETS && !dfHostLayout().portrait);
    checkPanel("quilt");
    activate(A);
    assert(g->page==ALBUM);
    checkPanel("album");
    int stitched=g->p.bySun;
    for (int i=0; i<PATCHES; ++i) {
        chooseRow(TOUCH_PATCH,i,0);
        assert(g->stories.reader==i && g->stories.question==patchSide(&g->p,i));
        assert(strstr(appleDisplay.reading,memories[i].name)==appleDisplay.reading);
        for (int d=0; d<2; ++d) {
            int old=g->stories.question;
            chooseRow(TOUCH_MEMORY,d,0);
            assert(g->stories.question==d && g->p.bySun==stitched);
            assert(g->sound==(old==d ? 0 : UI));
            chooseRow(TOUCH_MEMORY,d,0);
            assert(g->stories.question==d && !g->sound && g->p.bySun==stitched);
            if (heardStory(&g->p,i,d)) assert(strstr(appleDisplay.reading,memories[i].story[d]));
        }
    }
    activate(B);
    assert(g->page==BOOK && g->bookTab==FRIENDS);
    action(B);
    assert(g->page == PLAY);
    checkPantry();
    openShop(g, BUY);
    draw();
    saveFrame("shop");
    int purse = g->p.gold;
    tap(227,160);
    assert(g->row == 1 && g->p.gold == purse);
    dfHostScroll(0,1);
    draw();
    assert(g->row==2 && g->p.gold == purse);
    checkPanel("buy");
    int held = stock(&g->p,COMB);
    activate(A);
    assert(stock(&g->p,COMB)==held+1 && g->p.gold==purse-5);
    assert(g->notice);
    chooseRow(TOUCH_ROW,0,0);
    assert(!g->notice);
    activate(RIGHT);
    assert(g->shop==SELL && g->row==0);
    chooseRow(TOUCH_ROW,2,0);
    checkPanel("sell");
    assert(g->p.gold==purse-5);
    activate(A);
    assert(g->p.gold==purse-3 && stock(&g->p,COMB)==held);
    dfHostScroll(0,10);
    for (int i=0; i<10; ++i) draw();
    assert(g->row==stallRows(&g->p,SELL)-1);
    activate(LEFT);
    assert(g->shop==BUY && !g->row);
    activate(B);
    assert(g->page == PLAY);
    openShop(g,ANVIL);
    draw();
    chooseRow(TOUCH_ROW,3,0);
    assert(g->row==3 && !g->p.maul);
    checkPanel("smith");
    activate(X);
    assert(g->shopNeeds);
    chooseRow(TOUCH_INGREDIENT,0,0);
    assert(g->shopNeeds==1);
    checkPanel("materials");
    chooseRow(TOUCH_INGREDIENT,1,0);
    assert(g->shopNeeds==2 && g->row==3 && !g->p.maul);
    dfHostScroll(0,-2);
    draw(); draw();
    assert(g->shopNeeds==1 && !g->p.maul && g->p.gold==purse-3);
    activate(B);
    assert(g->page==SHOP && !g->shopNeeds && g->row==3);
    activate(B);
    openShop(g,KITCHEN);
    draw();
    chooseRow(TOUCH_ROW,2,0);
    checkPanel("kitchen");
    activate(X);
    chooseRow(TOUCH_INGREDIENT,0,0);
    checkPanel("trout");
    activate(B);
    activate(B);
    assert(g->page==PLAY && g->p.gold==purse-3);
    openShop(g,BUY);
    draw();
    chooseRow(TOUCH_ROW,2,0);
    stallChecks();
    activate(B);
    action(START);
    tap(119,418);
    assert(g->page == TITLE);
    Save p;
    assert(load(2,&p) > 0 && valid(&p) && p.weapon == BOW);
    assert(p.gold==purse-23 && stock(&p,COMB)==held && finerOn(&p,HAT_PLACE)==RED_BOW);
}
static void styleReview(void) {
    // Select all seven actual cuts from the appearance panel. A half
    // turn exposes seams under the crown and above the coat collar.
    assert(g->page==CREATE && g->closeUp);
    Save before=g->p;
    unsigned seen=0;
    dfHostSetSurfaceSize(678,466,2034,1398,3,93,0,0,20);
    dfHostConfigureDisplay(60,2);
    draw();
    for (int k=0;k<HAIRCUTS;++k) {
        int style=g->p.style;
        assert(style>=0 && style<HAIRCUTS && !(seen&(1u<<style)));
        seen|=1u<<style;
        for (int side=0;side<2;++side) {
            if (side) dfHostTurn(2.87);
            draw();
            DFMetalMetrics m=dfMetalMetrics();
            assert(m.figureRigs && m.figureTriangles && m.figureTriangles%4==0 &&
                   m.shadowTriangles && m.figureStoreKiB<=16384);
            DFHairTrace trace=dfReadHair();
            bool trailing=style==0 || style==3 || style==4;
            assert(trace.corners>0 && trace.peak<.20f && !!trace.tips==trailing);
            if (style==2 || style==5) assert(!trace.painted);
            else assert(trace.painted>0);
            if (trailing) assert(trace.pinned && trace.peak>.00001f);
            if (!side)
                printf("Style %d pinned %d, tips %d, transfer %d, maximum %.5f m\n",
                       style,trace.pinned,trace.tips,trace.painted,trace.peak);
            char name[40];
            snprintf(name,sizeof name,"style-%d-%s",style,side ? "back" : "front");
            saveFrame(name);
            if (side) dfHostTurn(-2.87);
            draw();
        }
        chooseRow(TOUCH_ROW,1,RIGHT);
    }
    dfHostSetSurfaceSize(640,480,640,480,1,0,0,0,0);
    dfHostConfigureDisplay(60,3);
    draw();
    assert(seen==(1u<<HAIRCUTS)-1 && !memcmp(&before,&g->p,sizeof before));
    printf("PASS %d hairstyle pairs, real style taps, posed meshes and shadows\n",HAIRCUTS);
}

static void blinkReview(void) {
    assert(g->page==CREATE && g->closeUp);
    Save before=g->p;
    int beat=g->poseTime%463;
    int target=beat<122?126:beat<366?370:463+126;
    for (int i=beat;i<target-4;++i) draw();
    assert(g->poseTime%463==(target-4)%463);
    dfHostSetSurfaceSize(678,466,2034,1398,3,93,0,0,20);
    dfHostConfigureDisplay(120,2);
    unsigned seen=0;
    int prev=0;
    float angle=g->spin;
    for (int k=0;k<36;++k) {
        // Keep the preview in direct manipulation at the fast rate.
        dfHostTurn(k&1?-.002:.002);
        frameAt(1./120.);
        int lid=appleDisplay.eyelid;
        assert(lid>=0 && lid<=8 && abs(lid-prev)<=2);
        if (!(seen&(1u<<lid))) {
            char file[32];
            snprintf(file,sizeof file,"blink-%d",lid);
            saveFrame(file);
        }
        assert((seen&256)?lid<=prev:lid>=prev);
        prev=lid;
        seen|=1u<<lid;
    }
    dfHostSetSurfaceSize(640,480,640,480,1,0,0,0,0);
    dfHostConfigureDisplay(60,3);
    draw();
    assert(seen==511 && !prev && fabsf(g->spin-angle)<.001f);
    assert(!memcmp(&before,&g->p,sizeof before));
    puts("PASS all nine lid positions in a continuous 120 Hz preview blink");
}

static void mirrorMotion(void) {
    int steady = g->opt.steady;
    g->opt.steady = 0;
    assert(!g->closeUp && dfHostLayout().preview);
    // Direct manipulation moves the preview by the same angle on every
    // layout. The game camera, clothes and position must remain unchanged.
    Save before = g->p;
    dfHostTurn(.64);
    dfHostTurn(-.21);
    draw();
    assert(fabsf(g->spin-.43f)<.001f && dfHostFastMotion());
    assert(fabsf(g->spin-appleDisplay.mirror.angle)<.001f);
    dfHostTurn(-.43);
    draw();
    activate(X);
    assert(g->closeUp && appleDisplay.mirror.zoom>0 && appleDisplay.mirror.zoom<.1f);
    float last = appleDisplay.mirror.zoom;
    for (int i=1; i<13; ++i) {
        draw();
        float zoom = appleDisplay.mirror.zoom;
        assert(zoom>last && zoom-last<.12f);
        last = zoom;
    }
    assert(last==1.f);
    saveFrame("close-preview");
    styleReview();
    blinkReview();
    activate(X);
    for (int i=0; i<12; ++i) draw();
    assert(!appleDisplay.mirror.zoom);
    activate(Y);
    assert(fabsf(g->spin)>3 && fabsf(appleDisplay.mirror.angle)<.1f);
    dfHostConfigureDisplay(120,3);
    int moving = 0;
    last = appleDisplay.mirror.angle;
    for (int i=0; i<52; ++i) {
        frameAt(1./120.);
        float angle = appleDisplay.mirror.angle;
        float delta = fabsf(remainderf(angle-last,2*PI));
        if (delta>1.e-5f) ++moving;
        assert(delta<.151f);
        last = angle;
    }
    assert(moving>=30 && fabsf(last)>3 && !dfHostFastMotion());
    dfHostConfigureDisplay(60,3);
    g->opt.steady = 1;
    activate(Y);
    assert(fabsf(appleDisplay.mirror.angle)<.001f);
    g->opt.steady = 0;
    activate(Y);
    for (int i=0; i<6; ++i) draw();
    last = appleDisplay.mirror.angle;
    assert(fabsf(last)>.9f && fabsf(last)<1.4f);
    dfHostTurn(.11);
    draw();
    assert(fabsf(appleDisplay.mirror.angle-last-.11f)<.001f);
    dfHostTurn(-last-.11);
    draw();
    dfHostTurn(-1.8);
    draw();
    assert(fabsf(appleDisplay.mirror.angle+1.8f)<.001f);
    dfHostTurn(1.8);
    draw();
    g->opt.steady = steady;
    assert(!memcmp(&before,&g->p,sizeof before));
    printf("PASS preview drag, 13-tick lens, %d moving half-steps, idle cap and steady camera\n",moving);
}

static void village(void) {
    checkPanel("traveler-slots");
    chooseRow(TOUCH_ROW,0,A);
    assert(g->page == CREATE);
    checkPanel("appearance");
    mirrorMotion();
    int style = g->p.style;
    chooseRow(TOUCH_ROW,1,RIGHT);
    assert(g->p.style!=style);
    chooseRow(TOUCH_ROW,1,LEFT);
    assert(g->p.style==style);
    activate(SELECT);
    checkPanel("details");
    assert(g->trims && lookRow(g,3)==CLOAK_SIGN);
    int sign = g->p.stitching.sign;
    chooseRow(TOUCH_ROW,3,RIGHT);
    assert(g->p.stitching.sign!=sign && fabsf(g->spin)>3);
    chooseRow(TOUCH_ROW,3,LEFT);
    assert(g->p.stitching.sign==sign);
    activate(SELECT);
    saveFrame("create");
    activate(START);
    assert(g->pen.open);
    checkPanel("name-entry");
    saveFrame("name");
    chooseRow(TOUCH_LETTER,0,A);
    chooseRow(TOUCH_LETTER,1,A);
    assert(!strcmp(g->pen.text, "Ab"));
    activate(X);
    assert(!strcmp(g->pen.text, "A"));
    activate(Y);
    assert(!g->pen.open);
    activate(A);
    assert(g->page == PLAY && g->slot == 0);
    saveFrame("village");
    int saved = g->opt.res;
    g->opt.res = 3;
    const int caps[] = {2,3,1,0,2};
    for (int i=0; i<COUNT(caps); ++i) {
        dfHostConfigureDisplay(60,caps[i]);
        draw();
        DFMetalMetrics m = dfMetalMetrics();
        if (caps[i]<2) {
            assert(!m.shadowLevels && !m.shadowSize && !m.shadowTriangles && !m.shadowDraws);
            assert(!m.plants && !m.plantDraws && !m.boughs && !m.boughTriangles);
            assert(!m.skyTextures && !m.skyDraws);
        } else {
            assert(m.shadowLevels==2 && m.shadowSize==(caps[i]==3 ? 1536 : 1024));
            assert(m.shadowTriangles>m.triangles && m.shadowDraws && m.passes>=3);
            assert(m.plants && m.plantDraws>0 && m.plantDraws<=3);
            assert(m.skyTextures==2 && m.skyDraws==1);
            printf("%u plants in %u draws. ",m.plants,m.plantDraws);
            printf("Village preset %d, %u cascades of %u, %u shadow triangles in %u draws and %u total passes\n",
                   caps[i],m.shadowLevels,m.shadowSize,m.shadowTriangles,m.shadowDraws,m.passes);
        }
    }
    g->opt.res = saved;
    dfHostConfigureDisplay(60,3);
    puts("PASS shadow allocation, quality transitions and return from low power");
    dfHostMap();
    draw();
    assert(g->page == MAP && !g->desk.mode);
    checkPanel("village");
    saveFrame("local-map");
    int destinationPin = g->pin;
    activate(Y);
    assert(g->peopleChart);
    checkPanel("people");
    int person = g->row;
    dfHostScroll(0,2);
    draw(); draw();
    assert(person!=g->row && g->pin==destinationPin);
    activate(B);
    assert(!g->peopleChart);
    activate(RIGHT);
    assert(g->desk.mode==PLACE_LIST);
    checkPanel("places");
    chooseRow(TOUCH_PLACE_FILTER,MISSED_NOTES,0);
    draw();
    assert(g->desk.stops.filter==MISSED_NOTES);
    checkPanel("missed");
    chooseRow(TOUCH_PLACE_FILTER,ANY_STOP,0);
    draw();
    assert(g->desk.stops.filter==ANY_STOP);
    activate(B);
    assert(!g->desk.mode && destinationPin==g->pin);
    activate(X);
    assert(g->regionChart);
    checkPanel("region");
    saveFrame("region");
    activate(R);
    assert(g->chartPan!=0);
    checkPanel("sheet");
    activate(L);
    assert(g->pin==destinationPin);
    activate(SHOT);
    assert(g->desk.mode == MOVE_CURSOR);
    DFTouchLayout hud = dfHostLayout();
    assert(hud.atlasScale > 0);
    checkPanel("atlas");
    saveFrame("atlas");
    assert(canTrace(g));
    float x = g->p.x, z = g->p.z;
    int priorZoom = g->desk.zoom;
    Point anchor = g->desk.cursor;
    activate(SPRINT);
    assert(g->desk.mode == TRACE_PATH && g->desk.distance > 0);
    hud = dfHostLayout();
    checkPanel("trace");
    int slider = dfHostHit(hud.x+491*hud.scale,hud.y+137*hud.scale);
    DFMenuItem track;
    assert(slider && dfHostMenuItem(slider-1,&track));
    assert(dfHostScrub(slider,track.x+16));
    assert(dfHostScrub(slider,track.x+track.w*.5));
    draw();
    assert(fabsf(g->desk.stop/g->desk.lastStop-.5f)<.001f);
    assert(dfHostSliderPercent(slider)==50);
    saveFrame("trace");
    Point mid = tracePoint(g,g->desk.stop);
    activate(DOWN);
    assert(g->desk.stop == g->desk.lastStop);
    dfHostPoint(mid.x,mid.z);
    draw();
    assert(fabsf(g->desk.stop/g->desk.lastStop-.5f)<.002f);
    activate(LEFT);
    assert(g->desk.stop == ceilf(.5f*g->desk.lastStop)-1);
    activate(RIGHT);
    assert(g->desk.stop == ceilf(.5f*g->desk.lastStop));
    activate(UP);
    assert(g->desk.stop == 0);
    tap(610,137);
    assert(g->desk.stop == g->desk.lastStop);
    activate(B);
    assert(g->desk.mode == MOVE_CURSOR && g->desk.zoom == priorZoom);
    assert(g->p.x == x && g->p.z == z && g->desk.cursor.x == anchor.x && g->desk.cursor.z == anchor.z);
    puts("PASS route scrubbing, polyline tap, step, endpoint and map return");
    activate(X);
    activate(A);
    assert(g->desk.mode==SET_FLAG);
    chooseRow(TOUCH_FLAG,1,0);
    assert(g->desk.slot==1 && !g->p.flagsOnMap[1].set);
    checkPanel("choose-flag");
    activate(B);
    activate(SHOT);
    assert(g->desk.mode==LIST_FLAGS);
    checkPanel("unused-flags");
    activate(B);
    activate(Y);
    assert(g->desk.mode==BELL_ROUTE);
    checkPanel("bell-route");
    activate(B);
    assert(g->desk.mode==MOVE_CURSOR && !g->p.flagsOnMap[1].set);
    dfHostPoint(-14, 25);
    draw();
    assert(g->desk.cursor.x == -14 && g->desk.cursor.z == 25);
    int old = g->desk.zoom;
    dfHostZoom(old < 3 ? 1 : -1);
    draw();
    assert(g->desk.zoom != old);
    saveFrame("atlas-zoom");
    while (g->desk.zoom<3) {
        int start = g->desk.zoom;
        activate(R);
        assert(g->desk.zoom==start+1);
    }
    dfHostSetSurfaceSize(678,466,2034,1398,3,93,0,0,20);
    draw();
    saveFrame("chart-detail");
    chartJoin(true);
    chartJoin(false);
    assert(g->pin==destinationPin && g->p.x==x && g->p.z==z);
    puts("PASS high-resolution village, east and south chart joins at native scale");
    dfHostSetSurfaceSize(640,480,640,480,1,0,0,0,0);
    draw();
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
    const char *letter = sideNotice(SIDE_CLUB)->paper;
    char copy[512];
    touchWording(letter,copy,sizeof copy);
    assert(!strcmp(copy,letter) && strstr(copy,"- B"));
    const char *handwriting="All five wrote the same crooked Y.";
    touchWording(handwriting,copy,sizeof copy);
    assert(!strcmp(copy,handwriting));
    touchWording("Start pauses. Check your kit with Y.",copy,sizeof copy);
    assert(strstr(copy,"Pause") && strstr(copy,"Kit") && !strstr(copy,"Jump"));
    touchWording("Use A beside Rowan to mount.",copy,sizeof copy);
    assert(!strcmp(copy,"Beside Rowan, tap Ride the post road."));
    touchWording("Press A beside him to ride through eight gold gates.",copy,sizeof copy);
    assert(!strcmp(copy,"Tap Ride the post road and head through eight gold gates."));
    touchWording("Rowan   /   B to dismount",copy,sizeof copy);
    assert(!strcmp(copy,"Rowan   /   Tap Dismount"));
    touchWording("B gets you down. B   Dismount before fighting",copy,sizeof copy);
    assert(!strcmp(copy,"Tap Dismount to hop off. Dismount before fighting"));
    touchWording("Ride to the habitat, then press B to dismount.",copy,sizeof copy);
    assert(!strcmp(copy,"Ride to the habitat, then tap Dismount."));
    touchWording("B   Dismount to sketch",copy,sizeof copy);
    assert(!strcmp(copy,"Dismount to sketch"));
    checkPanel("notices");
    saveFrame("notices");
    chooseRow(TOUCH_NOTICE,3,0);
    assert(g->index.cursor == 3 && appleDisplay.list.first == 0);
    dfHostScroll(0, 4);
    for (int i=0; i<4; i++) draw();
    assert(appleDisplay.list.first == 4);
    assert(g->index.cursor == 7 && !memcmp(&before,&g->p.leads,sizeof before));
    saveFrame("scrolled");
    activate(Y);
    assert(g->index.work);
    checkPanel("jobs");
    saveFrame("jobs");
    chooseRow(TOUCH_JOB,3,0);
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
    chooseRow(TOUCH_ROW,2,0);
    assert(!g->p.gold && !stock(&g->p,COMB));
    activate(A);
    assert(!g->p.gold && !stock(&g->p,COMB) && g->notice);
    checkPanel("out-of-coins");
    activate(B);
    assert(g->page==PLAY);
}
static void travelFolds(Game *road) {
    // Exercise the actual presentation clock on a copy of the Scout.
    // Changing lenses or redrawing the same pose must never add energy.
    DFWalkPose frame,repeat;
    float offset=appleDisplay.poseBack;
    appleDisplay.poseBack=0;
    for (int cut=0;cut<6;cut++) {
        *road=*g;
        dfStrideAdvance(NULL);
        for (int t=0;t<80;t++) {
            road->poseTime++;
            road->walk+=.28f;
            road->moving=true;
            road->stride=1;
            road->gait.speed=7.3f;
            road->face=(t/6)%2 ? PI : 0;
            road->gait.swish=(Point){(t/5)%2 ? 1 : -1,1};
            float yaw=dfStrideAdvance(road);
            assert(dfStrideSample(road,yaw,&frame));
            assert(dfStrideAdvance(road)==yaw && dfStrideSample(road,yaw,&repeat));
            assert(!memcmp(&frame.cloth,&repeat.cloth,sizeof frame.cloth));
            Point angles[]={frame.cloth.cape,frame.cloth.hem,frame.cloth.tuft,frame.cloth.ends};
            for (int i=0;i<COUNT(angles);i++)
                assert(hypotf(angles[i].x,angles[i].z)<.8f);
        }
        assert(frame.cloth.cape.z>.2f && frame.cloth.ends.z>.05f);
        if (cut==0) road->p.x+=4;
        if (cut==1) road->poseTime+=45;
        if (cut==2) road->slot++;
        if (cut>=3) {
            if (cut==3) road->page=TITLE;
            if (cut==4) road->dodge=1;
            if (cut==5) road->p.riding=1;
            dfStrideAdvance(road);
            assert(!dfStrideSample(road,road->face,&repeat));
            road->page=PLAY;
            road->dodge=0;
            road->p.riding=0;
        }
        road->poseTime++;
        road->gait.swish=(Point){0};
        road->gait.speed=road->stride=0;
        road->moving=false;
        float yaw=dfStrideAdvance(road);
        appleDisplay.poseBack=.5f;
        assert(dfStrideSample(road,yaw,&repeat));
        Point ends[]={repeat.cloth.cape,repeat.cloth.hem,repeat.cloth.tuft,repeat.cloth.ends};
        for (int i=0;i<COUNT(ends);i++)
            assert(!ends[i].x && !ends[i].z);
        appleDisplay.poseBack=0;
    }
    dfStrideAdvance(NULL);
    appleDisplay.poseBack=offset;
    puts("PASS bounded travel folds, duplicate samples and six cuts back to rest");
}

// Exercise the fractional camera at the wrap as well as the real
// flight clock. All three legs keep their authored destinations.
static void crossingMotion(Game *a,Game *b,Game *stable) {
    for (int leg=SKY_RESCUE;leg<=SKY_DOWN;++leg) {
        *a=*g;
        a->p.area=FIELD;
        int site=leg==SKY_RESCUE ? GILT_KID : leg==SKY_UP ? LOW_CALL : HIGH_CALL;
        a->p.x=sites[site].x;
        a->p.z=sites[site].z;
        takeWing(a,leg);
        a->wind.glance=PI-.004f;
        a->wind.tilt=.45f;
        assert(dfMotionActivity(a));
        *b=*a;
        dfMotionBeforeStep(a);
        step(b,(Cmd){.turn=1,.tilt=.1f});
        assert(b->wind.glance<0);
        *stable=*b;
        for (int i=1;i<4;++i) {
            float t=i*.25f;
            Game *v=dfMotionSample(b,t);
            assert(v!=b && appleDisplay.ride.age==1-t && appleDisplay.tickBack==1-t);
            assert(fabsf(remainderf(v->wind.glance-PI,2*PI))<.06f);
            if (leg==SKY_RESCUE) assert(v->p.x==a->p.x && v->p.z==a->p.z);
            else {
                SkyPose p=wingPath(leg,t);
                assert(v->p.x==p.x && v->p.z==p.z && v->face==p.yaw);
                assert(fabsf(v->y+ground(p.x,p.z)-1-p.y)<.0001f);
            }
        }
        assert(!memcmp(b,stable,sizeof *b));
        b->wind.voyage=leg==SKY_UP ? SKY_DOWN : SKY_UP;
        assert(dfMotionSample(b,.5f)==b && !appleDisplay.ride.age);
        *b=*stable;
        b->wind.tick++;
        assert(dfMotionSample(b,.5f)==b);
        *b=*stable;
        dfMotionReset();
        assert(dfMotionSample(b,.5f)==b);
        float start=b->wind.glance;
        step(b,(Cmd){.hit=UP});
        assert(b->wind.centering && fabsf(b->wind.glance-start)<.01f);
        for (int i=0;i<12;++i) step(b,(Cmd){0});
        float now=b->wind.glance;
        step(b,(Cmd){.turn=-1});
        assert(!b->wind.centering && b->wind.glance<now && now-b->wind.glance<.06f);
        int tick=b->wind.tick;
        for (int i=0;i<80;++i) {
            float h=fabsf(b->wind.glance),v=fabsf(b->wind.tilt);
            step(b,(Cmd){.hit=i ? 0 : UP});
            assert(fabsf(b->wind.glance)<=h && h-fabsf(b->wind.glance)<.064f);
            assert(fabsf(b->wind.tilt)<=v && v-fabsf(b->wind.tilt)<.064f);
        }
        assert(!b->wind.glance && !b->wind.tilt && b->wind.tick==tick+80);
        dfMotionBeforeStep(b);
        step(b,(Cmd){.hit=B});
        assert(b->page==PLAY && !b->wind.voyage && !dfMotionActivity(b));
        assert(dfMotionSample(b,.5f)==b && !appleDisplay.ride.age);
        dfMotionReset();
    }
    *a=*g;
    a->p.area=FIELD;
    a->page=WIND_TALE;
    a->p.sail|=WING_CALL;
    a->wind=(HighWind){.tick=27,.first=true};
    a->inspected=LOW_CALL;
    assert(dfMotionActivity(a));
    dfMotionBeforeStep(a);
    *b=*a;
    step(b,(Cmd){0});
    *stable=*b;
    assert(b->sound==TONE_LOW && b->wind.tick==28);
    Game *sample=dfMotionSample(b,.5f);
    assert(sample!=b && sample->wind.tick==28 && sample->sound==TONE_LOW &&
           renderTravel(sample->wind.tick)==27.5f && !memcmp(b,stable,sizeof *b));
    b->inspected=HIGH_CALL;
    assert(dfMotionSample(b,.5f)==b && !appleDisplay.ride.age);
    b->inspected=LOW_CALL;
    b->wind.tick=0;
    assert(dfMotionSample(b,.5f)==b && !appleDisplay.ride.age);
    b->inspected=GILT_KID;
    assert(!dfMotionActivity(b));
    dfMotionReset();
    puts("PASS sailback rescue, both crossings, wrapped glance, interrupted Center, landing and whistle timing");
}

// A night flight once left the scales at midday brightness while
// the rest of the roost darkened. Keep the angle and pose fixed,
// vary the clock and read the shoulder between the neck and web.
static void roostLight(void) {
    static Game copy;
    const int width=1152, height=792;
    dfHostSetSurfaceSize(576,396,width,height,2,0,0,0,0);
    dfHostConfigureDisplay(60,2);
    dfMotionReset();
    copy=*g;
    copy.page=WIND_TALE;
    copy.p.area=FIELD;
    copy.p.sail|=WING_CALL|CUT_LOOSE;
    copy.p.x=sites[LOW_CALL].x;
    copy.p.z=sites[LOW_CALL].z;
    copy.inspected=LOW_CALL;
    copy.wind=(HighWind){.first=true,.tick=1};
    copy.opt.res=2;
    unsigned char *image=malloc(width*height*4);
    assert(image);
    int red[2]={0};
    for (int i=0;i<2;i++) {
        copy.p.clock=((i ? 23 : 12)-6)*60*MINUTE_TICKS;
        @autoreleasepool {
            assert(dfGLBeginFrame(width,height,NULL) && dfMotionDraw(&copy,g));
        }
        dfGLDrain();
        assert(dfMetalReadBGRA(image,width,height));
        for (int y=241;y<289;y++) for (int x=649;x<697;x++)
            red[i]+=image[4*(y*width+x)+2];
        saveFrame(i ? "perch-night" : "perch-noon");
    }
    free(image);
    printf("Perch red channel means %.2f at noon and %.2f at night\n",red[0]/2304.,red[1]/2304.);
    fflush(stdout);
    assert(red[0]>125*2304 && red[1]<red[0]*.78);
}

// Exercise the real 25-step whistle, including the final saddle checks.
// A new command must neither recenter like Face nor roll like Dodge.
static void rowanControls(Game *r) {
    *r=*g;
    r->p.area=WINDMERE;
    r->p.x=8;
    r->p.z=12;
    r->p.riding=r->whistle=0;
    r->p.sunhart=MET_AMA|FED_ROWAN;
    r->attack=r->dodge=0;
    r->y=0;
    r->p.yaw=.63f;
    r->face=-1.12f;
    r->pitch=.33f;
    r->energy=100;
    memset(&r->gait,0,sizeof r->gait);
    dfInputInit();
    assert(!dfInputCanCallRowan(r));
    dfTouchRowan(false);
    assert(!dfInputBuild(r,1).held);
    r->p.sunhart|=COURIER;
    r->p.area=HOME;
    assert(!dfInputCanCallRowan(r));
    r->p.area=WINDMERE;
    assert(dfInputCanCallRowan(r) && !solid(WINDMERE,8,12,.49f));
    for (int cancel=0;cancel<7;cancel++) {
        dfTouchRowan(false);
        for (int t=1;t<=11;t++) {
            Cmd cmd=dfInputBuild(r,1);
            assert(!(cmd.hit&UP) && (cmd.held&UP) && !!(cmd.held&DF_ROWAN_CALL)==(t==1));
            step(r,cmd);
            assert(r->whistle==t && !r->p.riding);
        }
        switch (cancel) {
            case 0: dfTouchRowan(false); break;
            case 1: dfInputFocusLost(); break;
            case 2: dfInputContextChanged(); break;
            case 3: dfTouchCancel(); break;
            case 4: dfInputSetControllerActive(1); dfInputSetControllerActive(0); break;
            case 5: dfTouchStopWhistle(); break;
            case 6: dfTouchTap(L); break;
        }
        for (int t=0;t<16;t++) {
            Cmd cmd=dfInputBuild(r,1);
            assert(!(cmd.held&(UP|DF_ROWAN_CALL)) && !(cmd.hit&B));
            step(r,cmd);
            assert(!r->whistle && !r->p.riding);
        }
    }
    assert(fabsf(r->p.yaw-.63f)<.0001f && fabsf(r->pitch-.33f)<.0001f);
    dfTouchRowan(false);
    for (int t=1;t<=25;t++) {
        step(r,dfInputBuild(r,1));
        assert(r->whistle==(t<25 ? t : 0) && r->p.riding==(t==25));
    }
    assert(!dfInputCanCallRowan(r) && fabsf(r->p.yaw-.63f)<.0001f && fabsf(r->pitch-.33f)<.0001f);
    dfTouchSetStick(0,1);
    dfTouchSetHeld(SPRINT);
    for (int t=0;t<18;t++) step(r,dfInputBuild(r,1));
    assert(r->gait.speed>8 && r->energy<100);
    dfTouchRowan(true);
    Cmd down=dfInputBuild(r,1);
    assert((down.hit&B) && (down.held&SPRINT) && down.z>.9f);
    step(r,down);
    assert(!r->p.riding && !r->dodge);
    dfTouchCancel();
    dfTouchRowan(true);
    Cmd stale=dfInputBuild(r,1);
    assert(!stale.held && !stale.hit);
    step(r,stale);
    assert(!r->dodge);
    // Open-country visibility cannot authorize an unsafe saddle.
    r->p.x=8;
    r->p.z=12;
    dfTouchRowan(false);
    for (int t=1;t<25;t++) step(r,dfInputBuild(r,1));
    r->y=.54f;
    step(r,dfInputBuild(r,1));
    assert(!r->p.riding && !r->whistle && r->notice);
    r->y=r->vy=0;
    // An ordinary controller hold still recenters and can call Rowan.
    r->p.x=8;
    r->p.z=12;
    r->face=.9f;
    dfInputSetControllerActive(1);
    dfInputSetHeld(UP,DF_SOURCE_CONTROLLER);
    for (int t=0;t<25;t++) {
        step(r,dfInputBuild(r,1));
        if (!t) assert(r->pitch==.22f && r->p.yaw==.9f);
    }
    assert(r->p.riding==1 && !r->whistle);
    dfInputInit();
    puts("PASS earned Rowan whistle, 7 interrupts, camera, gallop, held steering, safe dismount and controller");
}

static void cadence(void) {
    assert(dfHostFastMotion());
    const int rates[] = {30,60,80,90,120};
    for (int k=0; k<5; k++) {
        int hz = rates[k], start = g->tick;
        dfHostConfigureDisplay(hz,3);
        dfTouchSetMove(.43f,.3f);
        int fractional = 0;
        for (int j=0; j<hz; j++) {
            frameAt(1./hz);
            fractional += appleDisplay.poseBack > 0 && appleDisplay.poseBack < 1;
            assert(g->page == PLAY);
        }
        dfTouchSetMove(0,0);
        assert(g->tick-start == 60);
        assert(hz > 60 ? fractional >= hz/4 : !fractional);
        printf("PASS %d Hz, %d ticks and %d intermediate poses\n", hz,g->tick-start,fractional);
    }
    dfHostConfigureDisplay(60,3);
    int before = g->tick;
    frameAt(1.33);
    assert(g->tick == before+6);
    dfHostPause();
    frameAt(2);
    dfHostResume();
    assert(g->tick == before+6);
    frameAt(1./60.);
    assert(g->tick == before+7 && !appleDisplay.poseBack);

    static Game first, second, reference;
    rowanControls(&first);
    crossingMotion(&first,&second,&reference);
    travelFolds(&first);
    first = *g;
    first.face = PI-.1f;
    first.walk = 2*PI-.05f;
    second = first;
    second.face = -PI+.1f;
    second.walk = .05f;
    second.p.x += .16f;
    second.poseTime++;
    second.tick++;
    reference = second;
    dfMotionBeforeStep(&first);
    Game *sample = dfMotionSample(&second,.5f);
    assert(sample != &second && fabsf(sample->face-PI)<.001f);
    assert(fabsf(sinf(sample->walk)) < .001f);
    assert(fabsf(sample->p.x - first.p.x - .08f)<.001f);
    assert(!memcmp(&second,&reference,sizeof second));
    second.p.x += 14;
    assert(dfMotionSample(&second,.5f) == &second && !appleDisplay.poseBack);
    second = reference;
    second.opt.firstPerson = !first.opt.firstPerson;
    dfMotionBeforeStep(&first);
    assert(dfMotionSample(&second,.5f) == &second);

    // Launch real projectiles in the village. The first tick sweeps the
    // weapon's reach. The second is the first full tick of visible travel.
    for (int kind = 0; kind < 2; ++kind) {
        int id = kind ? STAFF : BOW;
        first = *g;
        float yaw = 0;
        for (int k = 0; k < 12; ++k) {
            yaw = k*PI/6;
            if (missileLine(first.p.area, first.p.x, first.p.z,
                            first.p.x+4*sinf(yaw), first.p.z+4*cosf(yaw))) break;
        }
        fire(&first,-1,id,first.p.x,first.p.z,yaw,weapon(id)->reach,8);
        assert(first.fight.shots[0].launch > 0);
        dfMotionBeforeStep(&first);
        step(&first,(Cmd){0});
        const Missile *a = &first.fight.shots[0];
        assert(a->left > 0 && !a->launch);
        assert(dfMotionSample(&first,.5f)->fight.shots[0].left == a->left);
        second = first;
        dfMotionBeforeStep(&first);
        step(&second,(Cmd){0});
        reference = second;
        const Missile *b = &second.fight.shots[0];
        assert(b->left > 0 && b->left < a->left);
        for (int j = 0; j < 4; ++j) {
            float phase = j*.25f;
            const Missile *m = &dfMotionSample(&second,phase)->fight.shots[0];
            assert(fabsf(m->x - a->x - (b->x-a->x)*phase)<.0001f);
            assert(fabsf(m->z - a->z - (b->z-a->z)*phase)<.0001f);
            assert(fabsf(m->left - a->left - (b->left-a->left)*phase)<.0001f);
        }
        assert(!memcmp(&second,&reference,sizeof second));
    }
    puts("PASS arrow and staff release, fractional travel and unmodified simulation");
    first = *g;
    first.page = ANGLING;
    first.rod.mode = REEL;
    first.rod.cursor = .22f;
    first.rod.trout = .54f;
    second = first;
    second.rod.cursor += .04f;
    second.rod.trout -= .02f;
    second.rod.time++;
    second.poseTime++;
    second.tick++;
    reference = second;
    dfMotionBeforeStep(&first);
    sample = dfMotionSample(&second,.5f);
    assert(sample != &second && appleDisplay.poseBack == .5f);
    assert(fabsf(sample->rod.cursor - .24f) < .0001f);
    assert(fabsf(sample->rod.trout - .53f) < .0001f);
    assert(!memcmp(&second,&reference,sizeof second));
    second.rod.mode = LANDED;
    assert(dfMotionSample(&second,.5f) == &second && !appleDisplay.poseBack);
    DFDisplayPlan hot = dfHostDisplayPlan(120,3,false);
    assert(hot.hz == 30 && hot.qualityCap == 0);
    assert(dfHostDisplayPlan(120,2,false).qualityCap == 1);
    assert(dfHostDisplayPlan(120,1,false).hz == 60);
    assert(dfHostDisplayPlan(120,0,true).hz == 60);
    assert(dfHostDisplayPlan(120,0,false).hz == 120);
    assert(dfHostDisplayPlan(60,0,false).hz == 60);
    int res = g->opt.res;
    dfHostConfigureDisplay(hot.hz, hot.qualityCap);
    frameAt(1./30.);
    assert(appleDisplay.sceneWidth == 384 && appleDisplay.sceneHeight == 288);
    assert(g->opt.res == res);
    dfHostConfigureDisplay(60,3);
    draw();
    assert(appleDisplay.sceneWidth > 384 && g->opt.res == res);
    puts("PASS camera cuts, angular wrap, suspend, catch-up ceiling and thermal policy");
}

static void controls(void) {
    dfTouchAddLook(9,-6);
    float dx=0, dy=0;
    for (int i=0; i<3; i++) {
        Cmd c = dfInputBuild(g,1);
        assert(fabsf(c.turn)<=4 && fabsf(c.tilt)<=3);
        dx+=c.turn; dy+=c.tilt;
    }
    assert(fabsf(dx-9)<.001f && fabsf(dy+6)<.001f);
    dfTouchAddLook(12,5);
    dfInputContextChanged();
    Cmd stopped = dfInputBuild(g,1);
    assert(!stopped.turn && !stopped.tilt);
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
static void projection(void) {
    static const int screens[][6] = {
        {2034,1398,279,0,0,60}, {2034,1398,0,279,0,60},
        {2340,1080,141,141,0,63}, {2266,1488,0,0,72,60},
        {2853,2007,0,0,66,63}, {1334,750,0,0,0,0}
    };
    for (int i=0; i<COUNT(screens); i++) {
        const int *m = screens[i];
        float w=m[0], h=m[1];
        dfHostSetSurfaceSize(w,h,w,h,1,m[2],m[3],m[4],m[5]);
        AppleProjection fit = touchProjection(true);
        float wide = w*.75f/h;
        for (int v=111; v<397; v+=60) for (int u=102; u<533; u+=52) {
            // The same point projected by the puzzle lens and by the HUD.
            float worldX = .5f*w*(1+((u-320)/320.f*fit.scale + fit.x)/wide);
            float worldY = .5f*h*(1-((240-v)/240.f*fit.scale + fit.y));
            float hudX = appleDisplay.x + u*appleDisplay.hudWidth/640.f;
            float hudY = appleDisplay.y + v*appleDisplay.hudHeight/480.f;
            assert(fabsf(hudX-worldX) < .6f && fabsf(hudY-worldY) < .6f);
            // A combat marker goes the opposite way, through an unshifted lens.
            int x=u,y=v;
            touchAimPoint(&x,&y);
            assert(fabsf(appleDisplay.x + x*appleDisplay.hudWidth/640.f -
                         (.5f*w + (u-320)*h/480.f)) <= h/960.f+.01f);
            assert(fabsf(appleDisplay.y + y*appleDisplay.hudHeight/480.f -
                         v*h/480.f) <= h/960.f+.01f);
        }
    }
    puts("PASS puzzle lens and combat aim projection across six safe areas");
}
// Run the real builders after drawing. Every triangle of a material
// must agree on its type, including shapes that retain snow.
static void verifyMaterials(void) {
    int bins[256] = {0};
    for (int i=0; i<=nhouses; ++i) {
        nv = 0;
        if (i < nhouses)
            house(i);
        else
            foliage(0,0,0,2.26f,3.52f,7,0x67a13e);
        assert(nv > 0 && nv%3 == 0);
        snowCaps(0);
        for (int k=0; k<nv; k+=3) {
            unsigned char tag = verts[k].a;
            assert(tag == verts[k+1].a && tag == verts[k+2].a);
            ++bins[tag];
        }
    }
    assert(bins[0] && bins[DFPost] && bins[DFBeam] && bins[DFPlaster] && bins[DFStone]);
    assert(bins[DFRoofXSnow] && bins[DFRoofZSnow] && bins[DFLeavesSnow] && bins[DFLeaves]);
    assert(!bins[DFWaterSurface]);
    printf("PASS %d house meshes, %d winter roof triangles, %d luminous triangles and %d plaster triangles\n",
           nhouses, bins[DFRoofXSnow]+bins[DFRoofZSnow], bins[0], bins[DFPlaster]);
    nv = 0;
}

static void verifyMeadow(void) {
    for (int k=0; k<DFPlantForms; ++k) {
        DFPlantMesh m;
        dfMeadowMesh(k,&m);
        assert(m.points && m.indices && m.indices%3 == 0);
        for (unsigned i=0; i<m.indices; i+=3) {
            simd_float3 p[3];
            for (int j=0; j<3; ++j) {
                assert(m.index[i+j] < m.points);
                DFPlantPoint q = m.point[m.index[i+j]];
                p[j] = (simd_float3){q.x,q.y,q.z};
                if (q.y<0 && k<DFMeadowForms) assert(!q.bend);
            }
            assert(simd_length(simd_cross(p[1]-p[0],p[2]-p[0])) > .000001f);
        }
    }
    const DFPlantPatch first = *dfMeadowPatch(FIELD,2,0);
    assert(first.count > 0);
    int pages = 0, all[DFMeadowForms] = {0};
    const int areas[] = {WINDMERE, SPINE, BLACKROOT, BELLWATER, BELLBOUGH, FIELD};
    for (int a=0; a<COUNT(areas); ++a) {
        int area = areas[a];
        for (int z = area==FIELD ? FIRST_ROW : -2; z < (area==FIELD ? COUNTRY_SIDE : 2); ++z)
            for (int x = area==FIELD ? -COUNTRY_SIDE : -2; x < (area==FIELD ? EAST_END : 2); ++x) {
                if (area == FIELD) {
                    if (pageIndex(x,z)<0) continue;
                    ++pages;
                }
                for (int j=0; j<FIELD_CELL/DFPlantSide; ++j)
                    for (int i=0; i<FIELD_CELL/DFPlantSide; ++i) {
                        int col = x*FIELD_CELL/DFPlantSide+i;
                        int row = (z*FIELD_CELL+HEART_Z)/DFPlantSide+j;
                        const DFPlantPatch *p = dfMeadowPatch(area,col,row);
                        assert(p->count <= DFPlantSide*DFPlantSide);
                        for (int k=0; k<p->count; ++k) {
                            DFLightVector r = p->plants[k].root;
                            assert(p->form[k] < DFMeadowForms && r.w>0);
                            if (area==FIELD) assert(!dfOnDoorstep(r.x,r.z));
                            ++all[p->form[k]];
                            assert(fieldFloor(r.x/DFPlantSide)==col && fieldFloor(r.z/DFPlantSide)==row);
                            assert(r.y == countryGround(area,r.x,r.z) && !onTrail(area,r.x,r.z,0));
                            if (area==FIELD) {
                                assert(greyDepth(r.x,r.z)<0 && !onLane(r.x,r.z,0));
                                assert(dist((r.x-POND_X)/POND_WIDE,(r.z-POND_Z)/POND_DEEP)>=1);
                            } else assert(!landscapeBlocks(area,r.x,r.z,.15f,0));
                        }
                    }
            }
    }
    const DFPlantPatch *again = dfMeadowPatch(FIELD,2,0);
    assert(again->count == first.count && !memcmp(again->form,first.form,first.count));
    assert(!memcmp(again->plants,first.plants,first.count*sizeof *first.plants));
    assert(pages==PAGE_COUNT && all[DFGrass] && all[DFFern] && all[DFDaisy]);
    printf("PASS anchored meadow across %d pages and five upland areas, %d grasses, %d ferns, %d daisies and stable eviction\n",
           pages,all[DFGrass],all[DFFern],all[DFDaisy]);
}
static void gearReach(DFControlSpace space, DFControlPlan plan) {
    const DFControlFrame *at=plan.controls;
    double center=space.left+space.width*.5;
    DFControlFrame gear=at[DFGear], attack=at[DFAttack];
    DFControlPlan scratch=plan;
    if (!dfControlAddRowan(space,&scratch)) {
        fprintf(stderr,"Missing Rowan at %.0f x %.0f, grip %d\n",space.width,space.height,plan.movementRight);
        abort();
    }
    assert(!dfControlAddRowan(space,&scratch));
    DFControlFrame button=scratch.controls[DFRoom];
    assert(button.size>=44 && dfControlHit(&plan,button.x,button.y)<0);
    if (space.hud.screenWidth==678 && space.hud.screenHeight==466) {
        assert(hypot(button.x-gear.x,button.y-gear.y)<3.5*(gear.size+7));
        assert(button.y<attack.y-gear.size);
    }
    for (int armed=0;armed<=1;++armed) {
        space.hud.armed=armed;
        DFControlPlan outfitted=dfControlVisible(plan,space.hud,true);
        DFControlPlan visible=dfControlVisible(scratch,space.hud,true);
        assert(dfControlHit(&visible,button.x,button.y)==DFRoom);
        for (int i=0;i<DFControlCount;i++) {
            if (i==DFRoom) continue;
            DFControlFrame before=outfitted.controls[i];
            assert(!memcmp(&visible.controls[i],&before,sizeof before));
            if (before.size) assert(dfControlHit(&visible,before.x,before.y)==i);
        }
        DFPlayState riding={.riding=true};
        dfControlEquipment(&outfitted,&riding,true);
        for (int i=0;i<DFControlCount;i++) {
            if (dfControlWeapon(i) || i==DFGuard || i==DFAttack || i==DFShoot || i==DFDraw || i==DFCast)
                assert(!outfitted.controls[i].size);
        }
        assert(dfControlHit(&outfitted,attack.x,attack.y)==DFUse);
        assert(outfitted.controls[DFDodge].size>=44 && outfitted.controls[DFRun].size>=44);
    }
    scratch=plan;
    space.hud.home=true;
    assert(!dfControlAddRowan(space,&scratch));
    assert((gear.x<center)==plan.movementRight);
    assert(gear.y<attack.y);
    assert(hypot(gear.x-attack.x,gear.y-attack.y)<3.5*at[DFRun].size);
    for (int i=0;i<DFControlCount;i++) if (dfControlWeapon(i)) {
        DFControlFrame b=at[i];
        if (space.width>=568) assert((b.x<center)==plan.movementRight);
        assert(hypot(gear.x-b.x,gear.y-b.y)<=2*(gear.size+7)+.001);
    }
}
// Guide, Map and Book used to share a row. Saved controls are absolute.
// A grip change must preserve even that older arrangement on the two
// sides of the cover, whose camera insets are quite different.
static void travelSpace(DFControlSpace space,DFControlPlan plan,bool cover) {
    DFControlFrame g=plan.controls[DFGuide],m=plan.controls[DFMapButton];
    DFControlFrame k=plan.controls[DFBook],j=plan.controls[DFJoystick];
    assert(g.size>=44 && g.size==m.size && g.size==k.size);
    if (g.x!=m.x) {
        assert(!cover && g.y==m.y && m.y==k.y);
        return;
    }
    assert(m.x==k.x && m.y-g.y>=g.size+6 && k.y-m.y>=k.size+6);
    double r=.5*j.size, reach=r+fmin(18,fmax(.30*r,12));
    assert(j.y-r-k.y-.5*k.size>=reach-r+8);
    if (cover) assert(j.y-r-k.y-.5*k.size>=30);
    for (int i=-2;i<=2;i++)
        assert(dfControlHit(&plan,j.x+reach*sin(.4*i),j.y-reach*cos(.4*i))<0);

    double step=(plan.movementRight ? -1 : 1)*(g.size+7);
    plan.controls[DFMapButton]=(DFControlFrame){g.x+step,g.y,g.size};
    plan.controls[DFBook]=(DFControlFrame){g.x+2*step,g.y,g.size};
    assert(dfControlValid(space,&plan));
    DFControlPlan old=plan;
    assert(dfControlSwitchSides(space,&plan) && plan.movementRight!=old.movementRight);
    assert(fabs(plan.controls[DFBook].y-g.y)<.001);
    assert(dfControlSwitchSides(space,&plan) && plan.movementRight==old.movementRight);
    for (int i=0;i<DFControlCount;i++) {
        DFControlFrame a=plan.controls[i],b=old.controls[i];
        assert(hypot(a.x-b.x,a.y-b.y)<.001 && a.size==b.size);
    }
}

// Sample the actual hit paths at the center of each safe-area point.
// Keep the result separate from the visible HUD. Rounded corners and
// capture slop are relevant to camera pans even with dimmed icons.
static int thumbArea(const DFControlPlan *plan,int left,int width,int height,int *center) {
    int n=0;
    *center=0;
    for (int y=0;y<height;y++) for (int x=0;x<width;x++) {
        if (dfControlHit(plan,left+x+.5,y+.5)<0) continue;
        ++n;
        if (x+.5>=.2*width && x+.5<=.8*width && y+.5>=.2*height && y+.5<=.7*height)
            ++*center;
    }
    return n;
}

static void ridingSpace(void) {
    for (int open=0;open<=1;open++) for (int right=0;right<=1;right++) {
        int w=open?951:594,h=open?635:432,left=open?0:84;
        double scale=fmin(w/640.,h/480.);
        DFTouchLayout hud={.x=left+(w-640*scale)*.5,.y=(h-480*scale)*.5,.scale=scale,
                           .screenWidth=w+left,.screenHeight=h+34};
        DFControlSpace space={hud,left,0,w,h};
        DFControlPlan all=dfControlPreset(space,right);
        int area[5]={0};
        for (int mode=0;mode<5;mode++) {
            bool gear=mode==4;
            DFControlPlan profile=all;
            hud.armed=mode==1 || mode==2 || gear;
            if (gear) assert(dfControlAddRowan(space,&profile));
            DFControlPlan visible=dfControlVisible(profile,hud,gear);
            DFPlayState state={.riding=mode==3,.maul=true,
                .tool=mode==2 ? DFBowTool : hud.armed ? DFBladeTool : DFNoTool};
            dfControlEquipment(&visible,&state,gear);
            int center;
            area[mode]=thumbArea(&visible,left,w,h,&center);
            if (!mode) {
                DFControlFrame k=visible.controls[DFBook],j=visible.controls[DFJoystick];
                double reach=hypot(k.x-j.x,k.y-j.y);
                assert(center<700 && reach<(open ? 240 : 120));
                printf("PASS %s %s, %d central points taken, stick to Book %.1f pt\n",
                       open?"open":"cover",right?"right":"left",center,reach);
            }
        }
        assert(area[3]<area[0] && area[0]<area[2] && area[2]<area[1] && area[1]<area[4]);
        double pc=100./(w*h);
        printf("PASS %s %s safe control area, field %.2f%% blade %.2f%% bow %.2f%% Rowan %.2f%% Gear %.2f%%\n",
               open?"open":"cover",right?"right":"left",pc*area[0],pc*area[1],pc*area[2],pc*area[3],pc*area[4]);
    }
}

static void layoutChecks(void) {
    ridingSpace();
    int plans = 0;
    // Previous profiles let people park any two controls where the new
    // gear buttons go. New slots may shift or shrink, old ones may not.
    const int spans[][4]={{678,466,93,20},{812,375,100,21},{568,320,0,0},{1133,744,0,20}};
    for (int d=0;d<COUNT(spans);d++) for (int grip=0;grip<2;grip++) {
        double w=spans[d][0]-spans[d][2], h=spans[d][1]-spans[d][3];
        double left=d==0 ? 93 : spans[d][2]*.5;
        double scale=fmin(w/640.,h/480.);
        DFTouchLayout hud={.x=left+(w-640*scale)*.5,.y=(h-480*scale)*.5,.scale=scale,
                           .screenWidth=spans[d][0],.screenHeight=spans[d][1],.armed=1};
        DFControlSpace space={hud,left,0,w,h};
        DFControlPlan before=dfControlPreset(space,grip);
        assert(dfControlValid(space,&before));
        before.controls[DFGuide]=before.controls[DFStaffSlot];
        before.controls[DFGear]=before.controls[DFMaulSlot];
        DFControlPlan migrated=before;
        assert(dfControlAddGear(space,&migrated));
        assert(dfControlValid(space,&migrated) && migrated.movementRight==grip);
        for (int i=0;i<DFControlCount;i++) {
            DFControlFrame after=migrated.controls[i];
            if (i!=DFStaffSlot && i!=DFMaulSlot)
                assert(!memcmp(&after,&before.controls[i],sizeof after));
            if (after.size) assert(dfControlHit(&migrated,after.x,after.y)==i);
        }
        before.controls[DFGuide]=before.controls[DFRun];
        assert(!dfControlAddGear(space,&before));
    }
    puts("PASS two added weapon slots preserve older layouts and reject invalid controls on both grips");
    for (double r=35;r<=76;r+=.5) {
        assert(!dfControlSprint(r+4,r,false));
        assert(dfControlSprint(r+18,r,false));
        assert(dfControlSprint(r,r,true));
        assert(!dfControlSprint(.91*r,r,true));
        assert(!dfControlSprint(0,r,true));
        assert(!dfControlSprint(INFINITY,r,true));
        assert(!dfControlBoost(0,r+4,r,false));
        assert(dfControlBoost(0,r+18,r,false));
        for (int side=-1;side<=1;side+=2) {
            assert(dfControlBoost(side*r*.6,r+18,r,false));
            assert(!dfControlBoost(side*r*1.1,r*.6,r,false));
            assert(dfControlBoost(side*r*1.1,r*.6,r,true));
            assert(!dfControlBoost(side*r*1.1,r*.3,r,true));
            assert(!dfControlBoost(side*r*2,0,r,true));
            assert(!dfControlBoost(side*r,-2*r,r,false));
            assert(!dfControlBoost(side*r,-2*r,r,true));
        }
        assert(!dfControlBoost(0,.91*r,r,true));
        assert(!dfControlBoost(NAN,r,r,true));
        assert(!dfControlBoost(0,INFINITY,r,false));
    }
    // Physical cover bounds in both landscape orientations. In addition
    // to the camera keep four points clear for the stick and menus.
    for (int side=0;side<2;++side) for (int edge=77;edge<=96;++edge)
        for (int home=0;home<=34;++home) for (int grip=0;grip<2;++grip) {
            double w=678-edge,h=466-home,l=side ? 0 : edge,s=fmin(w/640,h/480);
            DFTouchLayout hud={.x=l+(w-640*s)*.5,.y=(h-480*s)*.5,.scale=s,
                              .screenWidth=678,.screenHeight=466,.armed=1};
            DFControlSpace space={hud,l,0,w,h};
            DFControlPlan plan=dfControlPreset(space,grip);
            assert(dfControlValid(space,&plan));
            assert(dfControlSwitchSides(space,&plan) && plan.movementRight==!grip);
            assert(dfControlSwitchSides(space,&plan) && plan.movementRight==grip);
            gearReach(space,plan);
            travelSpace(space,plan,true);
            assert(plan.promptWidth>=245);
            assert((plan.controls[DFRun].x<339)==grip && (plan.controls[DFGuard].x<339)==grip);
            double stick=plan.controls[DFJoystick].x,attack=plan.controls[DFAttack].x;
            assert((grip ? 678-stick : stick)<(grip && side ? 145 : 102));
            assert((grip ? attack : 678-attack)<170);
            if (!side && edge==84 && home==34 && grip) {
                // The simulator's free look after a charged shot once
                // started another arrow, 3.4 pt outside the Shoot rim.
                DFControlFrame arrow=plan.controls[DFShoot];
                double x=.36*678,y=.52*466;
                double gap=hypot(x-arrow.x,y-arrow.y)-arrow.size*.5;
                assert(gap>0 && dfControlHit(&plan,x,y)<0);
                printf("PASS mirrored cover look %.2f pt outside Shoot\n",gap);
            }
            for (int i=0;i<DFControlCount;i++) {
                DFControlFrame b=plan.controls[i];
                if (!b.size) continue;
                double cx=side ? 630 : 48,cy=side ? 418 : 48;
                double r=.5*b.size;
                assert(hypot(fmax(0,fabs(b.x-cx)-r),fmax(0,fabs(b.y-cy)-r))>25);
                assert(dfControlHit(&plan,b.x,b.y)==i);
            }
        }
    // Sweep the transitions between one-, two- and three-column margins,
    // including the 13 mini, Duo, standard ratio and tablet proportions.
    for (int h=320; h<=920; h+=5) {
        for (int w=(int)fmax(426,h*1.24); w<=h*23/10; w+=7) for (int grip=0;grip<2;++grip) {
            double left = w%2 ? 0 : 59, top = h%4 ? 0 : 8;
            double scale = fmin(w/640.,h/480.);
            DFTouchLayout hud = {.x=left+(w-640*scale)*.5, .y=top+(h-480*scale)*.5, .scale=scale};
            DFControlSpace space={hud,left,top,w,h};
            DFControlPlan all=dfControlPreset(space,grip);
            if (!dfControlValid(space,&all)) {
                fprintf(stderr,"Control placement rejected at %d x %d\n",w,h);
                abort();
            }
            gearReach(space,all);
            travelSpace(space,all,false);
            DFControlPlan collision=all;
            collision.controls[DFJump]=all.controls[DFDodge];
            assert(!dfControlValid(space,&collision));
            collision=all;
            collision.controls[DFUse].x=NAN;
            assert(!dfControlValid(space,&collision));
            assert(all.controls[DFAttack].size >= all.controls[DFUse].size*1.3);
            assert(dfControlHit(&all,left+w*.5,top+h*.54)==-1);
            for (int mode=0; mode<6; ++mode) {
                hud.armed = mode>1;
                hud.home = mode>=4;
                DFControlPlan plan = grip ? dfControlVisible(all,hud,mode&1) : dfPlayLayout(hud,left,top,w,h,mode&1);
                assert(plan.movementRight==grip);
                const DFControlFrame *a = plan.controls;
                assert(a[DFMapButton].size && a[DFRun].size && a[DFUse].size);
                assert((a[DFJoystick].x>left+w*.5)==grip && (a[DFRun].x<left+w*.5)==grip &&
                       (a[DFGuard].x<left+w*.5)==grip);
                if (a[DFBowSlot].size) assert((a[DFBladeSlot].x>a[DFBowSlot].x)==grip);
                assert(!!a[DFRoom].size == !!hud.home);
                assert(!!a[DFAttack].size == (hud.armed && !hud.home));
                assert(!!a[DFDraw].size == !!a[DFAttack].size);
                if (a[DFAttack].size) {
                    DFControlPlan calls=plan;
                    dfControlEquipment(&calls,&(DFPlayState){.rail=true},mode&1);
                    for (int j=0;j<DFControlCount;++j) {
                        if (j==DFAttack || j==DFGuard || j==DFShoot || j==DFCast)
                            assert(calls.controls[j].size>=44);
                        if (j==DFGear || j==DFDraw || j==DFItem || j==DFFace || dfControlWeapon(j))
                            assert(!calls.controls[j].size);
                    }
                    DFControlFrame attack=a[DFAttack];
                    assert(hypot(attack.x-a[DFUse].x,attack.y-a[DFUse].y)<1.75*a[DFUse].size);
                    for (int t=DFBladeTool;t<=DFMaulTool;++t) {
                        DFControlPlan equipped=plan;
                        DFPlayState s={.tool=t,.maul=true};
                        dfControlEquipment(&equipped,&s,mode&1);
                        for (int j=0;j<DFControlCount;++j) {
                            bool hidden=!(mode&1) && ((j==DFShoot && t==DFBowTool) ||
                                                     (j==DFCast && t==DFStaffTool));
                            if (!hidden) assert(!memcmp(&a[j],&equipped.controls[j],sizeof a[j]));
                            else {
                                assert(!equipped.controls[j].size);
                                assert(dfControlHit(&equipped,a[j].x,a[j].y)<0);
                            }
                        }
                        if (t==DFStaffTool) {
                            s.skill[DFCast]=DFGuardHeal;
                            equipped=plan;
                            dfControlEquipment(&equipped,&s,mode&1);
                            assert(dfControlHit(&equipped,a[DFCast].x,a[DFCast].y)==DFCast);
                        }
                    }
                }
                for (int slot=0;slot<DFJoystick;slot++)
                    if (dfControlWeapon(slot)) assert(!!a[slot].size==(hud.armed && (mode&1)));
                if (a[DFMaulSlot].size) {
                    DFControlPlan locked=plan;
                    DFPlayState state={.tool=DFBladeTool};
                    dfControlEquipment(&locked,&state,true);
                    assert(!locked.controls[DFMaulSlot].size);
                    assert(dfControlHit(&locked,a[DFMaulSlot].x,a[DFMaulSlot].y)<0);
                    assert(locked.controls[DFBladeSlot].size && locked.controls[DFBowSlot].size &&
                           locked.controls[DFStaffSlot].size);
                }
                assert(plan.promptWidth >= 245 && plan.promptX >= 0 && plan.promptY >= 0);
                assert(plan.promptHeight*scale >= 44-.0001 && plan.promptY+plan.promptHeight <= 480);
                assert(plan.promptX+plan.promptWidth <= 640);
                for (int i=0; i<DFControlCount; ++i) if (a[i].size) {
                    double x=a[i].x, y=a[i].y, r=a[i].size*.5;
                    assert(dfControlHit(&plan,x,y)==i);
                    for (int k=0;k<8;k++) {
                        double angle=k*3.141592653589793/4;
                        assert(dfControlHit(&plan,x+(r-1)*cos(angle),y+(r-1)*sin(angle))==i);
                        if (i!=DFJoystick && !dfControlSquare(i))
                            assert(dfControlHit(&plan,x+(r+.5)*cos(angle),y+(r+.5)*sin(angle))!=i);
                    }
                    assert(r>=22 && x-r>=left && x+r<=left+w && y-r>=top && y+r<=top+h);
                    assert(x+r+4 <= hud.x+plan.promptX*scale ||
                           x-r-4 >= hud.x+(plan.promptX+plan.promptWidth)*scale ||
                           y+r+4 <= hud.y+plan.promptY*scale ||
                           y-r-4 >= hud.y+(plan.promptY+plan.promptHeight)*scale);
                    // Leave the vitals, weapon, quest, distance and puzzle or combat row visible.
                    assert(x-r>=hud.x+184*scale || x+r<=hud.x+13*scale ||
                           y-r>=hud.y+105*scale || y+r<=hud.y+12*scale);
                    assert(x-r>=hud.x+627*scale || x+r<=hud.x+199*scale ||
                           y-r>=hud.y+105*scale || y+r<=hud.y+12*scale);
                    for (int k=0; k<i; ++k) if (a[k].size) {
                        if (hypot(x-a[k].x,y-a[k].y)<r+a[k].size*.5) {
                            fprintf(stderr,"Controls %d and %d overlap at %d x %d\n",i,k,w,h);
                            abort();
                        }
                    }
                }
                ++plans;
            }
        }
    }
    printf("PASS %d safe-area control layouts with clear status and quest strips\n",plans);
}

static void checkUnlocked(const char *dir) {
    int fd = open(dir,O_RDONLY | O_DIRECTORY);
    assert(fd >= 0 && !flock(fd,LOCK_EX | LOCK_NB));
    assert(close(fd) == 0);
}

static void checkMarkers(void) {
    for (int lens=5;lens<=28;++lens) {
        float zoom=lens*.1f, prior=0;
        for (int i=1;i<3600;++i) {
            float depth=i*.01f;
            float s=dfMarkerScale(depth,zoom);
            assert(s>=prior-.00001f && s<=1);
            assert(.62f*.90665f*zoom*s/depth<.08f);
            prior=s;
        }
        assert(prior==1);
    }
    puts("PASS near marker height at 24 focal lengths");
}

static void checkQuiver(void) {
    for (int i=0;i<PROJECTILES;++i)
        assert(g->fight.shots[i].left<=0 || g->fight.shots[i].owner>=0);
}

static void bowDrops(void) {
    DFControlSpace space={dfHostLayout(),93,0,585,446};
    for (int tick=0;tick<80;++tick) draw();
    for (int hand=0;hand<2;++hand) {
        DFControlPlan plan=dfControlPreset(space,hand);
        DFControlFrame dodge=plan.controls[DFDodge],key=plan.controls[DFDraw];
        dfTouchSetHeld(DF_DRAW_CHORD);
        for (int tick=0;tick<58;++tick) draw();
        assert(drawing(g) && g->fight.action.tension==STRING_POWER);
        dfTouchSetMove(hand ? -.85f : .85f,0);
        draw();
        DFPlayState state=dfHostPlayState();
        assert(!dfBowTarget(&plan,&state,0,key.x,key.y));
        int hover=dfBowTarget(&plan,&state,0,dodge.x,dodge.y);
        assert(hover==DFBowRoll);
        assert(!dfBowTarget(&plan,&state,hover,key.x,key.y));
        assert(!dfBowTarget(&plan,&state,hover,NAN,dodge.y));
        dfTouchBowHover(hover);
        draw();
        assert(strstr(appleDisplay.vitals,"Lift to roll"));
        if (!hand) saveFrame("bow-roll");
        float cost=rollStamina(g),before=g->energy;
        float yaw=g->p.yaw;
        dfTouchBowRelease(hover);
        dfTouchSetHeld(0);
        draw();
        assert(!drawing(g) && g->dodge && !dfTouchBowTarget());
        assert(g->energy<before && g->fight.action.rollPaid==cost);
        float lateral=g->dashX*cosf(yaw)-g->dashZ*sinf(yaw);
        assert(hand ? lateral<-.95f : lateral>.95f);
        checkQuiver();
        dfTouchSetMove(0,0);
        for (int t=0;t<32;++t) draw();
        assert(!g->dodge && !g->attack && !g->cool);
        checkQuiver();
    }
    // Spend stamina through repeated real rolls. End well below the
    // cost so the following shot cannot earn another one on release.
    for (int i=0;g->energy>rollStamina(g)-3;++i) {
        assert(i<10);
        while (g->energy<rollStamina(g)) draw();
        dfTouchSetMove((i&1) ? -.85f : .85f,0);
        dfTouchTap(B);
        draw();
        assert(g->dodge);
        dfTouchSetMove(0,0);
        for (int k=0;k<40 && g->dodge;++k) draw();
    }
    dfTouchSetHeld(DF_DRAW_CHORD);
    draw();
    int drop=dfHostPlayState().bowDrop;
    assert(drawing(g) && drop==DFBowLower);
    dfTouchBowHover(drop);
    draw();
    assert(strstr(appleDisplay.vitals,"Lift to lower"));
    saveFrame("bow-lower");
    float before=g->energy;
    dfTouchBowRelease(drop);
    dfTouchSetHeld(0);
    draw();
    assert(!drawing(g) && !g->dodge && g->energy>=before);
    for (int i=0;i<48;++i) draw();
    checkQuiver();
    puts("PASS draw to Dodge in both grips, steered rolls, tired lower and no loose arrows");
}

static int liveArrows(const Game *journey) {
    int count=0;
    for (int k=0;k<PROJECTILES;k++) {
        const Missile *m=journey->fight.shots+k;
        if (m->left>0 && m->owner<0 && m->weapon==BOW) ++count;
    }
    return count;
}

static void bowInterruptions(void) {
    // Use the same earned bow in the same quiet field. Test complete
    // input callbacks, including pausing the live host with the string taut.
    assert(!g->attack && !g->cool && !liveArrows(g));
    for (int cut=0;cut<6;cut++) {
        dfTouchSetContacts(0,true);
        for (int tick=0;tick<(cut==0 ? 2 : 68);tick++) draw();
        assert(drawing(g) && (!cut || g->fight.action.tension==STRING_POWER));
        float energy=g->energy;
        if (cut==0) dfTouchCancel();
        if (cut==1) {
            dfHostPause();
            dfHostResume();
        }
        if (cut==2) {
            dfInputContextChanged();
            dfTouchCancel();
        }
        if (cut==3) {
            dfTouchBowRelease(DFBowRoll);
            dfTouchSetContacts(0,false);
            dfTouchCancel();
        }
        if (cut==4) {
            dfTouchCancel();
            dfControllerCancel();
        }
        if (cut==5) {
            dfInputFocusLost();
            dfControllerSetActive(1);
        }
        for (int tick=0;tick<36;tick++) {
            draw();
            assert(!drawing(g) && !g->dodge && !liveArrows(g) && g->energy>=energy);
        }
        dfControllerSetActive(0);
        assert(!g->cool && !g->attack && !dfHostPlayState().chargeCue);
    }
    puts("PASS interrupted nock, suspension, context, pending roll, system cancel and pad takeover");
}

static void aimTravel(void) {
    // UIKit can batch movement or split it at arbitrary display times.
    // The combined turn must depend on travel, never on the event count.
    double turns[2]={0};
    for (int draw=0;draw<=1;draw++) for (int s=-1;s<=1;s+=2) {
        double fine=.135*(draw ? .53 : .82);
        DFBowSweep start=dfControlBowSweep((DFBowSweep){0},s*24,.03,draw);
        assert(fabs(start.turn-s*24*fine)<1.e-9);
        DFBowSweep whole=dfControlBowSweep((DFBowSweep){0},s*126,.08,draw);
        double degrees=s*whole.turn*.04*(draw ? .54 : 1)*180/PI;
        assert(draw ? degrees>20 && degrees<22 : degrees>36 && degrees<39);
        turns[draw]=degrees;
        for (int parts=2;parts<=120;parts++) {
            DFBowSweep at={0};
            double sum=0;
            for (int i=0;i<parts;i++) {
                at=dfControlBowSweep(at,s*126./parts,.017,draw);
                sum+=at.turn;
            }
            assert(fabs(sum-whole.turn)<1.e-9);
            assert(!dfControlBowSweep(at,0,.02,draw).turn);
            assert(fabs(dfControlBowSweep(at,-s*4,.01,draw).turn+s*4*fine)<1.e-9);
            assert(fabs(dfControlBowSweep(at,s*4,.22,draw).turn-s*4*fine)<1.e-9);
        }
        assert(!dfControlBowSweep(start,NAN,.1,draw).turn);
    }
    printf("PASS 126-point sweep at default speed, quick %.2f, draw %.2f degrees and fine corrections\n",
           turns[0],turns[1]);
}

// A held shortcut and the equipped bow must repeat on the same
// authoritative cooldown. Keep moving the whole time. After a lift
// the last shot finishes, and no fresh shot starts.
static void repeatArrows(void) {
    static Game field;
    int interval=weaponDelay(&g->p,BOW);
    for (int equipped=0;equipped<2;equipped++) {
        field=*g;
        dfInputInit();
        if (equipped) {
            dfTouchTap(DF_BIT_BOW);
            step(&field,dfInputBuild(&field,1));
            assert(field.p.weapon==BOW);
        }
        const unsigned trigger=equipped ? X : SHOT;
        dfTouchSetStick(.52f,0);
        float heading=field.p.yaw;
        int started=0,loosed=0;
        for (int tick=0;tick<5*interval;tick++) {
            if (!tick) dfTouchSetContacts(trigger,false);
            if (tick==3*interval+2) dfTouchSetContacts(0,false);
            if (tick<3*interval) dfTouchAddLook(.082f,0);
            Cmd c=dfInputBuild(&field,1);
            assert(!!(c.hit&trigger)==!tick && !(c.held&L));
            step(&field,c);
            assert(field.page==PLAY && field.moving && !drawing(&field));
            if (!field.attack) continue;
            assert(field.fight.action.form==DRAW_BOW);
            const Technique *form=forms+DRAW_BOW;
            int age=form->duration-field.attack;
            if (!age) {
                assert(tick==interval*started);
                ++started;
            } else if (age==form->contact) {
                ++loosed;
                assert(liveArrows(&field));
            }
        }
        assert(started==4 && loosed==4 && !field.attack && !liveArrows(&field));
        assert(fabsf(remainderf(field.p.yaw-heading,2*PI))>.15f);
    }
    dfInputInit();
    printf("PASS quick arrows every %d ticks on both controls, steering and clean stop\n",interval);
}

static void bowRecovery(void) {
    static Game archer;
    int delay=weaponDelay(&g->p,BOW);
    for (int gap=0;gap<=delay+3;gap++) {
        archer=*g;
        dfInputInit();
        dfTouchSetHeld(DF_BIT_SHOT);
        step(&archer,dfInputBuild(&archer,1));
        assert(archer.attack && archer.fight.action.form==DRAW_BOW);
        dfTouchSetHeld(0);
        for (int j=0;j<gap;j++) step(&archer,dfInputBuild(&archer,1));
        dfTouchSetContacts(0,true);
        int starts=0;
        for (int t=0;t<delay+80;t++) {
            bool ready=!archer.attack && archer.cool<=1;
            // A new UIKit sample on an existing contact is not a new press.
            if (!(t%3)) dfTouchSetContacts(0,true);
            Cmd c=dfInputBuild(&archer,1);
            if (c.hit&SHOT) {
                assert(ready && (c.held&DF_DRAW_CHORD)==DF_DRAW_CHORD);
                ++starts;
            }
            step(&archer,c);
            assert(!archer.shield && (!ready || starts) && starts<=1);
        }
        assert(starts==1 && drawing(&archer) && archer.fight.action.tension==STRING_POWER);
        assert(!liveArrows(&archer));
        dfTouchSetContacts(0,false);
        step(&archer,dfInputBuild(&archer,1));
        assert(liveArrows(&archer)==1 && !drawing(&archer));
    }
    // A tap that ends before the cooldown expires must never become a
    // delayed attack. An independent Guard finger keeps its own hold.
    for (int guard=0;guard<2;guard++) {
        archer=*g;
        dfInputInit();
        dfTouchSetHeld(DF_BIT_SHOT);
        step(&archer,dfInputBuild(&archer,1));
        dfTouchSetHeld(0);
        dfTouchSetContacts(guard ? L : 0,true);
        for (int t=0;t<5;t++) {
            Cmd c=dfInputBuild(&archer,1);
            assert(!(c.held&SHOT) && !!(c.held&L)==guard);
            step(&archer,c);
        }
        dfTouchSetContacts(guard ? L : 0,false);
        for (int t=0;t<delay+52;t++) {
            Cmd c=dfInputBuild(&archer,1);
            assert(!(c.held&SHOT));
            step(&archer,c);
            assert(!drawing(&archer));
        }
        assert(!liveArrows(&archer) && !!archer.shield==guard);
    }
    dfInputInit();
    printf("PASS Draw after Shoot at %d offsets, one release, no queued tap and separate Guard\n",delay+4);
}

static void bowAndShield(void) {
    assert(g->p.weapon && !g->attack && !g->cool && !g->dodge);
    DFPlayState s=dfHostPlayState();
    assert(s.tool && !s.meter[DFDraw].signal);
    float yawAtStart=g->p.yaw;
    dfTouchSetHeld(DF_DRAW_CHORD);
    int charged=0;
    float last=0;
    for (int tick=0;tick<72;++tick) {
        // A deliberate drag to the right followed by a small correction.
        if (tick>=8 && tick<21) dfTouchAddLook(.32f,-.025f);
        if (tick==37) dfTouchAddLook(-.22f,.03f);
        draw();
        assert(drawing(g));
        s=dfHostPlayState();
        DFActionMeter m=s.meter[DFDraw];
        assert(m.signal==DFCharge || m.signal==DFCharged);
        assert(s.chargeCue==(m.signal==DFCharged ? DFBowReady : DFNoChargeCue));
        assert(m.progress>=last && m.progress<=1);
        last=m.progress;
        if (m.signal==DFCharged) {
            assert(m.progress==1 && g->fight.action.tension==STRING_POWER);
            if (++charged==5) saveFrame("held-draw");
        }
    }
    assert(charged>=5 && fabsf(sinf(g->p.yaw-yawAtStart))>.04f);
    dfTouchSetHeld(0);
    draw();
    assert(!drawing(g) && !dfHostPlayState().chargeCue && dfHostPlayState().meter[DFDraw].signal==DFTimingWindow);
    int shots=0;
    for (int i=0;i<PROJECTILES;++i) {
        const Missile *b=g->fight.shots+i;
        if (b->left<=0 || b->owner>=0) continue;
        ++shots;
        assert(b->weapon==BOW && b->charged && b->freeFlight);
        assert(b->dx*sinf(g->face)+b->dz*cosf(g->face)>.99f);
    }
    assert(shots==1);
    for (int i=0;i<50;++i) draw();
    assert(!g->attack && !g->cool && !dfHostPlayState().meter[DFDraw].signal);
    dfTouchSetHeld(L);
    dfTouchSetMove(.74f,0);
    draw();
    assert(g->shield && dfHostPlayState().meter[DFGuard].signal==DFTimingWindow);
    for (int i=0;i<24;++i) draw();
    assert(g->shield && dfHostPlayState().meter[DFGuard].progress==1);
    dfTouchSetMove(0,0);
    dfTouchSetHeld(0);
    draw();
    assert(!g->shield && !dfHostPlayState().meter[DFGuard].signal);
    dfTouchTap(B);
    draw();
    assert(g->dodge && dfHostPlayState().meter[DFDodge].signal==DFTimingWindow);
    for (int i=0;i<EVADE_TICKS;++i) draw();
    assert(!dfHostPlayState().meter[DFDodge].signal);
    dfTouchTap(SHOT);
    for (int tick=0;tick<11;++tick) {
        draw();
        assert(g->attackId==BOW && dfHostPlayState().meter[DFShoot].signal);
    }
    puts("PASS aimed full draw, one charged arrow on release, parry, moving guard and recovery");
}

static void toggleView(void) {
    bool before=g->opt.firstPerson;
    action(START);
    assert(g->page==PAUSE);
    chooseRow(TOUCH_ROW,4,A);
    assert(g->page==OPTIONS);
    dfHostScroll(0,12);
    for (int i=0;i<10;++i) draw();
    chooseRow(TOUCH_ROW,12,RIGHT);
    assert(!!g->opt.firstPerson!=before);
    activate(B);
    chooseRow(TOUCH_ROW,0,A);
    assert(g->page==PLAY);
}

// Use the same taps and drags in both camera modes with both earned
// companions. Finish with a sprint across the path in both directions.
static void friendsAtLens(void) {
    assert(g->party.pet[HARE].active && g->party.pet[BELLWING].active);
    int seen[PETS]={0}, transitions[PETS]={0}, close[PETS]={0};
    int lowest[PETS]={16,16};
    float nearest[PETS]={100,100};
    dfHostSetSurfaceSize(678,466,1017,699,1.5,93,0,0,20);
    for (int i=0;i<480;++i) {
        if (i==265) dfTouchSetHeld(0);
        if (i==305) toggleView();
        if (i==325) dfTouchSetHeld(DF_DRAW_CHORD);
        if (i==415) {
            dfTouchSetHeld(SPRINT);
            dfTouchSetMove(-1,0);
        }
        if (i==445) dfTouchSetMove(1,0);
        if (i==473) {
            dfTouchSetHeld(0);
            dfTouchSetMove(0,0);
        }
        if (i==76) dfTouchSetHeld(DF_DRAW_CHORD);
        float step=.016f+.006f*g->opt.speed;
        float turn=i<415 ? .041f : i<445 ? -.094f : .083f;
        dfTouchAddLook(turn/(drawing(g) ? step*.54f : step),0);
        draw();
        assert(g->page==PLAY);
        for (int pet=0;pet<PETS;++pet) {
            const Buddy *b=g->party.pet+pet;
            int level=dfFriendVisibility(pet);
            if (level<0) continue;
            assert(level<=16);
            seen[pet]++;
            float distance=dist(b->x-eye.x,b->z-eye.z);
            if (distance<nearest[pet]) nearest[pet]=distance;
            if (distance<1.173f) ++close[pet];
            if (level<lowest[pet]) {
                if (level<12 && lowest[pet]>=12) saveFrame(pet==HARE ? "reed-cross" : "cinder-cross");
                lowest[pet]=level;
            }
            if (level>0 && level<16) {
                transitions[pet]++;
            }
        }
        if (i==180 || i==362 || i==432) {
            for (int k=0;k<PETS;++k) {
                const Buddy *b=g->party.pet+k;
                float x=b->x-eye.x,z=b->z-eye.z;
                printf("Orbit %d pet %d side %.2f depth %.2f distance %.2f opacity %d\n",
                       i,k,x*cosf(yaw)-z*sinf(yaw),x*sinf(yaw)+z*cosf(yaw),dist(x,z),dfFriendVisibility(k));
            }
        }
        if (i==180) saveFrame("party-aim");
        if (i==362) saveFrame("party-first");
        if (i==432) saveFrame("party-retreat");
    }
    toggleView();
    for (int k=0;k<PETS;++k) {
        printf("Pet %d in view %d, nearest %.3f m, inside %.3f m %d, partial %d, min %d\n",
               k,seen[k],nearest[k],1.173,close[k],transitions[k],lowest[k]);
        assert(seen[k]>100 && close[k]>0);
    }
    assert(lowest[BELLWING]==0 && transitions[BELLWING]>0 && transitions[BELLWING]<60);
    assert(lowest[HARE]==16);
    puts("PASS companion orbit, armed first-person aim and sprint across the lens");
    fflush(stdout);
}

static void sameView(unsigned char *pixels,int w,int h) {
    static Game sample;
    sample=*g;
    @autoreleasepool {
        assert(dfGLBeginFrame(w,h,NULL) && dfMotionDraw(&sample,g));
        bool ok=dfMetalReadBGRA(pixels,w,h);
        if (!ok) examineInterruption();
        assert(ok);
    }
    assert(!dfHostGraphicsPressure());
}

static void restoreView(void) {
    int w=appleDisplay.width,h=appleDisplay.height;
    size_t bytes=(size_t)w*h*4;
    unsigned char *before=malloc(bytes), *after=malloc(bytes);
    assert(before && after);
    Save save=g->p;
    Camera camera=g->view;
    int tick=g->tick;
    int cap=appleDisplay.qualityCap;
    sameView(before,w,h);
    DFMetalMetrics warm=dfMetalMetrics();
    dfHostPause();
    dfHostReleaseFrames();
    dfHostReleaseFrames();
    unsigned trimmed=dfMetalMetrics().allocatedKiB;
    assert(trimmed+bytes/1024<warm.allocatedKiB);
    dfHostResume();
    sameView(after,w,h);
    assert(memcmp(before,after,bytes)==0);
    for (int tier=1;tier>=0;--tier) {
        dfHostConfigureDisplay(60,tier);
        dfHostReleaseFrames();
        sameView(after,w,h);
        assert(appleDisplay.quality==tier && appleDisplay.sceneWidth<w && !dfMetalMetrics().shadowLevels);
    }
    dfHostConfigureDisplay(60,cap);
    sameView(after,w,h);
    assert(!memcmp(before,after,bytes));
    assert(!memcmp(&g->p,&save,sizeof save) && !memcmp(&g->view,&camera,sizeof camera) && tick==g->tick);
    printf("PASS frame memory, %s final depth, %u KiB to %u KiB to %u KiB, %zu identical bytes after pause and both lower tiers\n",
           dfMetalTileDepth() ? "tile" : "private",warm.allocatedKiB,trimmed,dfMetalMetrics().allocatedKiB,bytes);
    // Recreate all resources, including the command queue and resident
    // room pages. The world must remain intact even across callbacks
    // that would otherwise advance six simulation ticks.
    static Game frozen;
    frozen=*g;
    assert(!dfHostGraphicsInterrupted() && !dfHostRestoreRenderer());
    for (int cycle=0;cycle<3;++cycle) {
        @autoreleasepool {
            dfHostReleaseRenderer();
            dfHostReleaseRenderer();
            assert(dfHostReady() && dfHostGraphicsInterrupted() && !dfGLDevice());
            dfHostFrame(.1,NULL,NULL,0);
            dfHostPause();
            dfHostReleaseFrames();
            assert(!dfHostRestoreRenderer());
            dfHostResume();
            assert(!memcmp(g,&frozen,sizeof frozen));
            assert(dfHostRestoreRenderer() && dfGLDevice() && !dfHostGraphicsInterrupted());
            assert(!memcmp(g,&frozen,sizeof frozen));
        }
        sameView(after,w,h);
        printf("Rebuilt scene %d, %u KiB, %u draws\n",cycle,dfMetalMetrics().allocatedKiB,
               dfMetalMetrics().draws);
        assert(!memcmp(before,after,bytes));
        assert(!memcmp(g,&frozen,sizeof frozen));
    }
    puts("PASS renderer recovery, live game and pixels after three complete rebuilds");
    free(before);
    free(after);
}
static void walkAndSprint(void) {
    // Use Scout at the cottage gate. Exercise a joined hold, a one-thumb
    // extension, two-finger direction changes and both release orders.
    static Game travel;
    assert(dfHostPlayState().stickRun);
    for (int i=0;i<2;++i) {
        travel=*g;
        dfTouchSetMove(0,1);
        for (int j=0;j<22;++j) step(&travel,dfInputBuild(&travel,1));
        assert(travel.gait.speed>4.2f && travel.gait.speed<4.9f);
        float energy=travel.energy;
        bool run=dfControlSprint(65,44,false);
        dfTouchSetHeld(i ? SPRINT : run ? DF_BIT_SPRINT : 0);
        for (int j=0;j<23;++j) {
            if (j==11) dfTouchSetMove(.4f,.93f);
            Cmd c=dfInputBuild(&travel,1);
            assert(c.z>.8f && (c.held&SPRINT) && !!(c.hit&SPRINT)==(j==0));
            if (j>=11) assert(c.x>.3f);
            step(&travel,c);
        }
        assert(travel.gait.speed>7 && travel.energy<energy);
        if (i) {
            dfTouchSetMove(0,0);
            Cmd stop=dfInputBuild(&travel,1);
            assert(!stop.z && !stop.x && (stop.held&SPRINT) && !stop.hit);
            step(&travel,stop);
        } else {
            run=dfControlSprint(44,44,run);
            assert(run);
            run=dfControlSprint(38,44,run);
            assert(!run);
            dfTouchSetHeld(0);
            // Turn back up the path before the garden fence.
            dfTouchSetMove(-.4f,-.93f);
            for (int j=0;j<20;++j) step(&travel,dfInputBuild(&travel,1));
            assert(travel.gait.speed>4 && travel.gait.speed<5);
        }
        dfTouchSetMove(0,0);
        dfTouchSetHeld(0);
        Cmd rest=dfInputBuild(&travel,1);
        assert(!rest.hit && !rest.held && !rest.x && !rest.z);
        for (int j=0;j<24;++j) step(&travel,rest);
        assert(travel.gait.speed<.08f);
    }
    puts("PASS held sprint with steering, stick extension and retreat, stamina and both release orders");
}
static void travelCamera(void) {
    static Game walk;
    float largest=0,drift=0;
    // Each run starts with Scout's actual progress outside the cottage.
    // The same stick angle must give a fixed world direction before and
    // after the camera has caught up, across both sides of the yaw seam.
    for (int hand=-1;hand<=1;hand+=2) for (int axis=0;axis<2;axis++) {
        dfTouchCancel();
        walk=*g;
        float base=walk.p.yaw,angle=hand*(axis ? PI*.25f:PI*.5f);
        dfTouchSetStick(sinf(angle),cosf(angle));
        for (int tick=0;tick<110;tick++) {
            Cmd c=dfInputBuild(&walk,1);
            assert(!c.hit && !c.held && fabsf(dist(c.x,c.z)-1)<.001f);
            float old=walk.p.yaw;
            step(&walk,c);
            float turn=remainderf(walk.p.yaw-old,2*PI);
            largest=fmaxf(largest,fabsf(turn));
            if (tick<5 || tick>=105) assert(fabsf(turn)<.0001f);
            assert(turn*hand>=-.0001f);
            float error=remainderf(walk.p.yaw+atan2f(c.x,c.z)-base-angle,2*PI);
            drift=fmaxf(drift,fabsf(error));
        }
        assert(fabsf(remainderf(walk.p.yaw-base-angle,2*PI))<.002f);
        assert(largest<=.0481f && drift<.001f);
        for (int tick=1;tick<=10;tick++) {
            float back=angle*(1-tick*.1f);
            dfTouchSetStick(sinf(back),cosf(back));
            Cmd c=dfInputBuild(&walk,1);
            assert(c.z>.99f && fabsf(c.x)<.01f && fabsf(c.turn)<.01f);
            step(&walk,c);
        }
        dfTouchSetMove(0,0);
        Cmd stopped=dfInputBuild(&walk,1);
        assert(!stopped.turn && !stopped.tilt && !stopped.x && !stopped.z);
    }
    printf("PASS one-thumb travel, peak %.4f rad/tick, held course drift %.6f rad\n",largest,drift);
    // Intentional pans survive until release, and aiming, defensive
    // footwork, a retreat and an external controller never borrow yaw.
    for (int mode=0;mode<6;mode++) {
        dfTouchCancel();
        walk=*g;
        dfTouchSetCameraFollow(mode!=0);
        dfTouchSetStick(mode==1 ? 0:1,mode==1 ? -1:0);
        if (mode==2) dfTouchSetHeld(L);
        if (mode==3) dfTouchSetHeld(DF_DRAW_CHORD);
        if (mode==4) dfTouchSetLooking(true);
        if (mode==5) {
            dfControllerSetActive(1);
            dfControllerSetMove(-1,0);
        }
        for (int tick=0;tick<65;tick++) {
            Cmd c=dfInputBuild(&walk,1);
            assert(!c.turn && !c.tilt);
            if (mode==1) assert(c.z<-.99f);
            else assert(c.x*(mode==5 ? -1:1)>.99f);
            step(&walk,c);
        }
        if (mode==5) dfControllerCancel();
    }
    dfTouchCancel();
    walk=*g;
    dfTouchSetStick(1,0);
    for (int i=0;i<18;i++) step(&walk,dfInputBuild(&walk,1));
    dfTouchAddLook(-1.2f,.8f);
    Cmd look=dfInputBuild(&walk,1);
    assert(look.turn==-1.2f && look.tilt==.8f);
    step(&walk,look);
    for (int i=0;i<40;i++) {
        Cmd c=dfInputBuild(&walk,1);
        assert(!c.turn && !c.tilt);
        step(&walk,c);
    }
    dfTouchCancel();
    puts("PASS Free camera, retreat, guard, draw, manual takeover, pad and release");
    for (int follow=0;follow<2;follow++) {
        dfTouchSetCameraFollow(follow);
        walk=*g;
        dfTouchSetStickLook(.07f,-.06f);
        Cmd still=dfInputBuild(&walk,1);
        assert(!still.turn && !still.tilt && !still.x && !still.z);
        dfTouchSetStickLook(.84f,.04f);
        for (int t=0;t<25;t++) {
            Cmd c=dfInputBuild(&walk,1);
            assert(!c.x && !c.z && !c.tilt && c.turn>.62f);
            step(&walk,c);
        }
        dfTouchSetStickLook(.015f,-.61f);
        for (int t=0;t<20;t++) {
            Cmd c=dfInputBuild(&walk,1);
            assert(!c.x && !c.z && !c.turn && c.tilt<-.12f);
            step(&walk,c);
        }
        assert(walk.pitch<g->pitch-.09f && dist(walk.p.x-g->p.x,walk.p.z-g->p.z)<.03f);
        dfTouchSetMove(0,0);
        Cmd released=dfInputBuild(&walk,1);
        assert(!released.turn && !released.tilt);
        dfTouchCancel();
    }
    puts("PASS stationary stick look, center rest, cardinal axis lock and release in both camera modes");
}

static void runCamera(void) {
    // Start at the cottage gate with Scout's actual save. Run can start
    // as a second stick. Giving movement to the regular stick must turn
    // its next swipe into a camera drag, without replaying the old vector.
    static Game travel;
    for (int hand=-1;hand<=1;hand+=2) for (int first=0;first<2;++first) {
        travel=*g;
        double x=hand>0 ? 64 : 614, y=318;
        DFRunDrag drag={.x=x,.y=y};
        if (first) {
            dfTouchSetHeld(DF_BIT_SPRINT);
            y-=54;
            drag=dfControlRunDrag(drag,x,y,false);
            assert(drag.dragging && !drag.camera && !drag.turn && !drag.tilt);
            dfTouchSetMove(0,1);
        } else {
            dfTouchSetMove(0,1);
        }
        Cmd start=dfInputBuild(&travel,1);
        assert(!start.turn && !start.tilt && !!(start.hit&SPRINT)==first);
        step(&travel,start);
        dfTouchSetHeld(DF_BIT_SPRINT);
        dfTouchSetMove(.24f,.96f);
        drag=dfControlRunDrag(drag,x,y,true);
        assert(drag.camera && !drag.dragging && !drag.turn && !drag.tilt);
        DFRunDrag jitter=dfControlRunDrag(drag,x+hand*5,y-2,true);
        assert(!jitter.dragging && !jitter.turn && !jitter.tilt);
        float yaw=travel.p.yaw, pitch=travel.pitch;
        DFRunDrag flat=dfControlRunDrag(drag,x+hand*20,y-3,true);
        assert(!flat.tilt && flat.turn*hand>.56);
        DFRunDrag high=dfControlRunDrag(drag,x-4,y-27,true);
        assert(!high.turn && fabs(high.tilt+.63)<.001);
        drag=dfControlRunDrag(drag,x+hand*20,y-9,true);
        assert(drag.camera && drag.dragging && drag.turn*hand>.55 && drag.turn*hand<.76);
        assert(drag.tilt<-.08 && drag.tilt>-.14);
        dfTouchSetRunLook(drag.turn,drag.tilt);
        // A stationary thumb reports no further move events.
        for (int t=0;t<18;++t) {
            Cmd c=dfInputBuild(&travel,1);
            assert(c.x>.17f && c.z>.88f && (c.held&SPRINT));
            assert(!!(c.hit&SPRINT)==(!first && !t) && c.turn*hand>.53f);
            assert(fabs(c.tilt-drag.tilt)<.001 && fabs(c.turn-drag.turn)<.001);
            step(&travel,c);
        }
        assert(sinf(travel.p.yaw-yaw)*hand>.12f && fabsf(travel.pitch-pitch)>.01f);
        assert(travel.gait.speed>7 && travel.energy<g->energy);
        if (first) {
            // Lift the stick, keep dragging Run. It stays a camera
            // until lifted. A new Run contact can steer immediately.
            dfTouchSetMove(0,0);
            drag=dfControlRunDrag(drag,x-hand*26,y,false);
            assert(drag.camera && drag.dragging);
            dfTouchSetRunLook(drag.turn,drag.tilt);
            Cmd pan=dfInputBuild(&travel,1);
            assert(!pan.x && !pan.z && (pan.held&SPRINT) && pan.turn*hand < -.99f);
            drag=dfControlRunDrag(drag,x+4,y,false);
            assert(!drag.dragging && !drag.turn && !drag.tilt);
            dfTouchSetRunLook(drag.turn,drag.tilt);
            Cmd center=dfInputBuild(&travel,1);
            assert(!center.x && !center.z && !center.turn && !center.tilt && (center.held&SPRINT));
        } else {
            dfTouchSetHeld(0);
            Cmd walk=dfInputBuild(&travel,1);
            assert(walk.x>.17f && walk.z>.88f && !walk.turn && !walk.tilt && !walk.held);
        }
        dfTouchSetHeld(0);
        dfTouchSetMove(0,0);
        Cmd rest=dfInputBuild(&travel,1);
        assert(!rest.x && !rest.z && !rest.turn && !rest.tilt && !rest.held && !rest.hit);
    }
    for (int i=0;i<3;++i) {
        dfTouchSetHeld(DF_BIT_SPRINT);
        dfTouchSetRunLook(.9f,.4f);
        assert(!dfInputBuild(&travel,0).turn);
        assert(dfInputBuild(&travel,1).turn>.89f);
        if (i==0) dfInputContextChanged();
        if (i==1) dfInputFocusLost();
        if (i==2) dfTouchCancel();
        dfTouchSetHeld(0);
        dfTouchSetHeld(DF_BIT_SPRINT);
        Cmd restart=dfInputBuild(&travel,1);
        assert(!restart.turn && !restart.tilt && (restart.hit&SPRINT));
        dfTouchSetHeld(0);
    }
    puts("PASS two-thumb movement, sprint and camera together, either grip and both transfer orders");
}
static void guardSlide(void) {
    // Equip Scout's earned staff through Gear. Try the same short move in
    // both orientations of the grip with an independent steering contact.
    // The full menu journey saves with the bow. The field journey starts
    // with the sword. Keep the equipped weapon across the test either way.
    int equipped=g->p.weapon;
    if (equipped==BOW) action(LEFT);
    assert(g->p.weapon==SWORD && rank(&g->p,SORCERY)>=2);
    assert(!dfHostPlayState().skill[DFAttack]);
    action(LEFT);
    for (int i=0;i<20;++i) draw();
    DFPlayState state=dfHostPlayState();
    assert(g->p.weapon==STAFF && state.skill[DFAttack]==DFGuardWeave);
    DFControlSpace space={dfHostLayout(),93,0,585,446};
    static Game actor;
    for (int side=0;side<=1;++side) {
        DFControlPlan plan=dfControlPreset(space,side);
        DFControlFrame key=plan.controls[DFAttack],shield=plan.controls[DFGuard];
        DFGuardAim start={0};
        assert(!dfGuardAim(&plan,&state,start,shield.x,shield.y).skill);
        DFGuardAim choice=dfGuardAim(&plan,&state,start,key.x,key.y);
        assert(choice.skill==DFGuardWeave);
        assert(!dfGuardAim(&plan,&state,choice,key.x+key.size,key.y).skill);
        assert(!dfGuardAim(&plan,&state,choice,NAN,key.y).skill);
        assert(!dfGuardAim(&plan,&state,start,key.x+.49*key.size,key.y).skill);
        assert(dfGuardAim(&plan,&state,choice,key.x+.49*key.size,key.y).skill==choice.skill);
        DFGuardAim reply={DFAttack,DFGuardReply,false};
        DFGuardAim expired=dfGuardAim(&plan,&state,reply,key.x,key.y);
        assert(expired.expired && !expired.skill);
        assert(!dfGuardAim(&plan,&state,expired,key.x,key.y).skill);
        DFGuardAim away=dfGuardAim(&plan,&state,expired,shield.x,shield.y);
        assert(!away.expired && !away.skill);
        assert(dfGuardAim(&plan,&state,away,key.x,key.y).skill==choice.skill);
        actor=*g;
        dfTouchSetMove(.45f,.81f);
        dfTouchSetHeld(L);
        for (int i=0;i<24;++i) step(&actor,dfInputBuild(&actor,1));
        assert(actor.shield && actor.moving);
        float mana=actor.mana;
        dfTouchGuardRelease(dfGuardButton(choice.skill));
        dfTouchSetHeld(0);
        Cmd release=dfInputBuild(&actor,1);
        assert(release.held==(L|X) && release.hit==X && release.z>.65f && release.x>.3f);
        step(&actor,release);
        assert(actor.attack && actor.fight.action.form==STARWEAVE && actor.mana<mana);
        Cmd next=dfInputBuild(&actor,1);
        assert(!next.held && !next.hit && next.z==release.z);
        dfTouchSetMove(0,0);
    }
    for (int i=0;i<3;++i) {
        dfTouchSetHeld(L);
        assert(dfInputBuild(g,1).hit==L);
        dfTouchGuardRelease(X);
        if (i==0) dfTouchCancel();
        else if (i==1) dfInputFocusLost();
        else dfInputContextChanged();
        dfTouchSetHeld(0);
        Cmd clear=dfInputBuild(g,1);
        assert(!clear.held && !clear.hit);
    }
    action(RIGHT);
    assert(g->p.weapon==SWORD);
    if (equipped==BOW) action(RIGHT);
    assert(g->p.weapon==equipped);
    puts("PASS both grips, moving Guard to Starweave, one release, no new parry and three cancellations");
}

static float travelerLine(float height) {
    float along=(g->p.x-eye.x)*sinf(yaw)+(g->p.z-eye.z)*cosf(yaw);
    float above=surface(g->p.area,g->p.x,g->p.z)+height-eye.y;
    float z=along*cosf(pitch)-above*sinf(pitch);
    return .5f-.90665f*lensScale*(along*sinf(pitch)+above*cosf(pitch))/z;
}
static void gearInMotion(void) {
    assert(g->page==PLAY && g->p.area==FIELD && !g->p.maul && weaponCount(&g->p)==3);
    assert(!dfHostPlayState().maul);
    for (int i=0;i<45;++i) draw();
    dfTouchSetMove(1,0);
    for (int i=0;i<16;++i) draw();
    float x=g->p.x,z=g->p.z;
    unsigned pick[]={DF_BIT_BLADE,DF_BIT_STAFF,DF_BIT_BOW,DF_BIT_MAUL,
                     DF_BIT_STAFF|DF_BIT_BLADE,DF_BIT_BLADE};
    int expected[]={SWORD,STAFF,BOW,BOW,BOW,SWORD};
    for (int i=0;i<COUNT(pick);i++) {
        dfTouchTap(pick[i]);
        draw();
        assert(g->p.weapon==expected[i] && !g->attack && !g->dodge);
        assert(g->gait.speed>3.f && g->page==PLAY);
    }
    assert(dist(g->p.x-x,g->p.z-z)>.35f);
    // The same held steering contact may cross the sprint threshold
    // while the action thumb is sliding across the equipment buttons.
    dfTouchSetHeld(DF_BIT_SPRINT);
    for (int i=0;i<15;++i) draw();
    x=g->p.x;
    z=g->p.z;
    for (int i=0;i<COUNT(pick);i++) {
        dfTouchTap(pick[i]);
        draw();
        assert(g->p.weapon==expected[i] && !g->attack && !g->dodge);
        assert(g->gait.speed>6.8f && g->page==PLAY);
    }
    assert(dist(g->p.x-x,g->p.z-z)>.66f);
    dfTouchSetHeld(0);
    dfTouchSetMove(0,0);
    draw();
    // Simultaneous Pause wins before equipment. A guarded tap must
    // neither pass through to gameplay nor reappear upon returning.
    dfTouchTap(DF_BIT_START|DF_BIT_STAFF);
    draw();
    assert(g->page==PAUSE && g->p.weapon==SWORD);
    dfTouchTap(DF_BIT_B);
    draw(); draw();
    assert(g->page==PLAY && g->p.weapon==SWORD);
    puts("PASS direct weapon changes while walking and sprinting, locked maul, conflicting taps and pause");
}
static void cottageDoor(void) {
    assert(g->page == PLAY && g->p.area == HOME);
    dfHostSetSurfaceSize(678,466,2034,1398,3,93,0,0,20);
    draw();
    DFTapTarget original={0};
    for (int i=0; i<appleDisplay.count; ++i) {
        const TouchRegion *r=appleDisplay.regions+i;
        if (r->target==TOUCH_ACTION && r->button==A)
            original=dfHostTapTarget(i+1);
    }
    assert(original.hit && original.site!=LEAVE);
    dfTouchSetMove(0,-1);
    for (int tick=0; tick<145 && g->target != LEAVE; ++tick) draw();
    dfTouchSetMove(0,0);
    draw();
    assert(g->target == LEAVE);
    // Back away while holding a finger over the loom. The door has
    // reused the same button slot, but only a fresh touch may leave.
    DFMenuItem door;
    assert(dfHostMenuItem(original.hit-1,&door));
    double x=door.x+.5*door.w, y=door.y+.5*door.h;
    int hit=dfHostHit(x,y);
    assert(hit==original.hit && !dfHostLift(original,x,y));
    draw();
    assert(g->p.area==HOME && dfHostLift(dfHostTapTarget(hit),x,y));
    puts("PASS a moving finger cannot activate the next interaction");
    draw();
    for (int i=0; i<24; ++i) draw();
    assert(g->p.area == FIELD && g->target == COTTAGE);
    walkAndSprint();
    travelCamera();
    runCamera();
    printf("Porch traveler %.2f %.2f yaw %.2f arm %.3f, eye %.2f %.2f %.2f, pitch %.3f, scale %.3f\n",
           g->p.x,g->p.z,g->p.yaw,g->view.arm,eye.x,eye.y,eye.z,pitch,lensScale);
    assert(g->view.arm < 2 && !g->opt.firstPerson && !g->opt.steady);
    assert(eye.y-g->view.y > .4f && lensScale < .90f);
    assert(!cameraBlocked(FIELD,eye.x,eye.z,eye.y-surface(FIELD,eye.x,eye.z)));
    // The traveler's head should clear the direction and message area.
    float headY=travelerLine(2.07f);
    printf("Porch head %.3f feet %.3f height %.3f\n",headY,travelerLine(0),travelerLine(0)-headY);
    assert(headY>.34f && headY<.52f);
    assert(travelerLine(0)<=.96f && travelerLine(0)-headY<=.60f);
    DFMetalMetrics trees=dfMetalMetrics();
    assert(trees.boughs && trees.boughTriangles && trees.boughTriangles<12000);
    printf("Porch %u sprays, %u extra triangles\n",trees.boughs,trees.boughTriangles);
    saveFrame("porch");
    DFControlSpace space={dfHostLayout(),93,0,585,446};
    DFControlPlan opposite=dfControlPreset(space,true);
    dfHostSetControlFrames(&opposite);
    draw();
    float right=(g->p.x-eye.x)*cosf(yaw)-(g->p.z-eye.z)*sinf(yaw);
    assert(right>.28f && fabsf(eye.y-g->view.y)>.4f);
    assert(fabsf(travelerLine(2.07f)-headY)<.01f && travelerLine(0)<=.96f);
    assert(!cameraBlocked(FIELD,eye.x,eye.z,eye.y-surface(FIELD,eye.x,eye.z)));
    saveFrame("porch-right");
    restoreView();
    DFControlPlan regular=dfControlDefaults(space);
    dfHostSetControlFrames(&regular);
    draw();
    assert((eye.x-g->p.x)*cosf(yaw)-(eye.z-g->p.z)*sinf(yaw)>.28f);
    dfTouchSetMove(0,1);
    float move=0,tilt=0,zoom=0;
    for (int i=0; i<55; ++i) {
        V before=eye;
        float angle=pitch,scale=lensScale;
        draw();
        move=fmaxf(move,hypotf(hypotf(eye.x-before.x,eye.z-before.z),eye.y-before.y));
        tilt=fmaxf(tilt,fabsf(pitch-angle));
        zoom=fmaxf(zoom,fabsf(lensScale-scale));
        if (i==13) saveFrame("garden");
    }
    printf("Porch peak step %.4fm tilt %.4f rad zoom %.4f\n",move,tilt,zoom);
    assert(move<.10f && tilt<.018f && zoom<.020f);
    dfTouchSetMove(0,0);
    draw();
    printf("Cottage path %.2f %.2f arm %.3f, eye %.2f %.2f %.2f, rig %.2f %.2f %.2f\n",
           g->p.x,g->p.z,g->view.arm,eye.x,eye.y,eye.z,g->view.x,g->view.y,g->view.z);
    assert(g->view.arm >= 3.6f && fabsf(eye.y-g->view.y) < .001f);
    saveFrame("outside");
    aimTravel();
    repeatArrows();
    bowRecovery();
    bowInterruptions();
    bowAndShield();
    friendsAtLens();
    guardSlide();
    bowDrops();
    gearInMotion();
    puts("PASS cottage exit, clear view over the shoulder and return to open-field framing");
}
static void restart(const char *dir) {
    assert(!dfHostReady() && !sheet && !artBankBytes());
    checkUnlocked(dir);
    assert(!dfHostStart(dir,dir)); // A card has no art manifest.
    assert(strstr(dfHostError(),"manifest") && !dfHostReady() && !sheet);
    checkUnlocked(dir);
    for (int pass=0; pass<2; ++pass) {
        assert(dfHostStart(dir,"ios/Generated/DawnforgeData") && dfHostSelectScout());
        dfHostSetSurfaceSize(640,480,640,480,1,0,0,0,0);
        draw();
        assert(g->page == TITLE && appleDisplay.count > 0);
        tap(142,288);
        assert(g->page == PLAY && g->slot == 2);
        DFMenuItem vitals;
        assert(dfHostReadout(DFVitals,&vitals) && strstr(vitals.name,"Health"));
        if (pass == 0) saveFrame("reloaded");
        else cottageDoor();
        dfHostStop();
        dfHostStop();
        checkUnlocked(dir);
    }
    puts("PASS card unlock, missing resource, renderer restart and Scout reload");
}
typedef struct { double x,y; DFSceneTarget tap; } ScenePoint;

static ScenePoint subjectPoint(const DFControlPlan *plan,int id) {
    for (int i=0;i<dfHostSceneCount();++i) {
        DFMenuItem item;
        DFSceneTarget target;
        if (!dfHostSceneItem(i,plan,&target,&item) || target.subject!=id) continue;
        double x=item.x+item.w*.5,y=item.y+item.h*.5;
        assert(item.w>=44 && item.h>=44 && !dfHostHit(x,y));
        assert(dfControlHit(plan,x,y)<0 && dfHostSceneHit(x,y).subject==id);
        return (ScenePoint){x,y,target};
    }
    if (id>0) fprintf(stderr,"Subject %s, target %d, camera %.3f,%.3f,%.3f\n",
                      sites[id-1].name,g->target,eye.x,eye.y,eye.z);
    const DFTouchLayout f=dfHostLayout();
    for (int i=0;i<dfWorldCount();++i) {
        Point p;
        if (dfWorldCenter(i,f.screenWidth,f.screenHeight,.5f,0,&p)!=id) continue;
        for (int j=9;j>=1;j--) {
            fprintf(stderr,"target %d %% ",j*10);
            for (int k=-4;k<=4;k++) {
                dfWorldCenter(i,f.screenWidth,f.screenHeight,.1f*j,.2f*k,&p);
                int hit=dfWorldHit(g,f.screenWidth,f.screenHeight,p.x,p.z);
                fprintf(stderr,"%c",hit==id ? (dfControlHit(plan,p.x,p.z)>=0 ? 'c' :
                        dfHostSceneHit(p.x,p.z).subject==id ? '+' : 'h') : '.');
            }
            fputc('\n',stderr);
        }
    }
    saveFrame("lost-target");
    fprintf(stderr,"No visible tap point for subject %d, page %d at %d x %d\n",
            id,g->page,appleDisplay.width,appleDisplay.height);
    abort();
}

// Check the built mesh itself. A coincident pair of vertices could
// look fine spread out and still tear apart at the wrist when folding.
static void checkSails(void) {
    static const double knots[]={0,.27,.56,.702,.751,.855,1};
    float peak=0;
    for (int i=0; i<2; ++i) {
        const Model *m=dfWingModel(i);
        int side=i ? 1 : -1, edge[COUNT(knots)];
        for (int k=0; k<COUNT(knots); ++k) {
            double u=knots[k];
            int x=side*lrint(869-135*u), y=lrint(1503-616*u), z=lrint(126-717*u);
            edge[k]=-1;
            for (int j=0; j<m->count; ++j) {
                const JointPoint *p=m->points+j;
                if (p->x==x && p->y==y && p->z==z && p->joint==SAIL0+i) edge[k]=j;
            }
            assert(edge[k]>=0);
            if (!k) continue;
            int hits=0;
            for (int j=0;j<m->triangles;++j) {
                const Facet *f=m->faces+j;
                int a=edge[k-1], b=edge[k];
                hits+=(a==f->a || a==f->b || a==f->c) && (b==f->a || b==f->b || b==f->c);
            }
            assert(hits==2);
        }
        for (int j=0;j<256;++j) {
            Joint arm,tip;
            rootJoint(&arm,(V){0,.34f,-.15f},j*.083f,.641f);
            arm.y=scaleV(arm.y,.851f);
            bellwingFold(&tip,&arm,side,-.5f+j*.01f);
            for (int k=0;k<COUNT(knots);++k) {
                const JointPoint *p=m->points+edge[k];
                V v={p->x/1024.f,p->y/1024.f,p->z/1024.f};
                V a=transform(&arm,v), b=transform(&tip,v);
                float d=dist(a.x-b.x,dist(a.y-b.y,a.z-b.z));
                peak=fmaxf(peak,d);
                assert(d<.001f);
            }
        }
    }
    printf("PASS 512 Bellwing folds, 12 welded seam edges, peak pivot error %.6f m\n",peak);
}

// Both starts are complete pilot saves. The story reaches two
// different sets of friends at home and after the walk.
static void sitterChecks(bool companions) {
    if (companions) checkSails();
    static const char *const names[]={"friends","bellwing",NULL,"stellum","claude","sasha","andarna"};
    _Static_assert(COUNT(names)==FRIEND_PAGES,"friend frames");
    action(SELECT);
    chooseRow(TOUCH_TAB,FRIENDS,0);
    assert(g->bookTab==FRIENDS && g->page==BOOK);
    for (int row=companions ? HARE : FIRST_LODGER; row<(companions ? PETS : FRIEND_PAGES); ++row) {
        if (row!=g->row) chooseRow(TOUCH_ROW,row,0);
        assert(g->row==row && dfHostLayout().portrait && !g->spin);
        checkPanel(names[row]);
        if (companions) {
            dfHostSetSurfaceSize(678,466,678,466,1,93,0,0,20);
            draw();
            DFMetalMetrics m=dfMetalMetrics();
            assert(m.figureRigs==1 && m.figureTriangles==dfCompanionFacets(row));
            saveFrame(row==HARE ? "reed-linear" : "cinder-linear");
        }
        dfHostSetSurfaceSize(678,466,2034,1398,3,93,0,0,20);
        draw();
        if (companions) {
            DFMetalMetrics m=dfMetalMetrics();
            assert(m.figureRigs==1 && m.figureTriangles==4*dfCompanionFacets(row));
            printf("PASS %s, %u to %u triangles, %u bytes of pose and block uploads\n",
                   names[row],m.figureTriangles/4,m.figureTriangles,m.figureUploadBytes);
        }
        else {
            static const unsigned coat[]={DFFlightFeather,DFFleece,DFFleece,DFScute};
            unsigned kind=coat[row-FIRST_LODGER];
            int surfaces=dfGroomFacets(0), locks=dfGroomFacets(kind);
            printf("PASS %s, %d attached %d total household triangles\n",names[row],locks,surfaces);
            assert(locks>=96 && surfaces>=locks && surfaces<8192);
            int cap=appleDisplay.qualityCap;
            dfHostConfigureDisplay(60,1);
            draw();
            assert(!dfGroomFacets(0));
            dfHostConfigureDisplay(60,cap);
            draw();
            assert(dfGroomFacets(kind)>=96);
        }
        // The travel ledger can cross a tenth of a second on any frame.
        // Account for exactly that time, then compare the complete save.
        static Game elapsed;
        elapsed=*g;
        float yaw=g->p.yaw, pitch=g->pitch;
        for (int i=0; i<4; ++i) {
            dfHostTurn(PI*.5);
            draw();
            visitFrame(&elapsed,(1./60.)*1000.,true);
            elapsed.visit.idle=0;
            assert(fabsf(remainderf(g->spin-(i+1)*PI*.5f,2*PI))<.001f);
            assert(dfHostFastMotion() && g->p.yaw==yaw && g->pitch==pitch);
            char label[48];
            snprintf(label,sizeof label,"turn-%s-%d",names[row],i+1);
            saveFrame(label);
        }
        assert(!memcmp(&elapsed.p,&g->p,sizeof elapsed.p));
        if (row>=FIRST_LODGER && row<FIRST_LODGER+HOUSE_PETS) {
            activate(X);
            assert(g->respond && g->row==row && g->bookTab==FRIENDS);
            for (int tick=0;tick<14;++tick) draw();
            char label[48];
            snprintf(label,sizeof label,"hello-%s",names[row]);
            saveFrame(label);
        }
        dfHostTurn(.94f);
        draw();
        assert(fabsf(g->spin-.94f)<.001f);
    }
    chooseRow(TOUCH_ROW,PETS,0);
    assert(g->row==PETS && !g->spin && !dfHostLayout().portrait);
    puts("PASS Friends portrait turns, page changes and independent game camera");
    if (companions) return;
    activate(B);
    assert(g->page==PLAY && g->p.pets&WALKIES && g->p.pets&ON_SHOULDER);
    dfHostSetSurfaceSize(678,466,1017,699,1.5,93,0,0,20);
    int visible[2]={0},feathers=0,hidden=0,min=16;
    bool inSight=false;
    for (int i=0;i<475;++i) {
        if (i==160) toggleView();
        dfTouchAddLook(.043f/(.016f+.006f*g->opt.speed),i>=312 && i<320 ? .69f : 0);
        if (i==88 || i==250) dfTouchSetHeld(DF_DRAW_CHORD);
        if (i==142 || i==306) dfTouchSetHeld(0);
        draw();
        int dog=dfFriendVisibility(PETS+SASHA_PET);
        int macaw=dfFriendVisibility(PETS+STELLUM_PET);
        assert(g->page==PLAY && dog>=0);
        if (dog==16) ++visible[!!g->opt.firstPerson];
        if (macaw>0) ++feathers;
        if (dog<16) {
            // No isolated fur left in front of the body.
            assert(!dfGroomFacets(DFFleece));
            if (dog<min) min=dog;
            if (!hidden++) saveFrame("sasha-cross");
        }
        if (i==60) saveFrame("walking-together");
        float dx=g->pets.dog.x-eye.x, dz=g->pets.dog.z-eye.z;
        if (g->opt.firstPerson && !inSight && dog==16 && dfGroomFacets(DFFleece) &&
            dx*sinf(yaw)+dz*cosf(yaw)>0 && fabsf(dx*cosf(yaw)-dz*sinf(yaw))<.38f) {
            inSight=true;
            saveFrame("sasha-first");
        }
    }
    printf("Household at %d, Sasha %d and %d solid, %d faded, min %d, Stellum %d\n",
           g->p.area,visible[0],visible[1],hidden,min,feathers);
    assert(visible[0] && visible[1] && feathers && inSight && hidden && min==0);
    toggleView();
    puts("PASS household walk and turn in both camera views");
}

static void checkAirPage(const char *name,const char *line,int choices) {
    checkPanel(name);
    assert(g->page==AIRMAIL);
    // The small 310 pt safe height makes the 44 pt minimum a 69-unit
    // target. Keep the seal, reading area and both buttons separate.
    dfHostSetSurfaceSize(568,320,1136,640,2,0,0,0,10);
    draw();
    DFMenuItem reading;
    assert(appleDisplay.count==choices && dfHostReadout(DFReading,&reading));
    assert(strstr(reading.name,line) && !strstr(reading.name,"Hold Down"));
    for (int i=0;i<choices;++i) {
        DFMenuItem button;
        assert(dfHostMenuItem(i,&button));
        assert(button.w>=43.99 && button.h>=43.99 && button.y+button.h<=310.01);
        // Paging lives in the header, decisions live below the letter.
        int key=appleDisplay.regions[i].button;
        if (key==LEFT || key==RIGHT) assert(button.y+button.h<=reading.y+.001);
        else assert(button.y+.001>=reading.y+reading.h);
        assert(dfHostHit(button.x+.5*button.w,button.y+.5*button.h)==i+1);
    }
    dfHostSetSurfaceSize(640,480,640,480,1,0,0,0,0);
    draw();
}

// A look contact starts on the world and leaves the sheet and button
// where they were. No motion before touching it or after folding it.
static void lookPastTheLetter(void) {
    DFMenuItem paper,key;
    assert(dfHostReadout(DFReading,&paper) && dfHostMenuItem(0,&key));
    assert(!dfHostPostLook(paper.x+paper.w*.5,paper.y+paper.h*.5));
    assert(!dfHostPostLook(key.x+key.w*.5,key.y+key.h*.5));
    assert(dfHostPostLook(320,paper.y>180 ? 92 : 273));
    float orbit=g->flight.orbit, tilt=g->pitch, altitude=g->flight.altitude;
    int cap=appleDisplay.qualityCap;
    // A traveler who just reads also accrues tenths of visit time.
    // Compare the whole record against the same elapsed frames.
    static Game reading;
    reading=*g;
    int address=g->flight.paper;
    dfHostConfigureDisplay(120,2);
    dfTouchSetLooking(1);
    for (int i=0;i<7;++i) {
        visitFrame(&reading,1000.*(1./120.),true);
        visitFrame(&reading,1000.*(1./120.),true);
        step(&reading,(Cmd){0});
        dfTouchAddLook(3,-.71f);
        frameAt(1./120.);
        frameAt(1./120.);
        assert(dfPostCard(g) && g->flight.paper==address && dfHostFastMotion());
        assert(fabs(appleDisplay.readingFrame.y-paper.y)<.01);
        assert(dfHostReadout(DFReading,&paper) && dfHostMenuItem(0,&key));
        assert(dfHostHit(key.x+key.w*.5,key.y+key.h*.5)==1);
    }
    dfTouchSetLooking(0);
    assert(appleDisplay.air.postEdge && !g->flight.steer && g->flight.looking);
    assert(g->flight.altitude==altitude && !memcmp(&reading.p,&g->p,sizeof reading.p));
    float gain=.016f+.006f*g->opt.speed;
    assert(fabsf(remainderf(g->flight.orbit-orbit,2*PI)-21*gain)<.001f);
    assert(fabsf(g->pitch-clamp(tilt+(g->opt.invert ? 1 : -1)*4.97f*gain,-.21f,.94f))<.001f);
    orbit=g->flight.orbit;
    tilt=g->pitch;
    dfHostConfigureDisplay(60,cap);
    for (int i=0;i<14;++i) draw();
    assert(!dfHostFastMotion() && g->flight.orbit==orbit && g->pitch==tilt);
    // Queue a turn, then send the same input cancellation as a change
    // of safe area before the next tick. The new frame is a clean read.
    dfTouchSetLooking(1);
    dfTouchAddLook(-18,7);
    dfHostCancel();
    dfTouchCancel();
    dfControllerCancel();
    dfHostSetSurfaceSize(678,466,678,466,1,0,84,0,34);
    draw();
    assert(dfPostCard(g) && !appleDisplay.air.postEdge && g->flight.paper==address);
    assert(g->flight.orbit==orbit && g->pitch==tilt);
    assert(dfHostMenuItem(0,&key) && key.x+key.w<=594 && key.h>=44);
    dfHostSetSurfaceSize(640,480,640,480,1,0,0,0,0);
    draw();
    activate(A);
    assert(g->page==PLAY && g->flight.orbit==orbit && g->pitch==tilt);
    assert(!appleDisplay.air.postEdge && !dfHostPostLook(320,130));
    draw();
    assert(g->flight.orbit==orbit && g->pitch==tilt);
    puts("PASS Rime reply pan, fixed post and paper, hover at 120 Hz, still after release");
}

// Reach the orchard using a different first letter from the simulator.
// Holding the stick past arrival must leave the named action in reach.
static void deliverBlossom(void) {
    const int target=PEAR_WATCH, mask=1<<target;
    assert(!g->p.sent && g->flight.goal==target && postAt(&g->p)<0);
    const int xp=g->p.xp;
    dfTouchSetMove(0,1);
    dfTouchSetHeld(DF_BIT_SPRINT);
    for (int i=0;i<90 && (postAt(&g->p)!=target || g->flight.speed>.1f);++i)
        frameAt(5./60.);
    dfTouchSetMove(0,0);
    dfTouchSetHeld(0);
    draw();
    assert(postAt(&g->p)==target && g->flight.steer && g->flight.speed<=.1f);
    assert(!g->p.sent && g->p.xp==xp);
    activate(A);
    assert(g->page==AIRMAIL && g->flight.card==MAIL_CHOOSER);
    activate(RIGHT);
    activate(A);
    assert(g->flight.wrong && !g->p.sent && g->p.xp==xp);
    assert(!dfHostPostLook(320,120));
    assert(!appleDisplay.air.newLetter);
    checkAirPage("wrong-seal","The bell stays quiet.",4);
    for (int i=0;i<COUNT(dfPears);++i) assert(!dfPears[i].open);
    activate(LEFT);
    assert(!g->flight.wrong && letters[g->flight.paper].to==target);
    activate(A);
    assert(g->flight.card==MAIL_REPLY && g->p.sent==mask && g->p.xp==xp+12);
    assert(appleDisplay.air.newLetter==mask && dfHostFastMotion());
    checkAirPage("silver-pear","I hid one in every pear",1);
    activate(A);
    assert(g->page==PLAY);
    for (int i=0;i<48 && g->flight.petals;++i) draw();
    assert(!appleDisplay.air.newLetter);
    activate(A);
    assert(!appleDisplay.air.newLetter);
    assert(g->flight.card==MAIL_REPLY && g->p.sent==mask && g->p.xp==xp+12);
    assert(!dfHostFastMotion());
    for (int i=0;i<COUNT(dfPears);++i) assert(dfPears[i].open==1);
    lookPastTheLetter();
    assert(g->page==PLAY && g->p.sent==mask && g->p.xp==xp+12);
    puts("PASS Rime to Frost Orchard, wrong seal, one reward, silver pear and repeat visit");
}

// Use the restored travelers at the actual gate, ride board and post.
static void readFlightBag(void) {
    int oldGoal=g->flight.goal;
    int oldMail=g->p.sent;
    activate(X);
    assert(g->page==AIRMAIL && g->flight.card==MAIL_READ);
    checkPanel("rime-letters");
    int first=g->flight.paper;
    DFMenuItem pin={0};
    DFTapTarget held={0};
    for (int i=0;i<appleDisplay.count;i++) if (appleDisplay.regions[i].button==A) {
        assert(dfHostMenuItem(i,&pin));
        held=dfHostTapTarget(i+1);
    }
    assert(held.hit && !strcmp(pin.name,"Pin address"));
    for (int i=1;i<=POST_BAG;++i) {
        activate(RIGHT);
        assert(g->flight.paper==(first+i)%POST_BAG && !g->flight.reveal);
        if (i==1) {
            double x=pin.x+pin.w*.5,y=pin.y+pin.h*.5;
            assert(dfHostHit(x,y)==held.hit && !dfHostLift(held,x,y));
        }
        const Letter *l=&letters[g->flight.paper];
        const char *name=perches[l->to].name;
        DFMenuItem text;
        assert(dfHostReadout(DFReading,&text) && strstr(text.name,l->letter) && !strstr(text.name,name));
        activate(Y);
        assert(g->flight.reveal && dfHostReadout(DFReading,&text) && strstr(text.name,name));
        activate(Y);
        assert(!g->flight.reveal && g->flight.goal==oldGoal && g->p.sent==oldMail);
    }
    activate(LEFT);
    int last=(first+POST_BAG-1)%POST_BAG;
    assert(g->flight.paper==last);
    activate(A);
    assert(dfWingMode(g)==DFRimeWings && g->flight.goal==letters[last].to &&
           g->flight.steer && g->p.sent==oldMail);
    puts("PASS letters, both directions, concealed addresses, stale pin rejected, last route pinned");
}

static void helpThePicnic(void) {
    const unsigned rain=LABEL_GOT<<BLANKET_LABEL;
    assert(!(g->p.winds&rain) && !g->winds.steer);
    int xp=g->p.xp;
    activate(RIGHT);
    assert(g->winds.goal==BLANKET_LABEL && g->winds.steer);
    for (int i=0;i<900 && !(g->p.winds&rain);++i) draw();
    assert((g->p.winds&rain) && g->p.xp==xp+20 && g->notice);
    DFMenuItem report;
    assert(dfHostReadout(DFReading,&report) && strstr(report.name,"Rain collected.") &&
           strstr(report.name,"Two hedgehogs"));
    saveFrame("picnic-aboard");
    for (int i=0;g->notice && i<180;++i) draw();
    assert(!g->notice && dfHostReadout(DFReading,&report) && !strstr(report.name,"Two hedgehogs") &&
           strstr(report.name,"Rain collected."));
    puts("PASS one guided rescue, two passengers, Rain in the readout after the notice clears");
}

// Compare the real departure with the same view immediately after the
// chosen pickup has disappeared. Change only the bit on a private copy.
// This measures contrast against that sky, not the brightness of gold
// in isolation. Avoid the twelfth pickup, which changes Rime's plumage.
static void featherChecks(Game *view, const Game *original, unsigned char *pixels, int w, int h) {
    const int targets[]={0,5,7};
    const size_t size=(size_t)w*h*4;
    assert(!original->p.feathers && appleDisplay.sceneOnly);
    for (int q=0;q<=2;q+=2) for (int i=0;i<COUNT(targets);++i) @autoreleasepool {
        int n=targets[i];
        SkyPoint p=plumes[n];
        *view=*original;
        view->opt.res=3;
        view->opt.steady=1;
        view->flight.orbit=atan2f(p.x-view->p.x,p.z-view->p.z)-view->p.yaw;
        view->pitch=.045f;
        dfHostConfigureDisplay(60,q);
        for (int taken=0;taken<2;taken++) {
            view->p.feathers=taken<<n;
            assert(dfGLBeginFrame(w,h,NULL) && dfMotionDraw(view,g));
            assert(dfMetalReadBGRA(pixels+size*taken,w,h));
        }
        int visible=0,strong=0;
        for (size_t j=0;j<size;j+=4) {
            const unsigned char *a=pixels+j,*b=a+size;
            int dy=19*(a[0]-b[0])+183*(a[1]-b[1])+54*(a[2]-b[2]);
            visible+=abs(dy)>=256*16;
            strong+=abs(dy)>=256*64;
        }
        printf("Blue feather %d cap %d, luma delta 16+ at %d px and 64+ at %d px\n",n,q,visible,strong);
        // Allow different coverage near a pixel boundary, especially on
        // the two distant arcs. A change across the whole view is a fault.
        if (n==0) assert(visible>=750 && visible<2100 && strong>=280);
        else assert(visible>=95 && visible<500);
    }
    puts("PASS blue feather contrast from South Gate near the rider and over the White Spine");
}

// One complete turn and its seam at 120 Hz. Inspect the actual moving
// mesh, including the cloth under gusts, without stepping the campaign.
static void millChecks(void) {
    SkyPoint site=perches[TWIN_MILLS].sky;
    int first=nv, count=0, eaves=0;
    float clearance=100, gap=100, highest=0, speed=0;
    Vertex previous[2048];
    for (int i=0;i<=480;++i) {
        nv=first;
        dfMillCloth(site,i/120.f);
        if (!i) count=nv-first;
        assert(nv-first==count && count>0 && count<=COUNT(previous));
        for (int j=0;j<count;++j) {
            Vertex v=verts[first+j];
            float h=v.y-(site.y-11.74f);
            assert(isfinite(v.x) && isfinite(v.y) && isfinite(v.z));
            gap=fminf(gap,h-.206f);
            highest=fmaxf(highest,h);
            if (v.x<site.x && h>=4.72f && h<=5.12f) {
                float d=hypotf(v.x-site.x+4.56f,v.z-site.z-.57f);
                clearance=fminf(clearance,d-2.033f);
                ++eaves;
            }
            if (i) {
                Vertex u=previous[j];
                speed=fmaxf(speed,hypotf(v.y-u.y,hypotf(v.x-u.x,v.z-u.z)));
            }
            previous[j]=v;
        }
    }
    nv=first;
    printf("Mill blades, %d moving triangles, %.3f m over the paving, %.3f m past the eave, "
           "%.3f m high, %.3f m maximum travel per sample\n",count/3,gap,clearance,highest,speed);
    fflush(stdout);
    assert(eaves>0 && gap>.15f && clearance>.03f && highest<8.1f && speed>.04f && speed<.08f);
}

// Follow the same hinges during the delivery at half ticks. A copied
// traveler exercises the full geometry without writing the earned save.
static void pearChecks(Game *view, const Game *original) {
    assert(!dfAllIslands && !appleDisplay.air.newLetter);
    int first=nv, size=0, opening=0;
    float back=appleDisplay.poseBack, speed=0, floor=100;
    float lift[COUNT(dfPears)]={0};
    V fixed[COUNT(dfPears)];
    Vertex previous[4096];
    *view=*original;
    view->p.sent=1<<PEAR_WATCH;
    appleDisplay.air.newLetter=view->p.sent;
    dfAllIslands=true;
    for (int i=0;i<=156;++i) {
        nv=first;
        dfFXClear();
        view->flight.petals=i<86 ? 43-(i+1)/2 : 0;
        appleDisplay.poseBack=(i&1)*.5f;
        dfMovingLandings(view,i/120.f);
        int index=0, warm=0;
        for (int j=0;j<COUNT(dfPears);++j) {
            DFPear lamp=dfPears[j];
            assert(lamp.first>=first && lamp.end<=nv && lamp.first<lamp.end);
            if (!i) fixed[j]=lamp.pivot;
            assert(lamp.open>=lift[j] && lamp.open<=1);
            assert(i || !lamp.open);
            assert(i<86 || lamp.open==1);
            lift[j]=lamp.open;
            warm+=lamp.open>0;
            bool anchor=false, lit=false;
            for (int k=lamp.first;k<lamp.end;++k) {
                Vertex v=verts[k];
                if (v.a==DFKiteLight) lit=true;
                if (v.x==fixed[j].x && v.z==fixed[j].z && v.y==fixed[j].y) anchor=true;
                assert(index<COUNT(previous) && isfinite(v.x) && isfinite(v.y) && isfinite(v.z));
                assert(v.y<perches[PEAR_WATCH].sky.y-2);
                floor=fminf(floor,v.y-(perches[PEAR_WATCH].sky.y-11.74f+.206f));
                if (i) {
                    Vertex u=previous[index];
                    speed=fmaxf(speed,hypotf(v.y-u.y,hypotf(v.x-u.x,v.z-u.z)));
                }
                previous[index++]=v;
            }
            assert(anchor && lit==(lamp.open>0));
        }
        if (warm>0 && warm<COUNT(dfPears)) ++opening;
        if (!i) size=index;
        assert(size==index);
    }
    dfFXClear();
    nv=first;
    dfAllIslands=false;
    appleDisplay.poseBack=back;
    appleDisplay.air.newLetter=0;
    printf("Pear lamps, %d triangles, %d staggered samples, %.3f m clearance, "
           "%.3f m peak step at 120 Hz\n",size/3,opening,floor,speed);
    fflush(stdout);
    assert(opening>24 && floor>1.5f && speed>.03f && speed<.072f);
}

// Verify the model against the same height limit as flight. Check
// the two seams sewn to each cord at 120 Hz all the way through a gust.
static void gateChecks(void) {
    SkyPoint site=perches[WIND_DOOR].sky;
    int first=nv;
    dfSouthGate(site);
    int cloth=nv, stones=(nv-first)/3;
    float margin=100, gap=100, speed=0, movement=100;
    for (int i=first;i<nv;++i) {
        Vertex v=verts[i];
        assert(isfinite(v.x) && isfinite(v.y) && isfinite(v.z));
        margin=fminf(margin,cloudFloor(v.x,v.z)-v.y);
    }
    assert(stones && stones<=3400 && margin>1.3f);
    enum {panels=10, span=27};
    Vertex last[panels*span], anchor[panels][2];
    float travel[panels]={0};
    for (int i=0;i<=720;++i) {
        nv=cloth;
        dfGateCloth(site,i/120.f);
        assert(nv-cloth==COUNT(last));
        for (int j=0;j<COUNT(last);++j) {
            Vertex v=verts[cloth+j];
            int panel=j/span;
            assert(isfinite(v.x) && isfinite(v.y) && isfinite(v.z));
            if (j%span<2) {
                if (!i) {
                    // Every knot must also be a real endpoint on the retained cable.
                    bool sewn=false;
                    for (int k=first;k<cloth && !sewn;++k)
                        sewn=v.x==verts[k].x && v.y==verts[k].y && v.z==verts[k].z;
                    assert(sewn);
                    anchor[panel][j%span]=v;
                }
                Vertex peg=anchor[panel][j%span];
                assert(v.x==peg.x && v.y==peg.y && v.z==peg.z);
            }
            gap=fminf(gap,v.y-(site.y-11.74f+.206f));
            if (i) {
                Vertex prev=last[j];
                float d=hypotf(v.x-prev.x,hypotf(v.y-prev.y,v.z-prev.z));
                speed=fmaxf(speed,d);
                if (j%span==span-1) travel[panel]+=d;
            }
            last[j]=v;
        }
    }
    nv=first;
    for (int j=0;j<panels;++j) movement=fminf(movement,travel[j]);
    printf("South Gate, %d fixed triangles, %.3f m below flight floor. Cloth %.3f m clear, "
           "%.3f m step, %.3f m shortest path in six seconds\n",stones,margin,gap,speed,movement);
    fflush(stdout);
    assert(gap>1.3f && speed<.04f && movement>1.8f);
}

// Compare the actual retained island ranges with the entire sea in one
// draw. Turn through the edges on the departure camera and pass over all
// five posts. These are temporary views of the same isolated traveler.
static void islandChecks(Game *view,const Game *original,int w,int h,int left,int right,int bottom) {
    dfHostSetSurfaceSize(w,h,w,h,1,left,right,0,bottom);
    dfHostConfigureDisplay(60,2);
    int pairs=0,removed=0,peak=0,all=0,missed=0;
    size_t most=0;
    size_t bytes=(size_t)w*h*4;
    unsigned char *buffer=malloc(2*bytes);
    assert(buffer);
    int sweep=left || right ? 72 : 12;
    for (int post=-1;post<PERCHES;++post) for (int i=0;i<(post<0 ? sweep : 12);++i) @autoreleasepool {
        *view=*original;
        view->opt.res=3;
        view->opt.steady=1;
        // Include returning visits with all three flags and the hearth
        // without coupling progress to the low or high viewing angle.
        if (i%4>=2) {
            view->p.sent=ALL_SENT;
            view->p.firstFire=1;
        }
        view->pitch=post<0 ? .094f : i%2 ? .719f : 1.063f;
        view->flight.orbit=i*2*PI/(post<0 ? sweep : 12)-view->p.yaw;
        if (post>=0) {
            SkyPoint at=perches[post].sky;
            view->p.x=at.x;
            view->p.z=at.z;
            view->p.altitude=1000*at.y;
            view->flight.goal=post;
            view->flight.altitude=at.y;
            view->flight.overlook=1;
            view->flight.takeoff=0;
        }
        int submitted[2];
        for (int full=1;full>=0;--full) {
            dfAllIslands=full;
            assert(dfGLBeginFrame(w,h,NULL) && dfMotionDraw(view,g));
            assert(dfMetalReadBGRA(buffer+bytes*full,w,h));
            assert(dfMetalMetrics().shadowLevels==2);
            submitted[full]=stats.tris;
        }
        if (post==WIND_DOOR && w==951 && (i==0 || i==3 || i==6 || i==9)) {
            char shot[32];
            snprintf(shot,sizeof shot,"south-gate-%d",i);
            assert(writeFrame(gallery,shot,buffer,w,h));
        }
        if (memcmp(buffer,buffer+bytes,bytes)) {
            size_t pixels=0;
            for (size_t k=0;k<bytes;k+=4) pixels+=memcmp(buffer+k,buffer+bytes+k,4)!=0;
            if (most<pixels) most=pixels;
            if (!missed++) fprintf(stderr,"Island cut visible at post %d heading %d, %zu pixels\n",
                                   post,i,pixels);
        }
        int cut=submitted[1]-submitted[0];
        assert(cut>=0);
        if (peak<cut) peak=cut;
        removed+=cut;
        all+=submitted[1];
        ++pairs;
    }
    free(buffer);
    fprintf(stderr,"%d x %d inset %d, %d of %d views changed, maximum %zu pixels\n",
            w,h,left,missed,pairs,most);
    assert(!missed && pairs==sweep+PERCHES*12 && removed>0 && all>removed);
    printf("PASS %d island views, identical pixels, %.2f%% fewer submitted triangles, up to %d\n",
           pairs,100.*removed/all,peak);
}

static const int handheldLayouts[][7]={
    {678,466,84,0,0,34,3}, {678,466,0,84,0,34,3}, {951,669,0,0,0,34,3},
    {812,375,50,50,0,21,3}, {1133,744,0,0,24,20,2}, {568,320,0,0,0,10,2},
    {640,480,0,0,0,0,1}
};

// Compare both faces in world coordinates. Count the light through each
// half of the glass and locate the brass knob separately from the hinge.
typedef struct {
    int knob,panes;
    unsigned tint[2][3];
} DoorFace;

static DoorFace readDoor(Wall wall,bool indoors) {
    DoorFace face={0};
    for (int j=0;j<nv;j+=3) {
        Vertex v=verts[j];
        float x=(v.x+verts[j+1].x+verts[j+2].x)/3-wall.x;
        float y=v.y-wall.y,z=(v.z-wall.z)*wall.nz;
        if (v.a==DFMetalwork && y>.85f && y<1.21f && z>.224f && fabsf(x)<.55f) {
            assert(!face.knob || face.knob*x>0);
            face.knob=x>0 ? 1 : -1;
        }
        if (v.a==(indoors ? DFBlownGlass : 0) && fabsf(x)<.49f) {
            assert(y>1.44f && y<2.2f && z>.13f && z<.16f);
            face.panes++;
            face.tint[x>0][0]+=v.r;
            face.tint[x>0][1]+=v.g;
            face.tint[x>0][2]+=v.b;
        }
    }
    assert(face.knob && face.panes && face.tint[0][0] && face.tint[1][0]);
    return face;
}

// Porch pots stand half a metre from the wall. Test the largest
// leaves and tilted flowers, including the larger nursery plant that
// stands further in and the four small pots at the Bookbinder.
static void checkPlantings(void) {
    static const float locations[][3]={
        {-1.55f,-4.5f,1.05f},{4.9f,4.1f,1.2f},{-4.9f,4.5f,.8f},{4.f,4.5f,.95f},{-5.1f,3.6f,1.05f}
    };
    int largest=0;
    for (int kind=DFIndoorLeaves;kind<=DFIndoorFern;kind++) for (int i=0;i<COUNT(locations);i++) {
        float x=locations[i][0],z=locations[i][1],size=locations[i][2];
        nv=0;
        dfHousePlant(x,z,size,(enum DFPlanting)kind,0xc57369);
        bool glaze=false,soil=false,leaf=false,foot=false;
        if (nv/3>largest) largest=nv/3;
        assert(nv>0 && nv%3==0 && nv/3<=1000);
        for (int j=0;j<nv;j+=3) {
            simd_float3 p[3];
            for (int k=0;k<3;k++) {
                Vertex v=verts[j+k];
                p[k]=(simd_float3){v.x-x,v.y,v.z-z};
                assert(v.a==verts[j].a && v.y>=0 && v.y<1.38f*size);
                assert(fabsf(v.z-z)<.47f*size && fabsf(v.x-x)<.47f*size);
                if (v.y==0) foot=true;
                if (v.a==DFGlaze && v.y>.4f*size) glaze=true;
                if (v.a==DFCarving && v.y<.39f*size) soil=true;
                if (v.a==DFCarving && v.y>.9f*size) leaf=true;
            }
            assert(simd_length(simd_cross(p[1]-p[0],p[2]-p[0]))>1e-8f);
        }
        assert(foot && glaze && soil && leaf);
    }
    nv=0;
    printf("PASS four indoor plantings at four scales and five positions, largest %d triangles\n",largest);
}

static void checkReturns(void) {
    for (int i=0;i<HOUSEHOLDS;++i) {
        Site door=sites[HOUSE_DOOR+i];
        int style=0;
        while (style<nhouses && fabsf(houses[style].x-door.x)>.01f) style++;
        assert(style<nhouses);
        House h=houses[style];
        Wall front={h.x,ground(h.x,h.z),h.z-h.d,0,-1,h.w};
        nv=0;
        dfVillageDoor(front,style,0,h.roof);
        DoorFace outsideFace=readDoor(front,false);
        float depth=places[sites[HOUSE_OUT+i].area].depth;
        nv=0;
        dfInsideDoor(i,depth,0xe1af92,0x66343e);
        assert(nv>0 && nv%3==0);
        bool mat=false;
        for (int j=0;j<nv;j+=3) {
            simd_float3 p[3];
            for (int k=0;k<3;k++) {
                Vertex v=verts[j+k];
                p[k]=(simd_float3){v.x,v.y,v.z};
                assert(v.a && v.a==verts[j].a && fabsf(v.x)<.96f);
                bool fitted=v.z>=.01f-depth && v.z<1.54f-depth && v.y>=0 && v.y<2.74f;
                if (!fitted) fprintf(stderr,"Outside return %d corner %d (%.4f,%.4f,%.4f) material %u\n",
                                     i,j+k,v.x,v.y,v.z+depth,v.a);
                assert(fitted);
                if (v.a==DFRug) mat=true;
            }
            assert(simd_length(simd_cross(p[1]-p[0],p[2]-p[0]))>1e-7f);
        }
        Wall back={0,0,.118f-depth,0,1,1};
        DoorFace insideFace=readDoor(back,true);
        assert(mat && outsideFace.knob==insideFace.knob && outsideFace.panes==insideFace.panes);
        assert(!memcmp(outsideFace.tint,insideFace.tint,sizeof insideFace.tint));
    }
    nv=0;
    printf("PASS %d returns, matched knobs and colored glass, frame and mat bounds\n",HOUSEHOLDS);
}

static void checkFronts(void) {
    int largest=0,steps=0;
    for (int i=0;i<nhouses;i++) {
        House h=houses[i];
        Wall w={h.x,ground(h.x,h.z),h.z-h.d,0,-1,h.w};
        nv=0;
        dfVillageDoor(w,i,0x38595a,h.roof);
        assert(nv>0 && nv%3==0);
        if (nv/3>largest) largest=nv/3;
        float sill=-INFINITY;
        int materials[256]={0};
        for (int j=0;j<nv;j+=3) {
            simd_float3 p[3];
            for (int k=0;k<3;k++) {
                Vertex v=verts[j+k];
                p[k]=(simd_float3){v.x,v.y,v.z};
                assert(v.a==verts[j].a && fabsf(v.x-w.x)<1.44f);
                if (!(v.z<=w.z+.08f && v.z>=w.z-1.071f && v.y<w.y+h.h))
                    fprintf(stderr,"Outside wall %d corner %d (%.3f,%.3f,%.3f) height %.3f\n",i,j+k,v.x-w.x,v.y-w.y,w.z-v.z,h.h);
                assert(v.z<=w.z+.08f && v.z>=w.z-1.071f && v.y<w.y+h.h);
                if (v.a==DFStonePath) sill=fmaxf(sill,v.y);
            }
            float area=simd_length(simd_cross(p[1]-p[0],p[2]-p[0]));
            assert(isfinite(area) && area>1e-7f);
            materials[verts[j].a]++;
        }
        assert(materials[0] && materials[DFMetalwork] && materials[DFPost] && materials[DFStonePath]);
        for (int k=-9;k<=9;k++) {
            float x=w.x+k*.1f;
            assert(dfOnDoorstep(x,w.z-.5f));
            assert(sill>=ground(x,w.z-.25f)+.027f);
        }
        if (materials[DFStonePath]>35) ++steps;
    }
    nv=0;
    assert(steps==4);
    printf("PASS %d entrances, %d fitted stairs, largest %d triangles\n",nhouses,steps,largest);
}

// Only the approach is staged. The same in-world target, lift and game
// tick used by a finger have to enter the right room and lead back out.
static ScenePoint doorPoint(int id,const DFControlPlan *plan,int w,int h) {
    int area=sites[id].area;
    assert(g->page==PLAY && g->p.area==area);
    dfHostCancel();
    g->notice=0;
    g->p.x=sites[id].x+.41f;
    g->p.z=sites[id].z+(area==FIELD ? -.83f : .83f);
    g->p.yaw=g->face=area==FIELD ? 0 : PI;
    g->pitch=id==WATCH_EXIT ? .43f : .19f;
    updateCamera(g,true);
    draw();
    draw();
    if (g->target!=id) fprintf(stderr,"Approaching %s got target %d\n",sites[id].name,g->target);
    assert(g->target==id);
    ScenePoint pt=subjectPoint(plan,id+1);
    bool surfaceFound=false;
    for (int k=0;k<dfWorldCount();++k) {
        Point wall;
        if (dfWorldCenter(k,w,h,.5f,1.57f,&wall)!=id+1) continue;
        assert(dfWorldHit(g,w,h,wall.x,wall.z)!=id+1);
        assert(!dfHostSceneLift(pt.tap,wall.x,wall.z));
        surfaceFound=true;
    }
    assert(surfaceFound);
    return pt;
}

// Place two active foes near the first house in the real field collision
// grid. Only the view state advances here. The campaign recordings exercise
// these same openings with the pilot moving and the enemies fighting.
static void canopySight(void) {
    static Game test,unchanged;
    test=*g;
    test.page=PLAY;
    test.p.area=FIELD;
    test.p.riding=0;
    test.y=0;
    test.fight.focus=CACHE_STONE;
    const House *home=&houses[0];
    test.p.x=home->x;
    test.p.z=home->z+home->d+2.5f;
    Enemy *first=test.enemy+CACHE_STONE,*second=test.enemy+WOOD_MOTH;
    *first=(Enemy){.x=home->x,.z=home->z+home->d+1,.hp=20,.memory=30};
    *second=*first;
    second->x+=.64f;
    assert(dfCanFocus(&test,CACHE_STONE) && dfCanFocus(&test,WOOD_MOTH));
    dfMotionReset();
    dfMotionClearAction();
    V at;
    float old=0;
    for (int i=0;i<8;i++) {
        dfMotionBeforeStep(&test);
        ++test.poseTime;
        unchanged=test;
        dfMotionAdvance(&test);
        float next=dfThreatSight(&test,&at);
        assert(next>old && next<=1 && at.x==first->x && at.z==first->z);
        dfMotionAdvance(&test);
        assert(dfThreatSight(&test,&at)==next && !memcmp(&test,&unchanged,sizeof test));
        old=next;
    }
    assert(old==1);
    test.fight.focus=WOOD_MOTH;
    for (int i=0;i<4;i++) {
        ++test.poseTime;
        dfMotionAdvance(&test);
        float next=dfThreatSight(&test,&at);
        assert(next<old && at.x==first->x);
        old=next;
    }
    assert(!old);
    for (int i=0;i<8;i++) {
        ++test.poseTime;
        dfMotionAdvance(&test);
        old=dfThreatSight(&test,&at);
        assert(old>0 && at.x==second->x);
    }
    V last=at;
    second->z=home->z-home->d-1;
    for (int i=0;i<10;i++) {
        second->x+=.016f;
        ++test.poseTime;
        assert(!dfCanFocus(&test,WOOD_MOTH));
        dfMotionAdvance(&test);
        float next=dfThreatSight(&test,&at);
        assert(next<old && at.x==last.x && at.z==last.z);
        old=next;
    }
    assert(!old);
    test.fight.focus=CACHE_STONE;
    ++test.poseTime;
    dfMotionAdvance(&test);
    assert(dfThreatSight(&test,&at)>0);
    test.page=PAUSE;
    dfMotionAdvance(&test);
    assert(!dfThreatSight(&test,&at));
    test.page=PLAY;
    test.fight.focus=WOOD_MOTH;
    ++test.poseTime;
    dfMotionAdvance(&test);
    assert(!dfThreatSight(&test,&at));
    dfMotionReset();
    dfMotionClearAction();
    puts("PASS tree opening, focus change, lost sight behind a house, pause and return");
}

// In the visor, held gear lives in coordinates relative to the lens.
// Moving the world camera cannot change the visible side of the hilt.
static void checkHandView(void) {
    static const int tools[]={SWORD, BOW, STAFF, MAUL};
    static const V places[]={{0,0,0},{-91,4,73},{123,19,-83},{2,-18,12}};
    static Vertex ref[COUNT(verts)];
    static Game held;
    held=*g;
    held.p.area=FIELD;
    held.opt.firstPerson=1;
    assert(held.page==PLAY && !held.attack);
    V saved=eye;
    DFGripTrace trace=appleDisplay.grip;
    for (int brace=0;brace<=1;++brace) for (int i=0;i<COUNT(tools);++i) {
        held.p.weapon=tools[i];
        held.fight.hand=(Handling){.id=tools[i],.length=UNFOLDED};
        held.fight.brace=brace*BRACE_TICKS;
        int count=0;
        for (int k=0;k<COUNT(places);++k) {
            eye=places[k];
            nv=0;
            firstArms(&held);
            assert(nv>0 && nv%3==0);
            assert(appleDisplay.grip.weapon==tools[i] && appleDisplay.grip.guard==brace);
            if (!k) {
                count=nv;
                memcpy(ref,verts,count*sizeof *ref);
            } else {
                if (nv!=count || memcmp(ref,verts,count*sizeof *ref)!=0) {
                    fprintf(stderr,"Visor changed on tool %d, guard %d, camera %d (%d to %d vertices)\n",
                            tools[i],brace,k,count,nv);
                    abort();
                }
            }
        }
    }
    nv=0;
    eye=saved;
    appleDisplay.grip=trace;
    puts("PASS 32 visor draws, four tools and shield at four world positions");
}

// Inspect the same geometry as the room cache. Measure the glazed
// bottles against the shelf planes before the first frame is packed.
static void checkSugarMouse(void) {
    nv=0;
    dfSugarMouse();
    bool counter=false,body=false,ears=false;
    assert(nv>0 && nv%3==0);
    for (int j=0;j<nv;j+=3) {
        simd_float3 p[3];
        for (int k=0;k<3;++k) {
            Vertex v=verts[j+k];
            p[k]=(simd_float3){v.x,v.y,v.z};
            assert(v.a==verts[j].a);
            assert(v.x>=-3.1f && v.x<-2.39f && v.z>=1.4f && v.z<=2.4f && v.y>=1.04f);
            counter|=v.a==DFCloth && v.y==1.04f;
            body|=v.a==DFGlaze && v.y<=1.158f;
            ears|=v.a==DFGlaze && v.y>1.42f;
        }
        assert(simd_length(simd_cross(p[1]-p[0],p[2]-p[0]))>1e-8f);
    }
    assert(counter && body && ears);
    int spun=nv/3;
    nv=0;
    homeRoom(SWEET_SHOP);
    float top[3][17]={0};
    bool feet[3][17]={0},large[5]={0};
    for (int k=0;k<nv;++k) {
        Vertex v=verts[k];
        if (v.a==DFBrass && v.y==.67f && v.x<-5) {
            for (int j=0;j<5;++j) {
                V m=dfSweetJarPlace(j);
                if (dist(m.x-v.x,m.z-v.z)<.33f) {
                    assert(v.x>=-6 && v.x<=-5.126f && fabsf(v.z-1.38f)<2.144f);
                    large[j]=true;
                }
            }
        }
        if (v.a!=DFGlaze || v.z<4.4f || v.y<1.5f) continue;
        int row=(int)((v.y-1.54f)/.85f),col=(int)roundf(v.x/.583f)+8;
        assert(row>=0 && row<3 && col>=0 && col<17);
        float h=v.y-(1.55f+.85f*row);
        assert(h>=0 && h<.8f && fabsf(v.x)<5 && v.z>=4.498f && v.z<=5);
        feet[row][col]|=h==0;
        top[row][col]=fmaxf(top[row][col],h);
    }
    for (int row=0;row<3;++row) {
        float lo=1,hi=0;
        for (int i=0;i<17;++i) {
            assert(feet[row][i] && top[row][i]>.23f);
            lo=fminf(lo,top[row][i]);
            hi=fmaxf(hi,top[row][i]);
        }
        assert(hi-lo>.2f);
    }
    for (int j=0;j<5;++j) assert(large[j]);
    nv=0;
    printf("PASS 56 jars sit on their shelves, sugar mouse and cushion on the counter (%d triangles)\n",spun);
}

// The earned cottage traveler has just opened this door. Leave room
// state, investment, clothing and pose untouched and borrow the camera
// on a copy. Include both the first sight and the view from the counter.
static void sweetShopViews(void) {
    assert(g->page==PLAY && g->p.area==sites[HOUSE_OUT+SWEET_HOUSE].area);
    DFRoomShade shade=dfActiveRoomShade(g->p.area);
    printf("Sugar cache %d bytes, %d shade, %d blockers, new %d\n",
           stats.roomBytes,shade.bytes,shade.blockerBytes,stats.roomBuilt);
    assert(stats.roomBuilt && stats.roomBytes>0 && stats.roomBytes<=ROOM_LIMIT);
    // Do not let an overfull shelf silently shrink either lighting map.
    assert(shade.blockerBytes>=48*48 && shade.bytes-shade.blockerBytes>=144*128);
    const int w=appleDisplay.width, h=appleDisplay.height;
    static const struct { const char *name; float x,z,yaw,pitch; int hour; } views[]={
        {"entry",0,0,0,0,12},
        {"shelves",1.85f,.84f,.10f,-.26f,12},
        {"lamps",1.85f,.84f,.10f,-.26f,23},
        {"mouse",-2.38f,.52f,-.06f,.44f,12},
        {"stripes",-3.82f,1.12f,-PI/2,.05f,12},
        {"mix",-3.21f,-2.49f,-PI/2-.071f,.35f,12},
        {"cakes",3.22f,-1.96f,PI/2+.25f,.28f,12},
        {"coins",-.39f,.12f,.07f,.18f,12},
        {"whiskers",-3.94f,1.835f,PI/2,.31f,12}
    };
    bool scene=appleDisplay.sceneOnly;
    appleDisplay.sceneOnly=true;
    static Game room;
    for (int i=0;i<COUNT(views);++i) @autoreleasepool {
        room=*g;
        room.opt.res=2;
        int tick=(views[i].hour-6)*60*MINUTE_TICKS;
        passTime(&room.p,(tick+DAY_TICKS-room.p.clock)%DAY_TICKS);
        assert(localMinute(&room.p)==views[i].hour*60);
        if (i) {
            room.opt.firstPerson=1;
            room.p.x=views[i].x;
            room.p.z=views[i].z;
            room.p.yaw=room.face=views[i].yaw;
            room.pitch=views[i].pitch;
        }
        updateCamera(&room,true);
        assert(dfGLBeginFrame(w,h,NULL) && dfMotionDraw(&room,g));
        dfGLDrain();
        DFMetalMetrics m=dfMetalMetrics();
        assert(!m.skyDraws && !m.precipitation && appleDisplay.quality==2);
        char name[48];
        snprintf(name,sizeof name,"sugar-%s",views[i].name);
        saveFrame(name);
        printf("Sugar %s, %u shadows, %u uploaded bytes, %u lights\n",
               views[i].name,m.shadowLevels,m.uploadBytes,m.localLights);
    }
    appleDisplay.sceneOnly=scene;
    draw(); // Return the real view and picks before tapping the exit.
}

static void doorChecks(void) {
    static const int ways[][2]={
        {COTTAGE,LEAVE},{DOOR,RETURN},{WATCH_DOOR,WATCH_EXIT},
        {HOUSE_DOOR+SWEET_HOUSE,HOUSE_OUT+SWEET_HOUSE},
        {HOUSE_DOOR+TALLA_HOUSE,HOUSE_OUT+TALLA_HOUSE},
        {HOUSE_DOOR+TOR_HOUSE,HOUSE_OUT+TOR_HOUSE},
        {HOUSE_DOOR+CAT_HOUSE,HOUSE_OUT+CAT_HOUSE},
        {HOUSE_DOOR+LOST_HOUSE,HOUSE_OUT+LOST_HOUSE},
        {HOUSE_DOOR+CLOCK_HOUSE,HOUSE_OUT+CLOCK_HOUSE}
    };
    assert(g->p.area==HOME && g->page==PLAY && g->slot==2);
    assert(g->p.weapon && (g->p.flags&PAID) && nhouses==COUNT(ways));
    checkHandView();
    checkFronts();
    checkReturns();
    checkPlantings();
    checkSugarMouse();
    enter(g,FIELD,10,-17);
    draw();
    int trips=0;
    for (int camera=0;camera<2;camera++) for (int k=0;k<COUNT(handheldLayouts);k++) {
        g->opt.firstPerson=camera;
        const int *p=handheldLayouts[k];
        int w=p[0],h=p[1];
        dfHostSetSurfaceSize(w,h,w*p[6],h*p[6],p[6],p[2],p[3],p[4],p[5]);
        DFControlSpace space={dfHostLayout(),p[2],p[4],w-p[2]-p[3],h-p[4]-p[5]};
        for (int hand=0;hand<2;hand++) {
            DFControlPlan plan=dfControlPreset(space,hand!=0);
            dfHostSetControlFrames(&plan);
            for (int i=0;i<COUNT(ways);i++) {
                int in=ways[i][0],out=ways[i][1];
                ScenePoint door=doorPoint(in,&plan,w,h);
                if (!k && !hand) {
                    char name[48];
                    snprintf(name,sizeof name,camera ? "door-hand-%d" : "door-%d",i);
                    saveFrame(name);
                }
                assert(dfHostSceneLift(door.tap,door.x,door.y));
                dfHostCancel();
                draw();
                assert(g->page==PLAY && g->p.area==FIELD && g->target==in);
                door=subjectPoint(&plan,in+1);
                assert(dfHostSceneLift(door.tap,door.x,door.y));
                draw();
                assert(g->page==PLAY && g->p.area==sites[out].area);
                if (in==HOUSE_DOOR+SWEET_HOUSE && !k && !hand && !camera) sweetShopViews();
                ScenePoint back=doorPoint(out,&plan,w,h);
                if (!k && !hand && i>=2) {
                    char name[48];
                    snprintf(name,sizeof name,camera ? "exit-hand-%d" : "exit-%d",i);
                    saveFrame(name);
                }
                assert(!dfHostSceneLift(door.tap,back.x,back.y));
                assert(dfHostSceneLift(back.tap,back.x,back.y));
                draw();
                assert(g->p.area==FIELD && g->page==PLAY);
                ++trips;
            }
        }
    }
    g->opt.firstPerson=0;
    // Leave the queued lift behind before the next simulation tick.
    // Also test approaching the same door from behind the house.
    int w=678,h=466;
    dfHostSetSurfaceSize(w,h,2034,1398,3,84,0,0,34);
    DFControlSpace cover={dfHostLayout(),84,0,594,432};
    DFControlPlan plan=dfControlPreset(cover,false);
    dfHostSetControlFrames(&plan);
    for (int i=0;i<COUNT(ways);i++) {
        int id=ways[i][0];
        ScenePoint door=doorPoint(id,&plan,w,h);
        assert(dfHostSceneLift(door.tap,door.x,door.y));
        g->p.z=sites[id].z-TALK_RANGE-.27f;
        updateCamera(g,true);
        draw();
        assert(g->p.area==FIELD && g->page==PLAY && g->target!=id);
        assert(!dfHostSceneLift(door.tap,door.x,door.y));
        g->p.z=sites[id].z+8.22f;
        g->p.yaw=g->face=PI;
        updateCamera(g,true);
        draw();
        draw();
        assert(g->target!=id && !dfHostSceneLift(door.tap,door.x,door.y));
    }
    // The same locations still defer to the story when the traveler
    // doesn't yet have Talla's equipment or the key from Orrin.
    g->p.weapon=0;
    ScenePoint tower=doorPoint(WATCH_DOOR,&plan,w,h);
    assert(dfHostSceneLift(tower.tap,tower.x,tower.y));
    draw();
    assert(g->p.area==FIELD && g->page==PLAY && g->notice && strstr(g->msg,"Talla"));
    g->p.flags&=~(DEED|PAID|HATCH);
    ScenePoint cottage=doorPoint(COTTAGE,&plan,w,h);
    assert(dfHostSceneLift(cottage.tap,cottage.x,cottage.y));
    draw();
    assert(g->p.area==FIELD && g->page==TALK && g->dialog==COTTAGE &&
           !(g->p.flags&DEED) && strstr(g->msg,"brass keyhole"));
    assert(trips==4*COUNT(handheldLayouts)*nhouses);
    printf("PASS %d village round trips, both cameras and grips, walls, stale lift, cancellation, distance, watch and keyhole\n",trips);
}

// Light the fire on a disposable copy. Advance the real simulation,
// never the live slot. Only the hover and the picture clock should
// move between ticks. Check both versions of Wick's reply.
static void firstFireChecks(Game *view,const Game *original) {
    assert(!appleDisplay.air.firstLight && !original->p.firstFire);
    SkyPoint site=perches[SKY_HEARTH].sky;
    *view=*original;
    view->p.x=site.x;
    view->p.z=site.z;
    view->flight.altitude=site.y;
    view->p.altitude=1000*site.y;
    view->pitch=.109f;
    view->opt.steady=1;
    view->opt.res=3;
    view->flight.overlook=1;
    view->flight.takeoff=0;
    view->p.sent=ALL_SENT^(1<<GOLD_ROOST);
    int xp=view->p.xp;
    assert(postAt(&view->p)==SKY_HEARTH);
    dfMotionStep(view,(Cmd){.hit=A});
    assert(view->page==PLAY && !view->p.firstFire && view->p.xp==xp);
    assert(!appleDisplay.air.firstLight);
    view->p.sent=ALL_SENT;
    dfMotionBeforeStep(view);
    dfMotionStep(view,(Cmd){.hit=A});
    assert(view->page==AIRMAIL && view->flight.card==FIRST_LIGHT && view->p.firstFire);
    assert(view->p.xp==xp+45 && view->flight.petals==66);
    assert(appleDisplay.air.firstLight && !appleDisplay.air.newLetter);
    assert(dfMotionSample(view,.5f)==view);
    for (int i=1;i<=66;++i) {
        float before=view->flight.beat;
        dfMotionBeforeStep(view);
        dfMotionStep(view,(Cmd){0});
        Game *sample=dfMotionSample(view,.5f);
        if (i==66) {
            assert(sample==view && !dfMotionFlight(view));
            break;
        }
        assert(sample!=view && dfMotionFlight(sample) && appleDisplay.poseBack==.5f);
        assert(fabsf(remainderf(sample->flight.beat-before,2*PI)-DT*4.91f*.5f)<.00001f);
        assert(view->p.xp==xp+45 && sample->flight.petals==66-i);
        assert(!memcmp(&sample->p,&view->p,sizeof view->p));
    }
    assert(!appleDisplay.air.firstLight && !view->flight.petals);
    dfMotionStep(view,(Cmd){.hit=A});
    assert(view->page==PLAY);
    dfMotionStep(view,(Cmd){.hit=A});
    assert(view->page==AIRMAIL && view->p.xp==xp+45 && !dfMotionFlight(view));
    dfMotionReset();

    double clear=1,button=1000,gap=480;
    int views=0,above=0;
    appleDisplay.sceneOnly=false;
    for (int i=0;i<COUNT(handheldLayouts);++i) {
        const int *p=handheldLayouts[i];
        int w=p[0],h=p[1];
        dfHostSetSurfaceSize(w,h,w,h,1,p[2],p[3],p[4],p[5]);
        unsigned char *pixels=malloc((size_t)w*h*4);
        assert(pixels);
        for (int near=0;near<2;++near) for (int k=0;k<POST_BAG+5;k++) @autoreleasepool {
            bool home=k==POST_BAG+4, fire=!home && k>=POST_BAG;
            int variant=fire ? k-POST_BAG : 0;
            view->flight.card=home ? GATE_RETURN : fire ? FIRST_LIGHT : MAIL_REPLY;
            view->flight.paper=(fire || home) ? 0 : k;
            view->p.secondFire=variant&1;
            if (variant&2) view->p.ledger|=KEYSTONE;
            else view->p.ledger&=~KEYSTONE;
            const char *text=home ? "Your letters will be safe." :
                             fire ? firstLightStory(&view->p) : letters[k].reply;
            SkyPoint post=perches[home ? WIND_DOOR : fire ? SKY_HEARTH : letters[k].to].sky;
            view->p.yaw=.331f;
            view->flight.orbit=0;
            view->p.x=post.x-(near ? 0 : 9.4f*sinf(view->p.yaw));
            view->p.z=post.z-(near ? 0 : 9.4f*cosf(view->p.yaw));
            view->p.altitude=1000*post.y;
            view->flight.altitude=post.y;
            V at={post.x,post.y-8.54f,post.z};
            Point flight,reply;
            view->page=PLAY;
            assert(dfGLBeginFrame(w,h,NULL) && dfMotionDraw(view,g) && dfMetalReadBGRA(pixels,w,h));
            assert(dfWorldToHUD(at,&flight) && !dfWorldCount());
            view->page=AIRMAIL;
            assert(dfGLBeginFrame(w,h,NULL) && dfMotionDraw(view,g) && dfMetalReadBGRA(pixels,w,h));
            assert(dfWorldToHUD(at,&reply) && !dfWorldCount());
            assert(fabsf(reply.x-flight.x)<.01f && fabsf(reply.z-flight.z)<.01f);
            if (fire) assert(dfMetalMetrics().localLights==2);
            DFMenuItem sheet,key;
            assert(appleDisplay.count==(home ? 2 : 1));
            assert(dfPostCard(view) && dfHostReadout(DFReading,&sheet) && dfHostMenuItem(0,&key));
            assert(strstr(sheet.name,text));
            if (fire) assert(strstr(sheet.name,variant&2 ?
                                    "First fire set in the crown" : "First fire collected"));
            if (home) {
                DFMenuItem confirm;
                assert(!strcmp(key.name,"Keep flying") && dfHostMenuItem(1,&confirm));
                assert(!strcmp(confirm.name,"Return to the pass"));
                assert(key.x+key.w<=confirm.x && confirm.x+confirm.w<=w-p[3]+.001);
                assert(confirm.y==key.y && confirm.h==key.h && confirm.w>=43.99);
                assert(dfHostHit(confirm.x+confirm.w*.5,confirm.y+confirm.h*.5)==2);
            } else assert(!strcmp(key.name,fire ? "Fly on" : "Fold the reply"));
            assert(key.w>=43.99 && key.h>=43.99 && sheet.y+sheet.h<=key.y);
            assert(sheet.x>=p[2] && sheet.x+sheet.w<=w-p[3]+.001);
            assert(key.x>=p[2] && key.x+key.w<=w-p[3]+.001 && key.y+key.h<=h-p[5]);
            assert(dfHostHit(key.x+key.w*.5,key.y+key.h*.5)==1);
            assert(!dfHostHit(sheet.x+sheet.w*.5,sheet.y+sheet.h*.5));
            DFPrompt paper=appleDisplay.readingFrame;
            double open=paper.y>reply.z ? sheet.y-p[4] : key.y-sheet.y-sheet.h;
            clear=fmin(clear,open/(h-p[4]-p[5]));
            double distance=fmax(paper.y-reply.z,reply.z-paper.y-paper.h);
            gap=fmin(gap,fmin(distance,appleDisplay.regions[0].y-reply.z));
            above+=paper.y<reply.z;
            button=fmin(button,key.h);
            if (i==5 && variant==3)
                assert(writeFrame(gallery,near ? "first-fire-overhead" : "first-fire-short",pixels,w,h));
            ++views;
        }
        free(pixels);
    }
    appleDisplay.sceneOnly=true;
    printf("First fire and return, %d post pairs, %d sheets above, %.2f%% clear, %.2f pt button, %.2f units spare\n",
           views,above,clear*100,button,gap);
    fflush(stdout);
    assert(views==112 && above==56 && clear>.52 && button>=43.99 && gap>26);
}

// Hold the earned gate departure still. Cross the texture seam, look
// down through the bank and change the cap without advancing the letter
// route. Re-render each cap after visiting all the others.
static void kiteSkyChecks(void) {
    const int w=appleDisplay.width,h=appleDisplay.height;
    assert(w==640 && h==480 && g->p.area==KITE_SEA);
    const int caps[]={2,0,3,1};
    static Game view,original;
    original=*g;
    const int cap=appleDisplay.qualityCap;
    const size_t size=(size_t)w*h*4;
    unsigned char *pixels=malloc(size*6);
    assert(pixels);
    unsigned memory[4]={0},growth=0;
    double seam=0;
    bool scene=appleDisplay.sceneOnly;
    appleDisplay.sceneOnly=true;
    for (int pass=0;pass<4;++pass) for (int i=0;i<COUNT(caps);i++) @autoreleasepool {
        int q=caps[i];
        dfHostConfigureDisplay(60,q);
        unsigned char *base=pixels+size*q;
        for (int side=0;side<2;side++) {
            view=original;
            view.opt.res=3;
            view.opt.steady=1;
            view.pitch=q%2 ? .879f : -.181f;
            view.flight.orbit=(side ? -PI : PI)-view.p.yaw;
            unsigned char *out=pixels+size*(4+side);
            assert(dfGLBeginFrame(w,h,NULL) && dfMotionDraw(&view,g));
            assert(dfMetalReadBGRA(out,w,h));
            DFMetalMetrics m=dfMetalMetrics();
            assert(m.islandSky==DFKiteSky && !m.skyDraws && m.skyTextures==2 && appleDisplay.quality==q);
            if (q>=2) assert(m.shadowLevels==2 && m.shadowSize==(q==3 ? 1536 : 1024) && m.shadowDraws);
            else assert(!m.shadowLevels && !m.shadowDraws);
            if (!side) {
                if (!pass) memcpy(base,out,size);
                else assert(!memcmp(base,out,size));
            } else {
                size_t d=0;
                for (size_t k=0;k<size;k++) d+=abs((int)base[k]-out[k]);
                seam=fmax(seam,(double)d/size);
                if (pass==1) memory[q]=m.allocatedKiB;
                if (pass>1 && m.allocatedKiB>memory[q]+growth)
                    growth=m.allocatedKiB-memory[q];
            }
        }
    }
    featherChecks(&view,&original,pixels,w,h);
    millChecks();
    gateChecks();
    pearChecks(&view,&original);
    islandChecks(&view,&original,w,h,0,0,0);
    islandChecks(&view,&original,678,466,84,0,34);
    islandChecks(&view,&original,678,466,0,84,34);
    islandChecks(&view,&original,951,669,0,0,34);
    firstFireChecks(&view,&original);
    dfHostSetSurfaceSize(w,h,w,h,1,0,0,0,0);
    appleDisplay.sceneOnly=scene;
    dfHostConfigureDisplay(60,cap);
    view=original;
    assert(dfGLBeginFrame(w,h,NULL) && dfMotionDraw(&view,g) && dfMetalReadBGRA(pixels,w,h));
    free(pixels);
    assert(!memcmp(g,&original,sizeof original));
    printf("Kite Sea, wrapped camera delta %.6f per channel, growth %u KiB\n",seam,growth);
    assert(seam<.015 && growth<1024);
    puts("PASS White Spine, four passes through four caps, stable sun, ridge and cloud floor");
}

static void flightSpace(const char *visit) {
    bool sea=!strcmp(visit,"rime"),night=!strcmp(visit,"nightpost");
    assert(g->target==(sea ? AERIE : night ? ROUND_MAP : WIND_BOARD));
    activate(A);
    assert(g->page==(sea ? AIRMAIL : night ? ROUND_PAGE : WING_PAGE));
    if (sea) checkAirPage("invitation","Hold Home",2);
    activate(A);
    assert(dfWingMode(g)==(sea ? DFRimeWings : night ? DFMailWings : DFRoundWings));
    double clearance=1000;
    for (int k=0;k<COUNT(handheldLayouts);k++) {
        const int *p=handheldLayouts[k];
        int w=p[0],h=p[1];
        double safe=w-p[2]-p[3], high=h-p[4]-p[5];
        dfHostSetSurfaceSize(w,h,w*p[6],h*p[6],p[6],p[2],p[3],p[4],p[5]);
        DFTouchLayout hud=dfHostLayout();
        DFControlSpace space={hud,p[2],p[4],safe,high};
        for (int hand=0;hand<2;hand++) {
            DFControlPlan plan=dfControlPreset(space,hand!=0);
            dfHostSetControlFrames(&plan);
            draw();
            assert(dfHostLayout().flight==DFCruiseFlight);
            double steering=w*(hand ? .68 : .32), y=.64*h;
            assert(!dfHostHit(steering,y) && !dfHostPress(steering,y));
            double area=0,nearest=safe;
            int found=0;
            for (int i=0;i<appleDisplay.count;i++) {
                DFMenuItem b;
                assert(dfHostMenuItem(i,&b) && b.w>=43.99 && b.h>=43.99);
                assert(b.x>=p[2]-.001 && b.y>=p[4]-.001);
                assert(b.x+b.w<=w-p[3]+.001 && b.y+b.h<=h-p[5]+.001);
                double cx=b.x+b.w*.5, cy=b.y+b.h*.5;
                assert(dfHostHit(cx,cy)==i+1);
                for (int j=0;j<i;j++) {
                    DFMenuItem a;
                    assert(dfHostMenuItem(j,&a));
                    assert(a.x+a.w<=b.x+.001 || b.x+b.w<=a.x+.001 ||
                           a.y+a.h<=b.y+.001 || b.y+b.h<=a.y+.001);
                }
                int bit=dfHostPress(cx,cy);
                if (bit==Y || bit==B || bit==SPRINT) {
                    assert((cx>w*.5)==(bit==SPRINT ? hand : !hand));
                    found|=bit;
                }
                double dx=fmax(0,fabs(cx-steering)-.5*b.w),dy=fmax(0,fabs(cy-y)-.5*b.h);
                nearest=fmin(nearest,hypot(dx,dy));
                area+=b.w*b.h;
            }
            assert(found==(Y|B|SPRINT) && nearest>22);
            if (sea) {
                unsigned offered=0;
                DFMenuItem reading;
                assert(postAt(&g->p)<0 && dfHostReadout(DFReading,&reading));
                assert(strstr(reading.name,"Height") && strstr(reading.name,"0 of 3 deliveries"));
                for (int j=0;j<appleDisplay.count;j++) {
                    DFMenuItem key;
                    assert(dfHostMenuItem(j,&key) && strcmp(key.name,"Check"));
                    assert(key.x+key.w<=reading.x+.001 || reading.x+reading.w<=key.x+.001 ||
                           key.y+key.h<=reading.y+.001 || reading.y+reading.h<=key.y+.001);
                    offered|=appleDisplay.regions[j].button;
                }
                assert(offered==(START|SELECT|WONDER|LEFT|RIGHT|UP|DOWN|SPRINT|Y|B|X));
            }
            clearance=fmin(clearance,nearest);
            if (!hand) {
                printf("Air targets %s %d x %d, %d keys, %.2f%% of safe area, clearance %.1f pt\n",
                       visit,w,h,appleDisplay.count,100*area/(safe*high),nearest);
            }
            if (k==0 || k==2 || k==5) {
                char name[72];
                snprintf(name,sizeof name,"air-%s-%d-%s",visit,w,hand ? "right" : "left");
                saveFrame(name);
            }
        }
    }
    if (sea) {
        kiteSkyChecks();
        readFlightBag();
        deliverBlossom();
    }
    else if (!night) helpThePicnic();
    printf("PASS %s flight, seven safe areas, both grips, steering clearance %.1f pt\n",visit,clearance);
}

static DFTapTarget stageHold(int button,DFMenuItem *item) {
    for (int i=0;i<appleDisplay.count;i++) {
        const TouchRegion *r=appleDisplay.regions+i;
        if (r->target==TOUCH_ACTION && r->button==button) {
            assert(dfHostMenuItem(i,item));
            return dfHostTapTarget(i+1);
        }
    }
    abort();
}

static void stagePaper(const char *name,const char *phrase) {
    checkPanel(name);
    DFMenuItem sheet;
    assert(dfHostReadout(DFReading,&sheet) && strstr(sheet.name,phrase));
    int wheels=0;
    for (int i=0;i<appleDisplay.count;i++) {
        const TouchRegion *r=appleDisplay.regions+i;
        if (r->target!=TOUCH_STAGE_WHEEL) continue;
        ++wheels;
        DFMenuItem item;
        assert(dfHostMenuItem(i,&item) && item.status && strstr(item.status," to "));
        assert(item.selected==(r->value==g->green.row));
    }
    assert(wheels==(g->green.mode==STAGE_PIPES ? ELBOWS : 0));
}

static void stageSaved(void) {
    Save p;
    assert(load(0,&p)>0 && valid(&p));
    assert(p.curtain==g->p.curtain && p.xp==g->p.xp);
}

// Begin with a real visitor from the first night under the lake. The
// original journey chooses combat, so finish every catch by touch here.
static void stageShutters(void) {
    const char *paper[]={"first-catch","counterweight","two-reversals"};
    int xp=g->p.xp;
    for (int round=0;round<HOUSE_CATCHES;round++) {
        assert(g->page==PLAY && g->target==PROMPT_BOX);
        unsigned before=g->p.curtain;
        assert(houseRound(before)==round && !(before&(SHUNT_BITS|CUT_CHAINS)));
        activate(A);
        assert(g->page==GREEN_PAGE && g->green.mode==STAGE_PIPES && !g->green.row);
        activate(A);
        assert(g->green.message==1 && g->p.curtain==before && g->p.xp==xp);
        chooseRow(TOUCH_STAGE_WHEEL,ELBOWS-1,X);
        assert(wingSetting(g->p.curtain,ELBOWS-1)==1 && g->green.row==ELBOWS-1);
        stageSaved();
        stagePaper(paper[round],"Tap a wheel");
        DFMenuItem key;
        DFTapTarget held=stageHold(X,&key);
        activate(Y);
        assert(g->green.message==2 && !g->green.row);
        assert(!dfHostLift(held,key.x+key.w*.5,key.y+key.h*.5));
        assert(!wingSetting(g->p.curtain,0));
        held=stageHold(SELECT,&key);
        chooseRow(TOUCH_STAGE_WHEEL,1,X);
        assert(!dfHostLift(held,key.x+key.w*.5,key.y+key.h*.5));
        activate(SELECT);
        assert(g->p.curtain==before);
        stageSaved();
        int turns=0;
        while (stageHint(g->p.curtain)>=0) {
            int next=stageHint(g->p.curtain);
            int old=wingSetting(g->p.curtain,next);
            assert(++turns<=3*ELBOWS);
            activate(Y);
            assert(g->green.message==2 && g->green.row==next);
            if (turns&1) activate(X);
            else chooseRow(TOUCH_STAGE_WHEEL,next,X);
            assert(wingSetting(g->p.curtain,next)==((old+1)&3));
            if (turns==1) {
                unsigned saved=g->p.curtain;
                dfHostPause();
                dfHostResume();
                draw();
                assert(g->page==GREEN_PAGE && g->green.mode==STAGE_PIPES && g->p.curtain==saved);
                activate(B);
                assert(g->page==PLAY);
                draw();
                activate(A);
                assert(g->green.mode==STAGE_PIPES && g->p.curtain==saved);
            }
        }
        WaterPath path;
        stageWater(g->p.curtain,&path);
        assert(path.works && path.hot<0 && g->p.xp==xp);
        DFMenuItem story;
        assert(dfHostReadout(DFReading,&story) && strstr(story.name,"Water all the way!"));
        activate(A);
        xp+=25;
        assert(g->green.mode==STAGE_WIN && g->p.xp==xp);
        assert(g->p.curtain==(before|(LAMP_UP<<round)));
        stageSaved();
        if (round==2) stagePaper("the-actors-stair","The stair opens");
        activate(A);
        draw();
        assert(g->page==PLAY && g->p.xp==xp);
    }
    puts("PASS three shutters, failed flow, wheel hints, stale turns, reset, suspension, reload and 75 XP without combat");
}

static void theatreChecks(void) {
    if (g->target==PROMPT_BOX) return stageShutters();
    bool seat=g->target==FINAL_SEAT;
    assert(seat || g->target==FOOTLIGHTS);
    unsigned before=g->p.curtain;
    int mode=seat ? STAGE_CHAIR : STAGE_RULES;
    activate(A);
    assert(g->page==GREEN_PAGE && g->green.mode==mode && !g->green.row);
    if (!seat) {
        activate(Y);
        assert(g->green.message);
    }
    stagePaper(seat ? "the-last-seat" : "how-to-brace",seat ? "Reserved" : "Brace");
    DFMenuItem key;
    DFTapTarget held=stageHold(A,&key);
    chooseRow(TOUCH_ROW,1,0);
    assert(g->green.row==1 && g->green.mode==mode);
    double x=key.x+.5*key.w,y=key.y+.5*key.h;
    assert(dfHostHit(x,y)==held.hit && !dfHostLift(held,x,y));
    draw();
    assert(g->p.curtain==before && g->green.mode==mode);
    chooseRow(TOUCH_ROW,0,0);
    assert(!g->green.row);
    activate(B);
    draw();
    assert(g->page==PLAY && g->p.curtain==before);
    activate(A);
    assert(g->green.mode==mode && !g->green.row);
    if (seat) {
        activate(A);
        assert(g->green.mode==STAGE_BOW && g->p.curtain==(before|LAST_SEAT));
        stagePaper("waiting-for-rill","You turn the paper over");
        stageSaved();
        activate(A);
        assert(g->page==PLAY && g->p.curtain==(before|LAST_SEAT));
        puts("PASS last seat, preview, stale choice, leave, return, blank paper and saved decision");
    } else {
        chooseRow(TOUCH_ROW,1,0);
        activate(A);
        assert(g->green.mode==STAGE_FIGHT);
        activate(START);
        assert(g->green.mode==STAGE_STOP);
        activate(X);
        assert(g->page==PLAY && g->p.curtain==before);
        puts("PASS Rattlefin, fighting instructions, stale choice, combat, pause and safe retreat");
    }
}

// This earned checkpoint stands at the red door. A reload returns the
// Draught to its nest, so closing the door here should only test the latch.
static void corrieChecks(void) {
    const int id=HOLLOW_DOOR;
    assert(g->page==PLAY && g->p.area==DRAUGHTY_CORRIE && g->target==id);
    assert(!dfHostPlayState().settledHollow);
    const float yaw=g->p.yaw,pitch=g->pitch;
    const Point d=hollowProps[THE_DRAUGHT][0];
    DFControlPlan plan;
    ScenePoint finger={0};
    for (int lens=1;lens>=0;--lens) {
        g->opt.firstPerson=lens;
        g->p.yaw=lens ? atan2f(d.x-.55f-g->p.x,d.z+.7f-g->p.z) : yaw;
        g->pitch=lens ? .18f : pitch;
        updateCamera(g,true);
        for (int k=0;k<COUNT(handheldLayouts);k++) {
            const int *p=handheldLayouts[k];
            dfHostSetSurfaceSize(p[0],p[1],p[0]*p[6],p[1]*p[6],p[6],p[2],p[3],p[4],p[5]);
            DFControlSpace space={dfHostLayout(),p[2],p[4],p[0]-p[2]-p[3],p[1]-p[4]-p[5]};
            for (int left=0;left<2;left++) {
                plan=dfControlPreset(space,left!=0);
                dfHostSetControlFrames(&plan);
                draw();
                DFTouchLayout hud=dfHostLayout();
                assert(g->target==id && !g->hollow.door[0] && hud.target==id+1);
                finger=subjectPoint(&plan,id+1);
                if (!left && !k) saveFrame(lens ? "corrie-close" : "corrie-approach");
                // Pass through the middle of the opening, beside the swung leaf.
                Point gap;
                assert(dfWorldToHUD((V){d.x,1.6f,d.z},&gap));
                double x=hud.x+gap.x*hud.scale,y=hud.y+gap.z*hud.scale;
                assert(x>=0 && x<hud.screenWidth && y>=0 && y<hud.screenHeight);
                assert(dfWorldHit(g,hud.screenWidth,hud.screenHeight,x,y)!=id+1);
                assert(!dfHostSceneLift(finger.tap,x,y));
                assert(dfHostSceneLift(finger.tap,finger.x,finger.y));
                dfHostCancel();
                draw();
                assert(g->page==PLAY && !g->hollow.door[0] && dfHostLayout().target==id+1);
            }
        }
    }
    finger=subjectPoint(&plan,id+1);
    assert(dfHostSceneLift(finger.tap,finger.x,finger.y));
    draw();
    saveFrame("corrie-shut");
    int left=g->hollow.door[0];
    assert(left>=DOOR_SHUT-1 && left<=DOOR_SHUT);
    for (;left>0;--left) {
        assert(g->page==PLAY && g->target==id && g->hollow.door[0]==left);
        assert(!dfHostLayout().target && dfOfferedSite(g)==-1);
        assert(!dfHostSceneLift(finger.tap,finger.x,finger.y));
        for (int i=0;i<appleDisplay.count;i++) {
            const TouchRegion *r=appleDisplay.regions+i;
            assert(r->target!=TOUCH_ACTION || r->button!=A || strcmp(r->name,sites[id].name));
        }
        draw();
    }
    assert(!g->hollow.door[0] && dfHostLayout().target==id+1 && dfOfferedSite(g)==id);
    finger=subjectPoint(&plan,id+1);
    assert(dfHostSceneLift(finger.tap,finger.x,finger.y));
    draw();
    assert(g->hollow.door[0]>=DOOR_SHUT-1 && !dfHostLayout().target);
    puts("PASS red door in 28 views, open gap, cancel, full cooldown, no duplicate and fresh slam");
}

static DFControlPlan settledControls(DFControlSpace space,bool left,bool report) {
    DFPlayState state=dfHostPlayState();
    assert(state.settledHollow && state.tool==DFBladeTool);
    DFControlPlan profile=dfControlPreset(space,left);
    DFControlPlan visible=dfControlVisible(profile,space.hud,false);
    DFControlPlan quiet=visible;
    dfControlEquipment(&quiet,&state,false);
    // Count actual hit points on a one-point grid in the safe rectangle.
    if (report) {
        DFPlayState ready=state;
        ready.settledHollow=false;
        dfControlEquipment(&visible,&ready,false);
        int old=0,now=0,cells=0;
        for (double y=space.top+.5;y<space.top+space.height;y+=1)
            for (double x=space.left+.5;x<space.left+space.width;x+=1) {
                ++cells;
                old+=dfControlHit(&visible,x,y)>=0;
                now+=dfControlHit(&quiet,x,y)>=0;
            }
        printf("Hollow %d x %d grip %d, %d -> %d of %d (%.2f%% -> %.2f%%), Mend %d\n",
               (int)space.width,(int)space.height,left,old,now,cells,100.*old/cells,
               100.*now/cells,state.skill[DFCast]!=DFGuardNone);
        assert(old>now);
    }
    for (int gear=0;gear<2;++gear) {
        DFControlPlan base=dfControlVisible(profile,space.hud,gear);
        for (int tool=DFBladeTool;tool<=DFMaulTool;tool++) {
            for (int mend=0;mend<2;mend++) {
                DFPlayState p=state;
                p.tool=tool;
                p.skill[DFCast]=mend ? DFGuardHeal : DFGuardNone;
                DFControlPlan full=base,small=base;
                p.settledHollow=false;
                dfControlEquipment(&full,&p,gear);
                p.settledHollow=true;
                dfControlEquipment(&small,&p,gear);
                for (int i=0;i<DFControlCount;i++) {
                    DFControlFrame old=full.controls[i],now=small.controls[i];
                    bool away=!gear && (i==DFShoot || (i==DFDraw && tool!=DFBowTool) ||
                                       (i==DFCast && !mend));
                    if (away) {
                        assert(now.size==0);
                        if (old.size) assert(dfControlHit(&small,old.x,old.y)<0);
                    } else {
                        assert(now.x==old.x && now.y==old.y && now.size==old.size);
                    }
                }
                assert(small.controls[DFGuard].size && small.controls[DFAttack].size);
                assert(small.controls[DFGear].size && small.controls[DFUse].size);
                if (mend) {
                    DFControlFrame cast=small.controls[DFCast];
                    assert(cast.size && dfGuardAim(&small,&p,(DFGuardAim){0},cast.x,cast.y).skill==DFGuardHeal);
                }
                if (tool==DFBowTool) assert(small.controls[DFDraw].size);
            }
        }
    }
    return quiet;
}

static DFControlPlan findSurfaces(int hollow,const char *name,int item,bool paid) {
    int id=HOLLOW_FIND+hollow;
    int coins=g->p.gold,held=stock(&g->p,item);
    unsigned bit=(unsigned)TUCKED_AWAY<<hollow;
    DFControlPlan plan;
    ScenePoint finger={0};
    const float yaw=g->p.yaw,pitch=g->pitch;
    const V at=dfHollowFindAt(hollow);
    for (int lens=1;lens>=0;--lens) {
        g->opt.firstPerson=lens;
        g->p.yaw=lens ? atan2f(at.x-g->p.x,at.z-g->p.z) : yaw;
        g->pitch=lens ? .60f : pitch;
        updateCamera(g,true);
        for (int k=0;k<COUNT(handheldLayouts);k++) {
            const int *p=handheldLayouts[k];
            dfHostSetSurfaceSize(p[0],p[1],p[0]*p[6],p[1]*p[6],p[6],p[2],p[3],p[4],p[5]);
            DFControlSpace space={dfHostLayout(),p[2],p[4],p[0]-p[2]-p[3],p[1]-p[4]-p[5]};
            for (int left=0;left<2;left++) {
                plan=settledControls(space,left!=0,!paid && !lens && hollow==OLD_HARROW);
                dfHostSetControlFrames(&plan);
                draw();
                if (!paid && !left && !k) {
                    char shot[64];
                    snprintf(shot,sizeof shot,"%s%s",name,lens ? "-close" : "");
                    saveFrame(shot);
                }
                finger=subjectPoint(&plan,id+1);
                assert(dfHostSceneLift(finger.tap,finger.x,finger.y));
                dfHostCancel();
                draw();
                assert(g->page==PLAY && !!(g->p.thanks&bit)==paid && g->p.gold==coins && stock(&g->p,item)==held);
            }
        }
    }
    return plan;
}

static void hollowFindChecks(int hollow) {
    static const struct Find { const char *name; int money,item,count; } finds[HOLLOWS]={
        [OLD_HARROW]={"field-lunch",25,COMB,1},
        [THE_SPOUT]={"pool-wishes",30,SKY_GLASS,2},
        [THE_DRAUGHT]={"corrie-picnic",30,NECTAR,1},
        [TANGLE_HARP]={"harp-stool",35,SKY_GLASS,2}
    };
    const struct Find *find=&finds[hollow];
    const int id=HOLLOW_FIND+hollow;
    assert(g->p.area==nuisances[hollow].area && g->target==id);
    const int coins=g->p.gold,held=stock(&g->p,find->item);
    unsigned bit=(unsigned)TUCKED_AWAY<<hollow;
    assert(!(g->p.thanks&bit));
    DFControlPlan plan=findSurfaces(hollow,find->name,find->item,false);
    ScenePoint finger={0};
    // Force each failure in isolation on this disposable visitor.
    // A closed pack or a full purse must leave the picture intact.
    for (int trial=0;trial<4;trial++) {
        int carry=trial==0 ? 100-find->count : held;
        int money=trial==1 ? MAX_COINS-find->money+1 : coins;
        if (trial<3) {
            assert(changeStock(&g->p,find->item,carry-stock(&g->p,find->item)));
            g->p.gold=money;
        }
        finger=subjectPoint(&plan,id+1);
        assert(dfHostSceneLift(finger.tap,finger.x,finger.y));
        draw();
        assert(g->page==TALK && g->dialog==id && !dfHostSceneCount());
        assert(!dfHostSceneLift(finger.tap,finger.x,finger.y));
        bool paid=trial>=2;
        assert(!!(g->p.thanks&bit)==paid);
        assert(g->p.gold==money+paid*find->money && stock(&g->p,find->item)==carry+paid*find->count);
        float prior=dfFindOpening(g);
        assert(prior==(trial==3));
        for (int i=0;i<32;++i) {
            draw();
            float open=dfFindOpening(g);
            if (trial==2) assert(open>prior && open<=1);
            else assert(open==prior);
            prior=open;
        }
        assert(prior==paid);
        activate(A);
        draw();
        assert(g->page==PLAY && g->target==id && dfFindOpening(g)==paid);
    }
    dfMotionClearAction();
    draw();
    assert(dfFindOpening(g)==1 && (g->p.thanks&bit));
    findSurfaces(hollow,find->name,find->item,true);
    char name[64];
    snprintf(name,sizeof name,"%s-empty",find->name);
    saveFrame(name);
    assert(g->p.gold==coins+find->money && stock(&g->p,find->item)==held+find->count);
    // The front face of the fully raised lid is above the base. Aim
    // over the rim and either side from the actual pickup position.
    if (hollow==THE_DRAUGHT || hollow==TANGLE_HARP) {
        const V at=dfHollowFindAt(hollow);
        g->opt.firstPerson=true;
        g->p.yaw=atan2f(at.x-g->p.x,at.z-g->p.z);
        g->pitch=.382f;
        updateCamera(g,true);
        draw();
        const DFTouchLayout hud=dfHostLayout();
        V raised=hollow==TANGLE_HARP ? (V){11.681f,1.073f,13.74f} :
                                       (V){-11.4f,.617f,12.824f};
        Point over;
        assert(dfWorldToHUD(raised,&over));
        double x=hud.x+over.x*hud.scale,y=hud.y+over.z*hud.scale;
        assert(dfWorldHit(g,hud.screenWidth,hud.screenHeight,x,y)==id+1);
        for (int n=-1;n<=1;++n) {
            V beside={raised.x+.78f*n,raised.y+(n ? 0 : .523f),raised.z};
            assert(dfWorldToHUD(beside,&over));
            x=hud.x+over.x*hud.scale;
            y=hud.y+over.z*hud.scale;
            assert(x>=0 && x<hud.screenWidth && y>=0 && y<hud.screenHeight);
            assert(dfWorldHit(g,hud.screenWidth,hud.screenHeight,x,y)!=id+1);
        }
    }
    printf("PASS %s, 28 views before and after, cancellation, full purse and bag, reward %d + %d coins once, revisit\n",
           find->name,find->count,find->money);
}

// A real hunt save after the parry and before collecting the money.
// Only the two inventory ceilings and alternate lenses are staged.
static void riverChestChecks(void) {
    assert(g->p.area==FIELD && g->target==CHEST && (g->p.cleared&1));
    assert(!(g->p.flags&FOUND) && solid(FIELD,sites[CHEST].x,sites[CHEST].z,.1f));
    int tea=g->p.tea, coins=g->p.gold, xp=g->p.xp;
    DFControlPlan plan;
    ScenePoint finger={0};
    for (int lens=1; lens>=0; --lens) {
        g->opt.firstPerson=lens;
        g->p.yaw=-.22f;
        g->pitch=lens ? .65f : .35f;
        updateCamera(g,true);
        for (int k=0;k<COUNT(handheldLayouts);++k) {
            const int *p=handheldLayouts[k];
            dfHostSetSurfaceSize(p[0],p[1],p[0]*p[6],p[1]*p[6],p[6],p[2],p[3],p[4],p[5]);
            DFControlSpace space={dfHostLayout(),p[2],p[4],p[0]-p[2]-p[3],p[1]-p[4]-p[5]};
            for (int left=0;left<2;left++) {
                plan=dfControlPreset(space,left!=0);
                dfHostSetControlFrames(&plan);
                draw();
                assert(g->target==CHEST && !dfRiverOpening(g));
                finger=subjectPoint(&plan,CHEST+1);
                if (!k && !left) saveFrame(lens ? "river-hand" : "river-bank");
                assert(!dfHostSceneLift(finger.tap,-1,finger.y));
                assert(dfHostSceneLift(finger.tap,finger.x,finger.y));
                dfHostCancel();
                draw();
                assert(g->page==PLAY && g->target==CHEST && !dfRiverOpening(g));
                assert(g->p.tea==tea && g->p.gold==coins && g->p.xp==xp);
            }
        }
    }
    for (int limit=0;limit<3;++limit) {
        g->p.tea=limit==0 ? 98 : tea;
        g->p.gold=limit==1 ? MAX_COINS-11 : coins;
        int cups=g->p.tea, purse=g->p.gold;
        finger=subjectPoint(&plan,CHEST+1);
        assert(dfHostSceneLift(finger.tap,finger.x,finger.y));
        draw();
        assert(g->page==TALK && g->dialog==CHEST && !dfHostSceneCount());
        assert(!dfHostSceneLift(finger.tap,finger.x,finger.y));
        if (limit<2) {
            assert(!dfRiverOpening(g) && !(g->p.flags&FOUND));
            assert(g->p.tea==cups && g->p.gold==purse && g->p.xp==xp);
            for (int i=0;i<24;++i) draw();
            activate(A);
            draw();
            assert(g->page==PLAY && g->target==CHEST);
        }
    }
    assert(g->p.flags&FOUND);
    assert(g->p.tea==tea+2 && g->p.gold==coins+12 && g->p.xp==xp+10);
    float old=dfRiverOpening(g);
    assert(!old);
    for (int i=1;i<=32;++i) {
        draw();
        float angle=dfRiverOpening(g);
        assert(angle>old && angle<=1);
        old=angle;
        if (i==16) saveFrame("river-roll");
    }
    assert(old==1);
    activate(A);
    assert(g->page==PLAY);
    int shown=0;
    for (int i=0;i<appleDisplay.count;i++) {
        const TouchRegion *r=appleDisplay.regions+i;
        if (r->target==TOUCH_ACTION && r->button==A && !strcmp(r->name,sites[CHEST].name)) ++shown;
    }
    assert(dfHostSceneHit(finger.x,finger.y).subject!=CHEST+1);
    assert(!dfHostSceneLift(finger.tap,finger.x,finger.y));
    assert(!shown && !dfHostLayout().target);
    draw();
    saveFrame("river-note");
    assert(g->page==PLAY && g->target!=CHEST && dfRiverOpening(g)==1);
    assert(!dfHostSceneLift(finger.tap,finger.x,finger.y));
    assert(dfHostSceneHit(finger.x,finger.y).subject!=CHEST+1);
    assert(solid(FIELD,sites[CHEST].x,sites[CHEST].z,.1f));
    dfMotionClearAction();
    draw();
    assert(dfRiverOpening(g)==1 && g->p.tea==tea+2 && g->p.gold==coins+12 && g->p.xp==xp+10);
    puts("PASS river chest, 28 views, canceled lifts, full bag and purse, one reward, note and solid");
}

// This visitor crossed Windmere and found all three clues. Start the
// first rush down the center, turn around its flank, then lead the next
// one straight into the western rick. Feed only movement and look input.
static void bucketChecks(void) {
    const int id=HOLLOW_REST+THE_SPOUT;
    const Enemy *e=g->enemy+HOLLOW_FOES+THE_SPOUT;
    const Encounter *home=encounters+HOLLOW_FOES+THE_SPOUT;
    assert(g->p.area==DRIPPING_POOL && settledIt(&g->p,THE_SPOUT) && !e->hp && !e->fading);
    int gold=g->p.gold,hp=g->p.hp;
    DFControlPlan plan={0};
    ScenePoint hit={0};
    float pitch=g->pitch;
    for (int lens=1;lens>=0;lens--) {
        g->opt.firstPerson=lens;
        g->pitch=lens ? .21f : pitch;
        updateCamera(g,true);
        for (int k=0;k<COUNT(handheldLayouts);k++) {
            const int *p=handheldLayouts[k];
            dfHostSetSurfaceSize(p[0],p[1],p[0]*p[6],p[1]*p[6],p[6],p[2],p[3],p[4],p[5]);
            DFControlSpace space={dfHostLayout(),p[2],p[4],p[0]-p[2]-p[3],p[1]-p[4]-p[5]};
            for (int left=0;left<2;left++) {
                plan=settledControls(space,left!=0,false);
                dfHostSetControlFrames(&plan);
                draw();
                assert(dfOfferedSite(g)==id);
                hit=subjectPoint(&plan,id+1);
                if (!left && !k) saveFrame(lens ? "bucket-close" : "bucket-approach");
                assert(dfHostSceneLift(hit.tap,hit.x,hit.y));
                dfHostCancel();
                draw();
                assert(g->page==PLAY && g->p.hp==hp && g->p.gold==gold);
            }
        }
    }
    dfHostSetSurfaceSize(640,440,960,660,1.5,0,0,0,0);
    plan=settledControls((DFControlSpace){dfHostLayout(),0,0,640,440},false,false);
    dfHostSetControlFrames(&plan);
    draw();
    saveFrame("bucket");
    int sent=0;
    for (int tick=0;tick<500;tick++) {
        draw();
        DFTouchLayout hud=dfHostLayout();
        Point v;
        assert(dfWorldToHUD((V){home->x,.502f,home->z-1.5f},&v));
        double x=hud.x+v.x*hud.scale,y=hud.y+v.z*hud.scale;
        int subject=dfWorldHit(g,640,440,x,y);
        if (subject!=id+1) fprintf(stderr,"Missing bucket %d xy %.1f %.1f got %d\n",tick,x,y,subject);
        assert(subject==id+1);
        hit=subjectPoint(&plan,id+1);
        if (dfSpoutTrace.spill>.5f) {
            if (!sent) saveFrame("bucket-pour");
            sent++;
        }
    }
    assert(sent);
    assert(dfHostSceneLift(hit.tap,hit.x,hit.y));
    draw();
    assert(g->page==TALK && g->dialog==id && g->p.hp==hp && g->p.gold==gold);
    saveFrame("bucket-read");
    for (int tick=0;tick<500;tick++) {
        draw();
        assert(g->page==TALK);
        if (dfSpoutTrace.tip>.84f && dfSpoutTrace.tip<.891f && dfSpoutTrace.spill)
            saveFrame("bucket-tilt");
    }
    printf("PASS bucket in 28 views, 500 projected hits and a full cycle in the reply, %d spills\n",sent);
}

// An optional stream for inspecting the warning, contact and recovery
// at full speed. Only the disposable Mac scene runner opens this pipe.
static void sceneFilm(const char *option,int tick,int length) {
    static FILE *movie;
    static unsigned char *pixels;
    const size_t bytes=960*660*4;
    if (tick==0 && getenv(option)) {
        movie=fdopen(3,"wb");
        pixels=malloc(bytes);
        assert(movie && pixels);
    }
    if (!movie) return;
    assert(dfMetalReadBGRA(pixels,960,660));
    assert(fwrite(pixels,1,bytes,movie)==bytes);
    if (tick+1==length) {
        assert(!fclose(movie));
        free(pixels);
        movie=NULL;
        pixels=NULL;
    }
}

// Walk from the return path to the camp without spending a reward.
// Hit the shade itself, leave the text and walk back to the wicket.
static void restAtLamp(int k,const DFControlPlan *plan) {
    int id=HOLLOW_LAMP+k,steps=0;
    Site s=sites[id];
    float yaw=g->p.yaw,pitch=g->pitch;
    g->p.yaw=atan2f(s.x+1.08f-g->p.x,s.z-.8f-g->p.z);
    updateCamera(g,true);
    for (;g->target!=id && steps<50;steps++) {
        dfTouchSetMove(0,.75f);
        draw();
    }
    dfTouchSetMove(0,0);
    draw();
    assert(g->target==id && dfLampCoverage==16);
    ScenePoint post=subjectPoint(plan,id+1);
    assert(dfHostSceneLift(post.tap,post.x,post.y));
    dfHostCancel();
    draw();
    assert(g->page==PLAY);
    char name[36];
    snprintf(name,sizeof name,"rest-%d",k);
    saveFrame(name);
    DFTouchLayout hud=dfHostLayout();
    Point pos;
    assert(dfWorldToHUD((V){s.x+1.08f,2.36f,s.z-.8f},&pos));
    double x=hud.x+pos.x*hud.scale,y=hud.y+pos.z*hud.scale;
    DFSceneTarget tap=dfHostSceneHit(x,y);
    if (tap.subject!=id+1) fprintf(stderr,"Lamp %.1f %.1f subject %d, %.3f %.3f yaw %.3f\n",x,y,tap.subject,g->p.x,g->p.z,g->p.yaw);
    assert(tap.subject==id+1 && dfHostSceneLift(tap,x,y));
    draw();
    assert(g->page==TALK && g->dialog==id && g->p.hp==100 && g->mana==100 && g->energy==100);
    activate(A);
    assert(g->page==PLAY);
    // The post no longer owns the action once the traveler returns.
    g->p.yaw=atan2f(-g->p.x,-13.8f-g->p.z);
    updateCamera(g,true);
    for (int i=0;g->target!=HOLLOW_OUT+k && i<50;i++) {
        dfTouchSetMove(0,.75f);
        draw();
    }
    dfTouchSetMove(0,0);
    g->p.yaw=yaw;
    g->pitch=pitch;
    updateCamera(g,true);
    draw();
    assert(g->target==HOLLOW_OUT+k && !dfHostSceneLift(tap,x,y));
}

// Replay a saved approach, circle the traveler and turn to walk back out.
static void wayBackChecks(int k) {
    assert(hollowOf(g->p.area)==k && g->p.z<-11 && !g->opt.firstPerson);
    dfHostSetSurfaceSize(640,440,960,660,1.5,0,0,0,0);
    DFControlPlan plan=dfControlVisible(dfControlPreset((DFControlSpace){dfHostLayout(),0,0,640,440},false),dfHostLayout(),false);
    dfHostSetControlFrames(&plan);
    V prev={0};
    float worst=0;
    int when=0,partial=0,change=0,level=0,lamps=0;
    for (int j=0;j<240;j++) {
        float turn=j<10 ? 0 : j<50 ? -.025f : j<130 ? .025f : j<170 ? -.025f :
                   j<230 ? PI/60 : 0;
        dfTouchAddLook(turn/(.016f+.006f*g->opt.speed),0);
        draw();
        assert(g->page==PLAY);
        sceneFilm("DF_WAYBACK_FILM",j,240);
        float delta=hypotf(dist(prev.x-eye.x,prev.z-eye.z),prev.y-eye.y);
        if (j && delta>worst) { worst=delta; when=j; }
        if (j<170) assert(delta<=.117f || !j);
        if (!dfLampCoverage) ++lamps;
        int c=dfBackCoverage,d=abs(c-level);
        if (!j || j==89 || j==169) assert(c==0);
        if (c>0 && c<16) ++partial;
        if (d>change) change=d;
        level=c;
        assert(g->target<0);
        prev=eye;
        if (j==0 || j==30 || j==90 || j==135 || j==239) {
            char name[40];
            snprintf(name,sizeof name,"back-%d-%d",k,j);
            saveFrame(name);
        }
        if (getenv("DF_WAYBACK_FILM")) printf("eye %d %.5f %.5f %.5f %.5f %.5f %d\n",j,eye.x,eye.y,eye.z,g->p.yaw,g->pitch,dfBackCoverage);
    }
    assert(lamps>0 && partial>=40 && change<=4 && worst<.237f && level==16);
    int steps=0;
    while (g->target!=HOLLOW_OUT+k && steps++<48) {
        dfTouchSetMove(0,.7f);
        draw();
    }
    dfTouchSetMove(0,0);
    draw();
    const int id=HOLLOW_OUT+k;
    assert(g->target==id && steps>0 && steps<48);
    int gold=g->p.gold;
    restAtLamp(k,&plan);
    int hp=g->p.hp;
    float pitch=g->pitch,yaw=g->p.yaw;
    ScenePoint hit={0};
    int views=0;
    for (int lens=1;lens>=0;lens--) {
        g->opt.firstPerson=lens;
        g->pitch=lens ? .105f : pitch;
        updateCamera(g,true);
        for (int i=0;i<COUNT(handheldLayouts);i++) {
            const int *p=handheldLayouts[i];
            dfHostSetSurfaceSize(p[0],p[1],p[0]*p[6],p[1]*p[6],p[6],p[2],p[3],p[4],p[5]);
            DFControlSpace space={dfHostLayout(),p[2],p[4],p[0]-p[2]-p[3],p[1]-p[4]-p[5]};
            for (int left=0;left<2;left++) {
                plan=dfControlPreset(space,left!=0);
                dfHostSetControlFrames(&plan);
                draw();
                assert(g->target==id && dfBackCoverage==16);
                hit=subjectPoint(&plan,id+1);
                DFTouchLayout hud=dfHostLayout();
                // At this approach the ponytail covers the left jamb
                // on the right-handed grip. Test above it on both grips.
                for (int n=-1;n<=2;n++) {
                    V mark={n<2 ? 1.31f*n : 1.31f,n==2 ? 2.022f : n ? 1.24f : 2.32f,-17.7f};
                    Point v;
                    assert(dfWorldToHUD(mark,&v));
                    double x=hud.x+v.x*hud.scale,y=hud.y+v.z*hud.scale;
                    int subject=dfWorldHit(g,hud.screenWidth,hud.screenHeight,x,y);
                    bool covered=!lens && !left && n==1;
                    assert(subject==(covered ? 0 : id+1));
                }
                Point outside;
                assert(dfWorldToHUD((V){-2.01f,.88f,-17.7f},&outside));
                assert(dfWorldHit(g,hud.screenWidth,hud.screenHeight,
                                  hud.x+outside.x*hud.scale,hud.y+outside.z*hud.scale)!=id+1);
                if (!i && !left) {
                    char name[40];
                    snprintf(name,sizeof name,"gate-%d-%s",k,lens ? "near" : "far");
                    saveFrame(name);
                }
                assert(dfHostSceneLift(hit.tap,hit.x,hit.y));
                dfHostCancel();
                draw();
                assert(g->page==PLAY && g->target==id && hollowOf(g->p.area)==k);
                ++views;
            }
        }
    }
    // Facing into the hollow, the exit is still in reach. It must
    // offer a prompt, never a tap through an invisible door.
    g->p.yaw=0;
    updateCamera(g,true);
    draw();
    assert(g->target==id && dfHostLayout().target==id+1 && dfBackCoverage==0);
    assert(!dfHostSceneLift(hit.tap,hit.x,hit.y));
    g->p.yaw=yaw;
    updateCamera(g,true);
    draw();
    hit=subjectPoint(&plan,id+1);
    assert(dfHostSceneLift(hit.tap,hit.x,hit.y));
    draw();
    assert(g->page==PLAY && g->p.area==sites[HOLLOW_GATE+k].area);
    assert(g->p.gold==gold && g->p.hp==hp);
    printf("PASS %s, %d steps, %d views, camera %.4f m at %d, %d partial frames, largest fade step %d\n",
           sites[id].name,steps,views,worst,when,partial,change);
}

// Use a real saved game after Cress's lesson. Check through the
// input adapter and normal step so that a Guide tap can't spend mana.
static void growingChecks(void) {
    assert(g->page==PLAY && (g->p.school&(BED_LESSON|ROOT_REACH))==BED_LESSON);
    assert(g->p.area==FIELD && g->mana>=ROOT_COST && !g->magic.roots);
    dfHostSetSurfaceSize(678,466,1017,699,1.5,84,0,0,34);
    DFPlayState state=dfHostPlayState();
    assert(state.skill[DFDodge]==DFGuardGrow && !state.bowDrop);
    static Game actor;
    for (int right=0;right<=1;right++) {
        DFControlSpace space={dfHostLayout(),84,0,594,432};
        DFControlPlan plan=dfControlVisible(dfControlPreset(space,right),space.hud,false);
        dfControlEquipment(&plan,&state,false);
        DFControlFrame guard=plan.controls[DFGuard],leaf=plan.controls[DFDodge];
        assert(leaf.size>=44 && guard.size>=44);
        DFGuardAim aim=dfGuardAim(&plan,&state,(DFGuardAim){0},leaf.x,leaf.y);
        assert(aim.skill==DFGuardGrow && dfGuardButton(aim.skill)==WONDER);
        assert(!dfGuardAim(&plan,&state,aim,guard.x,guard.y).skill);
        DFPlayState changed=state;
        changed.skill[DFDodge]=DFGuardNone;
        DFGuardAim expired=dfGuardAim(&plan,&changed,aim,leaf.x,leaf.y);
        assert(expired.expired && !dfGuardAim(&plan,&state,expired,leaf.x,leaf.y).skill);
        enum { GuideHeld, GuideTap, Slide, SecondFinger, Direct, Controller,
               Off, Cancel, Lost, Change, Cases };
        for (int how=0;how<Cases;how++) {
            dfInputInit();
            actor=*g;
            if (how==Controller) {
                dfInputSetControllerActive(1);
                dfInputSetHeld(L,DF_SOURCE_CONTROLLER);
            } else if (how!=Direct) dfTouchSetHeld(L);
            // Check fingers arriving together and a Guide tap over a held Guard.
            if (how!=GuideHeld)
                for (int i=0;i<24;i++) step(&actor,dfInputBuild(&actor,1));
            assert(actor.page==PLAY && !actor.magic.roots);
            float mana=actor.mana;
            if (how==GuideHeld) dfTouchSetHeld(L|WONDER);
            else if (how==GuideTap) dfTouchTap(WONDER);
            else if (how==Direct) dfTouchTap(L|WONDER);
            else if (how==Controller) dfInputSetHeld(L|WONDER,DF_SOURCE_CONTROLLER);
            else {
                if (how!=Off) dfTouchGuardRelease(dfGuardButton(aim.skill));
                if (how==Cancel) dfTouchCancel();
                if (how==Lost) dfInputFocusLost();
                if (how==Change) dfInputContextChanged();
                if (how!=SecondFinger) dfTouchSetHeld(0);
            }
            Cmd release=dfInputBuild(&actor,1);
            step(&actor,release);
            assert(!actor.dodge);
            if (how==GuideHeld || how==GuideTap) {
                assert(!(release.held&L) && actor.page==WHAT_NEXT);
                assert(!actor.magic.roots && actor.mana==mana);
            } else if (how>=Off) {
                assert(!release.held && !release.hit && actor.page==PLAY);
                assert(!actor.magic.roots && actor.mana==mana);
            } else {
                assert((release.held&(L|WONDER))==(L|WONDER) && (release.hit&WONDER));
                assert(actor.page==PLAY && actor.magic.roots==ROOT_TIME-1 && actor.magic.shelter);
                assert(actor.mana>=mana-ROOT_COST && actor.mana<mana-ROOT_COST+1);
                Cmd next=dfInputBuild(&actor,1);
                assert(!next.hit && (how!=SecondFinger || next.held==L));
                step(&actor,next);
                assert(actor.magic.roots==ROOT_TIME-2 && actor.mana>=mana-ROOT_COST);
            }
        }
    }
    dfInputInit();
    char copy[128];
    touchWording("Hold L1 and click either stick here.",copy,sizeof copy);
    assert(!strcmp(copy,"Hold Guard here, slide to Grow and lift."));
    touchWording("Find the pip with A first",copy,sizeof copy);
    assert(!strcmp(copy,"Tap the pip first"));
    // When the traveler stops for a few minutes, the separate What
    // next? suggestion arrives through navigation after dfInputBuild.
    for (int i=0;i<190*60 && !g->welcome.offer;i++)
        step(g,(Cmd){0});
    assert(g->page==PLAY && g->welcome.offer && g->target<0 && !g->notice);
    dfTouchSetHeld(L);
    for (int i=0;i<20;i++) draw();
    float before=g->mana;
    activate(WONDER);
    dfTouchSetHeld(0);
    assert(g->page==WHAT_NEXT && !g->magic.roots && g->mana==before);
    printf("PASS Cress, both grips, Guide, Grow, Shelter and cancellation\n");
}

static void fieldSlide(const DFControlPlan *plan,int slot,int skill) {
    dfTouchSetHeld(L);
    for (int j=0;j<22;j++) draw();
    DFPlayState state=dfHostPlayState();
    DFControlFrame f=plan->controls[slot];
    DFGuardAim aim=dfGuardAim(plan,&state,(DFGuardAim){0},f.x,f.y);
    assert(aim.skill==skill);
    dfTouchGuardRelease(dfGuardButton(aim.skill));
    dfTouchSetHeld(0);
    for (int j=0;j<30;j++) draw();
    assert(g->page==PLAY && !g->dodge && !g->y);
}

static DFControlPlan fieldControls(bool right) {
    dfHostSetSurfaceSize(678,466,1017,699,1.5,84,0,0,34);
    DFControlSpace space={dfHostLayout(),84,0,594,432};
    DFControlPlan plan=dfControlVisible(dfControlPreset(space,right),space.hud,false);
    DFPlayState start=dfHostPlayState();
    dfControlEquipment(&plan,&start,false);
    dfHostSetControlFrames(&plan);
    draw();
    return plan;
}

// The Big Dim shares a room with several smaller attackers.
// Test every offered takeoff on copies of the live encounter.
static float tryLeap(void) {
    static Game leap;
    leap=*g;
    const Enemy *boss=leap.enemy+BIG_DIM_FOE;
    float mana=leap.mana;
    for (int k=1;k<=40;k++) {
        step(&leap,k==1 ? (Cmd){.held=L|Y,.hit=Y} : (Cmd){0});
        assert(!leap.fight.glow && leap.mana==mana);
        if (boss->hitWave) {
            assert(leap.y>=.35f);
            return leap.y;
        }
    }
    abort();
}

static void waveChecks(int hz) {
    assert(g->p.area==UNLIT_ROOMS && (g->p.deep&KNOWS_GLOW));
    DFControlPlan plan=fieldControls(hz==120);
    DFControlFrame jump=plan.controls[DFJump];
    const Enemy *e=&g->enemy[BIG_DIM_FOE];
    DFGuardAim aim={0};
    bool stood=false,lit=false,warning=false,leaping=false,crossed=false;
    int offers=0,focus=0;
    int held[2]={0},longest[2]={0},floating[2]={0};
    double x=0,y=0;
    float low=2,mana=g->mana;
    dfTouchSetHeld(SPRINT);
    for (int i=0;i<1300;i++) {
        if (!stood) {
            float dx=-g->p.x,dz=9.f-g->p.z,d=hypotf(dx,dz);
            if (dist(g->p.x-e->x,g->p.z-e->z)<4.8f || d<.28f) {
                stood=true;
                dfTouchSetMove(0,0);
                dfTouchSetHeld(L);
            } else {
                float yaw=g->p.yaw;
                dfTouchSetMove((cosf(yaw)*dx-sinf(yaw)*dz)/d,(sinf(yaw)*dx+cosf(yaw)*dz)/d);
            }
        }
        memset(dfUnlitTrace,0,sizeof dfUnlitTrace);
        frameAt(warning ? 1./hz : 1./60);
        assert(g->page==PLAY && g->p.area==UNLIT_ROOMS);
        // This approach used to freeze both attackers in midair for
        // over a second. Follow the actual mesh through the long hold.
        if (hz==60) for (int j=0;j<2;j++) {
            int k=3+j;
            const Enemy *foe=&g->enemy[DEEP_FOES+k];
            const DFUnlitTrace *tr=dfUnlitTrace+k;
            bool still=tr->faces && !foe->fading && foe->speed==0;
            held[j]=still ? held[j]+1 : 0;
            if (held[j]>longest[j]) longest[j]=held[j];
            floating[j]=still && tr->lift>0 ? floating[j]+1 : 0;
            assert(floating[j]<=20);
        }
        if (!stood) continue;
        DFPlayState state=dfHostPlayState();
        aim=dfGuardAim(&plan,&state,aim,jump.x,jump.y);
        if (aim.skill==DFGuardGlow) lit=true;
        if (e->pulse && (e->wind || e->wave)) {
            assert(!state.skill[DFJump] && !glowAvailable(g) && !g->fight.glow);
            if (!warning) {
                assert(lit && aim.expired && !aim.skill);
                if (hz==60) saveFrame("dim-warning");
                warning=true;
            }
            for (int k=0;k<appleDisplay.count;k++) {
                TouchRegion r=appleDisplay.regions[k];
                assert(strcmp(r.name,"Glow"));
                if (strcmp(r.name,"Jump the wave!")) continue;
                DFMenuItem item;
                assert(dfHostMenuItem(k,&item));
                double cx=item.x+item.w*.5,cy=item.y+item.h*.5;
                assert(item.w>=44 && item.h>=44 && dfHostPress(cx,cy)==Y);
                assert(dfControlHit(&plan,cx,cy)<0);
                if (!offers) { x=cx; y=cy; }
                assert(cx==x && cy==y);
                if (leaping) {
                    assert(!g->y && !e->hitWave); // A second frame before the next tick.
                    continue;
                }
                focus|=frameOpponent(g)==BIG_DIM_FOE ? 1 : 2;
                low=fminf(low,tryLeap());
                offers++;
                if (e->wave && e->wave<=17) {
                    if (hz==60) saveFrame("dim-takeoff");
                    dfTouchSetHeld(L|dfHostPress(cx,cy));
                    leaping=true;
                }
            }
            if (e->wave && e->hitWave) assert(!dfHostHit(x,y));
            if (leaping && g->y) dfTouchSetHeld(0);
            if (!crossed && e->hitWave) {
                assert(leaping && g->y>=.35f && g->mana==mana);
                if (hz==60) saveFrame("dim-jump");
                crossed=true;
            }
        } else if (crossed && !g->y) {
            assert(g->mana==mana && state.skill[DFJump]==DFGuardGlow && !aim.skill && aim.expired);
            printf("Big Dim at %d Hz, %d frames, focus %d, clearance %.3f m, mana %.2f\n",
                   hz,offers,focus,low,g->mana);
            fflush(stdout);
            if (hz==60) {
                printf("Stopped dimling and snuffer, %d and %d steps\n",longest[0],longest[1]);
                fflush(stdout);
                assert(longest[0]>=60 && longest[1]>=120);
            }
            assert(offers>=8 && focus==3);
            puts("PASS same Jump target across focus, wave cleared and Glow disarmed until lift");
            return;
        }
    }
    abort();
}

static void valveChecks(bool lightFirst) {
    assert(g->page==PLAY && g->target==STEAM_VALVE && !(g->p.school&VALVE_GLASS));
    int glass=stock(&g->p,SKY_GLASS);
    DFControlPlan plan=fieldControls(lightFirst);
    if (lightFirst) fieldSlide(&plan,DFJump,DFGuardGlow);
    fieldSlide(&plan,DFUse,DFGuardFrost);
    assert(!dfHostPlayState().skill[DFUse]);
    if (!lightFirst) {
        assert(g->magic.vent>0);
        fieldSlide(&plan,DFJump,DFGuardGlow);
    }
    assert(g->magic.vent==VENT_LIT && g->magic.beacon);
    saveFrame(lightFirst ? "lit-valve" : "valve");
    dfTouchTap(A);
    draw();
    assert(g->page==TALK && (g->p.school&VALVE_GLASS));
    assert(stock(&g->p,SKY_GLASS)==glass+1);
    Save saved;
    assert(load(0,&saved)>0 && valid(&saved) && (saved.school&VALVE_GLASS));
    assert(stock(&saved,SKY_GLASS)==glass+1);
    printf("PASS Emberfall, %s, light in the ice and one saved Sky glass\n",
           lightFirst ? "Glow then Frost" : "Frost then Glow");
}

// Cinder has found the pip. Use the two actual field gestures in
// sequence. Asking for roots too early must leave the pip and mana alone.
static void pipChecks(void) {
    assert(g->page==PLAY && g->target==APPLE_PIP && !(g->p.school&APPLE_TREE));
    assert(g->p.school&FOUND_PIP);
    DFControlPlan plan=fieldControls(false);
    saveFrame("pip");
    float mana=g->mana;
    for (int i=0;i<3;i++) {
        if (i==1) fieldSlide(&plan,DFJump,DFGuardGlow);
        else fieldSlide(&plan,DFDodge,DFGuardGrow);
        if (!i) {
            assert(g->mana==mana && !g->magic.roots && !(g->p.school&APPLE_TREE));
        } else if (i==1) {
            assert(g->magic.beacon && !g->magic.roots && !(g->p.school&APPLE_TREE));
            assert(!dfHostPlayState().skill[DFJump]);
            saveFrame("pip-light");
        } else {
            assert(g->magic.roots && (g->p.school&APPLE_TREE));
            saveFrame("pip-tree");
        }
    }
    Save saved;
    assert(load(0,&saved)>0 && valid(&saved) && (saved.school&APPLE_TREE));
    puts("PASS Windmere pip, early Grow, Glow, Grow, apple tree in save");
}

static void pumpChecks(bool ice) {
    const Enemy *e=g->enemy+HOLLOW_FOES+THE_SPOUT;
    assert(g->p.area==DRIPPING_POOL && g->p.z<-11 && e->hp>0);
    dfHostSetSurfaceSize(640,440,960,660,1.5,0,0,0,0);
    DFControlPlan plan=dfControlVisible(dfControlPreset((DFControlSpace){dfHostLayout(),0,0,640,440},false),dfHostLayout(),false);
    dfHostSetControlFrames(&plan);
    int planted=0,cold=0,stopped=0,warnings=0,release=0,volley=0;
    float worst=0;
    int startingHP=g->p.hp;
    for (int j=0;j<(ice ? 465 : 920);j++) {
        if (g->p.z<-2.6f) dfTouchSetMove(-sinf(g->p.yaw),cosf(g->p.yaw));
        else dfTouchSetMove(0,0);
        if (ice && j==129) dfTouchSetHeld(L);
        if (ice && j==143) {
            DFPlayState state=dfHostPlayState();
            DFControlFrame cast=plan.controls[DFUse];
            DFGuardAim aim=dfGuardAim(&plan,&state,(DFGuardAim){0},cast.x,cast.y);
            assert(aim.skill==DFGuardFrost);
            dfTouchGuardRelease(dfGuardButton(aim.skill));
            dfTouchSetHeld(0);
        }
        int wind=e->wind,attacks=e->attacks;
        dfSpoutTrace=(DFSpoutTrace){0};
        draw();
        assert(g->page==PLAY && !dfHostPlayState().settledHollow);
        if (!ice) sceneFilm("DF_PRESSURE_FILM",j,528);
        DFSpoutTrace p=dfSpoutTrace;
        if (!j) {
            saveFrame("pump-arrival");
            printf("Pump entrance at %.3f %.3f %.3f\n",eye.x,eye.y,eye.z);
        }
        if (j<67) continue;
        assert(p.faces>1800 && !p.bucket && !p.sleep && p.shoe.y>=0);
        float grip=hypotf(dist(p.grip.x-p.pivot.x,p.grip.z-p.pivot.z),p.grip.y-p.pivot.y);
        worst=fmaxf(worst,fabsf(grip-hypotf(.502f,.841f)));
        if (e->speed>.02f) stopped=0;
        else if (++stopped>=23) {
            assert(p.shoe.y==0 && p.shadow.x==p.shoe.x && p.shadow.z==p.shoe.z);
            planted++;
        }
        if (e->chill) {
            cold++;
            if (cold==19 || cold==94) saveFrame(cold==19 ? "pump-frost" : "pump-cold");
        }
        if (!wind && e->wind) {
            warnings++;
            if (!ice && warnings<=3) saveFrame(warnings==1 ? "pump-raise" : warnings==2 ? "pump-aim" : "pump-lift");
        }
        if (!ice && warnings==3 && e->wave==16) saveFrame("pump-crest");
        if (wind && e->wind==7 && !ice && warnings<=3)
            saveFrame(warnings==1 ? "pump-brace" : warnings==2 ? "pump-pressure" : "pump-tall");
        if (attacks!=e->attacks) {
            release++;
            printf("Pump release %d on %d, wind %d, tilt %.3f, piston %.3f, hp %d\n",
                   release,j,wind,p.tilt,p.stroke,g->p.hp);
            assert(wind==1 && !e->wind && e->attacks==attacks+1 && p.shoe.y==0);
            if (e->pulse) {
                assert(p.stroke<-.22f && e->wave);
            } else if (e->move) {
                for (int k=0;k<PROJECTILES;k++) {
                    const Missile *shot=g->fight.shots+k;
                    if (shot->left>0 && shot->owner==HOLLOW_FOES+THE_SPOUT) volley++;
                }
            } else {
                assert(p.tilt>.18f);
                for (int i=0;i<3;i++) {
                    float x=p.spray[i].x-e->x,z=p.spray[i].z-e->z;
                    float a=e->aim+(i-1)*acosf(BLOW_MIN_COS);
                    assert(fabsf(dist(x,z)-species[SPOUT].reach)<.00001f);
                    assert(fabsf(remainderf(atan2f(x,z)-a,2*PI))<.00001f);
                }
            }
            if (!ice && release<=3) saveFrame(release==1 ? "pump-blow" : release==2 ? "pump-volley" : "pump-wave");
        }
    }
    assert(worst<.00001f && startingHP>g->p.hp && e->hp==160);
    assert(warnings==release && release==(ice ? 2 : 6) && volley==(ice ? 3 : 6));
    assert(planted==(ice ? 255 : 726) && cold==(ice ? 239 : 0) && g->p.hp==(ice ? 87 : 22));
    printf("PASS pump, %d alerts, %d strikes, %d shots, %d planted ticks, %d cold, %.6f m grip error, health %d\n",
           warnings,release,volley,planted,cold,worst,g->p.hp);
}

static void harrowChecks(void) {
    const Enemy *e=g->enemy+HOLLOW_FOES+OLD_HARROW;
    assert(g->p.area==CROOKED_FIELD && g->p.z<-11 && e->hp>0);
    dfHostSetSurfaceSize(640,440,960,660,1.5,0,0,0,0);
    int passes=0;
    for (int j=0;j<475 && !e->stun;j++) {
        bool turning=e->wind && e->wind<=36;
        int target=passes+turning;
        Point mark=target==0 ? (Point){0,-4.25f} : target==1 ? (Point){-2.83f,-2.33f} : (Point){1.15f,-2.85f};
        float dx=mark.x-g->p.x,dz=mark.z-g->p.z;
        float a=g->p.yaw,s=sinf(a),c=cosf(a);
        float r=fmaxf(.19f,dist(dx,dz));
        dfTouchSetMove((dx*c-dz*s)/r,(dx*s+dz*c)/r);
        if (target==2) dfTouchAddLook(clamp(remainderf(-.87f-a,2*PI)/(.016f+.006f*g->opt.speed),-2,2),0);
        int was=e->drive;
        DFHarrowTrace previous=dfHarrowTrace;
        dfHarrowTrace=(DFHarrowTrace){0};
        draw();
        if (!was && e->drive) passes++;
        if (e->stun) {
            // briarCharge advances its walk cycle before resolving the
            // attempted step. A blocked axle must not advance at all.
            assert(previous.faces && dfHarrowTrace.faces);
            assert(!memcmp(previous.pin,dfHarrowTrace.pin,sizeof previous.pin));
        }
        assert(g->page==PLAY);
    }
    dfTouchSetMove(0,0);
    assert(passes==2 && e->stun==STUCK);
    const Point stack=hollowProps[OLD_HARROW][0];
    float limit=1.15f+.9f*species[HARROW].radius;
    float dx=e->x-stack.x,dz=e->z-stack.z;
    assert(dist(dx,dz)>=limit);
    assert(dist(dx+CHARGE_STEP*sinf(e->aim),dz+CHARGE_STEP*cosf(e->aim))<limit);
    assert(g->p.hp==100);
    saveFrame("harrow-hit");
    DFHarrowTrace stopped=dfHarrowTrace;
    for (int j=1;j<=STUCK;j++) {
        dfHarrowTrace=(DFHarrowTrace){0};
        draw();
        assert(e->stun==STUCK-j && !e->drive && dfHarrowTrace.faces);
        assert(!memcmp(stopped.pin,dfHarrowTrace.pin,sizeof stopped.pin));
        if (j==42) saveFrame("harrow-stuck");
    }
    printf("PASS two dodged rushes, one hay impact, wheels stationary for all %d ticks\n",STUCK);
}

// Let the live encounter advance past two hits before closing the
// door. The narrow edge passes behind its post several times. On the
// third hit the traveler is still facing the door but out of reach.
static void lateGate(void) {
    const int id=HOLLOW_DOOR;
    dfHostSetSurfaceSize(678,466,2034,1398,3,84,0,0,34);
    DFControlSpace space={dfHostLayout(),84,0,594,432};
    DFPlayState state=dfHostPlayState();
    DFControlPlan plan=dfControlVisible(dfControlPreset(space,false),space.hud,false);
    dfControlEquipment(&plan,&state,false);
    dfHostSetControlFrames(&plan);
    int before=g->p.hp,atSlam=0,open=0,latched=0,away=0;
    DFSceneTarget stale={0};
    float sx=0,sy=0;
    for (int t=0;t<760;t++) {
        draw();
        assert(g->page==PLAY && !dfHostPlayState().settledHollow);
        DFSceneTarget found={0};
        float x=0,y=0;
        for (int j=0;j<dfHostSceneCount();j++) {
            DFSceneTarget option;
            DFMenuItem item;
            if (dfHostSceneItem(j,&plan,&option,&item) && option.subject==id+1) {
                assert(!found.subject && item.w==44 && item.h==44);
                x=item.x+item.w*.5f;
                y=item.y+item.h*.5f;
                found=option;
            }
        }
        bool offered=dfOfferedSite(g)==id;
        assert(!!found.subject==offered);
        if (offered) {
            assert(g->target==id && !g->hollow.door[0]);
            open++;
        } else {
            assert(stale.subject && !dfHostSceneLift(stale,sx,sy));
            if (g->hollow.door[0]) {
                assert(g->enemy[HOLLOW_FOES+THE_DRAUGHT].stun==g->hollow.door[0]);
                latched++;
            } else {
                assert(g->p.hp<atSlam && g->target!=id);
                away++;
            }
        }
        if (t==452) {
            assert(dfHostSceneLift(found,x,y));
            stale=found;
            sx=x; sy=y;
            atSlam=g->p.hp;
        }
        if (t==131 || t==643) saveFrame(t==131 ? "corrie-post" : "corrie-wave");
    }
    assert(atSlam<before && open==548 && latched==DOOR_SHUT && away==42);
    printf("PASS late slam, %d reachable, %d latched, %d out of reach, health %d to %d to %d\n",
           open,latched,away,before,atSlam,g->p.hp);
}

// The first frame finishes the renderer's uploads and draws the title.
// A title can leave both a different set of pages and a different
// horizon detail history. Freeze the same earned arrival through both
// a normal refill and a complete queue replacement.
static void entryRestore(int frame) {
    static Game frozen;
    frozen=*g;
    assert(g->page==PLAY && g->tick==frame-1 && !dfHostGraphicsInterrupted());
    int w=appleDisplay.width,h=appleDisplay.height;
    size_t bytes=(size_t)w*h*4;
    unsigned char *pixels=malloc(bytes),*reference=malloc(bytes);
    assert(pixels && reference);
    int pending=stats.waitingRows+stats.waitingCells;
    assert(writeFrame(gallery,"arrival",pixels,w,h));
    memcpy(reference,pixels,bytes);
    assert(dfRestoreCountry(g));
    sameView(pixels,w,h);
    assert(writeFrame(gallery,"resident",pixels,w,h));
    assert(pending || !memcmp(reference,pixels,bytes));
    assert(!memcmp(&frozen,g,sizeof frozen));
    memcpy(reference,pixels,bytes);
    DFMetalMetrics before=dfMetalMetrics();
    dfHostReleaseRenderer();
    assert(!dfGLDevice() && dfHostGraphicsInterrupted());
    dfHostFrame(.1,NULL,NULL,0);
    assert(!memcmp(&frozen,g,sizeof frozen));
    assert(dfHostRestoreRenderer());
    sameView(pixels,w,h);
    assert(writeFrame(gallery,"rebuilt",pixels,w,h));
    assert(!memcmp(&frozen,g,sizeof frozen));
    DFMetalMetrics after=dfMetalMetrics();
    printf("Reentry %d tick %d pending %d, triangles %u to %u, shadow %u to %u\n",
           frame,g->tick,pending,before.triangles,after.triangles,before.shadowTriangles,after.shadowTriangles);
    fflush(stdout);
    assert(before.triangles==after.triangles && before.shadowTriangles==after.shadowTriangles);
    assert(!memcmp(reference,pixels,bytes));
    free(pixels);
    free(reference);
    printf("PASS rebuild after entry %d\n",frame);
}

// A clean reference process records all 16 images. In a normal trial
// leave the submission order alone and read only the final frame.
static void entryFrame(int frame,bool reference,bool trial) {
    entryIndex=frame;
    draw();
    const char *retry=trial && frame>0 ? getenv("DF_RELOAD_ENTRY") : NULL;
    if (retry && frame==atoi(retry)) entryRestore(frame);
    if (reference || (trial && frame==15)) {
        char name[48];
        snprintf(name,sizeof name,"entry-%02d-%d-%d",frame,g->page,g->tick);
        int w=appleDisplay.width,h=appleDisplay.height;
        unsigned char *pixels=malloc((size_t)w*h*4);
        assert(w==640 && h==480 && pixels && writeFrame(gallery,name,pixels,w,h));
        free(pixels);
    }
    entryIndex=-1;
}

static void continueVisit(void) {
    assert(g->slotState[0] && !g->slotState[1] && !g->slotState[2]);
    DFMenuItem entry;
    bool tapped=false;
    for (int i=0;dfHostMenuItem(i,&entry);++i)
        if (!strcmp(entry.name,"Continue")) {
            tapped=dfHostTap(entry.x+.5*entry.w,entry.y+.5*entry.h);
            break;
        }
    assert(tapped);
}

// Move the eye, the sun and the tree tips across the shadow edges.
// Use copies of the arrival and the game's own weather for each date.
static void treelineWeather(void) {
    static const struct { int sunrise,hour,minute; } times[]={
        {2,6,9},{0,13,15},{3,12,0},{8,11,0},{13,9,0},{1,19,20}
    };
    static Game view,untouched;
    untouched=*g;
    dfMotionReset();
    int w=960,h=660;
    dfHostSetSurfaceSize(678,466,w,h,960./678,84,0,0,34);
    dfHostConfigureDisplay(60,3);
    int checked=0;
    for (int quality=2;quality<=3;++quality) {
        for (int k=0;k<COUNT(times);++k) {
            view=*g;
            view.opt.res=quality;
            view.p.sunrises=times[k].sunrise;
            view.p.clock=((times[k].hour-6)*60+times[k].minute)*MINUTE_TICKS;
            Weather sky=weatherAt(&view.p);
            if (k==0) assert(sky.mist>0);
            if (k==1) assert(sky.rain>.9f && sky.wind>.9f);
            if (k==2) assert(sky.wind>.85f && sky.rain==0);
            if (k==3) assert(sky.snow>.7f && sky.lying>.9f);
            if (k==4) assert(sky.fog>.7f);
            if (k==5) assert(sky.sun<.35f);
            for (int j=0;j<8;++j) {
                view.p.yaw=g->p.yaw+j*(PI/4);
                view.pitch=.065f+.15f*(j%3);
                updateCamera(&view,true);
                @autoreleasepool {
                    assert(dfGLBeginFrame(w,h,NULL) && dfMotionDraw(&view,&view));
                    dfGLDrain();
                    DFMetalMetrics m=dfMetalMetrics();
                    assert(!dfMetalInterrupted() && !*dfGLLastError());
                    assert(m.shadowLevels==2 && m.shadowSize==(quality==3 ? 1536 : 1024));
                    assert(stats.cellLoads+stats.rowLoads<=1 && m.shadowDraws && m.shadowTriangles);
                    ++checked;
                }
            }
        }
    }
    assert(!memcmp(&untouched,g,sizeof untouched));
    printf("PASS treeline weather, %d views, dawn, rain, wind, snow, fog and dusk\n",checked);
}

// Continue directly from the first title frame. Compare that arrival
// with its own fully resident view, with no extra step, turn or blink.
static void treeline(bool friends) {
    bool direct=getenv("DF_TIME_TREELINE")!=NULL;
    int w=2034,h=1398,steps=direct ? 240 : 60;
    dfHostSetSurfaceSize(678,466,w,h,3,84,0,0,34);
    unsigned char *pixels=malloc((size_t)w*h*4);
    assert(pixels);
    draw();
    assert(g->page==TITLE);
    if (!direct) assert(writeFrame(gallery,"hill",pixels,w,h));
    continueVisit();
    draw();
    assert(g->tick==0 && g->page==PLAY && g->p.area==FIELD);
    if (friends) assert((g->p.pets&WALKIES) && (g->p.pets&ON_SHOULDER));
    else assert(g->target==KEEPER);
    assert(stats.cellLoads+stats.rowLoads<=1);
    DFMetalMetrics m=dfMetalMetrics();
    printf("Arrival %d pending, %d cells, %d rows, %u triangles, %u shadows, %u KiB, %.4f ms GPU\n",
           stats.waitingCells+stats.waitingRows,stats.cellLoads,stats.rowLoads,m.triangles,
           m.shadowTriangles,m.allocatedKiB,m.gpuMs);
    // In a continuous run let the game stream its own pages. No readback
    // or image encoding until the very last timing sample has been taken.
    if (!direct) {
        assert(writeFrame(gallery,"arrival",pixels,w,h));
        static Game frozen;
        frozen=*g;
        assert(dfRestoreCountry(g));
        sameView(pixels,w,h);
        assert(writeFrame(gallery,"resident",pixels,w,h));
        assert(!memcmp(&frozen,g,sizeof frozen) && !stats.waitingRows && !stats.waitingCells);
    }
    for (int i=1;i<=steps;++i) {
        draw();
        assert(g->page==PLAY && g->tick==i && stats.cellLoads+stats.rowLoads<=1);
        m=dfMetalMetrics();
        printf("Grove %d %.7f %.7f %.7f %.7f %.7f %.7f %d %u %u %u %u %u %.4f %.4f %u\n",
               i,eye.x,eye.y,eye.z,yaw,pitch,lensScale,stats.horizonTris,
               m.triangles,m.shadowTriangles,m.draws,m.uploadBytes,m.allocatedKiB,m.gpuMs,stats.render,
               m.shadowDraws);
    }
    assert(!stats.waitingRows && !stats.waitingCells);
    assert(writeFrame(gallery,"settled",pixels,w,h));
    free(pixels);
    printf("PASS treeline, %s after %d steps\n",friends ? "friends" : "keeper",steps);
    if (getenv("DF_CHECK_TERRAIN_SHADOWS")) treelineWeather();
}

static void loadVisit(bool reference,bool trial) {
    dfHostSetSurfaceSize(640,480,640,480,1,0,0,0,0);
    entryFrame(0,reference,trial);
    continueVisit();
    for (int i=1;i<=15;++i) entryFrame(i,reference,trial);
    assert(g->page==PLAY);
}

// The map upload can be in flight before the first display callback.
// Exercise real pause and teardown while the original title is still
// cold. Never allow a successful rebuild to mask a failed submission.
static void interruptTitle(const char *mode) {
    bool rebuild=!strcmp(mode,"rebuild");
    assert(rebuild || !strcmp(mode,"pause"));
    static Game frozen;
    frozen=*g;
    assert(g->tick==0 && dfHostReady() && !dfHostGraphicsInterrupted());
    if (rebuild) {
        dfHostReleaseRenderer();
        assert(!dfGLDevice() && dfHostGraphicsInterrupted());
    }
    dfHostPause();
    dfHostReleaseFrames();
    assert(!dfMetalInterrupted() && !*dfGLLastError());
    dfHostFrame(.1,NULL,NULL,0);
    assert(!memcmp(&frozen,g,sizeof frozen));
    dfHostResume();
    if (rebuild) assert(dfHostRestoreRenderer());
    assert(dfGLDevice() && !dfHostGraphicsInterrupted() && !*dfGLLastError());
    assert(!memcmp(&frozen,g,sizeof frozen));
    printf("PASS cold %s before the first display callback\n",mode);
}

static int flightTarget(const char *visit) {
    return !strcmp(visit,"hop") ? WIND_BOARD : !strcmp(visit,"rime") ? AERIE :
           !strcmp(visit,"nightpost") ? ROUND_MAP : -1;
}

static int entryHollowIndex(const char *visit) {
    return !strcmp(visit,"fieldpath") ? OLD_HARROW : !strcmp(visit,"poolpath") ? THE_SPOUT :
           !strcmp(visit,"snowpath") ? THE_DRAUGHT : !strcmp(visit,"harppath") ? TANGLE_HARP : -1;
}

// Keep a saved touch on a real action while another finger changes the
// subject. Reusing its position must not actuate the new subject.
static void rejectOldLift(DFTapTarget start,DFMenuItem item) {
    assert(!dfHostLift(start,item.x+item.w*.5,item.y+item.h*.5));
    draw();
}

static void storyAndCrown(void) {
    assert(g->page==PLAY && kept(&g->p,GOLD_BAND) && keepsakes(&g->p)>=4);
    action(START);
    assert(g->page==PAUSE);
    activate(Y);
    assert(g->page==RECAP && !g->storyNotes);
    checkPanel("memory");
    DFMenuItem key;
    DFTapTarget stale=stageHold(START,&key);
    int first=g->row;
    activate(RIGHT);
    assert(g->row!=first);
    rejectOldLift(stale,key);
    assert(g->page==RECAP && g->row!=first);
    activate(LEFT);
    assert(g->row==first);
    activate(B);
    assert(g->page==PAUSE);
    activate(Y);
    assert(g->page==RECAP);
    activate(START);
    assert(g->page==PLAY);

    action(SELECT);
    assert(g->page==BOOK);
    chooseRow(TOUCH_TAB,SKILLS,0);
    activate(Y);
    assert(g->page==KEEPSAKES && g->row==GOLD_BAND && !g->hint && !g->spin);
    assert(dfHostLayout().preview && dfHostLayout().rotatable);
    checkPanel("front-of-the-crown");
    stale=stageHold(A,&key);
    chooseRow(TOUCH_RELIC,SNOW_SEAL,0);
    rejectOldLift(stale,key);
    assert(g->page==KEEPSAKES && g->row==SNOW_SEAL);
    chooseRow(TOUCH_RELIC,GOLD_BAND,0);
    dfHostTurn(PI);
    dfHostCancel();
    draw();
    assert(!g->spin && !g->hint);

    Save before;
    memcpy(&before,&g->p,sizeof before);
    for (int hz=30;hz<=120;hz*=2) {
        dfHostConfigureDisplay(hz,2);
        for (int sign=-1;sign<=1;sign+=2) {
            for (int speed=0;speed<2;speed++) {
                chooseRow(TOUCH_RELIC,SNOW_SEAL,0);
                chooseRow(TOUCH_RELIC,GOLD_BAND,0);
                assert(!g->hint && !g->spin);
                // A half turn over a second or a fast sweep past the back
                // delivered as three moves before the next simulation step.
                if (!speed) {
                    for (int i=0;i<hz;i++) {
                        dfHostTurn(sign*PI/hz);
                        frameAt(1./hz);
                        int shown=(i+1)-(hz==120 && !(i&1));
                        float want=sign*PI*shown/hz;
                        assert(fabsf(remainderf(g->spin-want,2*PI))<.0001f);
                        assert(!!g->hint==(fabsf(want)>PI-.36f));
                    }
                } else {
                    for (int i=0;i<3;i++) dfHostTurn(sign*1.2);
                    frameAt(1./hz);
                    if (hz==120) frameAt(1./hz);
                }
                assert(fabsf(fabsf(g->spin)-PI)<.0001f && g->hint);
                assert(g->page==KEEPSAKES && strstr(keepsakeStory(g),"Landing V"));
                assert(dfHostFastMotion());
                // The ledger records real foreground time during a drag.
                assert(g->p.here>=before.here && g->p.active>=before.active);
                assert(g->p.here-before.here==g->p.active-before.active);
                before.here=g->p.here;
                before.active=g->p.active;
                assert(!memcmp(&g->p,&before,sizeof before));
            }
        }
    }
    dfHostConfigureDisplay(60,3);
    checkPanel("ferrymans-mark");
    chooseRow(TOUCH_TURN_RELIC,GOLD_BAND,0);
    for (int i=0;i<4;i++) draw();
    float caught=g->spin;
    assert(fabsf(caught)>1 && fabsf(caught)<PI);
    dfHostTurn(-.21);
    draw();
    for (int i=0;i<25;i++) draw();
    assert(fabsf(g->spin-(caught-.21f))<.0001f && !dfHostFastMotion());
    activate(B);
    assert(g->page==BOOK && !g->spin && !g->hint);
    printf("PASS story resume and back, two stale lifts, canceled turn and 12 crown strokes at 30/60/120 Hz\n");
}

static void keepsakeShelf(bool late) {
    assert(g->page==PLAY);
    if (late) {
        action(START);
        activate(Y);
        int n=recapCount(&g->p);
        assert(n>80 && g->page==RECAP);
        for (int i=0;i<n && storyCard(&g->p,g->row).quest>=0;i++) activate(RIGHT);
        assert(storyCard(&g->p,g->row).quest<0);
        activate(A);
        assert(g->storyNotes && g->page==RECAP);
        checkPanel("activity-notes");
        DFMenuItem button;
        stageHold(A,&button);
        assert(!strcmp(button.name,"Back to the picture"));
        activate(A);
        assert(!g->storyNotes && g->page==RECAP);
        activate(A);
        activate(START);
        assert(!g->storyNotes && g->page==PLAY);
    }
    action(SELECT);
    chooseRow(TOUCH_TAB,SKILLS,0);
    activate(Y);
    assert(g->page==KEEPSAKES);
    int mask=0;
    for (int i=0;i<KEEPS;i++) if (kept(&g->p,i)) {
        chooseRow(TOUCH_RELIC,i,0);
        assert(g->row==i && !g->hint && !g->spin);
        char name[40];
        snprintf(name,sizeof name,"keepsake-%d",i);
        checkPanel(name);
        DFMenuItem description;
        assert(dfHostReadout(DFReading,&description) && description.w>300);
        chooseRow(TOUCH_TURN_RELIC,i,0);
        float previous=0;
        for (int t=1;t<=18;t++) {
            if (t>1) draw();
            assert(fabsf(g->spin)>previous && fabsf(g->spin)-previous<.27f);
            previous=fabsf(g->spin);
        }
        assert(fabsf(fabsf(g->spin)-PI)<.0001f);
        if (i>=SILVER_THREAD) {
            activate(Y);
            assert(g->hint && g->page==KEEPSAKES && g->row==i);
        }
        snprintf(name,sizeof name,"back-%d",i);
        checkPanel(name);
        assert(dfHostReadout(DFReading,&description));
        if (i==SILVER_THREAD) assert(strstr(description.name,"Tap Take Needle"));
        if (i==GOLD_BAND) assert(strstr(description.name,"Landing V") || strstr(description.name,"seven names"));
        dfHostSetReduceMotion(true);
        chooseRow(TOUCH_TURN_RELIC,i,0);
        assert(!g->spin);
        dfHostSetReduceMotion(false);
        mask|=1<<i;
    }
    int required=late ? (1<<GOLD_BAND)|(1<<SNOW_SEAL)|(1<<LEAF_SEAL)|(1<<FOX_SEAL)|
                           (1<<RETURN_COIL)|(1<<ORCHARD_GATE) :
                        (1<<SILVER_THREAD)|(1<<VAULT_NOTE);
    assert((mask&required)==required);
    printf("PASS earned keepsakes, both sides, mask %x\n",mask);
}

static void potDirections(void) {
    // Ask the real journal at each milestone with a private copy of
    // the earned visitor. Verify the wording against the actual offers.
    Save p=g->p;
    p.borrowers=POT_TRACK;
    p.hillside&=~kinds[KETTLE_CRAB].stamp;
    char text[512];
    touchWording(potsChapter(&p)->hint,text,sizeof text);
    assert(strstr(text,"hold the sketch prompt"));
    p.hillside|=kinds[KETTLE_CRAB].stamp;
    for (int i=0;i<4;i++) {
        if (i==1) p.borrowers|=POT_TAPPED;
        if (i==2) p.borrowers=g->p.borrowers;
        if (i==3) p.borrowers|=SWAP_MASK;
        static Game visit;
        visit.p=p;
        visit.inspected=potteryLead(&p);
        touchWording(potsChapter(&p)->hint,text,sizeof text);
        assert(strstr(text,potHint(&visit)) && !strstr(text,"Jump") && !strstr(text,"Action"));
        if (i==0) assert(strstr(text,"'Tap the cup' twice"));
        if (i==3) assert(strstr(text,"'Light the lamp'"));
    }
}

static void borrowedPots(void) {
    potDirections();
    assert(g->page==PLAY && !tradedPots(&g->p) && potGlaze(&g->p));
    for (int settled=0;settled<3;settled++) {
        if (g->page==PLAY) {
            assert(nearbyPlace(g)==HALF_HULL);
            DFMenuItem look;
            stageHold(A,&look);
            printf("Crab exchange %d, approach %s\n",settled+1,look.name);
            activate(A);
            assert(g->page==WAYSIDE && g->inspected==HALF_HULL);
            activate(Y);
        }
        assert(g->page==POTTERY && g->clay.mode==SHARE_POTS && !g->clay.step);
        assert(tradedPots(&g->p)==settled);
        if (!settled) checkPanel("crab-shelf");
        int next=nextBorrower(&g->p);
        chooseRow(TOUCH_CLAY,(next+1)%3,0);
        DFMenuItem key;
        DFTapTarget stale=stageHold(A,&key);
        chooseRow(TOUCH_CLAY,next,0);
        rejectOldLift(stale,key);
        assert(!g->clay.step && g->clay.row==next && tradedPots(&g->p)==settled);
        activate(A);
        assert(g->clay.step && tradedPots(&g->p)==settled+1);
        Save bank;
        assert(load(0,&bank)>0 && valid(&bank) && bank.borrowers==g->p.borrowers);
        for (int i=0;i<68;i++) draw();
        checkPanel(!settled ? "old-bell" : settled==1 ? "button" : "pin");
        activate(!settled ? B : A);
        assert(tradedPots(&g->p)==settled+1);
        if (!settled) assert(g->page==PLAY);
        else assert(g->page==POTTERY && !g->clay.step);
    }
    assert(g->clay.mode==LIGHT_FEAST);
    printf("PASS all three crab exchanges, saved handoffs, stale lifts, leave and return\n");
}

// A 210-unit rightward stroke at the center of the actual pedestal.
// Record the camera path used before direct manipulation as well so the
// same study can be linked to the pre-change host for a matched read.
static void crownStroke(void) {
    assert(g->page==PLAY && kept(&g->p,GOLD_BAND));
    dfHostSetSurfaceSize(678,466,1356,932,2,84,0,0,34);
    dfHostConfigureDisplay(60,2);
    action(SELECT);
    chooseRow(TOUCH_TAB,SKILLS,0);
    activate(Y);
    bool direct=dfHostLayout().preview;
    assert(dfHostLayout().rotatable && g->page==KEEPSAKES && !g->spin && !g->hint);
    double dx=210.*dfHostLayout().scale/48.;
    for (int i=0;i<96;i++) {
        if (i>=16 && i<64) {
            if (direct) dfHostTurn(dx*PI/(210*dfHostLayout().scale));
            else dfTouchAddLook(dx*.135,0);
        }
        draw();
        DFMetalMetrics m=dfMetalMetrics();
        assert(g->page==KEEPSAKES && g->row==GOLD_BAND && appleDisplay.quality==2);
        printf("TURN %d %d %d %.7f %d %u %u %u %u %.6f\n",i,g->tick,g->poseTime,g->spin,g->hint,
               m.draws,m.triangles,m.shadowTriangles,m.allocatedKiB,m.gpuMs);
        char name[32];
        snprintf(name,sizeof name,"turn-%03d",i);
        saveFrame(name);
    }
    printf("Crown stroke, %s, %.2f points, %.6f radians, mark %d\n",
           direct ? "model" : "camera",48*dx,g->spin,g->hint);
    fflush(stdout);
    assert(direct && g->hint && fabsf(fabsf(g->spin)-PI)<.0001f);
}

static void checkPaid(int slot,int answer,bool layouts) {
    const QuestList *q=&g->index;
    int id=heldJob(&g->p,slot),gold=g->p.gold;
    const Job *job=jobAt(id);
    const Commission *c=commissionAt(id);
    assert(job && c && c->answer[0]);
    bool correct=answer==1+c->right[jobVariant(&g->p,slot)];
    int due=correct ? job->pay : job->pay/2;
    assert(jobPay(&g->p,slot,id,answer)==due);
    assert(id && jobReady(&g->p,slot));
    unsigned times=timesSaved(0);
    DFMenuItem item;
    DFTapTarget pay=stageHold(A,&item);
    activate(A);
    rejectOldLift(pay,item);
    assert(q->reply==id && !q->choosing && q->wrong==!correct);
    assert(g->p.gold==gold+due && !heldJob(&g->p,slot));
    Save bank;
    assert(timesSaved(0)==times+1 && load(0,&bank)>0 && valid(&bank));
    assert(bank.gold==g->p.gold && !heldJob(&bank,slot));
    char receipt[96];
    snprintf(receipt,sizeof receipt,"%s paid %d coins",job->client,due);
    DFMenuItem read;
    assert(dfHostReadout(DFReading,&read) && strstr(read.name,receipt));
    assert(strstr(read.name,correct ? job->thanks : c->wrong));
    assert(!!strstr(read.name,"Half pay this time")==!correct);
    assert(q->slip==slot);
    if (layouts) checkPanel(slot==DELIVER ? "delivery-paid" : correct ? "full-pay" : "half-pay");
    activate(A);
    assert(!q->reply && !heldJob(&g->p,slot) && g->p.gold==gold+due && timesSaved(0)==times+1);
    printf("PASS %s, purse %d to %d, one receipt and one durable change\n",receipt,gold,g->p.gold);
}

static void chooseCommission(int slot,int id) {
    const Commission *c=commissionAt(id);
    int variant=jobVariant(&g->p,slot),gold=g->p.gold;
    unsigned times=timesSaved(0);
    QuestList *q=&g->index;
    bool witness=slot==LOOKOUT;
    chooseRow(TOUCH_JOB,slot,0);
    assert(q->work && !q->choosing && q->slip==slot && shownJob(&g->p,slot)==id);
    DFMenuItem item;
    DFTapTarget initial=stageHold(A,&item);
    assert(!strcmp(item.name,witness ? "Answer" : "Choose cargo"));
    activate(A);
    rejectOldLift(initial,item);
    assert(q->choosing && q->answer==1);
    checkPanel(witness ? "washing-notes" : "which-basket");
    DFMenuItem read;
    assert(dfHostReadout(DFReading,&read));
    if (witness) {
        for (int k=0;k<JOB_STOPS;k++) assert(strstr(read.name,c->clue[variant][k]));
    } else assert(strstr(read.name,jobAsk(&g->p,slot,id)));
    assert(!dfHostLayout().scrollable);
    for (int i=1;i<=REPLIES;i++) {
        DFTapTarget confirm=stageHold(A,&item);
        assert(!strcmp(item.status,c->answer[i-1]));
        int next=i%REPLIES+1;
        chooseRow(TOUCH_JOB_ANSWER,next,0);
        rejectOldLift(confirm,item);
        dfHostScroll(0,2);
        draw();
        assert(q->choosing && q->slip==slot && q->answer==next);
    }
    activate(B);
    assert(!q->choosing && !q->answer && q->slip==slot && g->p.gold==gold);
    assert(timesSaved(0)==times && !!heldJob(&g->p,slot)==witness);
    activate(A);
    assert(q->choosing && q->answer==1);
}

static void workBoard(const char *visit) {
    bool captain=!strcmp(visit,"captain"),delivery=!strcmp(visit,"cargo");
    assert(g->page==PLAY && g->target==(captain ? WARDEN_BOARD : NOTICEBOARD));
    dfHostSetSurfaceSize(678,466,1356,932,2,84,0,0,34);
    draw();
    DFMenuItem item;
    stageHold(A,&item);
    printf("At %s for %s\n",item.name,visit);
    activate(A);
    assert(g->page==CONTENTS);
    if (!g->index.work) activate(Y);
    assert(g->index.work);
    checkPanel("work-board");
    if (captain) {
        assert(mayChooseWork(&g->p));
        chooseRow(TOUCH_JOB,HUNT,0);
        int turns=0;
        while (offeredJob(&g->p,HUNT)!=CAPTAINS_ROUND) {
            assert(++turns<40);
            DFTapTarget old=stageHold(A,&item);
            int before=offeredJob(&g->p,HUNT);
            activate(X);
            rejectOldLift(old,item);
            Save bank;
            int after=offeredJob(&g->p,HUNT);
            assert(!heldJob(&g->p,HUNT) && after!=before);
            assert(load(0,&bank)>0 && valid(&bank) && offeredJob(&bank,HUNT)==after);
        }
        assert(turns>0);
        checkPanel("captains-slip");
        activate(A);
        assert(heldJob(&g->p,HUNT)==CAPTAINS_ROUND);
        printf("PASS %d changes of slip, old lifts refused and Captain's Round accepted\n",turns);
    } else if (delivery) {
        chooseRow(TOUCH_JOB,LOOKOUT,0);
        DFTapTarget hold=stageHold(A,&item);
        chooseRow(TOUCH_JOB,GATHER,0);
        rejectOldLift(hold,item);
        assert(!heldJob(&g->p,GATHER));
        chooseCommission(DELIVER,RIGHT_BASKET);
        int answer=commissionAt(RIGHT_BASKET)->right[jobVariant(&g->p,DELIVER)]+1;
        chooseRow(TOUCH_JOB_ANSWER,answer,0);
        activate(A);
        assert(heldJob(&g->p,DELIVER)==RIGHT_BASKET && jobAnswer(&g->p,DELIVER)==answer);
        Save bank;
        assert(load(0,&bank)>0 && valid(&bank) && jobAnswer(&bank,DELIVER)==answer);
        printf("PASS windmill choice, cancellation and accepted cargo saved\n");
    } else {
        chooseRow(TOUCH_JOB,DELIVER,0);
        checkPaid(DELIVER,jobAnswer(&g->p,DELIVER),true);
        chooseCommission(LOOKOUT,WASHING_THIEF);
        int answer=commissionAt(WASHING_THIEF)->right[jobVariant(&g->p,LOOKOUT)]+1;
        if (!strcmp(visit,"mistake")) answer=answer%REPLIES+1;
        chooseRow(TOUCH_JOB_ANSWER,answer,0);
        checkPaid(LOOKOUT,answer,true);
    }
}

// Isolated copies of the two board visits. Roll the offer pool and
// the day until the actual game offers the requested variant. The only
// skipped play after signing is travel to the job stops. Never export
// these synthetic branches as earned journeys or as player fixtures.
static void commissionMatrix(bool east) {
    assert(g->page==PLAY && g->target==(east ? WARDEN_BOARD : NOTICEBOARD));
    dfHostSetSurfaceSize(678,466,960,660,2,84,0,0,34);
    draw();
    activate(A);
    if (!g->index.work) activate(Y);
    assert(g->page==CONTENTS && g->index.work);
    static Game board;
    board=*g;
    int tested=0;
    for (int id=RIGHT_BASKET;id<JOB_END;id++) {
        const Commission *c=commissionAt(id);
        if (!!c->rank!=east || (c->method!=SORTING && c->method!=WITNESSING)) continue;
        const Job *job=jobAt(id);
        int slot=job->kind;
        assert(!heldJob(&board.p,slot) && jobOpen(&board.p,id));
        for (int v=0;v<VARIANTS;v++) {
            Save offer=board.p;
            offer.jobs[slot]=(uint32_t)v<<19;
            for (int days=0;offeredJob(&offer,slot)!=id;days++) {
                assert(days<JOB_TURNS);
                passTime(&offer,DAY_TICKS);
            }
            assert(jobVariant(&offer,slot)==v && valid(&offer));
            for (int answer=1;answer<=REPLIES;answer++) {
                dfHostCancel();
                *g=board;
                g->p=offer;
                draw();
                chooseRow(TOUCH_JOB,slot,0);
                assert(shownJob(&g->p,slot)==id);
                DFMenuItem text;
                assert(dfHostReadout(DFReading,&text) && strstr(text.name,jobAsk(&offer,slot,id)));
                activate(A);
                if (c->method==SORTING) {
                    assert(g->index.choosing);
                    assert(dfHostReadout(DFReading,&text) && strstr(text.name,c->ask[v]));
                    chooseRow(TOUCH_JOB_ANSWER,answer,0);
                    assert(!heldJob(&g->p,slot));
                    activate(A);
                    assert(jobAnswer(&g->p,slot)==answer);
                }
                assert(heldJob(&g->p,slot)==id && !jobStage(&g->p,slot));
                g->p.jobs[slot]|=(uint32_t)job->count<<8;
                assert(jobReady(&g->p,slot) && valid(&g->p));
                int gold=g->p.gold;
                g->p.gold=MAX_COINS;
                draw();
                unsigned before=timesSaved(0);
                activate(A);
                assert(!g->index.choosing && !g->index.reply && g->p.gold==MAX_COINS);
                assert(timesSaved(0)==before && jobReady(&g->p,slot));
                assert(dfHostReadout(DFReading,&text) && strstr(text.name,"Make room in your purse"));
                g->p.gold=gold;
                if (c->method==WITNESSING) {
                    activate(A);
                    assert(g->index.choosing && dfHostReadout(DFReading,&text));
                    for (int k=0;k<job->count;k++) assert(strstr(text.name,c->clue[v][k]));
                    chooseRow(TOUCH_JOB_ANSWER,answer,0);
                    assert(g->p.gold==gold && timesSaved(0)==before);
                }
                checkPaid(slot,answer,false);
                ++tested;
            }
        }
    }
    assert(tested==2*VARIANTS*REPLIES);
    printf("PASS %s, %d synthetic commission choices, full purse holds and saved receipts\n",
           east ? "Owlhold" : "Hearthvale",tested);
}

// Compare anchors in the world frame used by the actual figure batch.
// Test the spout, round belly and handle separately. A good centerline
// does not prevent the tip from catching another pot.
static float betweenJoints(V a,V b);
static void exchangeProof(const DFKettleTrace *tr,int index,int hz,int tick,int frame) {
    bool active=tick>0 && tick<=DFKettleEnd;
    float age=active ? tick-1 : DFKettleEnd;
    if (active && age>0 && hz==120 && frame%2) age-=.5f;
    assert(dfHostFastMotion()==active && fabsf(tr->age-age)<.001f);
    static const V checks[]={{0,.243f,0},{.694f,.586f,0},{-.611f,.33f,0}};
    static const float width[]={.41f,.125f,.051f};
    static const float house[]={0,.378f,.514f,.682f,.835f};
    static const float shell[]={.643f,.462f,.81f};
    for (int n=1;n<=4;n++) {
        const Joint *a=tr->pot+n;
        assert(tr->seen[n]==1);
        for (int k=0;k<3;k++) {
            V axis=k==0 ? a->x : k==1 ? a->y : a->z;
            assert(fabsf(betweenJoints((V){0},axis)-house[n])<.0001f);
            for (int j=1;j<n;j++) for (int m=0;m<3;m++) {
                V u=transform(a,checks[k]),v=transform(tr->pot+j,checks[m]);
                assert(betweenJoints(u,v)>width[k]*house[n]+width[m]*house[j]);
            }
        }
    }
    const DFCrabTrace *c=tr->crab+index;
    for (int i=0;i<6;i++) {
        float upper=betweenJoints(c->hip[i],c->knee[i]);
        float lower=betweenJoints(c->knee[i],c->ankle[i]);
        assert(fabsf(upper-.277f*shell[index])<.0002f && fabsf(lower-upper)<.0002f);
        assert(c->knee[i].y>c->ankle[i].y && c->ankle[i].y>c->toe[i].y);
    }
    if (index==2) {
        if (age>=35 && age<=43) assert(c->fold[0]>.87f && c->fold[1]==0);
        if (age>=78 && age<=81) assert(c->fold[0]>.99f && c->fold[1]>.99f);
        if (age>=74 && age<=77) assert(tr->lid[4]>.159f);
    } else if (index==0 && age>=72 && age<=103) {
        assert(c->call==1 && c->palm[0].y>c->palm[1].y+.074f);
        assert(betweenJoints(c->palm[0],c->eyes[0])>.166f);
    } else if (index==1 && age>=76 && age<=96) {
        V rim=transform(tr->pot+2,checks[1]);
        assert(c->peek==1 && tr->clearance>=0 && tr->clearance<1);
        assert(c->eyes[0].y>rim.y+.095f && c->eyes[1].y>rim.y+.095f);
        assert(betweenJoints(c->eyes[0],c->eyes[1])>.091f);
    }
}


// Sample the actual articulated shore rig during a sideways walk,
// escape and stop in both directions, for every den on the salt pans.
// Pace decays after the simulation has stopped advancing the phase.
static void shoreSteps(int hz) {
    int planted=0,ranges=0;
    float drift=0;
    for (int den=0;den<denCount;den++) {
        if (habitat[den].kind!=KETTLE_CRAB) continue;
        float size=habitat[den].size;
        ++ranges;
        for (int sign=-1;sign<=1;sign+=2) {
            V last[6];
            float d=0,pace=0,phase=0,high[6]={0};
            for (int n=0;n<3*hz;n++) {
                bool moving=n>0 && n<hz*2;
                if (moving) {
                    float dx=sign*kinds[KETTLE_CRAB].speed*(n<hz ? .276f : 1)/hz;
                    d+=dx;
                    phase=remainderf(phase+dx*PI/(.31f*size),2*PI);
                }
                pace+=(moving-pace)*(1-powf(.82f,60.f/hz));
                Joint base;
                rootJoint(&base,(V){d,0,0},0,size);
                dfTestShoreStep(&base,phase,pace,n<hz*2 ? 0 : 1-pace);
                const DFCrabTrace *c=&dfShoreTrace;
                int support=0;
                for (int k=0;k<6;k++) {
                    V toe=c->toe[k];
                    float upper=betweenJoints(c->hip[k],c->knee[k]);
                    float lower=betweenJoints(c->ankle[k],c->knee[k]);
                    assert(fabsf(upper-.277f*size)<.0002f && fabsf(upper-lower)<.0002f);
                    assert(toe.y>-.00001f && toe.y<=.105f*size);
                    high[k]=fmaxf(toe.y,high[k]);
                    bool down=toe.y<.00001f;
                    support+=down;
                    if (n && (!moving || (down && last[k].y<.00001f))) {
                        float step=dist(toe.x-last[k].x,toe.z-last[k].z);
                        drift=fmaxf(drift,step);
                        planted++;
                    }
                    last[k]=toe;
                }
                assert(support>=3);
            }
            for (int k=0;k<6;k++) assert(high[k]>.088f*size);
        }
    }
    printf("Shore steps at %d Hz, %d dens, %d planted pairs, max drift %.8f m\n",hz,ranges,planted,drift);
    assert(planted>0 && drift<.00001f);
}

// Turn each comfort setting on before an offer. A fast dismissal must
// never re-arm the old transfer on the next borrower's shelf.
static void quietPots(void) {
    assert(g->page==PLAY && !tradedPots(&g->p) && potGlaze(&g->p));
    dfHostConfigureDisplay(120,2);
    draw();
    activate(A);
    activate(Y);
    for (int i=0;i<3;i++) {
        dfHostSetReduceMotion(i==0);
        g->opt.steady=i==1;
        int crab=nextBorrower(&g->p);
        chooseRow(TOUCH_CLAY,crab,0);
        activate(A);
        for (int j=0;j<4;j++) {
            frameAt(1./120);
            assert(g->clay.mode==SHARE_POTS && g->clay.step && g->clay.flash);
            assert(dfHostFastMotion()==(i==2));
            assert((dfKettleTrace.age==DFKettleEnd)==(i!=2));
        }
        activate(A);
        assert(!g->clay.step && !dfHostFastMotion() && tradedPots(&g->p)==i+1);
    }
    assert(g->clay.mode==LIGHT_FEAST);
    dfHostSetReduceMotion(true);
    activate(A);
    frameAt(1./120);
    assert((g->p.borrowers&HULL_LIT) && dfLampTrace.warm==1);
    assert(!dfHostFastMotion() && dfLampTrace.age==DFLampTicks);
    dfHostSetReduceMotion(false);
    activate(A);
    assert(g->page==PLAY);
    printf("PASS reduced motion, Steady, early dismissal and instant lamp\n");
}

// Keep the camera, pose, pot ownership and wick fixed, and change only
// the clock on disposable copies. Read the scene texture before local
// lighting and bloom so the test measures the paint on the pottery.
static void eveningPaint(void) {
    static Game scene;
    const int hours[]={12,23};
    const int width=960,height=660;
    DFPaint samples[2][256];
    assert(g->clay.mode==LIGHT_FEAST && !g->clay.flash && (g->p.borrowers&HULL_LIT));
    Save save=g->p;
    dfHostConfigureDisplay(60,3);
    for (int quality=0;quality<4;quality++) {
        for (int j=0;j<2;j++) {
            scene=*g;
            scene.opt.res=quality;
            int tick=(hours[j]-6)*60*MINUTE_TICKS;
            passTime(&scene.p,(tick+DAY_TICKS-scene.p.clock)%DAY_TICKS);
            assert(localMinute(&scene.p)==hours[j]*60);
            @autoreleasepool {
                assert(dfGLBeginFrame(width,height,NULL) && dfMotionDraw(&scene,g));
                assert(dfMetalReadPaint(samples[j]));
            }
            DFPaint glaze=samples[j][DFGlaze],brass=samples[j][DFBrass],wick=samples[j][DFKiteLight];
            printf("Supper %d at %d, glaze %u %.1f %.1f %.1f, brass %u %.1f %.1f %.1f, wick %u %.1f %.1f %.1f\n",
                   quality,hours[j],glaze.count,glaze.red,glaze.green,glaze.blue,
                   brass.count,brass.red,brass.green,brass.blue,wick.count,wick.red,wick.green,wick.blue);
            fflush(stdout);
        }
        DFPaint a=samples[0][DFGlaze],b=samples[1][DFGlaze];
        DFPaint x=samples[0][DFKiteLight],y=samples[1][DFKiteLight];
        DFPaint c=samples[0][DFBrass],d=samples[1][DFBrass];
        assert(a.count>1000 && a.count==b.count && a.red>40 && b.red<a.red*.75);
        assert(c.count>500 && c.count==d.count && c.red>40 && d.red<c.red*.75);
        assert(fabs(b.red/a.red-d.red/c.red)<.02 && b.blue>a.blue*.70);
        assert(x.count>0 && x.count==y.count && y.red>200 && fabs(x.red-y.red)<1);
        assert(fabs(x.green-y.green)<1 && fabs(x.blue-y.blue)<1);
    }
    assert(!memcmp(&save,&g->p,sizeof save));
    dfHostConfigureDisplay(60,2);
    puts("PASS honey glaze in darkness and the light under the lid");
}

// Three separate offers in one visit. Film the entire exchange from
// the playing camera, including both pauses and a saved shell check.
static void passingPots(int hz) {
    shoreSteps(hz);
    bool shellFilm=getenv("DF_SHELL_FILM"),lampFilm=getenv("DF_LAMP_FILM");
    assert(g->page==PLAY && !tradedPots(&g->p) && potGlaze(&g->p));
    dfHostSetSurfaceSize(678,466,960,660,2,84,0,0,34);
    dfHostConfigureDisplay(hz,2);
    draw();
    assert(nearbyPlace(g)==HALF_HULL);
    activate(A);
    assert(g->page==WAYSIDE && g->inspected==HALF_HULL);
    activate(Y);
    float inside=1;
    int frames=hz*5/2;
    for (int i=0;i<3;i++) {
        int crab=nextBorrower(&g->p);
        assert(g->page==POTTERY && !g->clay.step && g->clay.mode==SHARE_POTS);
        chooseRow(TOUCH_CLAY,crab,0);
        int between=0;
        V last[5],home[3][6];
        for (int j=0;j<frames;j++) {
            if (j==hz*3/10) {
                DFMenuItem item;
                DFTapTarget offer=stageHold(A,&item);
                assert(dfHostLift(offer,item.x+item.w*.5,item.y+item.h*.5));
            }
            frameAt(1./hz);
            int tick=(j+1)*60/hz-18;
            assert(g->page==POTTERY && g->clay.row==crab && g->clay.mode==SHARE_POTS);
            assert(!!g->clay.step==(tick>0) && tradedPots(&g->p)==i+(tick>0));
            assert(g->clay.flash==(tick>0 && tick<=66 ? 67-tick : 0));
            DFMetalMetrics m=dfMetalMetrics();
            if (shellFilm) printf("POTS %d %d %d %d %d %u %u %u %u %.6f\n",i*frames+j,g->poseTime,crab,
                   g->clay.flash,g->p.borrowers,m.draws,m.triangles,m.shadowTriangles,m.allocatedKiB,m.gpuMs);
            const DFKettleTrace *tr=&dfKettleTrace;
            exchangeProof(tr,crab,hz,tick,j);
            for (int n=1;n<=4;n++) {
                if (j) assert(betweenJoints(last[n],tr->pot[n].pos)<.164f*60/hz);
                last[n]=tr->pot[n].pos;
            }
            if (tr->age<DFKettleEnd && tr->age!=floorf(tr->age)) ++between;
            if (tr->clearance<1) inside=fminf(inside,tr->clearance);
            for (int n=0;n<3;n++) for (int k=0;k<6;k++) {
                const DFCrabTrace *c=tr->crab+n;
                if (!j) home[n][k]=c->toe[k];
                if (c->fold[k]==0)
                    assert(betweenJoints(c->toe[k],home[n][k])<.0001f);
                if (c->fold[k]>0 && c->fold[k]<1)
                    assert(c->toe[k].y>=home[n][k].y-.0001f);
            }
            sceneFilm("DF_SHELL_FILM",i*frames+j,3*frames);
        }
        assert(between==(hz==120 ? DFKettleEnd-1 : 0));
        Save bank;
        assert(load(0,&bank)>0 && valid(&bank) && bank.borrowers==g->p.borrowers);
        activate(A);
    }
    assert(g->clay.mode==LIGHT_FEAST);
    printf("Minimum folded clearance %.6f m\n",inside);
    if (getenv("DF_LAMP_NIGHT")) {
        // An isolated copy at the same table after dark. Never apply
        // this to a physical journey or use it to assert earned time.
        int end=(23-6)*60*MINUTE_TICKS;
        passTime(&g->p,(end+DAY_TICKS-g->p.clock)%DAY_TICKS);
        assert(localMinute(&g->p)==23*60 && valid(&g->p));
    }
    printf("Supper start minute %d\n",localMinute(&g->p));
    unsigned saved=timesSaved(0);
    int start=g->p.xp;
    V seat={0};
    float previous=0;
    for (int j=0;j<2*hz;j++) {
        if (j==hz*3/10) {
            DFMenuItem item;
            DFTapTarget light=stageHold(A,&item);
            assert(dfHostLift(light,item.x+item.w*.5,item.y+item.h*.5));
        }
        frameAt(1./hz);
        int tick=(j+1)*60/hz-18;
        assert(g->page==POTTERY && g->clay.mode==LIGHT_FEAST);
        assert(!!(g->p.borrowers&HULL_LIT)==(tick>0) && tradedPots(&g->p)==3);
        assert(g->clay.flash==(tick>0 && tick<=60 ? 61-tick : 0));
        DFMetalMetrics m=dfMetalMetrics();
        assert(dfHostFastMotion()==(tick>0 && tick<=DFLampTicks));
        if (tick<1) {
            assert(dfKettleTrace.seen[1]==1);
            seat=dfKettleTrace.pot[1].pos;
        } else {
            const DFLampTrace *lamp=&dfLampTrace;
            float age=fminf(tick-1,DFLampTicks);
            if (hz==120 && j%2 && tick>1 && tick<=DFLampTicks) age-=.5f;
            assert(fabsf(age-lamp->age)<.001f && !dfKettleTrace.seen[1]);
            assert(fabsf(betweenJoints(lamp->lamp.y,(V){0})-.378f)<.0001f);
            V eyelet=transform(&lamp->lamp,(V){0,.844f,0});
            if (age<=10) assert(betweenJoints(seat,lamp->lamp.pos)<.0001f);
            if (age>=10) assert(betweenJoints(eyelet,lamp->knot)<.0001f);
            assert(lamp->warm>=previous && lamp->warm<=1);
            if (age<=33) assert(!lamp->warm);
            if (age>=52) assert(lamp->warm==1 && m.localLights>0);
            previous=lamp->warm;
        }
        if (lampFilm) printf("LIGHT %d %d %d %d %d %u %u %u %u %.6f\n",j,g->poseTime,g->clay.row,
               g->clay.flash,g->p.borrowers,m.draws,m.triangles,m.shadowTriangles,m.allocatedKiB,m.gpuMs);
        sceneFilm("DF_LAMP_FILM",j,2*hz);
    }
    Save bank;
    assert(timesSaved(0)==saved+1 && load(0,&bank)>0 && valid(&bank));
    assert(bank.borrowers==g->p.borrowers && completed(&bank,Q_POTS));
    assert(bank.xp==g->p.xp && g->p.xp==start+30);
    if (hz==60 && !getenv("DF_LAMP_NIGHT")) eveningPaint();
    printf("PASS supper, one lamp and 30 XP at %d Hz\n",hz);
    printf("PASS three exchanges at %d Hz, %d frames, three saved moves\n",hz,frames*3);
}

// Exercise the actual menu commands on a disposable, equipped traveler.
// A return from a quote or a workshop review must never agree to it.
static void resumeGame(const char *name) {
    checkPanel(name);
    Save saved=afterMenuTick();
    int pin=g->pin;
    unsigned writes=timesSaved(g->slot);
    DFMenuItem button;
    DFTapTarget exit=stageHold(SELECT,&button);
    assert(!strcmp(button.name,"Resume game"));
    assert(dfHostLift(exit,button.x+button.w*.5,button.y+button.h*.5));
    draw();
    assert(g->page==PLAY && g->pin==pin && timesSaved(g->slot)==writes);
    assert(!memcmp(&saved,&g->p,sizeof saved));
}

// A second finger can scroll the list underneath an already-held
// footer button. Its slot, bounds, caption and key can all survive.
static void staleFooter(int button,int row) {
    DFMenuItem control;
    DFTapTarget stale=stageHold(button,&control);
    assert(dfHostTapCurrent(stale) && row!=g->row);
    chooseRow(TOUCH_ROW,row,0);
    assert(g->row==row);
    double x=control.x+control.w*.5,y=control.y+control.h*.5;
    assert(dfHostHit(x,y)==stale.hit);
    DFTapTarget fresh=dfHostTapTarget(stale.hit);
    assert(!strcmp(fresh.name,stale.name) && fresh.button==stale.button);
    assert(!dfHostTapCurrent(stale) && dfHostTapCurrent(fresh));
    Save before=afterMenuTick();
    unsigned writes=timesSaved(g->slot);
    int coins=g->p.gold;
    bool applied=dfHostLift(stale,x,y);
    draw();
    if (applied) fprintf(stderr,"Stale %s after switching to row %d, coins %d to %d\n",
                          stale.name,row,coins,g->p.gold);
    assert(!applied && timesSaved(g->slot)==writes);
    assert(!memcmp(&before,&g->p,sizeof before));
}

static void returnToGame(void) {
    assert(g->page==PLAY && g->p.weapon);
    openShop(g,BUY);
    draw();
    int purse=g->p.gold,held=stock(&g->p,COMB);
    staleFooter(A,2);
    activate(A);
    assert(stock(&g->p,COMB)==held+1 && g->p.gold==purse-5);
    activate(RIGHT);
    assert(g->shop==SELL && g->row==0);
    staleFooter(A,2);
    activate(A);
    assert(stock(&g->p,COMB)==held && g->p.gold==purse-3);
    activate(B);
    assert(g->page==PLAY);
    openPantry(g);
    draw();
    staleFooter(A,1);
    staleFooter(X,0);
    int tea=stock(&g->p,SUN_TEA);
    assert(tea>0);
    activate(A);
    assert(stock(&g->p,SUN_TEA)==tea-1);
    DFMenuItem control;
    DFTapTarget deposit=stageHold(X,&control);
    activate(RIGHT);
    assert(g->take && !dfHostTapCurrent(deposit));
    activate(A);
    assert(stock(&g->p,SUN_TEA)==tea);
    activate(B);
    assert(g->page==PLAY);
    for (int i=0;i<4;i++) {
        action(SELECT);
        assert(g->page==BOOK);
        chooseRow(TOUCH_TAB,PACK,0);
        activate(i==0 ? Y : i==1 ? X : SPRINT);
        if (!i) {
            assert(g->page==SUPPLIES);
            staleFooter(A,1);
            staleFooter(X,0);
            resumeGame("return-supplies");
        } else if (i==1) {
            assert(g->page==MOVES);
            chooseRow(TOUCH_PLAYBACK,0,0);
            dfHostTurn(.4);
            draw();
            assert(g->lesson.paused && g->spin>.3f);
            resumeGame("return-lesson");
            assert(!g->spin && !g->lesson.paused && !g->lesson.stageTime);
        } else {
            assert(g->page==MONEY);
            if (i==3) {
                chooseRow(TOUCH_ROW,INN_TRADE,0);
                activate(Y);
                assert(g->money.details);
            }
            resumeGame(i==2 ? "return-money" : "return-repairs");
        }
    }
    static const char *const titles[]={"bench","order","review","trial","tale","reply",
                                       "roll","swap","write","undo","choice","rules"};
    _Static_assert(COUNT(titles)==FLOOR_FIGHT,"workbench pages");
    for (int mode=BENCH_CARD;mode<FLOOR_FIGHT;mode++) {
        visitBench(g,mode);
        draw();
        char name[48];
        snprintf(name,sizeof name,"return-%s",titles[mode]);
        assert(g->page==WORKSHOP && g->bench.mode==mode);
        if (mode==FLOOR_CHOICE) {
            checkPanel(name);
            for (int i=0;i<appleDisplay.count;i++)
                assert(appleDisplay.regions[i].button!=SELECT);
            activate(B);
            assert(g->page==PLAY);
        } else resumeGame(name);
        assert(!g->bench.draw && !g->bench.age);
    }
    visitBench(g,FLOOR_CHOICE);
    draw();
    DFTapTarget walk=stageHold(A,&control);
    dfHostScroll(0,1);
    draw();
    assert(g->bench.row==1 && !dfHostTapCurrent(walk));
    assert(!dfHostLift(walk,control.x+control.w*.5,control.y+control.h*.5));
    activate(A);
    assert(g->bench.mode==FLOOR_RULES && g->bench.row==1);
    resumeGame("return-fight");
    puts("PASS return to play from supplies, paused move, two account pages and both paths through the workshop");
}

// A lost touch is a cancellation even if the practice arrow can trip a latch.
static void pressPractice(int button) {
    for (int i=0;i<appleDisplay.count;i++) {
        const TouchRegion *r=appleDisplay.regions+i;
        if (r->target!=TOUCH_PRESS || r->button!=button) continue;
        DFMenuItem item;
        assert(dfHostMenuItem(i,&item));
        int press=dfHostPress(item.x+item.w*.5,item.y+item.h*.5);
        assert(press==button);
        dfTouchSetContacts(press,false);
        return;
    }
    fprintf(stderr,"No hold %d, page %d mode %d\n",button,g->page,g->bench.mode);
    abort();
}
static void holdPractice(int button) {
    pressPractice(button);
    draw();
}
static void loadDrill(void) {
    Workshop *b=&g->bench;
    assert(g->page==WORKSHOP && b->mode==FLOOR_CHOICE);
    if (!b->row) chooseRow(TOUCH_BENCH_ROW,1,0);
    assert(b->row==1);
    activate(A);
    assert(b->mode==FLOOR_RULES);
    activate(A);
    assert(b->mode==FLOOR_FIGHT && dfHostLayout().analog);
}
static void drawFirefly(void) {
    Workshop *b=&g->bench;
    dfTouchSetMove(0,-1);
    for (int i=0;i<23 && b->z>TREAD_HOME;i++) draw();
    dfTouchSetMove(0,0);
    assert(b->z==TREAD_HOME);
    holdPractice(SHOT);
    while (b->clock>18 && b->phase==TREAD_WARN) draw();
    assert(fireflyWindow(g) && b->draw==NOCKED+pullTime(bowLimb(&g->p)) && !b->arrow);
}
static void leaveDrill(void) {
    activate(START);
    assert(g->bench.mode==FLOOR_REST && !dfHostLayout().analog);
    activate(X);
    assert(g->bench.mode==FLOOR_CHOICE);
}
static void floorHands(const char *name) {
    checkPanel(name);
    dfHostSetSurfaceSize(678,466,960,660,2,84,0,0,34);
    draw();
    DFControlSpace space={dfHostLayout(),84,0,594,432};
    for (int hand=1;hand>=0;--hand) {
        DFControlPlan plan=dfControlPreset(space,hand);
        dfHostSetControlFrames(&plan);
        draw();
        int holds=0;
        for (int i=0;i<appleDisplay.count;i++) {
            const TouchRegion *r=appleDisplay.regions+i;
            if (r->target!=TOUCH_PRESS) continue;
            DFMenuItem item;
            assert(dfHostMenuItem(i,&item));
            double x=item.x+.5*item.w,y=item.y+.5*item.h;
            assert((x<381)==plan.movementRight && dfHostPress(x,y)==r->button);
            assert(!dfHostHit(762-x,y));
            double drift=.41*item.w;
            assert(drift>18 && dfHostKeepPress(r->button,x+drift,y,drift));
            assert(!dfHostKeepPress(r->button,x,y-item.h,item.h));
            holds|=r->button;
        }
        assert(holds==(g->bench.fighting ? L|SHOT : A));
    }
}

static void guardLift(void) {
    const Workshop *b=&g->bench;
    activate(A);
    activate(A);
    assert(b->mode==FLOOR_ROUTE);
    floorHands("inspection");
    holdPractice(A);
    assert(!b->brake && b->note==WORK_LOW && strstr(appleDisplay.reading,"Keep holding"));
    dfTouchSetContacts(0,false);
    draw();
    assert(!b->brake && strstr(appleDisplay.reading,"Hold Brake"));
    leaveDrill();
    loadDrill();
    floorHands("hammer");
    for (int i=0;i<125 && !(b->phase==TREAD_FALL && b->clock==5);i++) draw();
    assert(b->phase==TREAD_FALL && b->clock==5 && treadHit(b));
    assert(strstr(appleDisplay.reading,"Hold Guard now"));
    holdPractice(L);
    assert(b->guard && b->shield && strstr(appleDisplay.reading,"Hold Guard to catch"));
    // A tap can raise the shield but cannot intercept a later blow.
    dfTouchSetContacts(0,false);
    for (int i=0;i<4;++i) draw();
    assert(b->lives==2 && b->hit && !b->shield && b->recoil && b->note==WORK_BREAK);
    leaveDrill();
    puts("PASS both grips, exposed steering side, early Guard release takes the blow");
}

static void practiceFloor(void) {
    Workshop *b=&g->bench;
    assert(g->p.area==DRILL_YARD && g->target==HAMMER_TREAD);
    activate(A);
    guardLift();
    // Cancel in a real scoring window, then follow the would-be shot
    // all the way past contact. Repeat with a deliberate release below.
    for (int k=0;k<5;++k) {
        loadDrill();
        if (!k) {
            holdPractice(SHOT);
            dfTouchSetMove(0,-1);
            float z=b->z;
            dfTouchCancelShot();
            draw();
            assert(!b->draw && !b->arrow && b->z<z && !b->cool);
        }
        drawFirefly();
        int clock=b->clock;
        switch (k) {
        case 0: dfTouchCancel(); break;
        case 1: dfTouchCancelShot(); break;
        case 2: dfHostPause(); dfHostResume(); break;
        case 3: // The pause can arrive just as the last finger lifts.
        case 4:
            if (k==3) dfTouchSetContacts(0,false);
            activate(START);
            assert(b->mode==FLOOR_REST && b->clock==clock);
            dfTouchCancel();
            if (k==4) draw();
            activate(A);
            assert(b->mode==FLOOR_FIGHT && b->clock==clock);
            break;
        }
        draw();
        assert(!b->draw && !b->arrow && !b->latch && !b->cool && !b->bolt && g->sound!=LOOSE);
        for (int i=0;i<TREAD_FLIGHT;i++) draw();
        assert(!b->arrow && !b->latch && !b->draw && !b->cool && !b->bolt &&
               b->phase==TREAD_WARN && b->clock==clock-1-TREAD_FLIGHT);
        leaveDrill();
    }
    loadDrill();
    drawFirefly();
    dfTouchSetContacts(0,false);
    draw();
    assert(b->arrow==TREAD_FLIGHT && b->latch==2 && b->bolt==SHAFT_DELAY && g->sound==LOOSE);
    dfTouchCancel();
    activate(START);
    assert(b->mode==FLOOR_REST && b->arrow==TREAD_FLIGHT);
    draw();
    activate(A);
    assert(b->mode==FLOOR_FIGHT);
    for (int i=TREAD_FLIGHT;i>0;i--) {
        assert(b->arrow==i && b->phase==TREAD_WARN);
        draw();
    }
    assert(b->phase==TREAD_LOCK && b->note==WORK_FLASH && !b->latch && !b->arrow);
    leaveDrill();
    puts("PASS five cancelled draws, movement kept on slide off, released Firefly caught at tick 11 across pause");
}

static void fittingBench(void) {
    Workshop *b=&g->bench;
    assert(g->target==SMITH && g->p.glass>=2 && !g->p.hammer && !g->p.spare);
    activate(A);
    assert(g->page==SHOP && g->shop==ANVIL);
    activate(Y);
    assert(g->page==WORKSHOP && b->mode==BENCH_CARD);
    checkPanel("talla-bench");
    int purse=g->p.gold,glass=g->p.glass;
    unsigned writes=timesSaved(g->slot);
    // All nine row transitions, including repeat taps on the story
    // row. Merely selecting a task must not start Talla's story.
    for (int i=0;i<3;i++) {
        for (int j=0;j<3;j++) {
            chooseRow(TOUCH_BENCH_ROW,i,0);
            chooseRow(TOUCH_BENCH_ROW,j,0);
            assert(!g->p.hammer && b->mode==BENCH_CARD && b->row==j);
        }
    }
    assert(writes==timesSaved(g->slot));
    chooseRow(TOUCH_BENCH_ROW,1,0);
    activate(A);
    assert(b->mode==BENCH_ORDER && b->choice==ASH_BOW);
    activate(LEFT);
    assert(b->choice==LIMBS);
    checkPanel("talla-glow");
    activate(RIGHT);
    activate(RIGHT);
    assert(b->choice==WILLOW_BOW);
    checkPanel("talla-willow");
    activate(X);
    assert(b->mode==BENCH_TRY && !b->draw && !b->arrow);
    checkPanel("talla-range");
    holdPractice(SHOT);
    dfTouchCancelShot();
    draw();
    assert(!b->draw && !b->arrow && g->sound!=LOOSE);
    holdPractice(SHOT);
    int full=NOCKED+pullTime(WILLOW_BOW);
    for (int i=1;i<full;i++) draw();
    assert(b->draw==full);
    dfTouchCancel();
    draw();
    assert(!b->draw && !b->arrow && g->sound!=LOOSE);
    holdPractice(SHOT);
    for (int i=1;i<full;i++) draw();
    dfTouchSetContacts(0,false);
    draw();
    assert(b->draw==full && b->arrow==55 && g->sound==LOOSE);
    holdPractice(SHOT);
    dfTouchCancel();
    draw();
    assert(b->draw==full && b->arrow==53);
    for (int i=0;i<53;i++) draw();
    assert(!b->draw && !b->arrow);
    activate(B);
    DFMenuItem button;
    DFTapTarget review=stageHold(A,&button);
    activate(RIGHT);
    assert(b->mode==BENCH_ORDER && b->choice==HORN_BOW && !dfHostTapCurrent(review));
    activate(LEFT);
    assert(b->choice==WILLOW_BOW);
    activate(A);
    assert(b->mode==BENCH_PAY);
    checkPanel("talla-quote");
    activate(B);
    assert(g->p.gold==purse && g->p.glass==glass && !g->p.hammer && writes==timesSaved(g->slot));
    activate(B);
    chooseRow(TOUCH_BENCH_ROW,2,0);
    activate(A);
    assert(b->mode==BENCH_ROLL && !rollTrouble(g));
    activate(A);
    assert(b->mode==BENCH_WRITE);
    activate(A);
    unsigned previous=g->p.spare;
    assert(previous && previous==tieRoll(&g->p));
    checkPanel("talla-paired");
    activate(LEFT);
    assert(b->row==2);
    activate(A);
    assert(b->mode==BENCH_UNDO && g->p.spare==previous);
    activate(B);
    assert(g->p.spare==previous && b->mode==BENCH_ROLL && b->row==2);
    activate(RIGHT);
    assert(!b->row);
    activate(B);
    chooseRow(TOUCH_BENCH_ROW,1,0);
    activate(A);
    assert(b->choice==WILLOW_BOW);
    activate(A);
    assert(b->mode==BENCH_PAY);
    activate(A);
    assert(b->mode==BENCH_ORDER && bowLimb(&g->p)==WILLOW_BOW &&
           g->p.gold==purse-LIMB_COST && g->p.glass==glass-1 && g->p.spare==previous);
    activate(B);
    chooseRow(TOUCH_BENCH_ROW,2,0);
    activate(A);
    activate(X);
    assert(b->mode==BENCH_ROLL && b->page==1);
    activate(X);
    activate(A);
    assert(b->mode==BENCH_SWAP);
    activate(A);
    assert(b->mode==BENCH_ROLL && bowLimb(&g->p)==ASH_BOW && previous!=g->p.spare &&
           g->p.gold==purse-LIMB_COST && g->p.glass==glass-1 && valid(&g->p));
    puts("PASS Talla, direct rows, cancelled and released trial, paid once, kept and swapped spare");
}

// Sample every limb and the firefly binding in the same earned outfit.
static void practiceLine(int hz) {
    Workshop *b=&g->bench;
    dfHostSetSurfaceSize(678,466,960,660,2,84,0,0,34);
    dfHostConfigureDisplay(hz,2);
    draw();
    activate(A);
    activate(Y);
    chooseRow(TOUCH_BENCH_ROW,1,0);
    activate(A);
    int frames=2*hz,purse=g->p.gold,glass=g->p.glass;
    bool film=getenv("DF_RANGE_FILM");
    for (int i=0;i<=LIMBS;i++) {
        if (i) activate(RIGHT);
        assert(g->page==WORKSHOP && b->mode==BENCH_ORDER && b->choice==i);
        activate(X);
        assert(b->mode==BENCH_TRY && !b->draw && !b->arrow);
        int full=NOCKED+pullTime(i==LIMBS ? ASH_BOW : i);
        for (int j=0;j<frames;j++) {
            if (!j) dfTouchSetContacts(SHOT,false);
            if (j==hz) dfTouchSetContacts(0,false);
            frameAt(1./hz);
            int tick=(j+1)*60/hz,elapsed=tick-61;
            assert(b->draw==(elapsed>=55 ? 0 : tick<full ? tick : full));
            assert(b->arrow==(elapsed<0 || elapsed>=55 ? 0 : 55-elapsed));
            bool moving=b->arrow ? elapsed<=17 : b->draw>0 && b->draw<full;
            assert(dfHostFastMotion()==moving);
            if (b->arrow) {
                // On a 120 Hz callback the completed fixed step is
                // presented half a tick behind. The next callback
                // draws that step at its exact endpoint.
                float time=hz==120 ? fmaxf(0,(j+1)*60.f/hz-61.5f) : elapsed;
                int limb=i==LIMBS ? ASH_BOW : i;
                float end=156+14*(weapon(BOW)->reach+stringExtra(limb));
                float tip=128+(end-128)*fminf(1,time/17);
                if (fabsf(appleDisplay.range.tip-tip)>=.001f)
                    fprintf(stderr,"Limb %d frame %d tick %d flight %.2f back %.2f tip %.3f expected %.3f\n",
                            i,j,tick,time,appleDisplay.ride.age,appleDisplay.range.tip,tip);
                assert(fabsf(appleDisplay.range.tip-tip)<.001f);
                assert(fabsf(appleDisplay.range.nock-fminf(tip-69,87))<.001f);
                bool arrived=strstr(appleDisplay.reading,"Reached")!=NULL;
                assert(arrived==(time>=17));
                assert(arrived || strstr(appleDisplay.reading,"In flight"));
            } else {
                assert(appleDisplay.range.nock==appleDisplay.range.tail);
                assert(!strstr(appleDisplay.reading,"Reached"));
                if (b->draw==full) assert(appleDisplay.range.tip==128);
            }
            if (film) {
                DFMetalMetrics m=dfMetalMetrics();
                printf("RANGE %d %d %d %d %d %d %u %u %u %.5f\n",i*frames+j,g->poseTime,i,
                       tick,b->draw,b->arrow,m.draws,m.triangles,m.allocatedKiB,m.gpuMs);
                sceneFilm("DF_RANGE_FILM",i*frames+j,(LIMBS+1)*frames);
            }
        }
        activate(B);
        assert(g->p.gold==purse && g->p.glass==glass && !g->p.hammer);
    }
    printf("PASS four shots at %d Hz, %d frames, unchanged purse, sky glass and bow\n",hz,4*frames);
}

static void floorTap(int bit) {
    DFMenuItem item;
    DFTapTarget t=stageHold(bit,&item);
    assert(dfHostLift(t,item.x+item.w*.5,item.y+item.h*.5));
}

static void rehearse(bool fight,int tick) {
    const Workshop *b=&g->bench;
    if (!fight) {
        if (tick==52) assert(b->brake==1);
        if (tick==240) assert(!b->cog);
        inspectionInput(tick,pressPractice,floorTap);
        return;
    }
    switch (tick) {
        case 18: assert(b->z==TREAD_HOME); break;
        case 66:
            assert(fireflyWindow(g) && b->clock==18 && b->draw==NOCKED+pullTime(bowLimb(&g->p)));
            break;
        case 90: assert(b->phase==TREAD_LOCK && b->note==WORK_FLASH); break;
        case 208: assert(b->step==1 && b->phase==TREAD_FALL && treadHit(b)); break;
        case 216: assert(b->phase==TREAD_LOCK && b->note==WORK_CATCH && !b->hit); break;
        case 328: assert(b->step==2 && b->phase==TREAD_FALL); break;
        case 334: assert(b->stop && b->z>.22f && treadReady(b,b->lane)); break;
    }
    hammerInput(tick,pressPractice,floorTap);
}

static void checkFloorPose(int hz,int f,bool fight,DFYardArrow *release) {
    const Workshop *b=&g->bench;
    int tick=(f+1)*60/hz;
    bool active=b->mode==(fight ? FLOOR_FIGHT : FLOOR_ROUTE);
    assert(dfHostFastMotion()==active);
    if (!active) {
        assert(b->mode==FLOOR_RESULT && b->won && !dfYardTrace.flying);
        return;
    }
    assert(tick==b->time);
    float half=hz==120 && f%2;
    if (!half) {
        assert(dist(dfYard.feet.x-b->x,dfYard.feet.z-b->z)<.0001f);
        for (int k=0;k<TREAD_POSTS;k++) {
            assert(fabsf(dfYard.height[k]-treadHeight(b,k))<.0001f);
            if (!fight && !b->spark)
                assert(fabsf(remainderf(dfYard.turn[k]-treadGear(b,k)*.5f*PI,2*PI))<.0001f);
        }
    }
    if (!fight) return;
    if (tick==66 && !half) {
        assert(appleDisplay.grip.nocked);
        *release=(DFYardArrow){appleDisplay.grip.hand,appleDisplay.grip.point};
        assert(fabsf(betweenJoints(release->tail,release->tip)-.886f)<.0001f);
    }
    assert(dfYardTrace.flying==(tick>=67 && tick<=78));
    if (!dfYardTrace.flying) return;
    float age=fmaxf(0,tick-67-(half ? .5f : 0));
    V end=dfYardTrace.end;
    V path=addV(end,scaleV(release->tip,-1));
    V actual=dfYardTrace.tip;
    V expected=addV(release->tip,scaleV(path,age/(float)TREAD_FLIGHT));
    if (betweenJoints(actual,expected)>.0001f)
        fprintf(stderr,"Floor %d Hz frame %d tick %d back %.3f age %.3f tip error %.5f\n",
                hz,f,tick,appleDisplay.poseBack,dfYardTrace.flight,betweenJoints(actual,expected));
    assert(fabsf(dfYardTrace.flight-age)<.0001f && betweenJoints(actual,expected)<.0001f);
    assert(fabsf(betweenJoints(actual,dfYardTrace.tail)-.886f)<.0001f);
    if (!age) assert(betweenJoints(dfYardTrace.tail,release->tail)<.0001f);
    if (tick==78) {
        assert(b->phase==TREAD_LOCK && b->note==WORK_FLASH && !b->arrow);
        assert(fabsf(dist(end.x-treadDot(1),end.z-TREAD_LATCH)-.33f)<.001f);
        assert(fabsf(end.y-treadHeight(b,1)-.477f)<.001f);
    }
}

static void bothFloors(int hz) {
    const Workshop *b=&g->bench;
    dfHostSetSurfaceSize(678,466,960,660,2,84,0,0,34);
    dfHostConfigureDisplay(hz,2);
    draw();
    assert(g->target==HAMMER_TREAD);
    activate(A);
    assert(g->page==WORKSHOP && b->mode==FLOOR_CHOICE && !b->row);
    activate(A);
    assert(b->mode==FLOOR_RULES);
    activate(A);
    assert(b->mode==FLOOR_ROUTE);
    bool film=getenv("DF_TREAD_FILM");
    DFYardArrow release={0};
    int frames=(InspectionTicks+HammerTicks)*hz/60,split=InspectionTicks*hz/60;
    for (int j=0;j<frames;j++) {
        if (j==split) {
            assert(b->mode==FLOOR_RESULT && b->won && (g->p.hammer&BRAKED_HAMMER));
            activate(A);
            loadDrill();
        }
        int f=j<split ? j : j-split;
        if (!(f*60%hz)) {
            int tick=f*60/hz;
            rehearse(j>=split,tick);
        }
        frameAt(1./hz);
        assert(g->page==WORKSHOP && !b->hit && b->lives==3);
        checkFloorPose(hz,f,j>=split,&release);
        if (film) {
            DFMetalMetrics m=dfMetalMetrics();
            printf("TREAD %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %.6f %.6f %.6f %u %u %u %.5f\n",
                   j,g->poseTime,b->mode,b->time,b->phase,b->step,b->lane,b->clock,b->draw,b->arrow,b->wheel,
                   b->guard,b->stop,b->cog,b->spark,b->x,b->z,b->stride,m.draws,m.triangles,m.allocatedKiB,m.gpuMs);
            sceneFilm("DF_TREAD_FILM",j,frames);
        }
    }
    assert(b->mode==FLOOR_RESULT && b->won && (g->p.hammer&CLEAN_HAMMER) &&
           (g->p.hammer&MEND_HAMMER) && valid(&g->p));
    printf("PASS inspection and three clean catches at %d Hz, %d frames\n",hz,frames);
}

// Sample a full slow turn from either side. Turning the traveler's head
// through the assist must never make the view reverse direction.
static void shelfTurn(void) {
    static Game sweep;
    float slow=10,fast=0;
    for (int sign=-1;sign<=1;sign+=2) {
        sweep=*g;
        const float step=2*PI/720;
        for (int i=0;i<=720;i++) {
            float before=sweep.view.orbit;
            sweep.p.yaw=g->p.yaw+sign*step*i;
            updateCamera(&sweep,true);
            if (i) {
                float change=1-sign*.936f*(sweep.view.orbit-before)/step;
                slow=fminf(slow,change);
                fast=fmaxf(fast,change);
            }
        }
    }
    assert(slow>.2f && fast<1.8f);
    sweep.opt.steady=true;
    updateCamera(&sweep,true);
    assert(!sweep.view.orbit && !sweep.view.lift && !sweep.view.rise);
    sweep.opt.steady=false;
    sweep.opt.assist=false;
    updateCamera(&sweep,true);
    assert(!sweep.view.orbit && !sweep.view.lift && !sweep.view.rise);
    printf("Shelf %s slow %.3f fast %.3f\n",places[g->p.area].name,slow,fast);
}

// These are the neighboring jar, worktop, wall, wardrobe door, nearest
// stack of hats and empty wall beside the case. Project each through the
// real first-person lens rather than counting an offscreen miss.
static void missPerch(int house,ScenePoint good) {
    static const V adjacent[KITTENS]={
        {-5.54f,1.04f,.52f},{5.12f,.94f,-1.03f},{-5.96f,.47f,-2.6f},
        {5.91f,1.84f,2.34f},{6.4f,1.06f,-1.92f},{-5.98f,1.08f,-2.88f}
    };
    Point uv;
    assert(dfWorldToHUD(adjacent[house],&uv));
    DFTouchLayout l=dfHostLayout();
    double x=l.x+l.scale*uv.x,y=l.y+l.scale*uv.z;
    assert(x>=0 && x<l.screenWidth && y>=0 && y<l.screenHeight);
    assert(dfWorldHit(g,l.screenWidth,l.screenHeight,x,y)!=KITTEN+house+1);
    assert(!dfHostSceneLift(good.tap,x,y));
    if (house==TALLA_HOUSE) {
        const V spot[]={{5.072f,1.128f,-1.55f},{5.45f,1.639f,-2.269f},
                        {5.37f,1.117f,-.86f},{5.45f,1.806f,-1.83f}};
        for (int i=0;i<COUNT(spot);i++) {
            assert(dfWorldToHUD(spot[i],&uv));
            x=l.x+l.scale*uv.x; y=l.y+l.scale*uv.z;
            assert(x>=0 && x<l.screenWidth && y>=0 && y<l.screenHeight);
            int subject=dfWorldHit(g,l.screenWidth,l.screenHeight,x,y);
            assert((subject==KITTEN+house+1)==(i<2));
        }
    }
}

// Look along the ladle from a walkable spot beyond Talla's table.
// The stem crosses the plume. A billboard drawn over the handle will
// brighten the wood as well as the air on either side of it.
static void stew(void) {
    static Game room;
    room=*g;
    room.p.x=5.4f;
    room.p.z=-4.19f;
    assert(!solid(TALLA_KITCHEN,room.p.x,room.p.z,.32f));
    room.opt.firstPerson=true;
    room.face=room.p.yaw=atan2f(3.7f-room.p.x,-3.4f-room.p.z);
    room.pitch=.142f;
    updateCamera(&room,true);
    int w=appleDisplay.width,h=appleDisplay.height;
    size_t bytes=(size_t)w*h*4;
    unsigned char *cool=malloc(bytes),*hot=malloc(bytes);
    assert(cool && hot);
    unsigned low=0,n=0;
    for (int i=0;i<3;i++) {
        @autoreleasepool {
            assert(dfGLBeginFrame(w,h,NULL));
            if (i==1) dfFXColdFrame();
            assert(dfMotionDraw(&room,g));
            assert(dfMetalReadBGRA(i==1 ? cool : hot,w,h));
            DFMetalMetrics m=dfMetalMetrics();
            if (!i) n=m.particles;
            if (i==1) low=m.particles;
            if (i==2) {
                assert(n==m.particles);
                saveFrame("stew");
            }
        }
    }
    int mist=0,peak=0,left=0,right=0,stem=0;
    Point uv;
    assert(dfWorldToHUD((V){3.83f,1.24f,-3.46f},&uv));
    int x=appleDisplay.x+lroundf(uv.x*appleDisplay.hudWidth/640);
    int y=appleDisplay.y+lroundf(uv.z*appleDisplay.hudHeight/480);
    for (int j=0;j<h;j++) for (int i=0;i<w;i++) {
        size_t p=((size_t)j*w+i)*4;
        int diff=abs(hot[p]-cool[p]);
        if (diff>peak) peak=diff;
        if (diff>8) {
            ++mist;
            if (abs(j-y)<8 && abs(i-x)<107) {
                if (i<x) ++left;
                else ++right;
            }
        }
        if (abs(j-y)<=3 && abs(i-x)<=3 && diff) ++stem;
    }
    printf("Talla's stew %u extra sprites, %d pixels, peak %d, ladle (%d,%d) %d | %d | %d\n",
           n-low,mist,peak,x,y,left,stem,right);
    fflush(stdout);
    assert(n>=low+5 && n<=low+10 && mist>1000 && peak>21 && peak<=155);
    assert(left>40 && right>40 && !stem);
    free(hot);
    free(cool);
}

// An earned stop on the way to Crumb. Approach in third person,
// then look down into the pot. A spoonful should never come from a
// corner of the table or from the air above the pot.
static void tasteStew(void) {
    const int site=HOMELY+TALLA_HOUSE;
    assert(g->p.area==TALLA_KITCHEN && g->target==site);
    dfHostConfigureDisplay(60,2);
    g->opt.res=2;
    float initial=g->pitch;
    shelfTurn();
    int turn=g->household.again,coins=g->p.gold;
    ScenePoint tap={0};
    int failure[4]={0},checks=0;
    for (int k=0;k<COUNT(handheldLayouts);k++) {
        const int *p=handheldLayouts[k];
        int w=p[0],h=p[1];
        dfHostSetSurfaceSize(w,h,w*p[6],h*p[6],p[6],p[2],p[3],p[4],p[5]);
        DFControlSpace space={dfHostLayout(),p[2],p[4],w-p[2]-p[3],h-p[4]-p[5]};
        for (int hand=0;hand<2;hand++) {
            DFControlPlan plan=dfControlVisible(dfControlPreset(space,hand),space.hud,false);
            dfHostSetControlFrames(&plan);
            for (int angle=0;angle<3;angle++) {
                g->opt.firstPerson=angle==2;
                g->pitch=angle ? .31f : initial;
                updateCamera(g,true);
                draw();
                draw();
                if (!k && !hand) {
                    char shot[24];
                    snprintf(shot,sizeof shot,"serve-%d",angle);
                    saveFrame(shot);
                }
                tap=subjectPoint(&plan,site+1);
                assert(dfHostSceneLift(tap.tap,tap.x,tap.y));
                dfHostCancel();
                static const V spot[]={
                    {3.7f,1.078f,-3.4f},{3.913f,1.355f,-3.498f},
                    {2.661f,.775f,-3.853f},{3.7f,1.615f,-3.4f}
                };
                for (int i=0;i<COUNT(spot);i++) {
                    Point uv;
                    assert(dfWorldToHUD(spot[i],&uv));
                    double x=space.hud.x+space.hud.scale*uv.x,y=space.hud.y+space.hud.scale*uv.z;
                    assert(x>=0 && x<w && y>=0 && y<h);
                    if ((dfWorldHit(g,w,h,x,y)==site+1)!=(i<2)) failure[i]++;
                }
                draw();
                assert(g->page==PLAY && g->target==site && g->household.again==turn);
                checks++;
            }
        }
    }
    printf("Taste %d views, misses at pot %d handle %d, unwanted table %d air %d\n",
           checks,failure[0],failure[1],failure[2],failure[3]);
    fflush(stdout);
    for (int i=0;i<COUNT(failure);i++) assert(!failure[i]);
    assert(dfHostSceneLift(tap.tap,tap.x,tap.y));
    draw();
    assert(g->page==TALK && g->dialog==site && g->household.again==turn+1);
    assert(g->p.hp==100 && g->energy==100 && g->mana==100 && g->p.gold==coins);
    assert(!dfHostSceneLift(tap.tap,tap.x,tap.y));
    printf("PASS taste the stew %d views and cancellations, one serving\n",checks);
}

// Each visit is an actual save immediately before taking the kitten
// in opendoors. Keep the original camera, then look at the hiding place
// from the same spot through each lens.
static void kittenVisit(int house) {
    int site=KITTEN+house,count=kittensFound(&g->p);
    assert(g->p.area==sites[site].area && g->target==site && !hasKitten(&g->p,house));
    const char *name=kittenNames[house];
    V face=dfKittenPerch(house);
    face.y+=house==SWEET_HOUSE ? .12f : house==LOST_HOUSE ? .22f : .17f;
    dfHostConfigureDisplay(60,2);
    g->opt.res=2;
    const float initial=g->p.yaw,level=g->pitch;
    shelfTurn();
    if (house==TALLA_HOUSE) {
        dfHostSetSurfaceSize(678,466,2034,1398,3,84,0,0,34);
        stew();
    }
    ScenePoint tap={0};
    int probes=0;
    for (int k=0;k<COUNT(handheldLayouts);++k) {
        const int *p=handheldLayouts[k];
        int w=p[0],h=p[1];
        dfHostSetSurfaceSize(w,h,w*p[6],h*p[6],p[6],p[2],p[3],p[4],p[5]);
        DFControlSpace space={dfHostLayout(),p[2],p[4],w-p[2]-p[3],h-p[4]-p[5]};
        for (int hand=0;hand<2;++hand) {
            DFControlPlan plan=dfControlVisible(dfControlPreset(space,hand),space.hud,false);
            dfHostSetControlFrames(&plan);
            for (int angle=0;angle<3;++angle) {
                g->opt.firstPerson=angle==2;
                g->p.yaw=g->face=!angle ? initial : atan2f(face.x-g->p.x,face.z-g->p.z);
                g->pitch=!angle ? level : atan2f(1.61f-face.y,dist(face.x-g->p.x,face.z-g->p.z));
                updateCamera(g,true);
                draw();
                dfCheckPadContact=house==TALLA_HOUSE;
                draw();
                if (dfCheckPadContact) {
                    dfCheckPadContact=false;
                    assert(fabsf(dfHotelTrace.toeHeight[house]-dfCrumbPlace.y)<.003f);
                    assert(dfHotelTrace.floorHeight[house]>dfCrumbPlace.y-.006f);
                }
                assert(g->target==site && !hasKitten(&g->p,house));
                assert(eye.y<4.55f && eye.y+fabsf(eye.x)<places[g->p.area].width+3.67f);
                int offered=0;
                for (int i=0;i<dfHostSceneCount();++i) {
                    DFMenuItem item;
                    DFSceneTarget target;
                    if (dfHostSceneItem(i,&plan,&target,&item) && target.subject==site+1) ++offered;
                }
                Point uv;
                assert(dfWorldToHUD(face,&uv));
                double x=space.hud.x+uv.x*space.hud.scale,y=space.hud.y+uv.z*space.hud.scale;
                int picked=dfHostSceneHit(x,y).subject;
                if (offered!=1 || picked!=site+1)
                    fprintf(stderr,"Miss %s layout %d hand %d angle %d, hit %d offered %d\n",
                            name,k,hand,angle,picked,offered);
                assert(offered==1 && picked==site+1);
                tap=subjectPoint(&plan,site+1);
                if (angle==2) missPerch(house,tap);
                if (!k) {
                    char frame[48];
                    snprintf(frame,sizeof frame,"kitten-%s-%d",name,3*hand+angle);
                    saveFrame(frame);
                }
                assert(dfHostSceneLift(tap.tap,tap.x,tap.y));
                dfHostCancel();
                draw();
                assert(g->page==PLAY && g->target==site && !hasKitten(&g->p,house));
                ++probes;
            }
        }
    }
    assert(dfHostSceneLift(tap.tap,tap.x,tap.y));
    draw();
    assert(g->page==TALK && g->dialog==site && hasKitten(&g->p,house));
    assert(!dfHostSceneLift(tap.tap,tap.x,tap.y) && !dfHostSceneCount());
    assert(kittensFound(&g->p)==count+1 && !homesOpen(&g->p,site));
    printf("PASS kitten %s %d views and cancellations, %d of %d\n",name,probes,count+1,KITTENS);
}


// Probe the reachable floor around the real pot on disposable copies
// of this visit. The actual stick approach and tap are exercised below.
static void hotelFloor(void) {
    const int site=HOMELY+CAT_HOUSE;
    int starts=0,blocked=0,lost=0,minimum=4;
    float closest=99,peak=0,separation=99;
    static Game copy;
    for (int away=-1;away<KITTENS;away++) for (int z=-7;z<=10;z++) for (int x=-10;x<=10;x++) {
        copy=*g;
        for (int i=0;i<=away;i++) assert(homesVisit(&copy,CAT_BASKETS));
        assert(houseCat(&copy.p)==away);
        copy.p.x=sites[site].x+.246f*x;
        copy.p.z=sites[site].z+.246f*z;
        if (solid(CAT_HOTEL,copy.p.x,copy.p.z,.32f) || nearest(&copy)!=site) continue;
        copy.target=site;
        ++starts;
        assert(!homesVisit(&copy,site) && copy.household.feather==420);
        dfHotelAdvance(NULL);
        V last[KITTENS];
        float gap=99,nearby=99;
        int pair=0,tick=0;
        unsigned leaps=0;
        for (int i=0;i<=420;i++) {
            if (i) {
                ++copy.poseTime;
                --copy.household.feather;
            }
            dfHotelAdvance(&copy);
            for (int j=0;j<KITTENS;j++) {
                if (j==away) continue;
                float bat;
                V pos=dfHotelPosition(j,&bat);
                if (bat>.93f) leaps|=1<<j;
                if (i) peak=fmaxf(peak,betweenJoints(pos,last[j]));
                last[j]=pos;
                gap=fminf(gap,dist(pos.x-copy.p.x,pos.z-copy.p.z));
                for (int k=0;k<j;k++) if (k!=away && betweenJoints(pos,last[k])<nearby) {
                    nearby=betweenJoints(pos,last[k]);
                    pair=10*k+j;
                    tick=i;
                }
                if (!i || i==420) {
                    V bed=j==5 ? dfKittenChair() : dfKittenBed(j);
                    assert(betweenJoints(pos,bed)<.001f);
                }
            }
        }
        int jumped=__builtin_popcount(leaps);
        if (jumped<minimum) minimum=jumped;
        if (!jumped) ++lost;
        if (nearby<.37f) printf("Pair %.2f %.2f %d gap %.4f at %d away %d\n",copy.p.x,copy.p.z,pair,nearby,tick,away);
        separation=fminf(separation,nearby);
        if (gap<.43f) ++blocked;
        closest=fminf(gap,closest);
    }
    printf("Hotel %d starts, %d crossed the boots, %d lost all jumps, %d minimum, closest %.5f pairs %.5f peak %.5f\n",
           starts,blocked,lost,minimum,closest,separation,peak);
    assert(starts>=1000 && !blocked && !lost && peak<.115f && separation>.385f);
    dfHotelAdvance(NULL);
    dfHotelAdvance(g);
}

// Direct hits cycle the original choice. No guest can also be
// sleeping here while visiting the cottage.
static void basketChoices(void) {
    dfHostSetSurfaceSize(678,466,960,660,2,84,0,0,34);
    dfHostConfigureDisplay(60,2);
    DFControlSpace space={dfHostLayout(),84,0,594,432};
    DFControlPlan plan=dfControlVisible(dfControlPreset(space,0),space.hud,false);
    dfHostSetControlFrames(&plan);
    draw();
    for (int j=0;j<=KITTENS;j++) {
        assert(g->target==CAT_BASKETS);
        ScenePoint bed=subjectPoint(&plan,CAT_BASKETS+1);
        int was=houseCat(&g->p),who=j%KITTENS;
        assert(dfHostSceneLift(bed.tap,bed.x,bed.y));
        dfHostCancel();
        draw();
        assert(houseCat(&g->p)==was);
        assert(dfHostSceneLift(bed.tap,bed.x,bed.y));
        draw();
        assert(g->page==TALK && houseCat(&g->p)==who && strstr(g->msg,kittenNames[who]));
        assert(!dfHostSceneLift(bed.tap,bed.x,bed.y));
        activate(A);
        draw();
        assert(g->page==PLAY && valid(&g->p));
        assert(dfHotelTrace.active==(((1<<KITTENS)-1)^(1<<who)));
        for (int k=0;k<KITTENS;k++) assert(dfHotelTrace.draws[k]==(k!=who));
    }
    puts("PASS six cottage guests, a second turn, seven cancellations and seven selections");
}

static void featherViews(void) {
    int site=HOMELY+CAT_HOUSE,spots=0,edge=0;
    dfHostConfigureDisplay(60,2);
    g->opt.res=2;
    float initial=g->pitch;
    shelfTurn();
    DFControlPlan plan={0};
    for (int k=0;k<COUNT(handheldLayouts);k++) {
        const int *p=handheldLayouts[k];
        int w=p[0],h=p[1];
        dfHostSetSurfaceSize(w,h,w*p[6],h*p[6],p[6],p[2],p[3],p[4],p[5]);
        DFControlSpace space={dfHostLayout(),p[2],p[4],w-p[2]-p[3],h-p[4]-p[5]};
        for (int hand=0;hand<2;hand++) {
            plan=dfControlVisible(dfControlPreset(space,hand),space.hud,false);
            dfHostSetControlFrames(&plan);
            for (int view=0;view<3;view++) {
                g->opt.firstPerson=view==2;
                g->pitch=view ? .53f : initial;
                updateCamera(g,true);
                draw();
                draw();
                assert(g->target==site && !g->household.feather);
                ScenePoint toy=subjectPoint(&plan,site+1);
                assert(dfHostSceneLift(toy.tap,toy.x,toy.y));
                dfHostCancel();
                for (int i=0;i<8;i++) {
                    double x=toy.x+21.75*cos(2*PI*i/8),y=toy.y+21.75*sin(2*PI*i/8);
                    if (dfHostSceneHit(x,y).subject==site+1) ++edge;
                    else fprintf(stderr,"Edge miss layout %d hand %d view %d offset %d at %.3f,%.3f scene %d control %d\n",
                                 k,hand,view,i,x,y,dfWorldHit(g,w,h,x,y),dfControlHit(&plan,x,y));
                }
                draw();
                assert(!g->household.feather);
                ++spots;
            }
        }
    }
    printf("Cover feather %d views and cancellations, %d/%d hits at 21.75 points\n",spots,edge,spots*8);
    assert(edge==8*spots);
    // While the first four are still racing home, issue a second
    // tap. Stopping the host must also drop a queued tap and preserve
    // the current pose. This is a separate test from the film.
    g->opt.firstPerson=false;
    updateCamera(g,true);
    draw();
    draw();
    ScenePoint start=subjectPoint(&plan,site+1);
    assert(dfHostSceneLift(start.tap,start.x,start.y));
    draw();
    assert(g->household.feather==420);
    float peak=0;
    for (int i=1;i<=748;i++) {
        DFHotelTrace before=dfHotelTrace;
        if (i==116 || i==368) {
            ScenePoint press=subjectPoint(&plan,site+1);
            assert(dfHostSceneLift(press.tap,press.x,press.y));
            int left=g->household.feather;
            dfHostPause();
            draw();
            assert(g->household.feather==left);
            dfHostResume();
        }
        if (i==328) {
            ScenePoint tap=subjectPoint(&plan,site+1);
            assert(dfHostSceneLift(tap.tap,tap.x,tap.y));
        }
        draw();
        assert(g->household.feather==420-(i<328 ? i : i-328));
        assert(dfHotelTrace.active==before.active);
        for (int j=0;j<KITTENS;j++) {
            const DFKittenPose *now=dfHotelTrace.traveler+j,*was=before.traveler+j;
            peak=fmaxf(peak,betweenJoints(now->feet,was->feet));
        }
    }
    printf("Waves two plays, two interruptions, repeated while returning, max step %.4f m\n",peak);
    assert(!g->household.feather && peak<.115f);
}

// An earned pause at the baskets, before choosing anybody. Walk to
// the pot with the stick and let the entire seven-second action finish.
static void sleepyPaw(int hz) {
    dfHostSetSurfaceSize(678,466,960,660,2,84,0,0,34);
    dfHostConfigureDisplay(hz,2);
    DFControlSpace space={dfHostLayout(),84,0,594,432};
    DFControlPlan plan=dfControlVisible(dfControlPreset(space,0),space.hud,false);
    dfHostSetControlFrames(&plan);
    g->opt.res=2;
    draw();
    assert(g->p.area==CAT_HOTEL && g->target==CAT_BASKETS &&
           (g->p.homes&CATS_HOME) && houseCat(&g->p)<0);
    if (hz==60) hotelFloor();
    saveFrame("before-choosing");
    const char *film=getenv("DF_PAW_FILM");
    int site=HOMELY+CAT_HOUSE;
    g->p.yaw=g->face=atan2f(-1.57f-g->p.x,-1.95f-g->p.z);
    updateCamera(g,true);
    for (int i=0;i<84 && dist(g->p.x+1.57f,g->p.z+1.95f)>.083f;i++) {
        dfTouchSetMove(0,.8f);
        draw();
    }
    dfTouchSetMove(0,0);
    draw();
    printf("Paw %.3f %.3f target %d expected %d\n",g->p.x,g->p.z,g->target,site);
    assert(g->target==site && !g->household.feather);
    g->p.yaw=g->face=atan2f(-2.08f-g->p.x,-3.55f-g->p.z);
    g->pitch=.53f;
    g->opt.firstPerson=film && !strcmp(film,"nose");
    updateCamera(g,true);
    draw();
    draw();
    saveFrame("before-feather");
    printf("Lens %d at %.4f %.4f %.4f range %.4f yaw %.4f pitch %.4f\n",g->opt.firstPerson,eye.x,eye.y,eye.z,
           dist(eye.x+2.7f,eye.z+.4f),g->p.yaw,g->pitch);
    ScenePoint toy=subjectPoint(&plan,site+1);
    assert(dfHostSceneLift(toy.tap,toy.x,toy.y));
    draw();
    assert(g->page==PLAY && g->household.feather==420);
    dfCheckPadContact=true;
    int touches=0;
    float contact[KITTENS]={9,9,9,9,9,9},minY=9,minSole=9,slide=0,bodyStep=0;
    DFHotelTrace last={0};
    // The fast display first reuses the last whole pose and presents
    // the final half step before the resting sample. Include both.
    const int frames=7*hz+1+(hz==120);
    int firstTick=g->poseTime,recorded=0;
    const char *points=getenv("DF_PAW_POINTS");
    FILE *shared=points ? fopen(points,"wb") : NULL;
    assert(!points || shared);
    for (int i=0;i<frames;i++) {
        if (i) frameAt(1./hz);
        if (!i || i*2==3*hz || i==3*hz || i==6*hz || i==7*hz) {
            char frame[40];
            snprintf(frame,sizeof frame,"pounce-%03d",i*60/hz);
            saveFrame(frame);
        }
        const DFHotelTrace *trace=&dfHotelTrace;
        assert(trace->active==(1<<KITTENS)-1);
        for (int j=0;j<KITTENS;j++) {
            const DFKittenPose *k=trace->traveler+j;
            assert(trace->draws[j]==1);
            if (i) bodyStep=fmaxf(bodyStep,betweenJoints(k->feet,last.traveler[j].feet));
            minY=fminf(minY,trace->floorHeight[j]);
            minSole=fminf(minSole,trace->toeHeight[j]);
            if (k->bat>.93f) {
                V touch=trace->tip;
                touch.x+=.026f; touch.y-=.100f; touch.z+=.041f;
                contact[j]=fminf(contact[j],betweenJoints(touch,trace->toe[j][k->lead]));
            }
            if (i) for (int n=0;n<4;n++) {
                V at=trace->sole[j][n],was=last.sole[j][n];
                if (at.y<.005f && was.y<.005f) {
                    ++touches;
                    slide=fmaxf(slide,dist(at.x-was.x,at.z-was.z));
                }
            }
        }
        if (!appleDisplay.poseBack && g->poseTime-firstTick==2*recorded) {
            if (shared) {
                assert(fwrite(&trace->tip,sizeof(V),1,shared)==1);
                assert(fwrite(trace->sole,sizeof trace->sole,1,shared)==1);
                assert(fwrite(trace->toe,sizeof trace->toe,1,shared)==1);
            }
            ++recorded;
        }
        last=*trace;
        if (film) {
            DFMetalMetrics m=dfMetalMetrics();
            printf("PAW %d %d %d %.3f %u %u %u %.5f\n",i,g->poseTime,
                   g->household.feather,appleDisplay.poseBack,m.draws,m.triangles,m.allocatedKiB,m.gpuMs);
            printf("HUNT %d %d %d %.5f %.5f %.5f",i,trace->active,trace->travel,
                   trace->tip.x,trace->tip.y,trace->tip.z);
            for (int j=0;j<KITTENS;j++) {
                const DFKittenPose *k=trace->traveler+j;
                printf(" %.5f %.5f %.5f %.5f %.4f %.4f",k->feet.x,k->feet.y,k->feet.z,k->stride.yaw,k->air,k->bat);
            }
            puts("");
            printf("FEET %d",i);
            for (int j=0;j<KITTENS;j++) for (int k=0;k<4;k++) {
                V s=trace->sole[j][k],t=trace->toe[j][k];
                printf(" %.5f %.5f %.5f %.5f %.5f %.5f",s.x,s.y,s.z,t.x,t.y,t.z);
            }
            puts("");
            sceneFilm("DF_PAW_FILM",i,frames);
        }
        assert(g->page==PLAY && g->p.area==CAT_HOTEL && g->target==site && houseCat(&g->p)<0);
    }
    dfCheckPadContact=false;
    assert(recorded==211);
    if (shared) assert(!fclose(shared));
    printf("Soles %d pairs, slide %.6f min %.5f paws %.5f body %.5f\n",touches,slide,minY,minSole,bodyStep);
    printf("Swat %.4f %.4f %.4f %.4f\n",contact[1],contact[2],contact[3],contact[4]);
    assert(touches>30*hz && slide<.0002f && minY>=-.0001f && minSole>=-.0001f);
    assert(bodyStep*hz<7 && bodyStep>0);
    for (int j=1;j<=4;j++) assert(contact[j]<.006f);
    assert(!g->household.feather && valid(&g->p));
    printf("PASS feather at %d Hz, %d frames\n",hz,frames);
}

// The bell tower and Owlhold boards face along X. Recheck the
// camera strip with an older row or column saved in the inner margin.
// Every point must be on the visible noticeboard, clear of controls.
static void boardGrips(int id) {
    static const int insets[][3]={{93,0,20},{0,93,20},{84,0,34},{0,84,34}};
    int tested=0;
    for (int v=0;v<COUNT(insets);v++) {
        int l=insets[v][0],r=insets[v][1],bottom=insets[v][2];
        dfHostSetSurfaceSize(678,466,2034,1398,3,l,r,0,bottom);
        draw();
        DFTouchLayout hud=dfHostLayout();
        DFControlSpace space={hud,l,0,678-l-r,466-bottom};
        for (int hand=0;hand<2;hand++) for (int style=0;style<3;style++) {
            DFControlPlan plan=dfControlPreset(space,hand);
            double d=plan.controls[DFGuide].size;
            int slots[]={DFGuide,DFMapButton,DFBook};
            if (style) for (int j=0;j<3;j++) {
                double x=.705*d+(style==1 ? j*(d+7):0);
                double y=hud.y+105*hud.scale+.5*d+4+(style==2 ? j*(d+7):0);
                plan.controls[slots[j]]=(DFControlFrame){hand ? 678-r-x : l+x,y,d};
            }
            DFControlPlan saved=plan;
            assert(dfControlValid(space,&plan) && dfControlSwitchSides(space,&plan) &&
                   dfControlSwitchSides(space,&plan));
            for (int j=0;j<DFControlCount;j++) {
                DFControlFrame a=plan.controls[j],b=saved.controls[j];
                assert(hypot(a.x-b.x,a.y-b.y)<.001 && a.size==b.size);
            }
            plan=dfControlVisible(plan,hud,false);
            dfHostSetControlFrames(&plan);
            draw();
            ScenePoint point=subjectPoint(&plan,id);
            assert(point.tap.subject==id && dfHostSceneLift(point.tap,point.x,point.y));
            dfHostCancel();
            ++tested;
        }
    }
    printf("PASS %s, %d board approaches with both hands, cover insets, saved rows and columns\n",
           sites[id-1].name,tested);
}

// Use the visible, translated hit regions. A second touch can change
// a board while the first one is still down on the same named target.
static DFTapTarget keepMove(enum TouchTarget kind,int value,DFMenuItem *item) {
    for (int i=0;i<appleDisplay.count;i++) {
        const TouchRegion *r=appleDisplay.regions+i;
        if (r->target!=kind || r->value!=value) continue;
        assert(dfHostMenuItem(i,item) && *item->name && *r->status);
        DFTapTarget saved=dfHostTapTarget(i+1);
        assert(dfHostTapCurrent(saved));
        return saved;
    }
    abort();
}

static void quietPans(void) {
    assert(g->p.area==UNDERDEEP && g->target==PAN_SHELF && !(g->p.deep&HUNG_PANS));
    activate(A);
    assert(g->page==PAN_STACK);
    checkPanel("quiet-pans");
    DFMenuItem item;
    DFTapTarget first=keepMove(TOUCH_HOOK,0,&item);
    chooseRow(TOUCH_HOOK,0,A);
    rejectOldLift(first,item);
    assert(g->pans.holding==1 && !g->pans.moves);
    checkPanel("lifted-pan");
    chooseRow(TOUCH_HOOK,0,A);
    assert(!g->pans.holding && !g->pans.moves);
    chooseRow(TOUCH_HOOK,0,A);
    chooseRow(TOUCH_HOOK,1,A);
    chooseRow(TOUCH_HOOK,0,A);
    chooseRow(TOUCH_HOOK,1,A);
    assert(g->pans.clang==80 && g->pans.moves==1 && g->pans.holding==2 && g->pans.state==1);
    assert(dfHostMenuItem(3,&item) && !strcmp(item.name,"Put back"));
    assert(dfHostLift(dfHostTapTarget(4),item.x+item.w*.5,item.y+item.h*.5));
    draw();
    assert(!g->pans.holding && g->pans.hook==0 && g->pans.state==1 && g->pans.moves==1);
    chooseRow(TOUCH_HOOK,0,A);
    assert(g->pans.holding==2);
    activate(X);
    assert(!g->pans.clang && !g->pans.holding && !g->pans.moves && !g->pans.state);
    int count=0;
    for (int round=0;round<PAN_BOARDS;round++) {
        const PanBoard *b=panBoards+round;
        const PanPanel *p=&g->pans;
        assert(g->page==PAN_STACK && p->round==round && !p->wait && p->state==b->start);
        activate(Y);
        assert(p->help);
        int from,to;
        while (panHint(b,p->state,&from,&to)) {
            int next=panMove(b,p->state,from,to);
            assert(next>=0 && ++count<=17);
            chooseRow(TOUCH_HOOK,from,A);
            assert(p->holding && p->from==from);
            first=keepMove(TOUCH_HOOK,to,&item);
            chooseRow(TOUCH_HOOK,to,A);
            assert(!p->holding && p->state==next && !dfHostTapCurrent(first));
        }
        assert(p->wait==80 && !appleDisplay.count);
        for (int j=0;j<80;j++) draw();
        rejectOldLift(first,item);
    }
    assert(count==17 && g->page==TALK && (g->p.deep&HUNG_PANS));
    puts("PASS 17 direct pan moves, put back, clang, reset, stale fingers and all three lots");
}

static void lakeLights(void) {
    assert(g->p.area==UNDERDEEP && g->target==LAKE_STONE && !(g->p.deep&LIT_LAKE));
    activate(A);
    assert(g->page==LAKE_LIGHTS);
    int count=0;
    static const char *const labels[]={"sleeping-lake","lake-five","lake-seven"};
    for (int round=0;round<LAKE_BOARDS;round++) {
        const LakeBoard *b=lakeBoards+round;
        const LakePanel *t=&g->lake;
        assert(g->page==LAKE_LIGHTS && t->round==round && t->state==b->start);
        checkPanel(labels[round]);
        DFMenuItem item;
        DFTapTarget first=keepMove(TOUCH_CRYSTAL,0,&item);
        chooseRow(TOUCH_CRYSTAL,1,A);
        rejectOldLift(first,item);
        assert(t->state==lakeTouch(b,b->start,1) && t->touches==1 && t->at==1);
        activate(X);
        assert(t->state==b->start && !t->touches);
        activate(Y);
        assert(t->help);
        while (!lakeAwake(b,t->state)) {
            int tip=-1;
            assert(lakeHint(b,t->state,&tip)>0 && ++count<=9);
            int next=lakeTouch(b,t->state,tip);
            first=keepMove(TOUCH_CRYSTAL,tip,&item);
            chooseRow(TOUCH_CRYSTAL,tip,A);
            assert(t->at==tip && t->state==next && !dfHostTapCurrent(first));
        }
        assert(t->wait==80 && !appleDisplay.count);
        for (int j=0;j<80;j++) draw();
        rejectOldLift(first,item);
    }
    assert(count==9 && g->page==TALK && (g->p.deep&LIT_LAKE));
    puts("PASS 4, 5 and 7 crystals, all neighbors, hints, reset and stale lifts");
}

static void humByTouch(void) {
    assert(g->p.area==PILLOW && g->target==LOW_SEAT && !(g->p.deep&SANG_LOW));
    activate(A);
    assert(g->page==LOW_SONG);
    checkPanel("the-low-song");
    // Accessibility activation has no physical finger sending a held
    // bit. Test the same release path used by the UIKit element.
    DFMenuItem item;
    assert(dfHostMenuItem(0,&item) && !strcmp(item.name,"Hum"));
    double x=item.x+item.w*.5,y=item.y+item.h*.5;
    DFTapTarget tap=dfHostTapTarget(dfHostHit(x,y));
    assert(dfHostLift(tap,x,y));
    draw();
    assert(dfHostLift(tap,x,y));
    draw();
    for (int i=0;i<LONG_IN+3;++i) draw();
    assert(!g->song.humming && !g->song.hum);
    assert(dfHostLift(tap,x,y));
    draw();
    assert(g->song.humming && g->song.hum==1);
    dfHostCancel();
    draw();
    assert(!g->song.humming && g->song.hum==1);
    assert(dfHostLift(tap,x,y));
    for (int i=0;i<LONG_IN+2*LONG_OUT && (!g->song.line || !sleeperOut(&g->song));++i)
        draw();
    for (int i=0;i<4;++i) draw();
    assert(g->song.line==1 && sleeperOut(&g->song) && !g->song.humming && !g->song.hum);
    assert(dfHostLift(tap,x,y));
    draw();
    assert(g->song.humming);
    activate(B);
    assert(g->page==PLAY && !(g->p.deep&SANG_LOW));
    activate(A);
    assert(g->page==LOW_SONG);
    for (int i=0;i<LONG_IN;++i) draw();
    assert(!g->song.humming && !g->song.hum);
    int lines=0,pressed=0;
    for (int j=0;j<1800 && g->page==LOW_SONG;j++) {
        const SongPanel *s=&g->song;
        bool sing=!s->done && sleeperOut(s) && s->hum<humNeeded(s);
        if (sing && !s->hum) {
            assert(strstr(appleDisplay.reading,"Hold Hum") && !strstr(appleDisplay.reading,"Hold Action"));
            DFMenuItem hum,stop;
            assert(dfHostMenuItem(0,&hum) && !strcmp(hum.name,"Hum"));
            assert(dfHostMenuItem(1,&stop) && !strcmp(stop.name,"Stop for now"));
            double x=hum.x+hum.w*.5,y=hum.y+hum.h*.5;
            pressed=dfHostPress(x,y);
            assert(pressed==A && dfHostKeepPress(pressed,x+24,y,24));
            assert(!dfHostKeepPress(pressed,stop.x+5,stop.y+5,stop.x-x));
            ++lines;
        }
        dfTouchSetHeld(sing ? pressed:0);
        draw();
    }
    dfTouchSetHeld(0);
    assert(lines==LOW_LINES && g->page==TALK && (g->p.deep&SANG_LOW));
    puts("PASS the low song, single-breath activation, cancellation, return, drift and five breaths on cue");
}

static void sceneChecks(const char *visit) {
    if (!strcmp(visit,"pans") || !strcmp(visit,"crystals") || !strcmp(visit,"hum")) {
        loadVisit(false,false);
        if (!strcmp(visit,"pans")) return quietPans();
        if (!strcmp(visit,"crystals")) return lakeLights();
        return humByTouch();
    }
    if (!strcmp(visit,"Stew")) {
        loadVisit(false,false);
        return tasteStew();
    }
    if (!strcmp(visit,"feather") || !strcmp(visit,"nursery")) {
        loadVisit(false,false);
        if (!strcmp(visit,"feather")) return featherViews();
        return basketChoices();
    }
    if (!strcmp(visit,"paw30") || !strcmp(visit,"paw60") || !strcmp(visit,"paw120")) {
        loadVisit(false,false);
        return sleepyPaw(atoi(visit+3));
    }
    for (int i=0;i<KITTENS;++i) if (!strcmp(visit,kittenNames[i])) {
        loadVisit(false,false);
        return kittenVisit(i);
    }
    if (!strcmp(visit,"yard30") || !strcmp(visit,"yard60") || !strcmp(visit,"yard120")) {
        loadVisit(false,false);
        return bothFloors(atoi(visit+4));
    }
    if (!strcmp(visit,"range30") || !strcmp(visit,"range60") || !strcmp(visit,"range120")) {
        loadVisit(false,false);
        return practiceLine(atoi(visit+5));
    }
    if (!strcmp(visit,"fitting")) {
        loadVisit(false,false);
        return fittingBench();
    }
    if (!strcmp(visit,"tread")) {
        loadVisit(false,false);
        return practiceFloor();
    }
    if (!strcmp(visit,"returngame")) {
        assert(!g->slotState[0] && !g->slotState[1] && dfHostSelectScout());
        dfHostSetSurfaceSize(640,480,640,480,1,0,0,0,0);
        draw();
        tap(142,288);
        assert(g->slot==2 && g->p.area==HOME);
        return returnToGame();
    }
    if (!strcmp(visit,"potsquiet")) {
        loadVisit(false,false);
        return quietPots();
    }
    if (!strcmp(visit,"pots30") || !strcmp(visit,"pots60") || !strcmp(visit,"pots120")) {
        loadVisit(false,false);
        return passingPots(atoi(visit+4));
    }
    if (!strcmp(visit,"belljobs") || !strcmp(visit,"owljobs")) {
        loadVisit(false,false);
        return commissionMatrix(!strcmp(visit,"owljobs"));
    }
    if (!strcmp(visit,"cargo") || !strcmp(visit,"washing") || !strcmp(visit,"mistake") ||
        !strcmp(visit,"captain")) {
        loadVisit(false,false);
        return workBoard(visit);
    }
    if (!strcmp(visit,"stroke")) {
        loadVisit(false,false);
        return crownStroke();
    }
    if (!strcmp(visit,"wave") || !strcmp(visit,"wave30") || !strcmp(visit,"wave120")) {
        loadVisit(false,false);
        return waveChecks(visit[4] ? atoi(visit+4) : 60);
    }
    if (!strcmp(visit,"valve") || !strcmp(visit,"lightfirst")) {
        loadVisit(false,false);
        return valveChecks(!strcmp(visit,"lightfirst"));
    }
    if (!strcmp(visit,"pip")) {
        loadVisit(false,false);
        return pipChecks();
    }
    if (!strcmp(visit,"roots")) {
        loadVisit(false,false);
        return growingChecks();
    }
    bool crown=!strcmp(visit,"crown"),crabs=!strcmp(visit,"crabs");
    bool harrow=!strcmp(visit,"harrow"),pump=!strcmp(visit,"pump") || !strcmp(visit,"coldpump"),bucket=!strcmp(visit,"bucket");
    bool duel=!strcmp(visit,"opponents"), vault=!strcmp(visit,"vault");
    bool bell=!strcmp(visit,"board"),owl=!strcmp(visit,"wardens");
    bool pedal=!strcmp(visit,"pedal");
    bool pets=!strcmp(visit,"friends"), companions=!strcmp(visit,"companions");
    bool wings=flightTarget(visit)>=0;
    bool coffer=!strcmp(visit,"coffer"), corrie=!strcmp(visit,"corrie");
    int find=!strcmp(visit,"lunch") ? OLD_HARROW : !strcmp(visit,"wishes") ? THE_SPOUT :
             !strcmp(visit,"basket") ? THE_DRAUGHT : !strcmp(visit,"stool") ? TANGLE_HARP : -1;
    bool theatre=!strcmp(visit,"shutters") || !strcmp(visit,"stage") || !strcmp(visit,"seat");
    int path=entryHollowIndex(visit);
    bool leaving=!strcmp(visit,"fieldout") || !strcmp(visit,"poolout") || !strcmp(visit,"snowout") || !strcmp(visit,"harpout");
    bool needle=!strcmp(visit,"needle"),orchard=!strcmp(visit,"orchard");
    assert(needle || orchard || crown || crabs || leaving || path>=0 || pump || bucket || harrow || theatre || coffer || corrie || !strcmp(visit,"lategate") || find>=0 || wings || duel || vault || bell || owl || pedal || pets || companions || !strcmp(visit,"keeper"));
    loadVisit(false,false);
    if (needle || orchard) return keepsakeShelf(orchard);
    if (crown) return storyAndCrown();
    if (crabs) return borrowedPots();
    if (leaving) {
        int k=hollowOf(g->p.area),id=HOLLOW_OUT+k;
        assert(k>=0 && g->target==id);
        dfHostSetSurfaceSize(678,466,1017,699,1.5,84,0,0,34);
        DFControlPlan plan=settledControls((DFControlSpace){dfHostLayout(),84,0,594,432},false,false);
        dfHostSetControlFrames(&plan);
        draw();
        saveFrame(visit);
        assert(dfBackCoverage==16);
        ScenePoint hit=subjectPoint(&plan,id+1);
        assert(dfHostSceneLift(hit.tap,hit.x,hit.y));
        draw();
        assert(g->page==PLAY && g->p.area==sites[HOLLOW_GATE+k].area);
        printf("PASS %s to %s, offer %s\n",visit,places[g->p.area].name,g->target>=0 ? sites[g->target].name : "none");
        return;
    }
    if (path>=0) return wayBackChecks(path);
    if (harrow) return harrowChecks();
    if (pump) return pumpChecks(!strcmp(visit,"coldpump"));
    if (bucket) return bucketChecks();
    if (!strcmp(visit,"lategate")) return lateGate();
    if (corrie) return corrieChecks();
    if (find>=0) return hollowFindChecks(find);
    if (coffer) return riverChestChecks();
    if (theatre) return theatreChecks();
    if (wings) return flightSpace(visit);
    if (pets || companions) return sitterChecks(companions);
    if (duel) {
        // Patrol positions reset on load. Walk forward beyond the first
        // sentry until the second is aware and reachable from the player.
        assert(g->p.area==CRYPT && foesNear(g,SIGHT_FOE)==1);
        dfTouchSetMove(.32f,1);
        for (int i=0;i<125 && (!dfCanFocus(g,CRYPT_FOES+1) || foesNear(g,SIGHT_FOE)<2);++i) draw();
        dfTouchSetMove(0,0);
        assert(dfCanFocus(g,CRYPT_FOES) && dfCanFocus(g,CRYPT_FOES+1));
    }
    const int layouts[][7]={
        {812,375,44,44,0,21,3}, {678,466,93,0,0,20,3}, {678,466,0,93,0,20,3},
        {1133,744,0,0,24,20,2}, {667,375,0,0,0,0,2}, {1017,699,140,0,0,30,2}
    };
    int id=duel ? -(CRYPT_FOES+2) : (vault ? SUN : bell ? NOTICEBOARD : owl ? WARDEN_BOARD :
                                  pedal ? HORN_PEDAL+1 : KEEPER)+1;
    if (bell || owl) boardGrips(id);
    ScenePoint tapped={0};
    DFControlPlan plan;
    for (int k=0;k<COUNT(layouts);++k) {
        const int *p=layouts[k];
        dfHostSetSurfaceSize(p[0],p[1],p[0]*p[6],p[1]*p[6],p[6],p[2],p[3],p[4],p[5]);
        draw();
        DFTouchLayout hud=dfHostLayout();
        plan=dfPlayLayout(hud,p[2],p[4],p[0]-p[2]-p[3],p[1]-p[4]-p[5],false);
        dfHostSetControlFrames(&plan);
        draw();
        if ((bell || owl) && k==COUNT(layouts)-1) saveFrame(owl ? "wardens-wall" : "bell-wall");
        if (pedal && k==0) saveFrame("pedal-cover");
        if (duel && k==1) restoreView();
        tapped=subjectPoint(&plan,id);
        assert(!dfHostSceneLift(tapped.tap,-1,tapped.y));
        if (duel) {
            ScenePoint near=subjectPoint(&plan,-(CRYPT_FOES+1));
            // Same name, different encounter. A finger cannot slide
            // from the farther sentry to the nearer one and select it.
            assert(!strcmp(near.tap.action,tapped.tap.action));
            assert(!dfHostSceneLift(tapped.tap,near.x,near.y));
        } else if (vault) {
            bool hidden=false;
            for (int i=0;i<dfHostSceneCount();++i) {
                Point base;
                if (dfWorldCenter(i,p[0],p[1],.34f,0,&base)==id) {
                    hidden=true;
                    assert(!dfWorldHit(g,p[0],p[1],base.x,base.z));
                }
            }
            assert(hidden);
        }
    }
    assert(dfHostSceneLift(tapped.tap,tapped.x,tapped.y));
    dfHostCancel();
    draw();
    assert(g->page==PLAY && !g->fight.chosen && (!vault || g->p.puzzle==2));
    tapped=subjectPoint(&plan,id);
    assert(dfHostSceneLift(tapped.tap,tapped.x,tapped.y));
    draw();
    if (duel) {
        assert(g->fight.chosen==CRYPT_FOES+2 && g->fight.focus==CRYPT_FOES+1);
        saveFrame("far-sentinel");
        ScenePoint near=subjectPoint(&plan,-(CRYPT_FOES+1));
        assert(dfHostSceneLift(near.tap,near.x,near.y));
        draw();
        assert(g->fight.chosen==CRYPT_FOES+1 && g->fight.focus==CRYPT_FOES);
    } else if (vault) {
        assert(g->page==PLAY && g->p.puzzle==3 && hostile(g,BRASS_KEEPER));
    } else if (pedal) {
        assert(g->page==PLAY && !g->company.tune && g->notice && strstr(g->msg,"PARP"));
        DFMenuItem entry;
        for (int note=0;note<2;++note) {
            bool found=false;
            for (int i=0;dfHostMenuItem(i,&entry);++i) {
                if (strcmp(entry.name,sites[HORN_PEDAL+2].name)) continue;
                double x=entry.x+.5*entry.w,y=entry.y+.5*entry.h;
                assert(entry.w>=44 && entry.h>=44 && dfControlHit(&plan,x,y)<0);
                assert(dfHostLift(dfHostTapTarget(dfHostHit(x,y)),x,y));
                found=true;
                break;
            }
            assert(found);
            draw();
            assert(g->page==PLAY && g->company.tune==note+1);
        }
    } else if (bell || owl) {
        assert(g->page==CONTENTS && (bell ? g->index.leads : g->index.work));
    } else {
        assert(g->page==TALK && g->dialog==KEEPER && !dfHostSceneCount());
        assert(!dfHostSceneLift(tapped.tap,tapped.x,tapped.y));
    }
    saveFrame(visit);
    printf("PASS direct scene touch, %s, six safe areas, stale lift and cancellation\n",visit);
}

static float betweenJoints(V a,V b) {
    return hypotf(hypotf(a.x-b.x,a.y-b.y),a.z-b.z);
}

static void openHands(void) {
    // Check both bind directions and the cases where the gesture
    // must yield to equipment, work or the traveler's controls.
    const int habits[]={WAVING,FAR_LOOK,OFFER_HELP};
    const Look shapes[]={{.height=1,.breadth=1},{.height=.74f,.breadth=.88f},
                         {.height=1.12f,.breadth=1.15f}};
    const HillCart cart={0};
    const Pose actors[]={
        {.role=-1},{.role=-1,.weapon=SWORD},{.role=-1,.weapon=STAFF},{.role=SHEPHERD},
        {.role=-1,.weapon=BOW},{.role=-1,.weapon=MAUL},{.role=-1,.guard=true,.weapon=SWORD},
        {.role=-1,.brakes=&cart},{.role=-1,.handrail=true},{.role=-1,.attacking=true,.weapon=STAFF},
        {.role=-1,.fold=.5f,.weapon=SWORD},{.role=-1,.recover=.4f,.weapon=SWORD},
        {.role=-1,.reading=true},{.role=-1,.leading=true},{.role=-1,.laden=true}
    };
    for (int l=0;l<COUNT(shapes);l++) for (int i=0;i<COUNT(actors);i++) {
        const Look *look=shapes+l;
        Pose base=actors[i];
        base.arms.right=(V){.318f,.835f,.244f};
        base.arms.left=(V){-.309f,.953f,.218f};
        Rig rest={0};
        skeleton(&rest,look,(V){0},.74f,base);
        int freeHand=i==0 ? 1 : i<4 ? 0 : -1;
        for (int h=0;h<COUNT(habits);h++) for (int n=0;n<=40;n++) {
            Pose p=base;
            p.habit=habits[h];
            p.habitWeight=n/40.f;
            p.habitAge=n/60.f;
            int hand=n ? freeHand : -1;
            assert(helloHand(&p)==hand);
            Rig r={0};
            skeleton(&r,look,(V){0},.74f,p);
            for (int k=0;k<2;k++) {
                float x=k ? .285f : -.285f;
                if (k!=hand) {
                    assert(betweenJoints(grip(&r,k),grip(&rest,k))<.00001f);
                    if (k && p.role==SHEPHERD)
                        assert(!memcmp(&rest.pose[CROOK],&r.pose[CROOK],sizeof(Joint)));
                    continue;
                }
                V elbow={x,.963f,0}, wrist={x,.742f,.066f};
                Joint *open=r.pose+SIGNING,*lower=r.pose+ELBOW_L+k;
                assert(betweenJoints(transform(r.pose+ARM_L+k,elbow),transform(lower,elbow))<.00001f);
                assert(betweenJoints(open->pos,transform(lower,wrist))<.017f);
                V tip=transform(open,(V){-.02f,.201f,.021f});
                float length=betweenJoints(tip,open->pos)/look->height;
                assert(length>.172f && length<.237f);
                if (n==40) assert(tip.y>1.37f*look->height);
            }
        }
    }
    puts("PASS both open hands, three sizes, crook, occupied hands and weapons");
}

static void guestTurns(void) {
    // The middle of a turn crosses +/- pi, reverses, and then settles.
    // A planted ankle must stay put in world space for each display sample.
    const Look shapes[]={{.height=.74f,.breadth=.91f},{.height=1.13f,.breadth=1.17f}};
    for (int h=0;h<COUNT(shapes);h++) {
        DFPivot feet={0};
        V last[2]={0};
        float lift[2]={0};
        int steps[2]={0};
        for (int t=0;t<=172;t++) {
            float angle=t<62 ? 2.75f+.067f*t : t<94 ? 6.904f-.055f*(t-62) : 5.144f;
            float spin=t<62 ? 4.02f : t<94 ? -3.3f : 0;
            angle=remainderf(angle,2*PI);
            dfPivotAdvance(&feet,angle,spin,angle+spin*.31f);
            for (int sample=1;sample>=0;sample--) {
                DFPivotPose p=dfPivotSample(&feet,.5f*sample);
                assert(!p.lift[0] || !p.lift[1]);
                Pose pose={.role=-1,.turnSteps=p};
                Rig r={0};
                skeleton(&r,shapes+h,(V){0},p.body,pose);
                for (int k=0;k<2;k++) {
                    V ankle={k ? .12f : -.12f,.111f,0};
                    V foot=transform(r.pose+BOOT_L+k,ankle);
                    assert(betweenJoints(foot,transform(r.pose+SHIN_L+k,ankle))<.00001f);
                    if (p.lift[k] && !lift[k]) steps[k]++;
                    if (t) assert(betweenJoints(foot,last[k])<((lift[k] || p.lift[k]) ? .045f : .00001f));
                    lift[k]=p.lift[k];
                    last[k]=foot;
                }
            }
        }
        assert(steps[0]>=3 && steps[1]>=3 && !lift[0] && !lift[1]);
    }

    // Arrive in the middle of the mapmaker's long look across the road.
    appleResetManners();
    static Game day;
    day.p.area=FIELD;
    day.page=PLAY;
    Look look={.height=1,.breadth=1};
    V previous={0};
    bool lowered=false, waved=false;
    for (int tick=912;tick<=1140;tick++) {
        day.poseTime=tick;
        Manners m=mannersOf(&day,NEWCOMER_POSE+HOLLIS-JUNIPER,(V){0},0,true,tick>=1000);
        Pose p={.role=-1};
        withManners(&p,&m);
        Rig r={0};
        skeleton(&r,&look,(V){0},0,p);
        if (tick==1000) assert(m.habit==FAR_LOOK && m.weight>.98f);
        if (tick>1000 && !waved && m.weight<.005f) lowered=true;
        if (m.habit==WAVING && m.weight>.99f) {
            assert(lowered);
            waved=true;
        }
        V elbow=transform(r.pose+ARM_R,(V){.285f,.963f,0});
        if (tick>912) assert(betweenJoints(previous,elbow)<.053f);
        previous=elbow;
    }
    assert(waved);
    appleResetManners();
    puts("PASS planted turns across the angle wrap and mid-gesture greeting");
}

// A scripted actor never owns another person's smoothing history.
// Exercise the old sentinel through both the importer and the pose filters.
static void scriptedPoses(void) {
    const int habits[]={AT_LIPS,HANDS_TOGETHER,WAVING};
    const int slots[]={0,-1,INT_MAX};
    Look look={.height=1,.breadth=1};
    for (int h=0;h<COUNT(habits);h++) {
        Rig rest={0};
        for (int i=0;i<COUNT(slots);i++) {
            Manners m={.who=-1,.carry=slots[i],.habit=habits[h],.weight=1,.age=.4f};
            Pose pose={.role=-1};
            withManners(&pose,&m);
            assert(pose.carry==0 && pose.habit==habits[h]);
            pose.carry=slots[i];
            Rig r={0};
            skeleton(&r,&look,(V){0},0,pose);
            if (!i) rest=r;
            const int joints[]={NECK,ARM_L,ARM_R,ELBOW_L,ELBOW_R,PALM_L,PALM_R};
            for (int j=0;j<COUNT(joints);j++) {
                int k=joints[j];
                assert(!memcmp(rest.pose+k,r.pose+k,sizeof(Joint)));
            }
        }
    }
    puts("PASS scripted whistle, rowing and wave without a resident history slot");
}

// Keep ordinary output silent at the game's own master gain. The first
// few seconds of the title have no song loop or intentional rest.
static int audioRestarts(const char *dir) {
    for (int visit=0;visit<2;visit++) {
        assert(dfHostStart(dir,"ios/Generated/DawnforgeData"));
        g=(Game *)dfHostGame();
        g->opt.volume=0;
        g->opt.music=10;
        dfAudioProfile(1);
        for (int open=1;open<=3;open++) {
            uint64_t before=dfAudioSamples();
            if (!dfHostStartAudio()) { dfHostStop(); return 3; }
            for (int i=0;i<200 && dfAudioSamples()<before+4096 && !dfAudioHasFailed();i++)
                usleep(10000);
            dfAudioClose();
            uint64_t after=dfAudioSamples();
            DFAudioMetrics m=dfAudioMetrics();
            fprintf(stderr,"Title %d, open %d, %llu queued, score position %u, %u inactive, %u errors\n",
                    visit+1,open,(unsigned long long)after,dfHostMusicPosition(),m.inactiveCalls,m.failures);
            if (dfAudioHasFailed() || m.failures || m.audible || (int)m.starts!=open ||
                after<before+4096 || dfHostMusicPosition()!=after) {
                dfHostStop();
                return 1;
            }
        }
        dfHostStop();
    }
    puts("PASS six real queue opens, music continues through rebuild and resets on host restart");
    return 0;
}

// The two replaceable Metal buffers must hold every outdoor survey.
// Enter each one cold, return through the pinned field and repeat
// after eviction. The renderer checks every vertex against its source.
static void districtChecks(int repeats) {
    static Game view;
    view = *g;
    int packed[AREAS] = {0}, corners[AREAS] = {0};
    for (int pass = 0; pass < repeats; ++pass) {
        int checked = 0;
        for (int area = 0; area < AREAS; ++area) {
            if (area == FIELD || !outside(area)) continue;
            stats.district = (DistrictWork){0};
            stats.census = true;
            int prepared = stats.prepared;
            view.p.area = area;
            @autoreleasepool {
                assert(dfGLBeginFrame(640,480,NULL));
                assert(prepareScenery(&view));
                dfGLDrain();
                assert(!dfMetalInterrupted() && !*dfGLLastError());
            }
            DistrictWork d = stats.district;
            assert(stats.prepared == prepared+1 && !stats.gatePending);
            assert(d.district == area && d.corners >= d.kept && d.kept > 0);
            assert(d.vertexBytes == d.kept * sizeof(Vertex));
            if (pass) assert(d.kept == packed[area] && d.corners == corners[area]);
            packed[area] = d.kept;
            corners[area] = d.corners;
            printf("Packed %d %d %d %d %d %.4f %.4f %.4f %.4f\n", pass, area, d.corners, d.kept,
                   d.vertexBytes, d.propsMs, d.groundMs, d.landmarksMs, d.weldMs);
            fflush(stdout);
            ++checked;
        }
        assert(checked == OUTDOORS-1);
        view.p.area = FIELD;
        assert(prepareScenery(&view));
    }
    view.p.area = g->p.area;
    assert(!memcmp(&view, g, sizeof view));
    printf("PASS %d outdoor districts, %d cycles through both slots, all packed corners matched\n",
           OUTDOORS-1, repeats);
}

static int runChecks(int argc, char **argv) {
    if (argc==3 && !strcmp(argv[2],"--districts")) {
        assert(dfHostStart(argv[1],"ios/Generated/DawnforgeData"));
        g=(Game *)dfHostGame();
        districtChecks(12);
        dfHostStop();
        return 0;
    }
    if (argc==2 && !strcmp(argv[1],"--mesh")) {
        appleDisplay.wide=1.f;
        meshChecks();
        return 0;
    }
    if (argc==3 && !strcmp(argv[2],"--audio-restarts"))
        return audioRestarts(argv[1]);
    bool reference=argc==5 && !strcmp(argv[3],"--entry-reference");
    bool trial=argc==5 && !strcmp(argv[3],"--entry");
    bool valley=argc==5 && !strcmp(argv[3],"--treeline");
    if (argc==5 && (reference || trial || valley || !strcmp(argv[3],"--scene"))) {
        gallery=argv[2];
        assert(dfHostStart(argv[1],"ios/Generated/DawnforgeData"));
        g=(Game *)dfHostGame();
        if (valley) {
            assert(!strcmp(argv[4],"friends") || !strcmp(argv[4],"keeper"));
            treeline(!strcmp(argv[4],"friends"));
        } else if (trial || reference) {
            const char *interruption=trial ? getenv("DF_BEFORE_TITLE") : NULL;
            if (interruption) interruptTitle(interruption);
            loadVisit(reference || interruption,trial);
            int k=entryHollowIndex(argv[4]),target=flightTarget(argv[4]);
            if (!strcmp(argv[4],"keeper")) target=KEEPER;
            if (!strcmp(argv[4],"Stew")) target=HOMELY+TALLA_HOUSE;
            for (int i=0;i<KITTENS;i++)
                if (!strcmp(argv[4],kittenNames[i])) target=KITTEN+i;
            if (target>=0) {
                assert(g->target==target && g->p.area==sites[target].area);
            } else if (!strcmp(argv[4],"friends")) {
                assert(g->p.area==FIELD && (g->p.pets&WALKIES) && (g->p.pets&ON_SHOULDER));
            } else {
                assert(k>=0 && hollowOf(g->p.area)==k && g->enemy[HOLLOW_FOES+k].hp>0);
            }
            printf("PASS entry, area %d, tick %d, %s\n",g->p.area,g->tick,reference ? "reference" : "trial");
        } else sceneChecks(argv[4]);
        dfGLDrain();
        dfHostStop();
        return 0;
    }
    if (argc==4 && !strcmp(argv[3],"--doors")) {
        gallery=argv[2];
        assert(dfHostStart(argv[1],"ios/Generated/DawnforgeData"));
        g=(Game *)dfHostGame();
        assert(!g->slotState[0] && !g->slotState[1] && dfHostSelectScout());
        dfHostSetSurfaceSize(640,480,640,480,1,0,0,0,0);
        draw();
        tap(142,288);
        doorChecks();
        dfGLDrain();
        dfHostStop();
        return 0;
    }
    bool field=argc==4 && !strcmp(argv[3],"--field");
    if (argc != 3 && !field) return 2;
    gallery = argv[2];
    scriptedPoses();
    openHands();
    guestTurns();
    layoutChecks();
    checkMarkers();
    dfCheckTreeTips(true);
    if (!dfHostStart(argv[1],"ios/Generated/DawnforgeData")) {
        fprintf(stderr, "Cannot initialize test host %s\n", dfHostError());
        return 3;
    }
    g = (Game *)dfHostGame();
    assert(!g->slotState[0] && !g->slotState[1] && dfHostSelectScout());
    assert(g->opt.res == 2);
    Settings saved = g->opt, reloaded = {0};
    for (int detail = 3; detail >= 0; --detail) {
        saved.res = detail;
        assert(options(&saved, true) && options(&reloaded, false));
        assert(reloaded.res == detail && !reloaded.narrow);
    }
    assert(options(&g->opt, true));
    puts("PASS High default and all four iOS detail presets through card reload");
    projection();
    dfHostSetSurfaceSize(640,480,640,480,1,0,0,0,0);
    draw();
    saveFrame("title");
    tap(142,288);
    checkHandView();
    canopySight();
    if (field) {
        cottageDoor();
        dfGLDrain();
        dfHostStop();
        return 0;
    }
    navigation();
    village();
    controls();
    cadence();
    roostLight();
    dfGLDrain();
    dfHostStop();
    restart(argv[1]);
    appleDisplay.wide = 1.f;
    meshChecks();
    unsigned tips=dfCheckTreeTips(false);
    assert(tips>10000);
    printf("PASS %u tree tips within half a millimetre per axis of a parent corner\n",tips);
    verifyMaterials();
    verifyMeadow();
    puts("PASS touch navigation, inventory, map, notice board, settings, audio settings and save round trip");
    return 0;
}

int main(int argc, char **argv) {
    @autoreleasepool { return runChecks(argc,argv); }
}
