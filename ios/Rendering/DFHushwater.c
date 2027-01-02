// On the quiet shore a fingertip should land on the thing that moves.
// Share coordinates between the illustration, navigation and VoiceOver.
#include "DFPanels.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static void header(int width,const char *title,const char *task,int left,int right) {
    dfPanelPaper(width);
    icon(28,24,30,left,GOLD);
    icon(width-58,24,30,right,TEAL);
    label(-width/2,17,1,GOLD,"%s",title);
    label(-width/2,55,0,CREAM,"%s",task);
    appleDisplay.readingFrame=(DFPrompt){25,16,width-50,65};
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s",title,task);
}

// A corner of the pans, the hem of a sock and the cut of a crystal
// all go in the same untextured ink batch as the original lake threads.
static void face(int x,int y,int ax,int ay,int bx,int by,int cx,int cy,Color ink) {
    inkFace((Point){x+ax,y+ay},(Point){x+bx,y+by},(Point){x+cx,y+cy},ink,255);
}

static void footer(int w,const char *action,bool help,const PanPanel *pans) {
    int pitch=(w-34)/4;
    if (action) touchButton(20,392,pitch-6,70,action,A);
    else if (pans && pans->holding) {
        // The last destination was too small. A second press on
        // that stack would only clang again. Offer a safe way back.
        touchChoiceButton(20,392,pitch-6,70,"Put back",TOUCH_HOOK,pans->from,A);
        touchStatus("Return to the original hook",false);
    }
    touchButton(20+pitch,392,pitch-6,70,help ? "Hide hint":"Hint",Y);
    touchButton(20+2*pitch,392,pitch-6,70,"Start again",X);
    touchButton(20+3*pitch,392,w-40-3*pitch,70,pans ? "Leave pans":"Leave lake",B);
}

static void cue(int w,const char *message,Color color,const char *progress) {
    label(-w/2,329,0,color,"%s",message);
    label(-w/2,357,0,MUTED,"%s",progress);
    size_t n=strlen(appleDisplay.reading);
    snprintf(appleDisplay.reading+n,sizeof appleDisplay.reading-n," %s. %s",message,progress);
}

// The handles have to stay quiet. Pull a wool sock right over
// the end, with a ribbed cuff, two bands and a contrasting heel.
static void sock(int x,int y,int pan) {
    static const Color wool[MOST_PANS]={0xb85560,0x347d81,0x745899,0x4f71a4};
    Color yarn=wool[pan];
    touchBox(x,y+2,18,6,2,0x937a6c,255);
    touchBox(x+7,y,25,11,5,yarn,255);
    touchBox(x+23,y-5,10,15,5,yarn,255);
    touchBox(x+24,y-5,9,6,3,0xf7d39f,255);
    touchBox(x+6,y-1,5,13,2,CREAM,255);
    rect(x+14,y,2,11,0xf6cc9a,255);
    rect(x+18,y,2,11,0xf6cc9a,255);
    rect(x+11,y+9,12,2,0x1a2334,100);
}

static void pan(int x,int y,int size,bool up) {
    int r=29+12*size;
    bool copper=size&1;
    Color metal=copper ? 0xd88955 : 0x9db4cb, rim=copper ? 0xffcf84 : 0xe2f2f1;
    Color dark=copper ? 0x7b3f33 : 0x465671;
    touchBox(x-r,y+8,2*r,29,12,0x080f20,114);
    if (up) touchBox(x-r-5,y-5,2*r+10,43,15,0xfbc461,150);
    touchBox(x-r,y+1,2*r,31,11,dark,255);
    touchBox(x-r+3,y+1,2*r-7,27,10,metal,255);
    touchBox(x-r+10,y+8,6,15,3,rim,190);
    rect(x-r+20,y+9,2,10,rim,150);
    touchBox(x+r-16,y+9,6,7,3,dark,200);
    touchBox(x+r-15,y+9,4,4,2,rim,240);
    sock(x+r-3,y+8,size);
    touchBox(x-r-2,y,2*r+4,7,3,rim,255);
    touchBox(x-r+3,y+1,2*r-6,3,1,dark,255);
    rect(x-r+6,y+6,r,1,0xfff3c7,240);
    label(-x,y+5,0,INK,"%d",size+1);
}

