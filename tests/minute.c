#include "pilot.h"
#include <stdio.h>
#include <string.h>

// No position changes in the route. Visit the same clues in two orders,
// once directly from Quill, once from the other end of the valley.
static void at(int site, const char *name) {
    assert(g.page == PLAY && g.p.area == sites[site].area);
    strollTo(site);
    if (nearest(&g) != site)
        fprintf(stderr,"By %s (%d) expected %d, found %d at %.2f %.2f\n",
                sites[site].name,g.p.area,site,nearest(&g),g.p.x,g.p.z);
    assert(nearest(&g) == site);
    if (name)
        mark(name);
    press(A);
}
static void checkFile(int mode) {
    if (g.page != CASE_PAGE || g.file.mode != (enum FileMode)mode)
        fprintf(stderr,"Expected file %d, page %d mode %d site %d notes %08x\n",mode,g.page,g.file.mode,nearest(&g),g.p.minuteCase);
    assert(g.page == CASE_PAGE && g.file.kind==PALACE_FILE && !onPlank(&g) && g.file.mode == (enum FileMode)mode);
}
static void see(enum MinuteNote id, const char *name) {
    assert((unsigned)id < MINUTE_NOTES);
    at(minuteNotes[id].site,NULL);
    assert(g.page == TALK && g.p.minuteCase & (CASE_NOTE << id));
    mark(name);
    press(B);
    assert(g.page == PLAY);
}
static void notes(void) {
    press(SELECT);
    assert(g.page == BOOK);
    for (int n=0; n<QUEST_COUNT && g.row!=Q_MINUTE; ++n)
        press(DOWN);
    assert(g.row == Q_MINUTE);
    mark("westJournal");
    press(Y);
    checkFile(FILE_NOTES);
    assert(g.file.fromBook);
}
static void rowAt(int row) {
    for(int i=0;i<MINUTE_NOTES && g.file.row!=row;i++)
        press(DOWN);
    assert(g.file.row==row);
}
static void pin(int a,int b,const char *name) {
    checkFile(FILE_NOTES);
    rowAt(a);
    press(A);
    checkFile(FILE_PAIR);
    rowAt(b);
    if(name)
        mark(name);
    press(A);
    int bit=minuteMatch(a,b);
    checkFile(bit ? FILE_PROOF : FILE_SHOW);
    if (bit)
        assert(g.p.minuteCase & bit);
    press(A);
}
static void visitSquare(void) {
    see(COAT_SAMPLE, "coatLoops");
    see(BACK_OF_SIGN, "balloonClaim");
}
static void visitPalace(void) {
    at(PALACE_DOOR,NULL);
    assert(g.p.area==LONG_HALL);
    see(DUTY_LIST,"lastShift");
    resumeTrip();
    see(MINT_SLIP,"fiveOunces");
    at(PALACE_OUT,NULL);
    assert(g.p.area==KINGS_REST);
}
static void homeNotes(void) {
    at(WEST_DESK,"westInk");
    checkFile(FILE_SHOW);
    mark("littleSeal");
    press(A);
    checkFile(FILE_NOTES);
    mark("westSix");
    press(B);
    at(WEST_DIAL,NULL);
    checkFile(FILE_DIAL);
    press(A); // Wrong shadow. Try another without losing a hand.
    assert(g.file.text==1);
    press(Y);
    press(LEFT);
    assert(g.file.point==11);
    press(A);
    mark("oneShadow");
    press(B);
    resumeTrip();
    at(WEST_DIAL,NULL);
    checkFile(FILE_DIAL);
    assert(g.file.point==11 && !g.file.step);
    press(DOWN);
    press(LEFT);
    mark("bothShadows");
    press(A);
    checkFile(FILE_SHOW);
    assert(g.p.minuteCase & (CASE_NOTE << BRASS_STAR));
    mark("windingKey");
    press(B);
}
static void sit(int id,const char *name) {
    at(WEST_HEARTH,NULL);
    checkFile(FILE_TEA);
    rowAt(id);
    mark(id==4?"milkForOne":"aSpareCup");
    press(A);
    resumeTrip();
    assert(westGuest(&g.p)==id && !(g.p.minuteCase&TOOK_TEA));
    at(WEST_SEAT,NULL);
    checkFile(FILE_VISIT);
    mark(name);
    pauseSteps(57);
    press(B);
    assert(g.p.minuteCase&TOOK_TEA);
}
void westWalk(bool named) {
    assert(g.page==PLAY && g.p.area==KINGS_REST && minuteOpen(&g.p) && !g.p.minuteCase);
    int xp=g.p.xp, gold=g.p.gold;
    unsigned city=g.p.city, table=g.p.table, prior=g.p.riverCase;
    resumeTrip();
    mark("westOfTheSquare");
    trailTo(-9,-1.41f);
    look(-13.5f,-1.78f,.02f);
    pauseSteps(24);
    mark("aBlueDoor");
    at(WEST_DOOR,NULL);
    checkFile(FILE_START);
    mark("rentBook");
    press(A);
    assert(g.p.area==WEST_ROOM && g.p.minuteCase==CASE_BEGUN && g.p.tracked==Q_MINUTE);
    resumeTrip();
    pauseSteps(12);
    mark("westMorning");
    if(named)
        homeNotes();
    at(WEST_OUT,NULL);
    assert(g.p.area==KINGS_REST && valid(&g.p));
    if(named) {
        visitSquare();
        visitPalace();
    } else {
        visitPalace();
        visitSquare();
    }
    at(WEST_DOOR,NULL);
    assert(g.p.area==WEST_ROOM && g.page==PLAY);
    if(!named)
        homeNotes();
    notes();
    pin(DUTY_LIST,MELT_ORDER,"wrongNumber");
    pin(BRASS_STAR,MELT_ORDER,"twoStars");
    pin(MINT_SLIP,COAT_SAMPLE,"buttonsOnThread");
    // The long trip already used numberNine in the Um.
    pin(BACK_OF_SIGN,DUTY_LIST,named ? "numberNine" : "porterNine");
    assert((g.p.minuteCase&ALL_LINKS)==ALL_LINKS);
    press(X);
    checkFile(FILE_SHOW); // In the book, not at the desk.
    assert(strstr(minuteText(&g),"desk"));
    press(B);
    assert(g.page==BOOK);
    press(B);
    resumeTrip();
    at(WEST_DESK,NULL);
    checkFile(FILE_NOTES);
    press(X);
    checkFile(FILE_NAME);
    press(A);
    checkFile(FILE_SHOW);
    assert(!(g.p.minuteCase&MINUTE_NAMED));
    press(A);
    press(X);
    press(RIGHT);
    mark("westPorter");
    press(A);
    checkFile(FILE_LETTER);
    mark("fiveMinutes");
    press(B);
    resumeTrip();
    assert(!completed(&g.p,Q_MINUTE) && (g.p.minuteCase & MINUTE_NAMED));
    at(WEST_DESK,NULL);
    checkFile(FILE_LETTER);
    press(A);
    checkFile(FILE_INSCRIPTION);
    if(named)
        press(RIGHT);
    mark("inscription");
    press(A);
    mark(named?"isel":"nightShift");
    press(A);
    resumeTrip();
    assert(completed(&g.p,Q_MINUTE) && !!(g.p.minuteCase&SIGN_BY_NAME)==named);
    at(WEST_DESK,NULL);
    checkFile(FILE_LETTER);
    press(A);
    checkFile(FILE_NOTES);
    press(B);
    at(WEST_QUILT,NULL);
    checkFile(FILE_ROOM);
    press(LEFT);
    press(B);
    assert(!westLamp(&g.p));
    at(WEST_QUILT,NULL);
    press(RIGHT);
    press(DOWN);
    press(LEFT);
    mark("linen");
    press(A);
    resumeTrip();
    assert(westLamp(&g.p)==1 && westCloth(&g.p)==2);
    sit(named?1:3,named?"teaWithPosy":"teaWithQuill");
    if(named) {
        sit(4,"warmPaws");
        at(WEST_BED,NULL);
        assert(g.page==TALK && g.p.hp==100 && g.p.minuteCase&WEST_NAP);
        mark("oneWarmCat");
        press(B);
        assert(localMinute(&g.p)>=360 && localMinute(&g.p)<362);
    }
    at(WEST_DIAL,NULL);
    checkFile(FILE_DIAL);
    mark("clockRuns");
    press(A);
    at(WEST_OUT,NULL);
    trailTo(-8.4f,-1.64f);
    look(-13.55f,-.917f,-.061f);
    pauseSteps(24);
    mark("aboveTheDoor");
    resumeTrip();
    assert(g.p.area==KINGS_REST && g.p.gold==gold && g.p.xp==xp+110 && g.p.table==table &&
           g.p.city==city && g.p.riverCase==prior && completed(&g.p,Q_MINUTE));
    puts("PASS the West Window, six notes, a wrong number, the two shadows, the letter, linen and tea");
}

