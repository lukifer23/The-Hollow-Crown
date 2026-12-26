#include "pilot.h"
#include <string.h>

static void visit(int site) {
    assert(g.page == PLAY && sites[site].area == g.p.area);
    strollTo(site);
    assert(nearest(&g) == site);
    press(A);
}
static void answer(bool together) {
    assert(g.page == BRAID_PAGE && g.braid.mode == RACK_CALL);
    if (!hidAgain(g.p.braid)) {
        mark("aLittleSquareShoe");
        press(DOWN);
        assert(g.braid.moves==0 && g.braid.miss);
    }
    int k = hidAgain(g.p.braid);
    pauseSteps(44);
    mark(k ? "tickingAgain" : "earsPricked");
    press(foxCall(k,0));
    press(foxCall(k,1));
    if (!k)
        mark("twoTapsBack");
    if (together)
        assert(g.braid.helper==FIND_DOG);
    press(together ? Y : foxCall(k,2));
    assert(g.page==PLAY && (g.p.braid & FOX_FOUND));
}
void pickFinder(int who, int row) {
    assert(g.page==PLAY);
    press(SELECT);
    for(int j=0; j<BOOK_TABS && g.bookTab!=FRIENDS; j++)
        press(R);
    assert(g.page==BOOK && g.bookTab==FRIENDS);
    press(SPRINT);
    assert(g.page==BRAID_PAGE && g.braid.mode==RACK_PACK);
    for (int j=0;j<FIND_KINDS && g.braid.helper!=who;++j)
        press(RIGHT);
    if(g.braid.helper!=who)
        fprintf(stderr,"Finder %d missing in area %d, riding %d, row %d\n",who,g.p.area,g.p.riding,row);
    assert(g.braid.helper==who);
    for (int j=0;j<SEEK_COUNT && g.braid.row!=row;++j)
        press(DOWN);
    assert(g.braid.row==row);
}
void pocketsWalk(bool dog) {
    assert(g.page==PLAY && g.p.area==FIELD && braidOpen(&g.p) && !g.p.braid);
    mark("findMyTail");
    int xp=g.p.xp, gold=g.p.gold;
    visit(COTTAGE);
    go(0,0);
    go(1.2f,3);
    visit(BIG_DOOR);
    visit(YARD_DOOR);
    if (!(g.p.made & SAW_SNOWFAIR))
        xp+=20; // Bobbin's lane also discovers the fair on the shorter journey.
    visit(LANE_GATE);
    assert(g.p.xp==xp);
    assert(g.p.area==SNOW_FAIR);
    visit(SHED_DOOR);
    int old = g.p.tracked;
    bool busy = (g.p.flags & HEARD || old != Q_BELL) && !completed(&g.p,old);
    visit(BRAID_RACK);
    assert(g.page==BRAID_PAGE && g.braid.mode==RACK_FIRST);
    if (busy)
        assert(g.p.tracked==old);
    mark("threeLooseStrands");
    press(A);
    press(A);
    assert(g.braid.mode==RACK_CHOICE && g.braid.miss);
    mark("notYetWool");
    press(B);
    assert(g.p.braid==FOX_MISSING);
    press(SELECT);
    assert(g.page==BOOK && g.bookTab==QUESTS);
    for(int i=0;i<QUEST_COUNT && g.row!=Q_POCKETS;++i)
        press(UP);
    assert(g.row==Q_POCKETS);
    press(Y);
    mark("lookingForPockets");
    press(X);
    assert(g.page==PLAY && g.p.tracked==Q_POCKETS && goal(&g)->site==SHED_OUT);
    resumeTrip();
    visit(SHED_OUT);
    int who=dog ? FIND_DOG : OWN_FEET;
    pickFinder(who, SEEK_FOX);
    press(Y);
    mark("findersTogether");
    press(A);
    assert(g.page==PLAY && spotPin(&g)==MITTEN_TUFT && (g.p.braid & WALK_CLOSE));
    pauseSteps(90);
    mark("sashaKnows");
    visit(MITTEN_TUFT);
    assert(g.page==TALK && (g.p.braid & FOX_WOOL));
    if (dog)
        assert(strstr(g.msg,"Sasha"));
    mark("aLooseEnd");
    press(B);
    visit(SHED_DOOR);
    visit(BRAID_RACK);
    assert(g.braid.mode==RACK_CHOICE);
    press(DOWN);
    mark("whatItCosts");
    press(UP);
    press(A);
    assert(g.braid.mode==RACK_WEAVE);
    mark("firstCross");
    press(RIGHT);
    assert(!g.braid.moves && g.braid.miss);
    for (int j=0;j<LOOP_TURNS;++j) {
        if (j==3)
            mark("middleThread");
        press(braidMove(SCRAP_LOOP,j));
    }
    assert(g.braid.mode==RACK_ASK && !loopDye(g.p.braid));
    mark("lastKnot");
    press(A);
    assert(g.braid.mode==RACK_WORN && loopDye(g.p.braid)==1);
    press(B);
    resumeTrip();
    assert(g.p.xp==xp+25 && (g.p.braid & WALK_CLOSE) && loopDye(g.p.braid)==1);
    visit(SHED_OUT);
    for(int i=FOX_CURL;i<=FOX_DEN;++i) {
        assert(goal(&g)->site==i);
        pickFinder(who,SEEK_FOX);
        press(A);
        assert(g.page==PLAY && spotPin(&g)==i);
        pauseSteps(64);
        if (i==FOX_DEN)
            mark("beyondTheCastle");
        visit(i);
        if (i!=FOX_DEN) {
            assert(g.page==TALK);
            mark(i==FOX_CURL ? "bitsOfStuffing" : "aSquarePrint");
            press(B);
        }
    }
    answer(dog);
    assert(foundWith(g.p.braid)==who);
    resumeTrip();
    assert(goal(&g)->site==SHED_DOOR);
    visit(SHED_DOOR);
    visit(BRAID_RACK);
    assert(completed(&g.p,Q_POCKETS) && g.braid.mode==RACK_RETURN);
    pauseSteps(48);
    mark("restOfMe");
    press(A);
    if (dog) {
        for(int n=0;n<5 && !(g.p.braid & FOX_CHAT);++n) {
            visit(BOBBIN);
            assert(g.page==TALK);
            press(A);
        }
        assert(g.p.braid & FOX_CHAT);
        visit(BRAID_RACK);
        assert(g.braid.mode==RACK_SLEEP);
        mark("hideAndSeek");
        press(Y);
        int k=hidAgain(g.p.braid);
        assert(k && g.page==PLAY);
        visit(SHED_OUT);
        resumeTrip();
        assert(hidAgain(g.p.braid)==k);
        pickFinder(FIND_DOG,SEEK_FOX);
        press(A);
        visit(FOX_CURL+k-1);
        answer(true);
        assert(!hidAgain(g.p.braid) && g.p.braid & FOX_STAR);
    } else
        visit(SHED_OUT);
    visit(LANE_OUT);
    visit(YARD_OUT);
    visit(BIG_OUT);
    go(1.2f,3);
    go(0,0);
    go(0,-2.4f);
    use(LEAVE);
    assert(g.p.area==FIELD && g.p.xp==xp+90 && g.p.gold==gold);
    if (dog) {
        pickFinder(FIND_DOG,SEEK_BLOOM);
        int k=braidTarget(&g,SEEK_BLOOM);
        assert(k>=HERB1 && k<=HERB4);
        mark("needFlowers");
        press(A);
        assert(spotPin(&g)==k);
        pauseSteps(90);
        mark("guardingTheBloom");
        int n=stock(&g.p,STARBLOOM);
        visit(k);
        if (g.page==TALK)
            press(A);
        assert(stock(&g.p,STARBLOOM)==n+1);
        pickFinder(FIND_BIRD,SEEK_GLASS);
        mark("glassFromTheAir");
        press(A);
        assert(spotPin(&g)>=0);
    }
    resumeTrip();
    assert(g.p.braid & FOX_HOME);
    puts("PASS a loop of loose wool, the missing fox and a permanent way to find supplies");
}

