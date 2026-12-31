#include "DFPanels.h"
#include <stdio.h>

// Give the companion the center of the screen. The list and the
// three cues stay on the same side for every trick and every pet.
static void card(int x,int y,int w,int h) {
    touchBox(x+2,y+3,w,h,17,0x091524,107);
    touchBox(x,y,w,h,17,0x93805d,238);
    touchBox(x+1,y+1,w-2,h-2,16,0x0f1a2d,241);
}

void directionArrow(int x,int y,int dx,int dy,Color tone) {
    Point p[7];
    const int shape[][2]={{17,0},{0,-16},{-4,-12},{5,-3},{-15,-3},{-15,3},{5,3}};
    for (int i=0;i<7;++i)
        p[i]=(Point){x+shape[i][0]*dx-shape[i][1]*dy,y+shape[i][0]*dy+shape[i][1]*dx};
    inkFace(p[0],p[1],p[2],tone,255);
    inkFace(p[0],p[2],p[3],tone,255);
    inkFace(p[0],p[3],p[6],tone,255);
    inkFace(p[3],p[4],p[5],tone,255);
    inkFace(p[5],p[6],p[3],tone,255);
    Point a={x-16*dy,y+16*dx},b={x-4*dx-12*dy,y-4*dy+12*dx};
    inkFace(p[0],b,a,tone,255);
    inkFace(p[0],p[6],b,tone,255);
}

void dfTricks(const Game *g,int pet,const char *whose) {
    const Together *n=&g->together;
    int width=touchWidth(),left=185+(width-640)/6,right=width-169;
    int index=pet*TRICKS_EACH+n->row;
    int height=(int)clamp(appleDisplay.minTap,60,68);
    card(13,12,left,67+TRICKS_EACH*(height+5));
    icon(30,29,25,I_PAW,GOLD);
    drawText(65,24,1,CREAM,whose,left-61);
    for (int i=0;i<TRICKS_EACH;++i) {
        int key=pet*TRICKS_EACH+i,y=69+i*(height+5);
        bool ready=knowsTrick(&g->p,key),chosen=i==n->row;
        int color=chosen ? 0x16514f : 0x1d3046;
        touchBox(22,y,left-18,height,11,chosen ? GOLD : 0x355169,255);
        touchBox(24,y+2,left-22,height-4,10,color,255);
        icon(31,y+(height-21)/2,21,ready ? I_CHECK : I_PAW,ready ? TEAL : chosen ? GOLD : MUTED);
        drawText(60,y+(height-24)/2,0,chosen ? GOLD : CREAM,petTricks[key].name,left-65);
        touchCell(22,y,left-18,height,TOUCH_ACTION,0,chosen ? 0 : i==(n->row+1)%TRICKS_EACH ? R : L);
        char name[88];
        snprintf(name,sizeof name,"%s, %s%s",petTricks[key].name,ready ? "learned" : "practice",chosen ? ", selected" : "");
        touchName(name);
    }
    card(right,12,156,67+HAND_SIGNS*(height+5));
    drawText(-(right+78),28,0,GOLD,"Tap in order",134);
    for (int i=0;i<HAND_SIGNS;++i) {
        unsigned way=petTricks[index].signal[i];
        int y=69+i*(height+5),cy=y+height/2;
        bool hit=i<n->at,next=i==n->at;
        Color tone=hit ? TEAL : next ? GOLD : CREAM;
        touchBox(right+9,y,138,height,11,next ? GOLD : hit ? TEAL : 0x355169,255);
        touchBox(right+11,y+2,134,height-4,10,next ? 0x473a37 : hit ? 0x164048 : 0x1d3046,255);
        if (hit) icon(right+25,cy-11,22,I_CHECK,tone);
        else {
            char number[]={ '1'+i,0 };
            drawText(-(right+36),cy-12,0,tone,number,26);
        }
        directionArrow(right+89,cy,(way==RIGHT)-(way==LEFT),(way==DOWN)-(way==UP),tone);
        touchCell(right+9,y,138,height,TOUCH_ACTION,i+1,way);
        char label[64];
        snprintf(label,sizeof label,"Sign %d, point %s%s",i+1,way==UP ? "up" : way==DOWN ? "down" :
                 way==LEFT ? "left" : "right",hit ? ", done" : next ? ", next" : "");
        touchName(label);
    }
    card(13,368,width-26,102);
    const char *words=n->showing && *g->msg ? g->msg : "Pick a trick, then tap the three signs from top to bottom.";
    int room=width-214;
    dfPanelWrap(31,381,room,3,words,CREAM);
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s",words);
    appleDisplay.readingFrame=(DFPrompt){26,376,room+8,88};
    touchButton(width-163,381,135,76,"Finish",B);
}

