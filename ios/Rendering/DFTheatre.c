// The left wing of the Drowned Stage. The water and counterweights are
// read from the same drawing the game uses to release each catch.
#include "DFPanels.h"
#include <stdio.h>

static const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
static const char *const compass[]={"north","east","south","west"};

// Brass ferrule, inner conduit and a narrow glint on the moving water.
// Adjacent mouths meet at the tile boundary, even across a fixed joint.
static void pipeArm(int x,int y,int side,bool wet) {
    int a=dx[side],b=dy[side];
    int left=x+(a<0 ? -39 : 0),top=y+(b<0 ? -39 : 0);
    rect(left-(b ? 12 : 0),top-(a ? 12 : 0),a ? 39 : 24,b ? 39 : 24,0x775337,255);
    rect(left-(b ? 10 : 0),top-(a ? 10 : 0),a ? 39 : 20,b ? 39 : 20,0xce9656,255);
    rect(left-(b ? 8 : 0),top-(a ? 8 : 0),a ? 39 : 16,b ? 39 : 16,
         wet ? 0x269aa2 : 0x162539,255);
    if (wet) {
        rect(left-(b ? 6 : 0),top-(a ? 6 : 0),a ? 39 : 12,b ? 39 : 12,TEAL,255);
        rect(left-(b ? 5 : 0),top-(a ? 5 : 0),a ? 39 : 2,b ? 39 : 2,0xe2ffff,255);
    }
}

static void wheel(int x,int y,int index,int mask,bool selected,bool wet,bool blocked) {
    char label[36],state[48];
    Color edge=selected ? GOLD : 0xc59559;
    touchBox(x-20,y-20,40,40,20,0x231f27,255);
    touchBox(x-18,y-18,36,36,18,edge,255);
    touchBox(x-15,y-15,30,30,15,selected ? 0xf7ca74 : 0x263144,255);
    snprintf(label,sizeof label,"%d",index+1);
    drawText(-x,y-12,0,selected ? INK : CREAM,label,24);
    int ends[2]={0};
    for (int j=0,k=0;j<4 && k<2;j++) if (mask&(1<<j)) ends[k++]=j;
    snprintf(label,sizeof label,"Turn wheel %d",index+1);
    snprintf(state,sizeof state,"%s to %s, %s",compass[ends[0]],compass[ends[1]],
             blocked ? "blocked" : wet ? "flowing" : "dry");
    touchCell(x-37,y-37,74,74,TOUCH_STAGE_WHEEL,index,X);
    touchName(label);
    touchStatus(state,selected);
}

