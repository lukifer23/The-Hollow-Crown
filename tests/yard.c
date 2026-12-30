#include "pilot.h"
#include <stdio.h>

// Walk through the same west door on both trips. Either partner can
// bring the lamp home. Only the completed crossings are written down.
static const char *const crossingMoves[YARD_ROUNDS] = {"UYULUURYRUUULYU", "ULYUUURYRRRUUULLYLU", "YRYUULYLUULLUULYRRRUUYR"};
static void showAt(int site, const char *frame) {
    assert(g.page == PLAY && g.p.area == sites[site].area);
    strollTo(site);
    assert(nearest(&g) == site);
    if (frame)
        mark(frame);
    press(A);
}
static void cross(int n) {
    const char *p = crossingMoves[n];
    while (*p) {
        int b = *p == 'Y' ? Y : *p == 'R' ? RIGHT : *p == 'L' ? LEFT : *p == 'U' ? UP : DOWN;
        int turns = g.yard.turns;
        press(b);
        assert(g.yard.turns == turns + (b != Y));
        if (turns == 2 && b != Y)
            mark(n == 0 ? "moonBoards" : n == 1 ? "sunBoards" : "lookingBack");
        pauseSteps(11);
        ++p;
    }
}
static Cmd readMove(const Yard *y, int window) {
    const YardRival *r = &y->rival[y->active];
    if (y->traded)
        return (Cmd){.hit = Y, .held = Y};
    float dx = r->x - y->x, dz = r->z - y->z, d = dist(dx,dz);
    if (r->mode == PINNED_STEP || r->mode == CATCH_BREATH) {
        if (d > 1.65f)
            return (Cmd){.x = dx/d, .z = dz/d};
        if (!y->cool && !y->swing)
            return (Cmd){.hit = X, .held = X};
    }
    if (r->mode == YARD_RUSH && d < (y->active == STAG_MASK ? 1.14f : 1.42f) + .17f*(window-2))
        return (Cmd){.hit = y->blocking ? 0 : L, .held = L};
    return (Cmd){0};
}
static void spar(int n) {
    bool lift = false, rush = false, block = false, touch = false, change = false, call = false;
    Yard *y = &g.yard;
    for (int i = 0; i < 1800 && y->mode == YARD_FLOOR; ++i) {
        YardRival *r = &y->rival[y->active];
        if (!lift && r->mode == LIFT_SHIELD && r->age >= 23) {
            mark(n == 0 ? "antlersUp" : n == 1 ? "bigEars" : "twoGuards");
            lift = true;
        } else if (!rush && r->mode == YARD_RUSH && r->age >= 3) {
            mark(n == 0 ? "hornsDown" : n == 1 ? "firstCut" : "twoCharges");
            rush = true;
        } else if (!block && r->mode == PINNED_STEP && r->age >= 2) {
            mark(n == 0 ? "stopTheStag" : n == 1 ? "catchTheHare" : "lastWatch");
            block = true;
        } else if (!touch && y->swing && y->swing < 15) {
            mark(n == 0 ? "practiceBlade" : n == 1 ? "quickTouch" : "backToBack");
            touch = true;
        } else if (!call && y->traded) {
            pauseSteps(24);
            mark("overToDot");
            call = true;
        } else if (!change && y->partners && r->age >= 34) {
            mark("takeMyPlace");
            change = true;
        }
        cmd(readMove(y,yardParry(y->fit)));
    }
    if (!y->won || y->lives!=3 || !lift || !block || !touch)
        fprintf(stderr,"Round %d, %d lives at %d. Won %d, lift %d, rush %d, block %d, touch %d, trades %d, hits %d and %d\n",
                n,y->lives,y->time,y->won,lift,rush,block,touch,y->partners,y->rival[0].hits,y->rival[1].hits);
    assert(y->won && y->lives == 3 && lift && block && touch);
    assert(n != 2 || (call && change && y->partners == 3));
}
// A return visit after both sets of stamps. Use the same controls
// that the rail, Dot's call and the two handles show the traveler.
static void lightAtTheRail(bool fight) {
    showAt(YARD_POST, NULL);
    press(DOWN);
    press(DOWN);
    press(fight ? X : A);
    assert(g.yard.mode == YARD_BRIEF && g.yard.round == 2 && !g.yard.lit);
    press(Y);
    assert(g.yard.lit && g.yard.bout == fight);
    mark(fight ? "keepTheLight" : "carryTheFlame");
    press(A);
    assert(g.yard.mode == YARD_FLOOR && g.yard.lit);
}
static const char solo[] = "YRYUUYLYLYUYRYULYLYLUYRRYUYRYLYUUYR";
static const char together[] = "YRYUUALYLUYRRYURYRUAUYLYLLALYUYRYU";
static unsigned walkKey(char k) {
    return k == 'Y' ? Y : k == 'A' ? A : k == 'U' ? UP : k == 'D' ? DOWN : k == 'R' ? RIGHT : LEFT;
}
static void takeTheOtherEnd(void) {
    lightAtTheRail(false);
    unsigned trials = g.p.trials;
    int before = g.p.xp;
    for (int pair=0; pair<2; ++pair) {
        if (pair)
            press(X);
        assert(!g.yard.turns && !g.yard.load && !g.yard.helped);
        for (const char *step=pair?together:solo; *step; ++step) {
            int turns = g.yard.turns;
            if (*step=='A')
                assert(needsHand(&g.yard));
            press(walkKey(*step));
            assert(g.yard.turns==turns+(*step!='A' && *step!='Y'));
            pauseSteps(11);
            if (!pair && turns==4 && g.yard.turns==5)
                mark("steadyHands");
            if (pair && turns==3 && *step=='A')
                mark("oneMoreStep");
        }
        assert(g.yard.mode==YARD_RESULT && g.yard.won && !g.yard.newMark && g.yard.helped==pair);
        mark(pair ? "dotWasHere" : "cleanBoots");
        assert(g.p.trials==trials && g.p.xp==before);
    }
    press(A);
    assert(g.page==PLAY);
}
static Cmd coverMove(const Yard *y) {
    if (y->traded) {
        float dx=lampSide(y)-y->x, dz=-y->z, d=dist(dx,dz);
        return d < .22f ? (Cmd){.held=Y, .hit=Y} : (Cmd){.x=dx/d, .z=dz/d};
    }
    if (y->protect)
        return catchTheWick(y) ? (Cmd){.held=L, .hit=y->blocking?0:L} : (Cmd){0};
    return readMove(y, yardParry(y->fit));
}
static void keepTheWick(void) {
    int before = g.p.xp;
    unsigned trials = g.p.trials;
    lightAtTheRail(true);
    Yard *y=&g.yard;
    bool on=false, wait=false, guard=false, caught=false;
    for (int i=0; i<3200 && y->mode==YARD_FLOOR; ++i) {
        const YardRival *r=&y->rival[y->active];
        if (!on && y->traded) {
            pauseSteps(15);
            mark("theFarShield");
            on=true;
        } else if (!wait && y->protect && y->active==HARE_MASK && r->mode==LIFT_SHIELD && r->age>30) {
            mark("aFalseCut");
            wait=true;
        } else if (!guard && catchTheWick(y)) {
            mark("callOfGuard");
            guard=true;
        } else if (!caught && y->message==SAY_BRIGHT && r->mode==PINNED_STEP) {
            mark("wickStillLit");
            caught=true;
        }
        cmd(coverMove(y));
    }
    assert(on && wait && guard && caught && y->won && y->lives==3 && y->partners==3);
    assert(y->mode==YARD_RESULT && !y->newMark && g.p.xp==before && g.p.trials==trials);
    mark("handsAroundIt");
    press(A);
    assert(g.page==PLAY);
}
void drillAgain(void) {
    assert(g.page == YARD_PAGE && g.yard.mode == YARD_BOARD);
    press(DOWN);
    press(DOWN);
    assert(g.yard.round == 2);
    press(A);
    press(A);
    cross(2);
    assert(g.yard.mode == YARD_RESULT && g.yard.won && !g.yard.newMark);
    mark("eyesAndFeet");
    press(A);
    assert(g.page == PLAY);
}
void yardWalk(bool fight) {
    assert(yardOpen(&g.p) && !g.p.trials);
    if (g.p.area == BELLBOUGH) {
        strollTo(HOLD_DOOR);
        use(HOLD_DOOR);
    }
    assert(g.p.area == OWLHOLD);
    int xp = g.p.xp;
    mark("onTheWestSide");
    if (fight) {
        // First story in the third 31-bit word. Copy Dot's notice,
        // save it under glass and follow it before entering the yard.
        press(SELECT);
        press(SPRINT);
        assert(g.page==CONTENTS && g.index.leads);
        for(int k=0;k<g.index.count && g.index.ids[g.index.cursor]!=Q_TRIALS;++k)
            press(UP);
        assert(g.index.ids[g.index.cursor]==Q_TRIALS);
        mark("dotNeedsAHand");
        press(X);
        assert(g.page==PLAY && g.p.tracked==Q_TRIALS && hasLead(&g.p,Q_TRIALS));
        resumeTrip();
        assert(g.p.leads.words[2]&1u);
        assert(g.p.tracked==Q_TRIALS && hasPage(activeLeads(&g.p),Q_TRIALS));
        assert(goal(&g)->site==YARD_GATE);
        mark("followTheOwl");
    }
    showAt(YARD_GATE, "theLittleYard");
    assert(g.page == YARD_PAGE && g.p.area == DRILL_YARD && g.yard.mode == YARD_WELCOME);
    mark("halfALamp");
    press(A);
    pauseSteps(27);
    mark("practiceFloor");
    resumeTrip();
    assert(g.p.tracked == Q_TRIALS && g.p.trials == YARD_ENTERED && !hasLead(&g.p,Q_TRIALS));
    showAt(YARD_FORGE, "benchByWindow");
    assert(g.page == YARD_PAGE && g.yard.mode == YARD_BENCH);
    press(RIGHT);
    mark("reedPreview");
    press(RIGHT);
    mark("bellPreview");
    if (fight) {
        assert(!(g.p.flags & ARMED));
        press(A);
        assert(g.yard.mode==YARD_BENCH && g.yard.message==SAY_NONE && !(g.p.trials & FITTING_PAID));
        press(X);
        press(A);
        pauseSteps(90);
        mark("tryItFirst");
        press(SELECT);
        mark("stopTheDrill");
        press(B);
        assert(g.yard.mode == YARD_BENCH && g.yard.fit == HEAVY_GRIP);
        press(B);
    } else {
        assert(g.p.flags & ARMED);
        int gold = g.p.gold, glass = stock(&g.p, SKY_GLASS);
        printf("At the bench with %d sky glass, %d coins\n",glass,gold);
        assert(glass && gold >= FIT_COST);
        press(A);
        mark("makingTheGuard");
        assert(g.yard.mode == YARD_BUY);
        press(A);
        resumeTrip();
        assert(g.p.gold == gold-FIT_COST && stock(&g.p, SKY_GLASS) == glass-1 && (g.p.trials & FITTING_PAID));
        showAt(YARD_FORGE, NULL);
        press(LEFT);
        press(A);
        press(A);
        assert(g.p.gold == gold-FIT_COST && stock(&g.p, SKY_GLASS) == glass-1 && (g.p.trials/FITTING & 3) == QUICK_GRIP);
        resumeTrip();
        press(SELECT);
        press(RIGHT);
        assert(g.page == BOOK && g.bookTab == PACK);
        for (int i=0;i<weaponCount(&g.p) && gear[g.row].id!=SWORD;i++)
            press(DOWN);
        assert(gear[g.row].id==SWORD);
        if (g.p.weapon!=SWORD)
            press(A);
        if (holds(&g.p,SWORD))
            press(A);
        assert(g.p.weapon==SWORD && swordGrip(&g.p)==QUICK_GRIP);
        pauseSteps(20);
        mark("wearTheReed");
        press(B);
    }
    showAt(YARD_CARVING, NULL);
    assert(g.yard.mode == YARD_LOG);
    mark("firstCarving");
    press(B);
    showAt(YARD_POST,"theRail");
    for (int n = 0; n < YARD_ROUNDS; ++n) {
        assert(g.page == YARD_PAGE && g.yard.mode == YARD_BOARD && g.yard.round == n);
        mark(n == 0 ? "chooseACrossing" : n == 1 ? "oneStamp" : "twoStamps");
        press(fight ? X : A);
        assert(g.yard.mode == YARD_BRIEF);
        mark(n == 0 ? "littleLesson" : n == 1 ? "splitLesson" : "bothLesson");
        press(A);
        assert(g.yard.mode == YARD_FLOOR);
        if (fight)
            spar(n);
        else
            cross(n);
        assert(g.yard.mode == YARD_RESULT && g.yard.won && g.yard.newMark && valid(&g.p));
        assert(g.p.xp == xp + 30*(n+1));
        mark(n == 0 ? "oneDone" : n == 1 ? "twoDone" : "lastDone");
        press(A);
        if (!n) {
            press(B);
            showAt(DRILL_OUT, NULL);
            resumeTrip();
            showAt(YARD_GATE, NULL);
            assert(g.page == PLAY);
            showAt(YARD_POST, NULL);
        }
    }
    assert(!completed(&g.p, Q_TRIALS));
    showAt(YARD_BELL,"theBigBell");
    assert(g.yard.mode == YARD_RETURN && completed(&g.p,Q_TRIALS) && g.p.xp == xp+170);
    mark("takeTheWeight");
    pauseSteps(18);
    mark("bothRopes");
    pauseSteps(73);
    press(A);
    resumeTrip();
    showAt(YARD_BELL,NULL);
    assert(g.yard.mode == YARD_RETURN && g.p.xp == xp+170);
    press(B);
    if (fight) {
        // The last stamp is already dry. Walk the bridges afterwards
        // and reload both sets of marks without a second payment.
        for (int n=0;n<YARD_ROUNDS;++n) {
            showAt(YARD_POST,NULL);
            for(int k=0;k<n;k++)
                press(DOWN);
            assert(g.yard.round==n);
            press(A);
            if (!n)
                mark("howToCross");
            press(A);
            cross(n);
            assert(g.yard.mode==YARD_RESULT && g.yard.won && !g.yard.newMark);
            press(A);
            assert(g.page==PLAY && g.p.xp==xp+170);
        }
        resumeTrip();
        assert((g.p.trials & 7*BRIDGE_MARK)==7*BRIDGE_MARK && g.p.xp==xp+170);
        takeTheOtherEnd();
        keepTheWick();
        resumeTrip();
        assert(g.p.xp == xp+170 && valid(&g.p));
        puts("PASS both lit crossings, Dot's late counter, another visit with the same two sets of stamps");
    }
    showAt(YARD_CARVING,NULL);
    mark("namesInWood");
    press(A);
    showAt(DRILL_OUT,"outToBrock");
    assert(g.page == PLAY && g.p.area == OWLHOLD);
    strollTo(DOT);
    use(DOT);
    resumeTrip();
    assert(valid(&g.p) && g.p.xp == xp+170 && g.p.trials & YARD_READ);
    puts(fight ? "PASS three clean bouts in Owlhold with a borrowed blade" : "PASS three bridges with Dot, Sunsteel fitted and refitted");
}