static void roadButton(int width,int i,int n,const char *label,int button) {
    int x=21+(width-34)*i/n,w=21+(width-34)*(i+1)/n-x-8;
    int h=(int)clamp(appleDisplay.minTap,59,68);
    bool lit=button==X || button==A;
    touchBox(x,462-h,w,h,13,lit ? 0xe3c081 : 0x486780,250);
    touchBox(x+2,464-h,w-4,h-4,11,lit ? 0x174d50 : 0x20364b,255);
    drawText(-(x+w/2),462-h+(h-24)/2,0,lit ? GOLD : CREAM,label,w-16);
    touchCell(x,462-h,w,h,TOUCH_ACTION,0,button);
    touchName(label);
}

static void roadAnswerPanel(const RoadTable *t,int w) {
    dfRoadPicture(21,73,w-42,133);
    touchBox(39,91,w-78,96,16,0x081827,224);
    drawText(-w/2,107,0,CREAM,"The handle turns. The whole window fills with gold.",w-100);
    drawText(-w/2,143,0,GOLD,"What will you say to the road?",w-100);
    for (int i=0;i<2;++i) {
        int y=220+82*i;
        bool selected=t->goodnight==!i;
        const char *label=i ? "All clear! The road is safe." : "Goodnight, whoever's out there.";
        touchBox(25,y,w-50,74,14,selected ? TEAL : 0x486780,255);
        touchBox(27,y+2,w-54,70,12,selected ? 0x16514f : 0x1d3046,255);
        icon(49,y+20,33,i ? I_SUN : I_MOON,selected ? GOLD : CREAM);
        drawText(104,y+25,0,selected ? GOLD : CREAM,label,w-201);
        if (selected) icon(w-77,y+22,30,I_CHECK,TEAL);
        touchCell(25,y,w-50,74,TOUCH_BLINK,i,0);
        touchName(label);
    }
    roadButton(w,0,2,"Back",B);
    roadButton(w,1,2,"Blink",A);
}

static void roadStroke(Point a,Point b,float weight,Color c) {
    float dx=b.x-a.x,dy=b.z-a.z,scale=weight/hypotf(dx,dy);
    float u=dy*scale,v=-dx*scale;
    Point p={a.x+u,a.z+v},q={a.x-u,a.z-v},r={b.x-u,b.z-v},s={b.x+u,b.z+v};
    inkFace(p,q,r,c,255);
    inkFace(p,r,s,c,255);
}

static void ring(int x,int y,int radius,Color c,int alpha) {
    touchBox(x-radius,y-radius,radius*2,radius*2,radius,c,alpha);
}