// Try every dye, undo the preview, decline it, then tie the same fifth
// knot twice. Only the first confirmation can change the traveler's pack.
static void dyes(void) {
    for(int kind=0;kind<LOOP_KINDS;kind++) {
        Game a={0};
        Save p={.hp=100,.flags=ARMED|BOSS|PAID|DEED|HATCH,.weapon=SWORD,.puzzle=3,
                .area=SHED_ROOM,.x=-3.18f,.z=-1.34f,.made=SAW_SNOWFAIR,.braid=FOX_MISSING,.tracked=Q_POCKETS};
        int good=kind==BLUE_LOOP ? STARBLOOM : COMB;
        assert(valid(&p));
        resume(&a,p);
        assert(!braidVisit(&a,BRAID_RACK));
        for(int i=0;i<kind;i++)
            braidInput(&a,(Cmd){.hit=DOWN});
        Braid *b=&a.braid;
        assert(b->row==kind);
        braidInput(&a,(Cmd){.hit=A});
        assert(b->mode==RACK_CHOICE && b->miss && !a.p.xp);
        if (kind==SCRAP_LOOP)
            a.p.braid|=FOX_WOOL;
        else
            assert(changeStock(&a.p,good,1));
        for(int attempt=0;attempt<2;attempt++) {
            braidInput(&a,(Cmd){.hit=A});
            assert(b->mode==RACK_WEAVE);
            int strand[]={0,1,2};
            for(int i=0;i<LOOP_TURNS;i++) {
                int turn=braidMove(kind,i);
                braidInput(&a,(Cmd){.hit=LEFT|RIGHT});
                assert(b->miss && b->moves==i);
                braidInput(&a,(Cmd){.hit=turn});
                int side=turn==LEFT ? 0 : 2;
                int was=strand[1];
                strand[1]=strand[side];
                strand[side]=was;
                for(int j=0;j<3;j++)
                    assert(strandAt(kind,i+1,j)==strand[j]);
            }
            assert(b->mode==RACK_ASK && !a.p.xp && !loopDye(a.p.braid));
            assert(stock(&a.p,good)==(kind!=SCRAP_LOOP));
            braidInput(&a,(Cmd){.hit=attempt ? A : A|B});
            assert(b->mode==(attempt ? RACK_WORN : RACK_CHOICE));
        }
        assert(loopDye(a.p.braid)==kind+1 && !stock(&a.p,good) && a.p.xp==25 && a.save);
        braidInput(&a,(Cmd){.hit=A});
        assert(a.page==PLAY && !braidVisit(&a,BRAID_RACK) && b->mode==RACK_WORN);
        braidInput(&a,(Cmd){.hit=A});
        Save q=safeProfile(&a), back;
        assert(valid(&q) && writeSave(kind,&q) && load(kind,&back)==SLOT_READY);
        assert(back.braid==a.p.braid && back.xp==25 && !stock(&back,good));
    }
}