static void rail(int left,int width,int hook) {
    int x=left+10,w=width-20;
    switch (hook) {
    case 0: // Iron rails and a banked stove.
        touchBox(x,295,w,16,7,0x121c2c,255);
        touchBox(x+18,298,w-36,8,4,0x834139,255);
        for (int i=0;i<4;i++) {
            int at=x+w/2-42+i*23;
            touchBox(at,299,16,5,2,0xf49854,237);
        }
        break;
    case 1: // Slats over the draining board.
        for (int u=9;u<w-6;u+=12) cordStrip(x+u,293,6,17,2,0x86acb1);
        rect(x+8,309,w-10,2,0xb4d3cb,255);
        break;
    case SHELF_HOOK:
        for (int s=-1;s<=1;s+=2) {
            int a=x+w/2+s*(w/2-18);
            face(a,295,-8,0,8,0,0,17,0xd29a57);
        }
        break;
    }
    touchBox(x-1,290,w+2,9,4,hook==1 ? 0x769396 : 0x995438,255);
    rect(x+3,290,w-6,3,hook==1 ? 0xcde6df : 0xe9ad61,255);
}

static const char *const hookName[PAN_HOOKS]={"Hob","Drainer","Shelf"};

static void hookCard(const PanPanel *t,const PanBoard *b,int k,int left,int w,bool hint) {
    int mid=left+w/2, x=mid-13;
    bool focus=!t->wait && t->hook==k, shelf=k==SHELF_HOOK;
    Color edge=hint ? GOLD : focus ? TEAL : shelf ? 0x9f7b52 : 0x3e586d;
    touchBox(left,89,w,231,15,edge,255);
    touchBox(left+2,91,w-4,227,13,focus ? 0x224351 : 0x1e2d44,255);
    label(-mid,99,0,shelf ? GOLD : CREAM,"%s",hookName[k]);
    rect(left+12,131,w-24,1,edge,200);
    if (hint) icon(left+w-34,99,23,I_SPARK,GOLD);
    if (focus) face(left+22,110,-5,-7,5,0,-5,7,TEAL);
    // A hook on each board. Keep each handle inside that same target.
    touchBox(x-3,142,6,43,3,0x60758a,255);
    touchBox(x-8,138,16,16,8,0xc78c57,255);
    touchBox(x-4,141,8,8,4,0xffd28b,255);
    touchBox(x-4,173,22,15,7,0x93a3b2,255);
    touchBox(x+1,172,12,10,5,focus ? 0x224351 : 0x1e2d44,255);
    rail(left,w,k);
    int n=0;
    for (int i=b->pans-1;i>=0;i--) {
        if (panAt(t->state,i)!=k || i+1==t->holding) continue;
        pan(x,291-31*++n,i,false);
    }
    if (focus && t->holding) pan(x,144,t->holding-1,true);
    if (t->wait || (!n && !t->holding)) return;

    char status[48];
    int top=topPan(b,t->state,k)+1;
    if (!t->holding) snprintf(status,sizeof status,"Lift pan %d. %d on hook",top,n);
    else if (k==t->from) snprintf(status,sizeof status,"Put pan %d back",t->holding);
    else if (!n) snprintf(status,sizeof status,"Empty. Place pan %d",t->holding);
    else if (top<t->holding) snprintf(status,sizeof status,"Pan %d is too big for pan %d",t->holding,top);
    else snprintf(status,sizeof status,"Place pan %d on pan %d",t->holding,top);
    touchCell(left,89,w,231,TOUCH_HOOK,k,A);
    touchName(hookName[k]);
    touchStatus(status,focus);
}

static void shelf(const PanPanel *t) {
    static const char *const meals[]={"The breakfast pans","The dinner pans","Tuck's birthday pans"};
    const PanBoard *b=panBoards+t->round;
    int w=touchWidth(), from=-1, to=-1;
    char task[100], progress[92], tip[92];
    snprintf(task,sizeof task,"%s. All on the shelf hook, please.",meals[t->round]);
    header(w,"Quiet pans",task,I_TEA,I_BELL);
    if (t->help && !t->wait) panHint(b,t->state,&from,&to);
    int next=!t->holding ? from : from==t->from ? to : t->from;
    for (int k=0;k<PAN_HOOKS;k++) {
        int left=20+k*(w-32)/3,end=20+(k+1)*(w-32)/3;
        hookCard(t,b,k,left,end-left-8,from>=0 && k==next);
    }
    if (t->wait) {
        cue(w,"Not a sound. You could hear a sock drop.",TEAL,"All on the shelf.");
        return;
    }
    snprintf(progress,sizeof progress,"Lot %d of %d. Small sits in big. Only the top one lifts.",t->round+1,PAN_BOARDS);
    const char *msg=t->holding ? "Tap a hook to place it, or tap its old hook to put it back."
                               : "Tap a stack to lift the top pan.";
    if (from>=0) {
        if (t->holding && from!=t->from)
            snprintf(tip,sizeof tip,"Star   /   Put that one back on the %s first.",hookName[t->from]);
        else snprintf(tip,sizeof tip,"Star   /   %s to %s.",hookName[from],hookName[to]);
        msg=tip;
    }
    bool blocked=t->holding && t->from!=t->hook && panMove(b,t->state,t->from,t->hook)<0;
    if (t->clang && blocked) msg="Caught it! That would have gone CLANG.";
    cue(w,msg,from>=0 || t->clang ? GOLD : TEAL,progress);
    int top=topPan(b,t->state,t->hook);
    char action[32];
    if (t->holding && !blocked) snprintf(action,sizeof action,"%s",t->from==t->hook ? "Put back":"Put it down");
    else if (!t->holding && top>=0) snprintf(action,sizeof action,"Lift pan %d",top+1);
    else action[0]=0;
    footer(w,action[0] ? action : NULL,t->help,t);
}