void dfRoadPanel(const Game *g) {
    const RoadTable *t=&g->road;
    const NightRoad *r=nightRoads+t->road;
    int width=touchWidth();
    dfPanelPaper(width);
    icon(30,24,32,I_LAMP,GOLD);
    if (t->mode==CHOOSE_BLINK) {
        drawText(75,22,1,GOLD,"The great lamp",width-130);
        roadAnswerPanel(t,width);
        return;
    }
    int low=9,high=0,remaining=r->lamps;
    for (int i=0;i<r->posts;++i) {
        int j=r->at[i][1];
        if (j<low) low=j;
        if (j>high) high=j;
        if (t->lamps&(1<<i)) --remaining;
    }
    drawText(75,15,1,GOLD,r->name,width-307);
    drawText(32,52,0,CREAM,r->dens ? "Light every post. Keep the paw prints dark." :
             "Tap a post to hang a lamp. Tap again to take it back.",width-64);
    for (int i=0;i<r->lamps;++i) {
        int x=width-51-(r->lamps-1-i)*38;
        ring(x,32,17,i<remaining ? 0x543e2c : 0x24374a,255);
        icon(x-13,19,26,I_LAMP,i<remaining ? GOLD : 0x496075);
    }
    int lit=litPosts(r,t->lamps);
    bool lift=false;
    int tip=t->help && !t->wait ? roadTip(r,t->lamps,&lift) : -1;
    int span=(int)clamp((width-133)/4,112,173);
    int pitch=(int)fmin(101,204/(high-low));
    Point post[POSTS];
    for (int i=0;i<r->posts;++i)
        post[i]=(Point){width/2+(r->at[i][0]-2)*span,218+(2*r->at[i][1]-low-high)*pitch/2};
    rect(20,80,width-40,276,0x896f4e,255);
    dfRoadPicture(22,82,width-44,272);
    for (int i=0;i<r->paths;++i) {
        int a=r->path[i][0],b=r->path[i][1];
        bool on=t->lamps&((1<<a)|(1<<b));
        roadStroke(post[a],post[b],7,0x152534);
        roadStroke(post[a],post[b],5,on ? 0xd4924c : 0x7d736a);
        roadStroke(post[a],post[b],2,on ? 0xffe49e : 0xbbb195);
    }
    for (int i=0;i<r->posts;++i) {
        int x=post[i].x,y=post[i].z,bit=1<<i;
        bool lamp=t->lamps&bit,den=r->dens&bit,litHere=lit&bit;
        Color rim=den ? litHere ? 0xff8064 : TEAL : litHere ? GOLD : 0xb1c9ca;
        if (litHere) {
            ring(x,y,33,rim,32);
            ring(x,y,30,rim,49);
        }
        ring(x,y+3,26,0x061424,160);
        ring(x,y,26,rim,255);
        ring(x,y,23,den ? litHere ? 0x6d3040 : 0x102f40 : lamp ? 0x754424 :
             litHere ? 0xf7c35e : 0x152137,255);
        if (den) {
            icon(x-15,y-15,30,I_PAW,litHere ? 0xffc4a6 : TEAL);
            if (lamp) {
                ring(x+17,y+14,11,0x49251f,255);
                icon(x+8,y+5,18,I_LAMP,GOLD);
            }
        } else if (lamp) icon(x-17,y-17,34,I_LAMP,0xffe09b);
        else ring(x,y,litHere ? 10 : 6,litHere ? 0xfff7d4 : 0x7294aa,255);
        if (i==tip) {
            ring(x+25,y-18,14,0x522d31,255);
            icon(x+12,y-31,26,I_SPARK,GOLD);
        }
        int d=(int)clamp(appleDisplay.minTap,62,68);
        touchCell(x-d/2,y-d/2,d,d,TOUCH_LAMP,i,A);
        char caption[88];
        snprintf(caption,sizeof caption,"%s %d, %s, %s%s",den ? "Den" : "Post",i+1,
                 litHere ? "lit" : "dark",lamp ? "remove lamp" : "place lamp",i==tip ? ", hint" : "");
        touchName(caption);
    }
    bool ready=roadReady(r,t->lamps);
    const char *guide=t->wait && t->issue==OUT_OF_LAMPS ? "Tap a hanging lamp to take it back." :
        t->wait && t->issue==LIGHT_IN_DEN ? "Somebody growled. There's a light in a den." :
        t->wait && t->issue==DARK_POST ? "There's still a dark post on this road." :
        tip>=0 ? lift ? "Take the lamp back from the star." : "Hang a lamp at the star." :
        ready ? "Every post is lit!" : "A lamp lights its post and the posts next door.";
    drawText(-width/2,362,0,t->wait ? 0xffa494 : ready ? TEAL : tip>=0 ? GOLD : CREAM,guide,width-65);
    roadButton(width,0,3,"Leave",B);
    roadButton(width,1,3,t->help ? "Hide hint" : "Hint",Y);
    roadButton(width,2,3,ready ? "Light the road" : "Test lights",X);
}