void dfStageBoard(const Game *g) {
    const GreenWater *stage=&g->green;
    int round=houseRound(g->p.curtain);
    if (round>=HOUSE_CATCHES) return;
    WaterPath path;
    stageWater(g->p.curtain,&path);
    int width=touchWidth(),ox=67+(width-640)/5,oy=101;
    dfPanelPaper(width);
    icon(25,22,23,I_LAMP,GOLD);
    char title[64],turn[32];
    snprintf(title,sizeof title,"Shutter %d of %d",round+1,HOUSE_CATCHES);
    drawText(59,15,1,GOLD,title,293);
    int side=ox+304,space=width-side-28;
    drawText(side,21,0,TEAL,"The Drowned Stage",space);
    dfPanelDivider(width,55);

    for (int i=0;i<HOUSE_TILES;i++) {
        int x=ox+78*(i%STAGE_GRID),y=oy+78*(i/STAGE_GRID);
        if (!path.mask[i]) {
            touchBox(x-3,y-3,6,6,3,0x41435a,255);
            continue;
        }
        int j=-1;
        for (int k=0;k<ELBOWS;k++) if (hingeAt(round,k)==i) j=k;
        bool selected=j>=0 && j==stage->row,wet=(path.through & (1<<i))!=0;
        bool blocked=stage->message==1 && i==path.hot;
        touchBox(x-37,y-37,74,74,12,selected ? GOLD : j<0 ? 0x344058 : 0x917452,255);
        touchBox(x-34,y-34,68,68,10,selected ? 0x42404a : j<0 ? 0x1c293c : 0x29354b,255);
        for (int k=0;k<4;k++) if (path.mask[i] & (1<<k)) pipeArm(x,y,k,wet);
        if (j>=0) wheel(x,y,j,path.mask[i],selected,wet,blocked);
        else touchBox(x-8,y-8,16,16,5,wet ? TEAL : 0x162539,255);
        if (blocked) {
            touchBox(x+12,y-35,23,25,9,RUST,255);
            drawText(-(x+23),y-35,0,INK,"!",20);
        }
    }
    int source=oy+78*(path.source/STAGE_GRID),outlet=oy+78*(path.outlet/STAGE_GRID);
    directionArrow(ox-46,source,1,0,TEAL);
    directionArrow(ox+280,outlet,1,0,path.works ? GOLD : MUTED);

    drawText(side,72,0,CREAM,"Tap a wheel to turn it.",space);
    const char *rule=round==0 ? "Join the arrows. Water flows from left to right." :
                     round==1 ? "Wheel 1 drives 2 backwards. Set 1 first." :
                                "Wheel 1 drives 2 backwards. Wheel 3 does the same to 4.";
    dfPanelWrap(side,106,space,4,rule,MUTED);
    const char *advice="Test the flow to find a blockage.";
    if (path.works) {
        advice="Water all the way! Test the flow to open.";
        icon(side,220,22,I_CHECK,TEAL);
        drawText(side+29,219,0,TEAL,"Water all the way!",space-29);
        drawText(side,249,0,CREAM,"Test the flow to open.",space);
    } else if (stage->message==2) {
        snprintf(title,sizeof title,"Try wheel %d next.",stage->row+1);
        advice=title;
        drawText(side,219,0,GOLD,title,space);
    } else if (stage->message==1) {
        advice="Water stops at the ! mark. Turn a wheel.";
        dfPanelWrap(side,219,space,3,advice,RUST);
    } else {
        dfPanelWrap(side,219,space,3,advice,TEAL);
    }
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,
             "Shutter %d of %d. Tap a wheel to turn it. %s %s",round+1,HOUSE_CATCHES,rule,advice);
    appleDisplay.readingFrame=(DFPrompt){side,66,space,224};
    snprintf(turn,sizeof turn,"Turn wheel %d",stage->row+1);
    touchChoiceButton(side,304,space,72,turn,TOUCH_ACTION,stage->row,X);
    touchName("Turn highlighted wheel");
    touchStatus(turn,false);

    // Keep every other control stationary as the Reset action becomes
    // available. A reset clears only the current board's saved turns.
    int pitch=(width-32)/4;
    touchButton(19,391,pitch-6,70,"Leave",B);
    int settings=(g->p.curtain&SHUNT_BITS)>>SHUNT_SHIFT;
    if (settings)
        touchChoiceButton(19+pitch,391,pitch-6,70,"Reset",TOUCH_ACTION,settings,SELECT);
    else
        drawText(-(16+pitch+pitch/2),414,0,MUTED,"No turns yet",pitch-10);
    touchButton(19+pitch*2,391,pitch-6,70,"Hint",Y);
    touchChoiceButton(19+pitch*3,391,pitch-6,70,"Test flow",TOUCH_ACTION,settings,A);
}

static void stageCard(int width,int y,const char *title,const char *text) {
    touchBox(11,y,width-22,470-y,18,0x725c46,240);
    touchBox(13,y+2,width-26,466-y,16,INK,249);
    drawText(32,y+6,1,GOLD,title,width-64);
    dfPanelWrap(32,y+43,width-64,3,text,CREAM);
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s",title,text);
    appleDisplay.readingFrame=(DFPrompt){25,y+5,width-50,113};
}

// Keep the next destination separate from what is actually done by
// this tap. The player still walks back through the theatre.
void dfStageAfter(const char *title,const char *text,const char *next,const char *action) {
    int width=touchWidth();
    stageCard(width,255,title,text);
    if (next) {
        drawText(32,411,0,TEAL,next,width-266);
        snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s %s",title,text,next);
        appleDisplay.readingFrame.h=121;
    }
    touchButton(next ? width-223 : width/2-101,389,202,70,action,A);
}

// Tap either option to inspect it. The confirmation stays separate,
// particularly for the permanent decision at the last seat.
void dfStageChoice(const Game *g,const char *title,const char *text,const char *a,const char *b) {
    bool rules=g->green.mode==STAGE_RULES;
    int width=touchWidth(),half=(width-50)/2,row=g->green.row;
    stageCard(width,183,title,text);
    for (int i=0;i<2;i++) {
        int x=21+(half+8)*i;
        const char *name=i ? b : a;
        bool selected=i==row;
        touchBox(x,309,half,70,11,selected ? GOLD : 0x637a96,255);
        touchBox(x+2,311,half-4,66,10,selected ? 0x184849 : 0x1b2b41,255);
        if (selected) icon(x+12,332,23,I_CHECK,GOLD);
        drawText(-(x+half/2),332,0,selected ? GOLD : CREAM,name,half-72);
        touchCell(x,309,half,70,TOUCH_ROW,i,0);
        touchName(name);
        touchStatus(selected ? "Selected" : "Tap to select",selected);
    }
    int pitch=(width-34)/(rules ? 3 : 2);
    touchButton(21,389,pitch-8,70,"Leave",B);
    if (rules) touchButton(21+pitch,389,pitch-8,70,g->green.message ? "Story" : "How to fight",Y);
    touchButton(width-pitch-13,389,pitch-8,70,"Choose",A);
    touchStatus(row ? b : a,false);
}