// Water under the sleeper. Leave open space between crystals. None of
// the small echoes on the water should look like a sleeping eye.
static void stillWater(int w) {
    touchBox(20,88,w-40,237,16,0x355472,255);
    touchBox(22,90,w-44,233,14,0x132343,255);
    int mid=w/2;
    for (int i=0;i<7;i++) {
        int r=w/2-28-i*14, y=96+i*32;
        touchBox(mid-r,y,2*r,30,15,0x215677,28+9*i);
    }
    for (int s=-1;s<=1;s+=2) {
        int x=s<0 ? 32 : w-32;
        face(x,108,-5*s,9,-28*s,-12,-48*s,24,0x263f63);
        face(x,108,-5*s,9,-28*s,-12,-24*s,24,0x2b4b70);
        face(x,109,-31*s,21,-61*s,-16,-79*s,21,0x233956);
        for (int i=0;i<13;i++) {
            int u=9+(i*19+(s<0?22:0))%68, y=138+i*13;
            int dx=13+i*11%26;
            touchBox(s<0 ? x+u : x-u-dx,y,dx,2,1,0x7eb9c7,78);
        }
        for (int i=0;i<4;i++) {
            int a=x-s*(8+i*8),h=32+(i*37+(s<0?19:0))%49;
            face(a,307,-3,0,-s*(13-i*3),-h,2,0,0x296775);
            face(a,307,0,0,-s*(13-i*3),-h,2,0,0x58a797);
            touchBox(a-11,304+i%2*5,29,3,1,0x407991,202);
        }
    }
}

static void linkInk(Point a,Point b,bool near) {
    float x=b.x-a.x, y=b.z-a.z, d=fmaxf(1,sqrtf(x*x+y*y));
    float u=-y/d*(near?2:1.5f), v=x/d*(near?2:1.5f);
    Color thread=near ? 0xf6ca7e:0x688eaf;
    inkFace((Point){a.x+u,a.z+v},(Point){b.x+u,b.z+v},(Point){b.x-u,b.z-v},thread,255);
    inkFace((Point){a.x+u,a.z+v},(Point){b.x-u,b.z-v},(Point){a.x-u,a.z-v},thread,255);
    int midX=(int)(a.x+x*.5f), midY=(int)(a.z+y*.5f);
    if (near) touchBox(midX-4,midY-4,8,8,4,0xffefbd,255);
}

static void cutStone(int x,int y,int a,Color fill) {
    face(x,y,-a,0,0,-a,a,0,fill);
    face(x,y,-a,0,a,0,0,a,fill);
}

static void crystal(int x,int y,bool lit,bool chosen,bool hint) {
    touchBox(x-25,y+29,50,7,3,0x0e172f,194);
    touchBox(x-16,y+31,32,2,1,lit?TEAL:0x96a5c8,160);
    cutStone(x,y,36,INK);
    cutStone(x,y,34,chosen ? GOLD : lit ? 0xcdfcf2 : 0x7485af);
    cutStone(x,y,chosen?30:32,lit?0x368d9e:0x283760);
    face(x,y,-30,0,0,-30,-16,0,lit?0x71d8d0:0x6879a3);
    face(x,y,-16,0,0,-30,16,0,lit?0xd3ffeb:0x536991);
    face(x,y,-16,0,16,0,0,23,lit?0x99eadd:0x405982);
    face(x,y,16,0,0,-30,30,0,lit?0x56acc9:0x334973);
    face(x,y,-30,0,-16,0,0,30,lit?0x46b6b6:0x465983);
    face(x,y,30,0,16,0,0,30,lit?0x327394:0x2e3f69);
    face(x,y,-17,-8,-10,-16,-12,-9,lit?0xffffff:0xaab8d9);
    for (int s=-1;s<=1;s+=2) {
        int eye=x+s*8;
        if (lit) {
            touchBox(eye-3,y-6,6,12,3,0x0d2545,255);
            rect(eye-2,y-4,2,3,0xe2fffc,255);
        } else {
            // The little lids droop in the center when asleep.
            cordStrip(eye-6,y-2,6,3,3,CREAM);
            cordStrip(eye,y+1,6,-3,3,CREAM);
        }
    }
    if (chosen) face(x,y,-6,-37,6,-37,0,-29,GOLD);
    if (hint) icon(x+15,y-35,22,I_SPARK,GOLD);
}