// The drowned choir. Heights and reflection points use the same coordinates
// as glimmerLine. The moving lamp, tide and angle ease through the real move.
static void beam(Point a,Point b,float from,float to,Color c,int alpha) {
    float length=hypotf(b.x-a.x,b.z-a.z);
    if (length<.25f) return;
    float u=(b.z-a.z)/length, v=(a.x-b.x)/length;
    Point p={a.x+from*u,a.z+from*v},q={a.x-from*u,a.z-from*v};
    Point r={b.x-to*u,b.z-to*v},s={b.x+to*u,b.z+to*v};
    inkFace(p,q,r,c,alpha);
    inkFace(p,r,s,c,alpha);
}

static void litRay(Point a,Point b) {
    beam(a,b,10,17,0xf9c879,19);
    beam(a,b,4,7,0xffdf80,58);
    beam(a,b,1,2,0xffedaf,245);
}

// Keep the control pairs aligned with their labels, even with a large
// system safe area. A sun marks the suggested button when hints are on.
static void lightAxes(const LightPanel *t,int width,int tip) {
    static const int keys[]={LEFT,RIGHT,DOWN,UP,L,R};
    static const char *const labels[]={"Left","Right","Lower","Raise","Flatter","Steeper"};
    static const char *const spoken[]={"Lamp left","Lamp right","Water down","Water up","Tilt flatter","Tilt steeper"};
    int height=(int)clamp(appleDisplay.minTap,60,68),y=455-height*2;
    for (int i=0;i<6;++i) {
        int pair=20+(width-28)*(i/2)/3;
        int size=(20+(width-28)*(i/2+1)/3-pair-16)/2;
        int x=pair+(i%2)*(size+5);
        int mid=pair+size+2;
        bool hint=i==tip;
        Color ink=hint ? GOLD : CREAM;
        if (!(i&1))
            drawText(-mid,y-25,0,i==2 ? TEAL : GOLD,i==0 ? "Lamp" : i==2 ? "Water" : "Tilt",size*2);
        touchBox(x,y,size,height,11,hint ? GOLD : 0x516b7f,255);
        touchBox(x+2,y+2,size-4,height-4,9,hint ? 0x514329 : i/2==1 ? 0x154150 : 0x20364b,255);
        if (hint) icon(x+size/2-8,y+5,16,I_SUN,GOLD);
        drawText(-(x+size/2),y+(height-24)/2+(hint ? 8 : 0),0,ink,labels[i],size-8);
        touchCell(x,y,size,height,TOUCH_ACTION,0,keys[i]);
        char name[60];
        snprintf(name,sizeof name,"%s%s",spoken[i],hint ? ", suggested" : "");
        touchName(name);
    }
    roadButton(width,0,3,"Start again",X);
    roadButton(width,1,3,t->help ? "Hide hint" : "Hint",Y);
    roadButton(width,2,3,"Leave",B);
}
void dfWaterLight(const Game *g) {
    const int BASE=276, STEP=22, TOP=64;
    const LightPanel *t=&g->light;
    const GlimmerBoard *b=glimmerBoards+t->round;
    int width=touchWidth(), wall=width-218, done=t->state>>7, tip=-1;
    if (t->help && !t->wait) glimmerHint(b,t->state,&tip);
    dfPanelPaper(width);
    icon(29,19,31,I_LAMP,GOLD);
    drawText(72,15,1,GOLD,"The words in the water",width-287);
    char subtitle[64];
    snprintf(subtitle,sizeof subtitle,"Turn %d of %d",t->round+1,GLIMMER_BOARDS);
    drawText(-(width-113),21,0,TEAL,subtitle,164);
    rect(20,TOP,wall-20,289-TOP,0x0c2439,255);
    float across=(wall-32)/8.5f;
    // The stone vault recedes behind the brass rail.
    int ly=BASE-STEP*6,rail=ly-26;
    for (int i=0;i<4;++i) {
        int x=wall-(8.5f-i*2)*across;
        int w=2*across-10;
        touchBox(x,TOP+8,w,204,40,0x1c394f,250);
        touchBox(x+4,TOP+12,w-8,196,36,0x10253b,255);
        rect(x-2,TOP+56,8,165,0x28455b,255);
        rect(x-6,TOP+50,16,6,0x43596b,255);
        for (int j=0;j<5;++j) rect(x-2,TOP+70+j*22,8,1,0x132639,181);
    }
    float sea=BASE-STEP*t->level, lx=wall-across*(8-t->lamp);
    float slope=t->tilt+1, foot=lx+across*(6-t->level)/slope;
    float hit=sea-STEP*slope*(wall-foot)/across;
    Point lamp={lx,ly};
    if (foot<wall) {
        Point mirror={foot,sea};
        litRay(lamp,mirror);
        Point end=hit<TOP ? (Point){foot+(sea-TOP)*across/(STEP*slope),TOP+1}
                          : (Point){wall,hit};
        litRay(mirror,end);
    } else litRay(lamp,(Point){wall,ly+STEP*slope*(wall-lx)/across});
    for (int i=0;i<7;++i) {
        int x=wall-across*(8-i);
        if ((b->rock>>i)&1) {
            rect(x-across/2,rail,across*.32f,5,0xb27351,255);
            rect(x+across*.17f,rail,across*.34f,5,0xb27351,255);
            roadStroke((Point){x-7,rail-3},(Point){x+7,rail+10},1.6f,RUST);
            roadStroke((Point){x+7,rail-3},(Point){x-7,rail+10},1.6f,RUST);
        } else {
            rect(x-across/2,rail,across+1,5,0x976343,255);
            rect(x-across/2,rail,across+1,2,0xf4cb88,255);
            ring(x,rail+2,5,0xf4ce94,255);
            ring(x,rail+2,3,0x5d4130,255);
        }
    }
    for (int i=4;i>0;--i) ring(lx,ly,10+6*i,0xffc94c,18);
    icon((int)lx-17,ly-20,34,I_LAMP,GOLD);
    // Reflected highlights wander across the same water that moves the ray.
    int y=(int)roundf(sea);
    rect(20,y,wall-20,289-y,0x16516b,253);
    rect(20,y,wall-20,4,0x51aead,255);
    rect(20,y,wall-20,1,TEAL,255);
    for (int i=0;i<42;++i) {
        float u=(sinf(g->tick*.024f+i*5.34f)+1)*.5f;
        int x=28+(i*137)%(wall-93)+u*12;
        rect(x,y+4+(i*17)%(284-y),12+(i*13)%36,1+(i%4==0),i%3 ? TEAL : 0x67aed5,30+80*u);
    }
    if (foot<wall) {
        for (int i=0;i<5;++i) {
            float k=.65f+.35f*cosf(i*2.7f+g->tick*.08f);
            int r=fminf(40*k-i*3,wall-foot);
            if (r>0 && y+5*i<288) rect(foot-r,y+5*i,2*r,2,0xffde89,240-37*i);
        }
    }
    for (int i=0;i<4;++i) rect(20,BASE-STEP*i,12,3,CREAM,255);
    rect(wall,TOP,width-wall-20,289-TOP,0x30455a,255);
    for (int i=1;i<=9;++i) {
        int cy=BASE-STEP*i,word=-1;
        for (int j=0;j<GLIMMER_WORDS;++j)
            if (b->word[j]==i) word=j;
        rect(wall,cy+10,width-wall-20,1,0x1c3348,255);
        rect(wall,cy-1,8,3,0x89a9b4,255);
        if (word<0) {
            for (int k=0;k<5;++k) rect(wall+40+28*k,cy,13+(i*7+k*5)%10,2,0x547184,203);
            continue;
        }
        bool read=word<done, next=word==done;
        char text[25];
        snprintf(text,sizeof text,"Mark %d",word+1);
        rect(wall+34,cy-10,158,21,read ? 0xf2d391 : next ? 0x493b37 : 0x29394a,255);
        if (read && word+1==done && t->flash)
            rect(wall+34,cy-10,158,21,0xfff6d3,t->flash*5);
        if (next)
            inkFace((Point){wall+16,cy-8},(Point){wall+16,cy+8},(Point){wall+29,cy},GOLD,255);
        if (read) icon(wall+11,cy-9,18,I_CHECK,TEAL);
        drawText(wall+42,cy-11,0,read ? 0x192b40 : next ? GOLD : MUTED,
                 read ? waterWords[t->round][word] : text,143);
    }
    if (foot<wall && hit>=TOP && hit<=BASE) {
        ring(wall,hit,11,0xffc95a,102);
        ring(wall,hit,5,0xffefb7,255);
    }
    if (t->wait) {
        drawText(-width/2,334,1,GOLD,"Three marks. The words stay lit.",width-92);
        drawText(-width/2,398,0,TEAL,t->round+1<GLIMMER_BOARDS ? "The next turn begins soon." :
                 "The lamp reveals the whole wall.",width-92);
        return;
    }
    const char *line=glimmerLine(t->state)>0 ? "Bounce light off the water. Light the gold marks in order." :
                                              "The beam misses the marks. Aim for the gold arrow.";
    // One strip carries instructions over the darkened upper vault.
    rect(20,TOP,wall-20,33,0x0b1d31,203);
    drawText(-((20+wall)/2),TOP+4,0,CREAM,line,wall-36);
    lightAxes(t,width,tip);
}