void minuteChecks(void) {
    // Keep evidence on existing barriers, with all four places to read
    // it on clear floor. Older travelers may be standing anywhere there.
    assert(solid(KINGS_REST,-11.187f,-12.26f,.3f));
    assert(solid(KINGS_REST,5.4f,8.31f,.3f));
    assert(solid(LONG_HALL,7.4f,-10.441f,.3f));
    assert(solid(LONG_HALL,-7.4f,5.56f,.3f));
    for (int i=MINT_TRAY; i<=BALLOON_TAG; ++i)
        assert(!solid(sites[i].area,sites[i].x,sites[i].z,.4f));
    Game a={0};
    a.p=(Save){.area=WEST_ROOM, .hp=100};
    assert(!validMinute(&a.p) && !minuteOpen(&a.p));
    a.p.city=CITY_BITS;
    assert(!validMinute(&a.p));
    a.p.minuteCase=CASE_BEGUN;
    assert(validMinute(&a.p));
    for(int i=0;i<12;i++)
        for(int j=0;j<12;j++) {
            a.p.minuteCase=CASE_BEGUN|i*MINUTE_HOUR|j*MINUTE_HAND;
            minuteVisit(&a,WEST_DIAL);
            assert(a.file.mode==FILE_DIAL);
            fileInput(&a,(Cmd){.hit=A});
            assert(!!(a.p.minuteCase&(CASE_NOTE<<BRASS_STAR))==(i==11 && j==11));
            fileInput(&a,(Cmd){.hit=B});
            assert(a.page==PLAY && validMinute(&a.p));
        }
    unsigned hands=11*MINUTE_HOUR|11*MINUTE_HAND;
    for(int k=0;k<64;k++)
        for(int pair=0;pair<8;pair++) {
            a.p.minuteCase=CASE_BEGUN|hands|k*CASE_NOTE|pair*LINK_STAR;
            bool possible=(!(pair&1) || (k&3)==3) && (!(pair&2) || (k&12)==12) && (!(pair&4) || (k&48)==48);
            assert(validMinute(&a.p)==possible);
            if (possible) {
                const Task *job=&minuteChapter(&a.p)->task;
                assert((unsigned)job->site<SITES && minuteTask(&a.p,Q_MINUTE));
                if (k!=CASE_NOTES) {
                    bool linked=false;
                    for (int i=0; i<MINUTE_NOTES; ++i)
                        if (!(k & (1<<i)) && job->site==minuteNotes[i].site)
                            linked=true;
                    assert(linked);
                } else
                    assert(job->site==WEST_DESK);
            }
        }
    unsigned solved=CASE_BEGUN|hands|CASE_NOTES*CASE_NOTE|ALL_LINKS|MINUTE_NAMED|MINUTE_DONE;
    for(int lamp=0;lamp<4;lamp++)
        for(int cloth=0;cloth<4;cloth++)
            for(int guest=0;guest<8;guest++)
                for(int tea=0;tea<2;tea++) {
                    a.p.minuteCase=solved|lamp*MINUTE_LAMP|cloth*MINUTE_CLOTH|guest*MINUTE_GUEST|tea*TOOK_TEA;
                    assert(validMinute(&a.p)==(lamp<3 && cloth<3 && guest<5 && (!tea||guest)));
                }
    unsigned bad[]={solved^MINUTE_NAMED,solved^LINK_POST,solved^CASE_BEGUN,solved^MINUTE_HAND,
                    SIGN_BY_NAME|CASE_BEGUN,CASE_BEGUN|12*MINUTE_HAND,CASE_BEGUN|12*MINUTE_HOUR,solved|1u<<30};
    for(int i=0;i<COUNT(bad);i++) {
        a.p.minuteCase=bad[i];
        assert(!validMinute(&a.p));
    }
    a.p.minuteCase=solved;
    assert(validMinute(&a.p));
    a.p.city&=~TOLD_QUILL;
    assert(!validMinute(&a.p) && !minuteSite(&a.p,WEST_DOOR));
    puts("PASS all 144 lantern positions, 512 evidence sets, 256 household combinations and broken inscriptions");
}