static void island(const LakePanel *t,const LakeBoard *b,int i,Point p,int tip) {
    int x=(int)p.x,y=(int)p.z;
    bool awake=(t->state>>i)&1, chosen=t->at==i && !t->wait;
    crystal(x,y,awake,chosen,tip==i);
    if (t->wait) return;
    char name[32],status[48];
    snprintf(name,sizeof name,"Crystal %d",i+1);
    _Static_assert(MOST_CRYSTALS<=9,"one digit per neighboring crystal");
    char joined[MOST_CRYSTALS*2+1];
    int n=0;
    for (int j=0;j<b->crystals;j++)
        if (i!=j && (b->joined[i]>>j&1)) {
            joined[n++]=' ';
            joined[n++]=(char)('1'+j);
        }
    joined[n]=0;
    snprintf(status,sizeof status,"%s. Also changes%s%s",awake?"Awake":"Sleeping",
             joined,tip==i ? ". Hint" : "");
    touchCell(x-38,y-38,76,76,TOUCH_CRYSTAL,i,A);
    touchName(name);
    touchStatus(status,chosen);
}

static void lake(const LakePanel *t) {
    int w=touchWidth(),tip=-1,up=0;
    const LakeBoard *b=lakeBoards+t->round;
    if (t->help && !t->wait) lakeHint(b,t->state,&tip);
    header(w,"The dark lake","Wake them all. A nudge changes a crystal and its friends.",I_LAMP,I_SPARK);
    stillWater(w);
    Point stone[MOST_CRYSTALS];
    // Keep the space around each target. At the closest pair the
    // centers are 80 units apart in at least one direction.
    for (int i=0;i<b->crystals;i++) {
        int x=w/2+b->x[i]*(w>=730 ? 14 : 12);
        stone[i]=(Point){x,206+10*b->y[i]};
        up+=t->state>>i&1;
    }
    for (int i=0;i<b->crystals;i++)
        for (int j=i+1;j<b->crystals;j++)
            if (b->joined[i]>>j&1)
                linkInk(stone[i],stone[j],!t->wait && (t->at==i || t->at==j));
    for (int i=0;i<b->crystals;i++) island(t,b,i,stone[i],tip);
    char progress[76];
    snprintf(progress,sizeof progress,"Patch %d of %d. Awake   %d of %d",t->round+1,LAKE_BOARDS,up,b->crystals);
    cue(w,t->wait ? "All awake! Look at the water." :
          tip>=0 ? "Star   /   Nudge that one next." : "Tap a crystal to nudge it.",
        tip>=0 ? GOLD:TEAL,progress);
    if (t->wait) return;
    footer(w,"Nudge it",t->help,NULL);
}

void dfHushwater(const Game *g) {
    rect(0,0,touchWidth(),480,INK,113);
    if (g->page==PAN_STACK) shelf(&g->pans);
    else lake(&g->lake);
}

// Let the traveler watch the sleeper. Keep the two controls either
// side of the breath so a resting thumb never obscures the meter.
void dfLowSong(const SongPanel *t,bool out,int need,const char *line) {
    touchBox(150,13,340,64,16,INK,239);
    label(-320,19,0,GOLD,"The low song");
    for (int i=0;i<LOW_LINES;i++) {
        int x=240+i*40;
        icon(x-12,46,24,I_BELL,i<t->line ? TEAL : i==t->line ? GOLD : 0x6b7b93);
        if (i<t->line) touchBox(x-7,70,14,3,1,TEAL,255);
    }
    appleDisplay.readingFrame=(DFPrompt){40,340,560,37};
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,
             "The low song. %d of %d lines sung. %s",t->line,LOW_LINES,line);
    touchBox(31,339,578,t->done ? 42:130,16,INK,241);
    label(-320,348,0,t->done || out ? TEAL : t->missed ? GOLD : CREAM,"%s",line);
    if (t->done) return;
    touchHoldButton(42,388,151,70,"Hum",A);
    touchStatus("Activate once per breath. Again to stop.",false);
    touchButton(447,388,151,70,"Stop for now",B);
    touchBox(206,404,228,18,9,0x304469,255);
    int fill=228*(t->hum<need ? t->hum:need)/need;
    if (out && fill) touchBox(206,404,fill,18,fill<18 ? fill/2 : 9,TEAL,255);
    touchBox(206,432,228,6,3,0x304469,255);
    int breath=(int)(228*t->out);
    if (breath) touchBox(206,432,breath,6,breath<6 ? breath/2:3,out?GOLD:MUTED,255);
}