static void bandIndex(const Game *g,int wide,const Color *rainbow) {
    const Save *p=&g->p;
    int rows=appleDisplay.minTap>60 ? 3 : 4, pitch=252/rows;
    int first=touchList(appleDisplay.tuneAt,TUNE_KINDS,rows,0);
    appleDisplay.list.pitch=pitch;
    card(12,10,wide,294);
    drawText(29,16,1,GOLD,"Tunes",wide-160);
    char count[40];
    snprintf(count,sizeof count,"%d of %d",tunesKnown(p),TUNE_KINDS);
    drawText(-(wide-58),21,0,TEAL,count,115);
    int w=wide-28;
    for (int i=first;i<first+rows && i<TUNE_KINDS;++i) {
        int y=50+(i-first)*pitch;
        const BandTune *t=bandTunes+i;
        bool known=tuneKnown(p,i);
        bool playing=g->band.dance && g->band.tune==i+1;
        Color tone=playing ? GOLD : known ? CREAM : MUTED;
        int h=pitch-3;
        touchBox(21,y,w,h,9,playing ? 0x155052 : known ? 0x22384e : 0x172739,255);
        if (!known) {
            drawText(37,y+(h-24)/2,0,MUTED,"? ? ?",w-46);
            continue;
        }
        drawText(34,y+(h-45)/2,0,tone,t->name,w-70);
        int step=(w-71)/TUNE_LONGEST;
        for (int k=0;k<t->length;++k) {
            int x=34+k*step,note=t->note[k];
            int base=y+(h-45)/2+25;
            touchBox(x,base,step-4,21,5,rainbow[note],240);
            char text[]={'1'+note,0};
            drawText(-(x+step/2-2),base-1,0,0x0b192b,text,step-7);
        }
        directionArrow(w-7,y+h/2,1,0,playing ? GOLD : TEAL);
        touchCell(21,y,w,h,TOUCH_TUNE,i+1,0);
        char name[88];
        snprintf(name,sizeof name,"Practice %s",t->name);
        touchName(name);
    }
    dfPanelTrack(wide,52,246,first,TUNE_KINDS,rows);
}