static void calls(void) {
    for(int den=0;den<4;den++) {
        Game a={0};
        Save p={.hp=100,.flags=ARMED|BOSS|PAID|DEED|HATCH,.weapon=SWORD,.puzzle=3,
                .made=SAW_SNOWFAIR,.area=SNOW_FAIR,.x=3,.z=-6,
                .braid=FOX_MISSING|FOX_WOOL|LOOP_DYE|FOX_TUCK|FOX_PRINT};
        if (den)
            p.braid|=FOX_FOUND|FOX_HOME|(den*FOX_PLAY);
        assert(valid(&p));
        int site=den ? FOX_CURL+den-1 : FOX_DEN;
        resume(&a,p);
        assert(!braidVisit(&a,site) && a.page==BRAID_PAGE && a.braid.mode==RACK_CALL);
        int heard=0;
        for(int i=0;i<200;i++) {
            a.sound=0;
            braidInput(&a,(Cmd){0});
            if (!a.sound)
                continue;
            assert(heard<FOX_TAPS);
            int key=foxCall(den,heard++);
            assert(a.sound==(key==LEFT ? TONE_LOW : key==RIGHT ? TONE_HIGH : TONE_MIDDLE));
        }
        assert(heard==FOX_TAPS);
        braidInput(&a,(Cmd){.hit=foxCall(den,0)});
        assert(a.braid.moves==1);
        braidInput(&a,(Cmd){.hit=X});
        assert(!a.braid.moves && !a.braid.answer);
        braidInput(&a,(Cmd){.hit=B});
        assert(a.page==PLAY && a.p.braid==p.braid);
        assert(!braidVisit(&a,site));
        for(int j=0;j<FOX_TAPS;j++) {
            braidInput(&a,(Cmd){.hit=Y});
            assert(a.braid.moves==j && a.page==BRAID_PAGE && a.p.braid==p.braid);
            braidInput(&a,(Cmd){.hit=foxCall(den,j)});
        }
        assert(a.page==PLAY && a.p.braid&FOX_FOUND && !hidAgain(a.p.braid));
        assert(!!(a.p.braid&FOX_STAR)==!!den && !a.p.xp && !a.p.gold);
    }
}