// Compare all combinations with a description independent of the bit
// offsets used by the writer. A rematch may add a stamp, never another fee.
static void yardWords(void) {
    Save p = {.area=DRILL_YARD, .knock=ENTERED_BOUGH, .hold=HOLD_BITS, .hp=100, .flags=ARMED, .weapon=SWORD, .z=-6.79f};
    for (unsigned k=0; k<=YARD_MASK; k++) {
        p.trials=k;
        bool ok = k & YARD_ENTERED;
        int count=0;
        for (int n=0; n<YARD_ROUNDS; n++) {
            bool bout = k & (BOUT_MARK<<n);
            if (!bout && (k & (CLEAN_MARK<<n)))
                ok=false;
            if (bout || (k & (BRIDGE_MARK<<n))) {
                if (count!=n) ok=false;
                count++;
            }
        }
        if ((k & HALL_SIGNED) && count!=YARD_ROUNDS) ok=false;
        if ((k & YARD_READ) && !(k & HALL_SIGNED)) ok=false;
        if (k & (3*FITTING))
            ok = ok && (k & FITTING_PAID) && (k & (3*FITTING)) != 3*FITTING;
        assert(validYard(&p)==ok);
        if (ok) {
            assert(yardRound(k)==count);
            assert(!!(k & HALL_SIGNED)==completed(&p,Q_TRIALS));
            assert(yardChapter(&p)->task.site == (k & HALL_SIGNED ? -1 : count==3 ? YARD_BELL : YARD_POST));
        }
    }
    p.trials=YARD_ENTERED | 1u<<15;
    assert(!validYard(&p));
    p.trials=YARD_ENTERED;
    p.hold &= ~OWL_BADGE;
    assert(!validYard(&p));
    assert(yardStep(0,7,8,5)==-SAY_MOON && yardStep(0,7,6,5)==12);
    assert(yardStep(1,6,7,5)==-SAY_SUN && yardStep(1,6,9,5)==11);
    assert(yardStep(2,0,1,-1)==-SAY_OFF && yardStep(2,0,1,1)==-SAY_TOGETHER);
    assert(yardStep(0,1,3,2)==-SAY_OFF && yardStep(1,4,2,1)==-SAY_OFF);
}
static void fittings(void) {
    Game a = {0};
    Save p = {.hp=100, .area=DRILL_YARD, .z=-6.79f, .knock=ENTERED_BOUGH, .hold=HOLD_BITS, .trials=YARD_ENTERED,
              .flags=ARMED, .weapon=SWORD, .gold=FIT_COST};
    assert(valid(&p));
    resume(&a,p);
    yardVisit(&a,YARD_FORGE);
    yardInput(&a,(Cmd){.hit=RIGHT});
    yardInput(&a,(Cmd){.hit=A});
    assert(a.yard.mode==YARD_BENCH && a.p.gold==FIT_COST && a.yard.message==SAY_SHORT);
    assert(changeStock(&a.p,SKY_GLASS,1));
    yardInput(&a,(Cmd){.hit=A});
    assert(a.yard.mode==YARD_BUY);
    yardInput(&a,(Cmd){.hit=B});
    assert(a.yard.mode==YARD_BENCH && stock(&a.p,SKY_GLASS)==1 && a.p.gold==FIT_COST);
    int delay[]={26,23,30}, guard[]={10,7,14};
    for (int i=0; i<6; ++i) {
        int k=(i+1)%3;
        if (i) {
            yardVisit(&a,YARD_FORGE);
            yardInput(&a,(Cmd){.hit=RIGHT});
        }
        assert(a.yard.fit==k);
        yardInput(&a,(Cmd){.hit=A});
        assert(a.yard.mode==YARD_BUY);
        yardInput(&a,(Cmd){.hit=A});
        assert(a.page==PLAY && a.save && !a.p.gold && !stock(&a.p,SKY_GLASS));
        assert(valid(&a.p) && swordGrip(&a.p)==k && weaponDelay(&a.p,SWORD)==delay[k]);
        for (int mode=0;mode<2;mode++) {
            Game b={0};
            p=a.p;
            p.area=BELLBOUGH;
            p.z=60;
            resume(&b,p);
            b.opt.mode=mode;
            b.energy=100;
            combat(&b,(Cmd){.hit=L,.held=L});
            assert(b.shield && b.fight.parry==guard[k]+(mode?0:8));
            b.p.outfit=FEATHER_MAIL;
            assert(parryWindow(&b)==b.fight.parry+5);
            b.p.arms |= ARM_READY;
            assert(weaponDelay(&b.p,SWORD)==18 && swordGrip(&b.p)==ORIGINAL_GRIP && parryWindow(&b)==15+(mode?0:8));
            b.p.arms=0;
            b.p.weapon=MAUL;
            assert(parryWindow(&b)==15+(mode?0:8));
        }
    }
}
static void practice(void) {
    Game a={0};
    Save p = {.hp=100,.area=DRILL_YARD,.z=-6.79f,.knock=ENTERED_BOUGH,.hold=HOLD_BITS,.trials=YARD_ENTERED};
    resume(&a,p);
    a.opt.mode=1;
    yardVisit(&a,YARD_POST);
    yardInput(&a,(Cmd){.hit=X});
    yardInput(&a,(Cmd){.hit=A});
    for (int t=0;t<1500 && a.yard.mode==YARD_FLOOR;t++)
        yardInput(&a,(Cmd){0});
    assert(a.yard.mode==YARD_RESULT && !a.yard.won && !a.p.xp && a.p.hp==100 && a.p.trials==YARD_ENTERED);
    yardInput(&a,(Cmd){.hit=X});
    assert(a.yard.lives==3);
    yardInput(&a,(Cmd){.hit=SELECT});
    for (int t=0;t<450;t++)
        yardInput(&a,(Cmd){0});
    assert(a.yard.mode==YARD_PAUSE && a.yard.rival[0].age==0);
    yardInput(&a,(Cmd){.hit=B});
    assert(a.yard.mode==YARD_BOARD);
    yardInput(&a,(Cmd){.hit=A});
    yardInput(&a,(Cmd){.hit=A});
    yardInput(&a,(Cmd){.hit=UP});
    yardInput(&a,(Cmd){.hit=X});
    assert(a.yard.tile[0]==1 && a.yard.active==0 && !a.yard.turns && !a.yard.stepping);
    yardInput(&a,(Cmd){0});
    for (int i=0;i<40;++i)
        yardInput(&a,(Cmd){.z=.9f});
    assert(a.yard.turns==1 && a.yard.tile[0]==6);
    for (int mode=0;mode<2;mode++)
        for (int fit=0;fit<FITTINGS;fit++)
            for (int n=0;n<YARD_ROUNDS;n++) {
                a.opt.mode=mode;
                a.yard=(Yard){.mode=YARD_FLOOR,.bout=true,.round=n,.fit=fit};
                startBout(&a.yard);
                for (int t=0;t<1600 && a.yard.mode==YARD_FLOOR;t++)
                    yardInput(&a,readMove(&a.yard,yardParry(fit)));
                assert(a.yard.mode==YARD_RESULT && a.yard.won && a.yard.lives==3 && a.p.hp==100);
                assert(a.p.xp==(mode==0 && fit==0 ? 30*(n+1) : 90));
                a.yard.mode=YARD_FLOOR;
                a.yard.bout=false;
                yardResult(&a,true);
                assert(!a.yard.newMark && valid(&a.p));
            }
    assert(yardScores(a.p.trials)==7 && (a.p.trials & 7*BRIDGE_MARK)==7*BRIDGE_MARK);
    yardVisit(&a,YARD_BELL);
    assert(a.p.xp==170 && valid(&a.p));
    yardVisit(&a,YARD_BELL);
    assert(a.p.xp==170);
    assert(yardAsk(&a,DOT) && !yardAsk(&a,DOT) && valid(&a.p));
}
static void corners(void) {
    Game a={0};
    a.opt.mode=1;
    a.p=(Save){.hp=100, .area=DRILL_YARD, .hold=HOLD_BITS, .trials=YARD_ENTERED|7*BRIDGE_MARK};
    a.page=YARD_PAGE;
    Yard *y=&a.yard;
    // Hold the guard, take a hit, slip a charge and trade a place.
    // Each edge sees both rushing masks and the resting partner.
    for (int test=0;test<8;++test) {
        *y=(Yard){.mode=YARD_FLOOR,.bout=true,.round=2};
        startBout(y);
        y->active=test&1;
        float x=test&2?4.51f:-4.51f, z=test&4?3.78f:-3.78f;
        y->x=x;
        y->z=z;
        y->dotX=x*.88f;
        y->dotZ=z*.92f;
        YardRival *r=y->rival+y->active;
        r->x=x;
        r->z=z*.71f;
        r->mode=YARD_RUSH;
        r->aimZ=z>0?1:-1;
        r->length=16;
        r=y->rival+(y->active^1);
        r->mode=GUARD_SWAP;
        r->x=x*.82f;
        r->z=z;
        for(int t=0;t<200;++t) {
            Cmd c={.x=x>0?1:-1,.z=z>0?1:-1};
            if (t==0)
                c.hit=c.held=B;
            if (t>=30)
                c.held=L;
            yardInput(&a,c);
            if (t==1)
                assert(y->lives==3 && y->message==SAY_DODGE);
            float xx[]={y->x,y->dotX,y->rival[0].x,y->rival[1].x};
            float zz[]={y->z,y->dotZ,y->rival[0].z,y->rival[1].z};
            assert(y->mode==YARD_FLOOR);
            for(int i=0;i<4;++i) {
                assert(fabsf(xx[i])<=4.51f && fabsf(zz[i])<=3.78f);
                for(int j=i+1;j<4;++j)
                    assert(dist(xx[i]-xx[j],zz[i]-zz[j])>=.819f);
            }
        }
    }
    // A held block absorbs the first cut, but never earns a perfect
    // guard. The Hare changes her line and can be dodged or interrupted.
    *y=(Yard){.mode=YARD_FLOOR,.bout=true,.round=1};
    startBout(y);
    bool blocked=false, again=false;
    for(int t=0;t<360 && !again;++t) {
        yardInput(&a,(Cmd){.hit=t==0?L:0,.held=L});
        assert(y->lives==3 && y->rival[1].mode!=PINNED_STEP);
        if (y->message==SAY_BLOCK) blocked=true;
        if (y->rival[1].second && y->rival[1].mode==YARD_RUSH) again=true;
    }
    assert(blocked && again && y->lives==3);
    // The board is safe when practice is interrupted. A return to the
    // rail after a sample win must give neither stamps nor experience.
    a.p.trials=YARD_ENTERED;
    yardVisit(&a,YARD_FORGE);
    yardInput(&a,(Cmd){.hit=RIGHT});
    yardInput(&a,(Cmd){.hit=X});
    yardInput(&a,(Cmd){.hit=A});
    for(int t=0;t<1300 && y->mode==YARD_FLOOR;++t)
        yardInput(&a,readMove(y,yardParry(y->fit)));
    assert(y->mode==YARD_RESULT && y->won && y->sample && !a.p.xp && a.p.trials==YARD_ENTERED);
    yardInput(&a,(Cmd){.hit=A});
    assert(y->mode==YARD_BENCH && y->fit==QUICK_GRIP);
}
// A story star and a visitor's pin reach the same west door. Leave by
// the rail, open the map again and come back without tracking the story.
static void yardDirections(void) {
    Game a = {0};
    Save p = {.hp=100, .area=OWLHOLD, .knock=ENTERED_BOUGH, .hold=HOLD_BITS, .trials=YARD_ENTERED};
    assert(valid(&p));
    resume(&a,p);
    markSpot(&a,YARD_FORGE);
    assert(spotPin(&a)==YARD_FORGE && areaPin(&a)==DRILL_YARD);
    assert(goal(&a)->site==YARD_GATE);
    p.area=DRILL_YARD;
    p.z=-6.79f;
    resume(&a,p);
    markSpot(&a,YARD_FORGE);
    assert(goal(&a)->site==YARD_FORGE);
    markSpot(&a,DOT);
    assert(goal(&a)->site==DRILL_OUT);
}
// Turn back into the room with Rowan backed against the exit. The
// prompt must still work while the lens clears the boards and handle.
static void threshold(void) {
    Game a = {0};
    a.page = PLAY;
    a.p.area = DRILL_YARD;
    a.p.z = -7.62f;
    for (int i = -2; i <= 2; ++i) {
        a.p.x = .25f * i;
        assert(!solid(DRILL_YARD, a.p.x, a.p.z, .35f));
        for (int j = -12; j < 12; ++j) {
            a.p.yaw = j * PI / 12;
            updateCamera(&a, true);
            if (a.view.x > -1.7f && a.view.x < 1.7f && a.view.y < 4.2f)
                assert(a.view.z >= -8.04f);
        }
    }
}
static void lastTrial(Game *a, bool fight) {
    a->p=(Save){.hp=100,.area=DRILL_YARD,.z=-6.79f,.knock=ENTERED_BOUGH,.hold=HOLD_BITS,
                .trials=YARD_ENTERED | 3*BRIDGE_MARK};
    yardVisit(a,YARD_POST);
    assert(a->yard.round==2 && a->yard.mode==YARD_BOARD && !a->yard.lit);
    yardInput(a,(Cmd){.hit=fight?X:A});
    yardInput(a,(Cmd){.hit=Y});
    yardInput(a,(Cmd){.held=Y});
    assert(a->yard.lit);
    yardInput(a,(Cmd){.hit=A});
    assert(a->yard.mode==YARD_FLOOR);
}
static void testLight(void) {
    Game a={0};
    Yard *y=&a.yard;
    lastTrial(&a,false);
    for (const char *s="YRYUU"; *s; ++s) {
        yardInput(&a,(Cmd){.hit=walkKey(*s)});
        for (int i=0;i<11;i++)
            yardInput(&a,(Cmd){0});
    }
    assert(needsHand(y) && y->turns==3);
    yardInput(&a,(Cmd){.hit=Y});
    yardInput(&a,(Cmd){.hit=Y});
    yardInput(&a,(Cmd){.hit=LEFT});
    assert(needsHand(y) && y->turns==3 && y->message==SAY_WEIGHT && !y->stepping);
    yardInput(&a,(Cmd){.hit=A});
    yardInput(&a,(Cmd){.hit=LEFT});
    assert(y->helped && !y->brace && y->turns==4 && y->load==3);
    for (int i=0;i<11;i++)
        yardInput(&a,(Cmd){0});
    yardInput(&a,(Cmd){.hit=A});
    yardInput(&a,(Cmd){.hit=RIGHT});
    assert(y->message==SAY_WEIGHT && !y->stepping && y->turns==4);
    yardInput(&a,(Cmd){.hit=X});
    assert(y->lit && !y->helped && !y->turns && !y->load);
    for (const char *s=solo; *s; ++s) {
        yardInput(&a,(Cmd){.hit=walkKey(*s)});
        for (int i=0;i<11;i++)
            yardInput(&a,(Cmd){0});
    }
    assert(y->mode==YARD_RESULT && y->won && y->newMark && a.p.xp==30 && validYard(&a.p));
    yardInput(&a,(Cmd){.hit=B});
    assert(y->mode==YARD_BOARD && !y->lit && y->round==2);

    for (int fit=0; fit<FITTINGS; ++fit)
        for (int hard=0; hard<2; ++hard) {
            lastTrial(&a,true);
            a.opt.mode=hard;
            y->fit=fit;
            unsigned start=a.p.trials;
            for (int i=0; i<1000 && !y->traded; ++i)
                yardInput(&a,coverMove(y));
            assert(y->traded && !coversLamp(y));
            yardInput(&a,(Cmd){.hit=Y});
            assert(!y->protect && !y->partners && y->message==SAY_LIGHT);
            for (int i=0; i<250 && !y->protect; ++i)
                yardInput(&a,coverMove(y));
            assert(y->protect && coversLamp(y) && y->partners==1);
            yardInput(&a,(Cmd){.hit=SELECT});
            int tick=y->time, age=y->rival[HARE_MASK].age;
            for (int i=0;i<180;i++)
                yardInput(&a,(Cmd){.held=L});
            assert(y->mode==YARD_PAUSE && y->time==tick && y->rival[HARE_MASK].age==age);
            yardInput(&a,(Cmd){.hit=A});
            for (int i=0;i<220 && y->message!=SAY_EARLY;i++)
                yardInput(&a,(Cmd){.held=L,.hit=i?0:L});
            assert(y->message==SAY_EARLY && y->lives==3 && y->protect);
            for (int i=0;i<750 && y->mode==YARD_FLOOR;i++)
                yardInput(&a,(Cmd){.x=-1});
            assert(y->mode==YARD_RESULT && !y->won && !y->lives && a.p.trials==start && !a.p.xp && a.p.hp==100);
            for (int pass=0;pass<2;pass++) {
                yardInput(&a,(Cmd){.hit=X});
                assert(y->lit && !y->protect && y->lives==3 && !y->partners);
                int signals=0;
                for (int i=0;i<3100 && y->mode==YARD_FLOOR;i++) {
                    Cmd c=coverMove(y);
                    if (y->protect && (c.hit & L))
                        signals++;
                    yardInput(&a,c);
                }
                assert(y->won && y->lives==3 && y->partners==3 && signals==3 && y->newMark==!pass);
                assert(a.p.xp==30 && (a.p.trials & (CLEAN_MARK<<2)) && validYard(&a.p));
            }
        }
    puts("PASS two handles without a helper, one extra step, six guard setups, early block, loss, pause and retry");
}
// The same lamp with three grips. Dot calls just before the blow. Raise the
// guard at one fixed moment of the wind-up instead, and see who forgives a guess.
static int wickGuesses(int fit, int mode) {
    static Game a;
    int kept = 0;
    for (int press = 1; press <= 98 + 10; press++) {
        memset(&a, 0, sizeof a);
        Yard *y = &a.yard;
        lastTrial(&a, true);
        a.opt.mode = mode;
        y->fit = fit;
        bool early = false, up = false;
        int into = 0;
        for (int i = 0; i < 3100 && y->mode == YARD_FLOOR && !early; i++) {
            Cmd c = coverMove(y);
            const YardRival *r = &y->rival[y->active];
            if (y->protect && y->active == HARE_MASK) { // The long wind-up, with a false cut in it
                into = r->mode == LIFT_SHIELD ? r->age : r->mode == YARD_RUSH ? into + 1 : 0;
                bool now = into >= press;
                c = (Cmd){.held = now ? L : 0, .hit = now && !up ? L : 0};
                up = now;
            } else
                up = false;
            yardInput(&a, c);
            early |= y->message == SAY_EARLY;
        }
        kept += !early && y->won && y->lives == 3;
    }
    return kept;
}
static void threeGrips(void) {
    int guesses[2][FITTINGS];
    for (int mode = 0; mode < 2; mode++) {
        for (int fit = 0; fit < FITTINGS; fit++) {
            guesses[mode][fit] = wickGuesses(fit, mode);
            printf("Lamp drill, %s, %s. %d moments to raise a guard and keep the wick lit. %d ticks between swings\n",
                   mode ? "Adventure" : "Story", gripName(fit), guesses[mode][fit], yardDelay(fit));
        }
        const int *k = guesses[mode];
        assert(k[QUICK_GRIP] >= 22 && k[ORIGINAL_GRIP] == k[QUICK_GRIP] + 3 && k[HEAVY_GRIP] == k[ORIGINAL_GRIP] + 4);
    }
    assert(yardDelay(QUICK_GRIP) < yardDelay(ORIGINAL_GRIP) && yardDelay(ORIGINAL_GRIP) < yardDelay(HEAVY_GRIP));
}
void yardChecks(void) {
    testLight();
    threeGrips();
    threshold();
    yardDirections();
    yardWords();
    assert(solid(DRILL_YARD,-1.242f,7.09f,.32f) && solid(DRILL_YARD,1.242f,7.09f,.32f));
    assert(!solid(DRILL_YARD,0,6.72f,.32f));
    fittings();
    practice();
    corners();
    puts("PASS 32768 yard records, 18 clean bouts, corner dodges, practice, retries, both marks, guard timing and six refits");
}