static void bandCard(const Game *g,int wide,int tune,const Color *rainbow) {
    const Bandstand *b=&g->band;
    const BandTune *t=bandTunes+tune-1;
    int next=b->at;
    bool review=!b->lesson;
    bool done=review && b->dance && b->tune==tune && b->kept==0;
    if (review) {
        // Show the matching suffix of the player's own input. Only the
        // game's recognition rule can start a dance or teach a new tune.
        next=0;
        for (int len=1;len<=b->kept && len<t->length;++len) {
            bool match=true;
            for (int j=0;j<len;++j)
                if (b->last[RIFF-len+j]!=t->note[j]) match=false;
            if (match) next=len;
        }
    }
    card(12,10,wide,review ? 292 : 219);
    drawText(30,22,1,GOLD,t->name,wide-38);
    const char *what=done ? "You got everyone dancing!" :
                     review ? "Play along or try your own." : "Play it back, a note at a time.";
    drawText(30,62,0,CREAM,what,wide-38);
    for (int j=0;j<4;++j) rect(29,105+j*18,wide-36,1,0x3e536b,229);
    int pitch=(wide-34)/t->length;
    int side=(int)clamp(pitch-6,31,41);
    for (int j=0;j<t->length;++j) {
        int note=t->note[j],cx=29+j*pitch+pitch/2,cy=158-7*note;
        bool now=j==next && !done,played=j<next || done;
        int x=cx-side/2,y=cy-side/2;
        if (now) touchBox(x-4,y-4,side+8,side+8,11,GOLD,255);
        touchBox(x-2,y-2,side+4,side+4,9,played ? 0x267065 : 0x0d1727,255);
        touchBox(x,y,side,side,8,rainbow[note],played ? 140 : 255);
        char digit[]={'1'+note,0};
        drawText(-cx,cy-12,0,played ? 0xfff3ce : 0x142037,digit,side-2);
        if (played) icon(cx-8,y+side-5,16,I_CHECK,TEAL);
    }
    char message[84];
    if (done) snprintf(message,sizeof message,"Tap a key to play again.");
    else snprintf(message,sizeof message,"Next  %d      /      %d of %d played",t->note[next]+1,next,t->length);
    drawText(30,193,0,TEAL,message,wide-40);
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s %s",t->name,what,message);
    appleDisplay.readingFrame=(DFPrompt){17,15,wide-10,209};
    if (review) {
        int h=(int)clamp(appleDisplay.minTap,60,67);
        touchBox(24,295-h,wide-24,h,12,0x21455a,255);
        drawText(-(12+wide/2),295-h+(h-24)/2,0,CREAM,"Back to tunes",wide-50);
        touchCell(24,295-h,wide-24,h,TOUCH_TUNE,0,0);
        touchName("Back to tunes");
    }
}

