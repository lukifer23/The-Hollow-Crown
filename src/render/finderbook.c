#include "interface.h"

static void edge(const char *words) {
    panel(12,424,616,45);
    label(-320,434,0,CREAM,"%s",words);
}
static void findList(const Game *g) {
    const Braid *b=&g->braid;
    const Save *p=&g->p;
    char leader[48];
    finderName(p,b->helper,leader);
    static const char *const choices[]={"Pockets", "Starbloom", "Honeycomb", "Sky glass", "The cottage", "Spring wire", "Windfall"};
    static const int pic[]={I_PAW,I_BLOOM,I_COIN,I_SPARK,I_HOME,I_FISH,I_LEAF};
    _Static_assert(COUNT(choices)==SEEK_COUNT && COUNT(pic)==SEEK_COUNT, "One row per trail");
    panel(20,16,600,400);
    label(44,33,1,GOLD,"Finders");
    label(303,38,0,CREAM,"Walk   %s",p->braid & WALK_CLOSE ? "Close" : "Spread out");
    label(-320,79,0,TEAL,"<   %s   >",leader);
    int rows=finderRows(p), stride=210/rows;
    for(int i=0;i<rows;i++) {
        int site=braidTarget(g,i), y=114+stride*i;
        bool open=site>=0;
        if(i==b->row)
            rect(36,y-5,568,stride-1,SELECTED,255);
        icon(47,y-2,25,pic[i],open?GOLD:MUTED);
        label(83,y,0,open?CREAM:MUTED,"%s",i==SEEK_PIP&&(p->school&APPLE_TREE)?"Apple tree":choices[i]);
        label(280,y,0,open?TEAL:MUTED,"%s",open?places[sites[site].area].name:
              !loopDye(p->braid)?"Make the loop first":
              i==SEEK_PIP ? "Out in Windmere" :
              i==SEEK_WIRE ? (!curtainOpen(p) ? "After the bell" : "By way of Osier") : p->area!=FIELD?"Out in Hearthvale":"None left today");
    }
    rect(44,327,550,1,GOLD,150);
    static const char *const help[]={
        "Use the map needle. To bring a friend, try A on Reed's or Cinder's page before coming outside.",
        "Watch the ears. Reed goes ahead at a turn, then waits for you.",
        "Look for a pair of wings out in front. Cinder follows the trail round trees and buildings.",
        "Sasha takes the lead. She barks twice when she's close.",
        "Walk together. Your friend goes ahead when the path is clear.",
        "Stellum rides on your shoulder. He'll call out when you're nearly there."
    };
    paragraph(help[b->helper],44,342,549,CREAM);
    edge("Up / Down   Pick     < >   Who     A   Lead     Y   Walk     B   Back");
}
static int threadItem(int row) {
    return row==WAX_LOOP ? COMB : STARBLOOM;
}
static void chooseLoop(const Game *g) {
    const Braid *b=&g->braid;
    const Save *p=&g->p;
    for(int k=0;k<LOOP_KINDS;k++) {
        int n=k==SCRAP_LOOP ? !!(p->braid&FOX_WOOL) : stock(p,threadItem(k));
        int y=257+36*k;
        if(k==b->row)
            rect(34,y-5,572,34,SELECTED,255);
        label(55,y,0,n ? CREAM : MUTED,"%s",loopColour(k));
        label(259,y,0,GOLD,"%s",k==SCRAP_LOOP ? "Free strand" : "Use one");
        label(440,y,0,n ? TEAL : CREAM,"Have   %d",n);
    }
    label(-320,373,0,b->miss ? GOLD : TEAL,"%s",b->miss?
          "Free wool by the sledges. Try L2 in Friends." : "Same loop, three colours. Try one for free.");
    edge("Up / Down   Pick        A   Try weaving        B   Leave");
}
static void weave(const Game *g) {
    const Braid *b=&g->braid;
    int n=b->moves, k=b->row;
    static const char *const letters[]={"Sun","Leaf","Moon"};
    static const int signs[]={I_SUN,I_LEAF,I_MOON};
    Color ink[]={0xffa662,TEAL,k==BLUE_LOOP?0x8fbfff:k==WAX_LOOP?GOLD:CREAM};
    int want=strandAt(k,n+1,1);
    for(int i=0;i<3;i++) {
        int x=160+i*160, strand=strandAt(k,n,i);
        icon(x-16,253,32,signs[strand],ink[strand]);
        label(-x,289,0,ink[strand],"%s",letters[strand]);
    }
    label(-320,332,0,GOLD,"%d / %d      Bring %s to the middle",n+1,LOOP_TURNS,letters[want]);
    label(-320,372,0,CREAM,"%s",b->miss ?
          (braidMove(k,n)==LEFT?"Use the strand on the left.":"Use the strand on the right.") :
          "The old middle slips back to that side.");
    edge("Left / Right   Cross a strand      X   Unpick      B   Back");
}
static void call(const Game *g) {
    const Braid *b=&g->braid;
    int den=hidAgain(g->p.braid);
    char name[48];
    finderName(&g->p,b->helper,name);
    label(-320,285,0,GOLD,"Watch his ears or follow the arrows.");
    for(int n=0;n<3;n++) {
        int hit=foxCall(den,n);
        int x=158+162*n;
        rect(x-69,319,138,42,n==b->moves?SELECTED:INK,255);
        label(-x,327,0,n<b->moves?TEAL:n==b->moves?GOLD:CREAM,"%s",
              hit==LEFT?"Left":hit==RIGHT?"Right":"Up");
        if (n<b->moves)
            icon(x+41,326,21,I_CHECK,TEAL);
    }
    if (b->moves==2 && b->helper)
        label(-320,TOUCH_UI ? 429 : 368,0,TEAL,"Y   Let %s answer the last one",name);
    else
        label(-320,368,0,CREAM,"%s",b->miss?"Try that one again. He's listening.":"Read the taps from left to right.");
    edge("Arrows   Tap       X   Hear it again       B   Leave");
}
// He remembers who came looking even if the traveler has since changed
// partners, sent the dog home, or given a friend a new name.
static const char *welcomeBack(unsigned k) {
    static const char *const hello[FIND_KINDS]={
        "He's watching the door. One ear goes round very slowly. 'Ask him if he wants to hide again,' says Bobbin.",
        "'He wants to be a hare now.' Pockets stands his ears up and takes a little hop. There's a soft clunk inside him.",
        "Two scraps of sailcloth pinned to his shoulders. 'He saw your little dragon coming for him,' says Bobbin. 'Any day now.'",
        "Pockets barks twice. 'Sasha taught him,' says Bobbin. 'The first time I heard it I opened the door.'",
        "Pockets taps out two sets of footsteps. 'He knows what you sound like walking together,' says Bobbin.",
        "One ear whistles like Stellum. 'The other one's learning,' says Bobbin. They try a tune together."
    };
    return hello[foundWith(k)];
}
void braidPanel(const Game *g) {
    const Save *p=&g->p;
    const Braid *b=&g->braid;
    if (b->mode==RACK_PACK) {
        findList(g);
        return;
    }
    panel(19,9,602,49);
    label(37,21,0,GOLD,"%s",b->mode==RACK_CALL?"A sound under the snow":"Bobbin's little loom");
    label(385,21,0,CREAM,"%s",b->mode==RACK_CALL?"Pockets?":"The Making Shed");
    int margin=b->mode==RACK_CALL?40:b->mode==RACK_SLEEP || b->mode==RACK_RETURN?22:0;
    panel(20,236+margin,600,179-margin);
    const char *line=NULL,*foot="A   Close",*aside=NULL;
    switch(b->mode) {
    case RACK_CHOICE: chooseLoop(g); return;
    case RACK_WEAVE: weave(g); return;
    case RACK_CALL: call(g); return;
    case RACK_FIRST:
        line="'I made a clockwork fox when I was six. He could find anyone in the snow. Now he's gone and I've only got his tail. Hold a strand for me?'";
        aside="Take free wool by the sledges, or use a bloom or comb.";
        foot="A   See the strands      B   Leave";
        break;
    case RACK_ASK:
        label(-320,261,1,GOLD,"Tie the loop?");
        label(-320,308,0,CREAM,"%s",b->row==SCRAP_LOOP?"Free wool. Keep everything in your pack.":
              b->row==BLUE_LOOP?"Use one starbloom for blue thread.":"Use one honeycomb for waxed thread.");
        label(-320,365,0,TEAL,"Keep it for good. All three work alike.");
        edge("A   Tie it         B   Leave the strands here");
        return;
    case RACK_WORN:
        line="Bobbin knots the tail thread to the loop. It tugs towards the tin men. 'Let it show you. When you've found him, it'll find other things too.'";
        aside=TOUCH_UI ? "Book / Friends / Finders" : "Friends    L2   Finders";
        break;
    case RACK_RETURN:
        line="'That's MY shoe! I lost it on the way home when I was six. He's been looking for the rest of me.' Bobbin sits down on the floor. Pockets leans against her knee.";
        aside=TOUCH_UI ? "Keep the loop. See Finders in Friends." : "Keep the loop. Friends    L2   Finders";
        break;
    default:
        line=hidAgain(p->braid)?"He's hiding out at the fair. Think you've seen him? Look for something red with a key in it.":
            welcomeBack(p->braid);
        aside=p->braid & FOX_STAR?"A gold star on the pocket for finding him again.":"Use the loop for supplies in Hearthvale.";
        if (!hidAgain(p->braid))
            foot="Y   Hide again     A   Close";
        break;
    }
    paragraph(line,43,255+margin,551,CREAM);
    label(-320,385,0,TEAL,"%s",aside);
    edge(foot);
}