static void wholeParty(void) {
    for(int m=0;m<NEWCOMERS*8;m++) {
        int mate=m%NEWCOMERS;
        Save p=sharedHousehold(mate);
        p.flags |= REED | COMPANION;
        p.pets |= WALKIES | ON_SHOULDER;
        p.together |= ALONG;
        p.resting=0;
        p.braid=FOX_MISSING|FOX_WOOL|LOOP_DYE;
        p.area=SNOW_FAIR;
        p.x=2.4f;
        p.z=-13;
        p.yaw=(m/NEWCOMERS-4)*PI/4;
        assert(valid(&p));
        for(int who=0;who<FIND_KINDS;who++) {
            Game a={0};
            resume(&a,p);
            assert(activeFinder(&a.p,who));
            char name[48];
            finderName(&a.p,who,name);
            assert(*name);
            if (who==FIND_MATE)
                assert(!strcmp(name,newNames[mate]));
            openFinders(&a);
            for(int j=0;j<FIND_KINDS && a.braid.helper!=who;j++)
                braidInput(&a,(Cmd){.hit=RIGHT});
            assert(a.braid.helper==who);
            braidInput(&a,(Cmd){.hit=Y});
            braidInput(&a,(Cmd){.hit=A});
            assert(a.p.braid & WALK_CLOSE);
            assert(a.page==PLAY && spotPin(&a)==FOX_CURL);
            for(int t=0;t<150;t++)
                step(&a,(Cmd){0});
            assert(a.p.x==p.x && a.p.z==p.z && spotPin(&a)==FOX_CURL && a.braid.scout==who);
            Point lead;
            bool ahead=finderStep(&a,who,&lead);
            if (ahead!=(who!=OWN_FEET && who!=FIND_BIRD)) fprintf(stderr,"Yaw %d leader %d plan %d for %.2f %.2f dog %.2f %.2f human %.2f %.2f\n",m/NEWCOMERS,who,a.braid.ahead,a.braid.x,a.braid.z,a.pets.dog.x,a.pets.dog.z,a.together.x,a.together.z);
            assert(ahead==(who!=OWN_FEET && who!=FIND_BIRD));
            assert(a.party.pet[HARE].active && a.party.pet[BELLWING].active);
            Point at[FIND_KINDS]={
                {a.p.x,a.p.z},{a.party.pet[HARE].x,a.party.pet[HARE].z},
                {a.party.pet[BELLWING].x,a.party.pet[BELLWING].z},
                {a.pets.dog.x,a.pets.dog.z},{a.together.x,a.together.z}
            };
            for (int i=1;i<FIND_BIRD;i++) {
                if (solid(a.p.area,at[i].x,at[i].z,.18f)) fprintf(stderr,"Yaw %d leading %d spot %d in collision %.2f %.2f\n",m/NEWCOMERS,who,i,at[i].x,at[i].z);
                assert(!solid(a.p.area,at[i].x,at[i].z,.18f));
                for (int j=0;j<i;j++) {
                    float gap=dist(at[i].x-at[j].x,at[i].z-at[j].z);
                    if (gap<.62f)
                        fprintf(stderr,"Yaw %d leading %d, pair %d,%d, %.2fm at %.2f %.2f\n",m/NEWCOMERS,who,i,j,gap,at[i].x,at[i].z);
                    assert(gap>=.62f);
                }
            }
            if (ahead) {
                float off=dist(at[who].x-a.braid.x,at[who].z-a.braid.z);
                if (off>.61f)
                    fprintf(stderr,"Leader %d off by %.2fm, at %.2f %.2f for %.2f %.2f\n",who,off,at[who].x,at[who].z,lead.x,lead.z);
                assert(off<=.61f);
                a.fight.conflict=true;
                scoutTick(&a);
                assert(!finderStep(&a,who,&lead));
                a.fight.conflict=false;
            }
            markSpot(&a,FAIR_FIRE);
            scoutTick(&a);
            assert(!a.braid.ahead && !a.braid.goal && spotPin(&a)==FAIR_FIRE);
            // Near the den the needle clears automatically. Keep the
            // selected leader, including a solo choice in a full party.
            a.p.braid|=FOX_TUCK|FOX_PRINT;
            a.p.x=sites[FOX_DEN].x;
            a.p.z=sites[FOX_DEN].z-1;
            openFinders(&a);
            a.braid.helper=who;
            braidInput(&a,(Cmd){.hit=A});
            assert(spotPin(&a)==FOX_DEN);
            a.sound=0;
            scoutTick(&a);
            assert((a.sound==WOOF)==(who==FIND_DOG));
            a.target=FOX_DEN;
            reachSpot(&a);
            for(int t=1;t<=44;++t) {
                a.sound=0;
                scoutTick(&a);
                assert((a.sound==WOOF)==(t==18 && who==FIND_DOG));
            }
            assert(!a.pin && !a.braid.ahead);
            assert(!braidVisit(&a,FOX_DEN) && a.braid.helper==who);
            for (int t=0;t<3;t++)
                braidInput(&a,(Cmd){.hit=t==2 && who ? Y : foxCall(0,t)});
            assert(a.p.braid & FOX_FOUND);
            assert(foundWith(a.p.braid)==who && validBraid(&a.p));
        }
    }
}

void pocketsChecks(void) {
    dyes();
    calls();
    wholeParty();
    // Every accepted bit pattern, including holding an old invitation without
    // visiting the loom. An odd foot and a face have to belong to the same fox.
    Save p={.hp=100,.flags=ARMED|BOSS|PAID|DEED|HATCH,.weapon=SWORD,.puzzle=3,.z=-27};
    int n=0;
    for (unsigned k=0; k<=BRAID_MASK; ++k) {
        p.braid=k;
        if (!validBraid(&p))
            continue;
        ++n;
        assert(valid(&p));
        assert(completed(&p,Q_POCKETS) == !!(k&FOX_HOME));
        assert((braidTask(&p,Q_POCKETS)==NULL) == !!(k & FOX_HOME));
        assert(braidChapter(&p) && braidHint(&p,Q_POCKETS));
        if (k) {
            p.flags &= ~DEED;
            assert(!validBraid(&p));
            p.flags |= DEED;
        }
    }
    assert(n>100);
    printf("PASS %d valid fox records of %u, all three dyes, four calls and %d walking groups\n",
           n,BRAID_MASK+1,8*NEWCOMERS*FIND_KINDS);
}