void dfBandPanel(const Game *g,const Color *rainbow) {
    static const unsigned buttons[]={LEFT,DOWN,RIGHT,UP,Y,B,A,X};
    int width=touchWidth(),wide=348+(width-640)/3;
    const Save *p=&g->p;
    const Bandstand *b=&g->band;
    int tune=b->lesson ? b->lesson : appleDisplay.studying;
    if (tune>0 && tune<=TUNE_KINDS && (b->lesson || tuneKnown(p,tune-1)))
        bandCard(g,wide,tune,rainbow);
    else bandIndex(g,wide,rainbow);
    card(12,310,width-24,162);
    for (int i=0;i<NOTE_KEYS;++i) {
        int x=20+(width-40)*i/NOTE_KEYS;
        int w=20+(width-40)*(i+1)/NOTE_KEYS-x,mid=x+w/2;
        bool on=b->ring && b->note==i;
        int y=319+(on ? 4 : 0);
        touchBox(x+2,321,w-4,74,10,0x795d4a,255);
        touchBox(x+2,y,w-4,71,10,on ? GOLD : CREAM,255);
        touchBox(x+4,y+3,w-8,66,8,rainbow[i],on ? 247 : 80);
        touchBox(x+4,y+49,w-8,20,7,rainbow[i],255);
        if (on) touchBox(x+5,y+4,w-10,64,7,0xfffbe0,b->ring*5);
        char digit[]={'1'+i,0};
        drawText(-mid,y+7,1,0x172239,digit,w-13);
        if (on) ring(mid,y+59,5,CREAM,255);
        touchCell(x,316,w,82,TOUCH_PRESS,0,buttons[i]);
        char name[38];
        snprintf(name,sizeof name,"Note %d",i+1);
        touchName(name);
    }
    int n=instrumentsLent(p),now=instrumentNow(p);
    int w=(width-450)/2;
    int side=width-188, h=(int)clamp(appleDisplay.minTap,60,65);
    int prev=n>1 ? w+20 : 20, next=n>1 ? side-w-9 : side;
    if (n>1) {
        touchButton(20,401,w,h,"Previous",L);
        touchButton(next,401,w,h,"Next",R);
    }
    int available=next-prev-14;
    drawText(-(prev+next)/2,408,0,GOLD,instrumentNames[now],available);
    char text[52];
    snprintf(text,sizeof text,"Instrument %d of %d",now+1,n);
    drawText(-(prev+next)/2,435,0,TEAL,text,available);
    touchButton(side,401,166,h,"Put it away",START);
}

// Keep most of the cottage visible. Each tab retains its own sample.
// The lower row changes only the selected furnishing.
void dfSwatchBook(const Game *g,const char *words) {
    int w=touchWidth(), row=g->row, selected=snugColor(&g->p,row);
    card(12,211,w-24,259);
    int span=w-46;
    for (int i=0;i<SNUG_CHOICES;++i) {
        int x=26+i*span/SNUG_CHOICES, wide=span*(i+1)/SNUG_CHOICES-span*i/SNUG_CHOICES-6;
        bool hot=row==i;
        touchBox(x,222,wide,64,12,hot ? 0x19605d : 0x223850,255);
        touchBox(x+8,229,wide-16,13,6,choiceInk(i,snugColor(&g->p,i)),255);
        drawText(-x-wide/2,250,0,hot ? GOLD : CREAM,choiceNames[i],wide-9);
        touchRegion(x,222,wide,64,i,0,0);
        touchName(choiceNames[i]);
    }
    for (int i=0;i<SNUG_COLORS;++i) {
        int x=26+i*span/SNUG_COLORS, wide=span*(i+1)/SNUG_COLORS-span*i/SNUG_COLORS-6;
        bool hot=selected==i;
        touchBox(x,298,wide,88,12,hot ? GOLD : 0x384861,255);
        touchBox(x+3,301,wide-6,82,10,0x18243a,255);
        touchBox(x+6,304,wide-12,46,8,choiceInk(row,i),255);
        if (hot) {
            touchBox(x+wide/2-16,311,32,32,16,INK,211);
            icon(x+wide/2-11,316,22,I_CHECK,GOLD);
        }
        const char *name=choiceColors[row][i];
        drawText(-x-wide/2,355,0,hot ? GOLD : CREAM,name,wide-10);
        touchCell(x,298,wide,88,TOUCH_SWATCH,row*SNUG_COLORS+i,0);
        touchName(name);
    }
    dfPanelWrap(30,401,w-237,2,words,TEAL);
    touchButton(w-188,396,160,63,"Done",B);
}

void dfTableChoices(const Game *g,int rows,const int *icons,const char *const names[],
                    const char *const how[],const char *words,int complete) {
    int gap=rows==4 ? 77 : 93, top=rows==4 ? 86 : 99;
    card(14,74,303,326);
    card(326,74,300,326);
    for (int i=0;i<rows;++i) {
        int y=top+gap*i;
        bool hot=g->row==i;
        touchBox(24,y,283,gap-7,13,hot ? 0x19605d : 0x1e324a,255);
        icon(36,y+(gap-39)/2,32,icons[i],hot ? GOLD : TEAL);
        drawText(80,y+(how ? 14 : (gap-35)/2),1,hot ? GOLD : CREAM,names[i],181);
        if (how) drawText(80,y+50,0,TEAL,how[i],180);
        if (complete&(1<<i)) icon(271,y+(gap-29)/2,22,I_CHECK,TEAL);
        touchRegion(24,y,283,gap-7,i,0,0);
        touchName(names[i]);
    }
    int k=g->row;
    icon(448,96,56,icons[k],TEAL);
    drawText(-476,164,1,GOLD,names[k],266);
    dfPanelWrap(349,214,257,7,words,CREAM);
    touchButton(20,407,225,62,how ? "Back" : "Get up",B);
    touchButton(252,407,368,62,how ? "Sit down" : "Play",A);
}
