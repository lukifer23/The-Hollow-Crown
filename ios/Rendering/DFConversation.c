#include "DFPanels.h"
#include "textflow.h"
#include "conversations.h"
#include "memories.h"
#include "wildlife.h"
#include "hearth.h"
#include <assert.h>

// The scene still owns the speaker, the timing and every state change.
// Keep a reply, an optional destination and a paid service distinct.
typedef struct {
    int key, width;
    char name[108];
} Reply;
typedef struct {
    int count, recommended;
    Reply item[5];
    char note[160];
    bool advance;
} Answers;

static void offer(Answers *a,int key,const char *name) {
    // At most Questions, Stories, Leave, a service and Trade.
    assert(a->count<COUNT(a->item));
    Reply *r=&a->item[a->count++];
    r->key=key;
    touchWording(name,r->name,sizeof r->name);
    r->width=textWidth(r->name,0)+36;
    if (r->width<100) r->width=100;
}
static void proceed(Answers *a,const char *name) {
    offer(a,A,name);
    a->advance=true;
}

static void greeting(const Game *g,Answers *a) {
    const Save *p=&g->p;
    const Task *sent=g->pin ? NULL : questStep(g,p->tracked);
    if (sent && sent->site==g->dialog) {
        if (p->tracked==Q_TABLE || p->tracked==Q_BASKET) a->recommended=R;
        if (p->tracked==Q_QUILT) a->recommended=X;
    }
    if (canDiscuss(p,g->dialog)) offer(a,R,"Questions");
    if (g->dialog==FOX_PERCH && p->skyInk) {
        offer(a,X,"Quest list");
        snprintf(a->note,sizeof a->note,"Quest complete");
    } else if (memoryIndex(g->dialog)>=0) offer(a,X,"Stories");
    if (skyPass(g)) {
        offer(a,Y,p->area==HOURWELL ? "Send forever" : g->dialog==SKY_DIAL ? "To the Noon Cage" :
                  g->dialog==SUN_DAIS ? "Down the stair" : "Mail ladder");
        proceed(a,p->area==HOURWELL ? "Leave" : "OK");
    } else if (offerWatch(g)) {
        offer(a,Y,"Follow the Watch");
        proceed(a,"OK");
    } else if (g->dialog==WICK && p->secondFire) {
        offer(a,B,"Step away");
        offer(a,A,"See the city");
    } else if (g->dialog==HEALER) {
        int clue=g->wild.ivi;
        if (clue!=IVI_CHAT) {
            if (clue==IVI_CLOAK)
                snprintf(a->note,sizeof a->note,"Mosscloak   /   Book, then Outfits");
            else if (clue==IVI_DRAGONS)
                snprintf(a->note,sizeof a->note,"New story   /   Six Kinds of Dragon");
            else if (clue==IVI_STEPS)
                snprintf(a->note,sizeof a->note,"Four Pages for Ivi   /   Soft step learned");
            else
                snprintf(a->note,sizeof a->note,"%s   /   %s",
                         clue==IVI_LAMP ? "Tor's Window complete" : "Tor's lamp",kinds[lampKind(p)].name);
        }
        offer(a,Y,p->nightlight ? "Change lamp" : "Tor's window");
        proceed(a,"OK");
    } else if (g->dialog==INNKEEPER) {
        offer(a,B,"Step away");
        offer(a,Y,"Wait for dawn");
    } else if (g->dialog==TRADER) {
        offer(a,B,"Leave");
        if (p->towpath & ROAD_PASS) offer(a,Y,"East cart / 25 min");
        offer(a,A,"Trade");
    } else {
        if (canTakeTea(g)) offer(a,Y,"Join them for tea");
        else if (sharedPlace(g)>=0) {
            char inspect[96];
            snprintf(inspect,sizeof inspect,"Inspect %s",waymarks[sharedPlace(g)].name);
            offer(a,Y,inspect);
        } else if (counterOffer(g)>=0) offer(a,Y,"Shop");
        proceed(a,"OK");
    }
}

static int replyHeight(void) {
    return (int)fmaxf(appleDisplay.minTap,50);
}
static void replies(const Answers *a,int y,int h) {
    int room=touchWidth()-54, whole=0;
    for (int i=0;i<a->count;++i) whole+=a->item[i].width;
    int gaps=8*(a->count-1);
    int breadth=(int)clamp(whole+(a->count==1 ? 56 : 38*a->count),0,room-gaps);
    int x=touchWidth()-27-breadth-gaps, used=0;
    // Reserve a complete hit target for every response before sharing
    // the remaining width by printed length.
    int freeWidth=breadth-a->count*h, weights=whole-a->count*h;
    for (int i=0;i<a->count;++i) {
        const Reply *r=&a->item[i];
        int w=h+freeWidth*(used+r->width-h)/weights-freeWidth*used/weights;
        used+=r->width-h;
        if (a->recommended==r->key)
            touchBox(x-3,y-3,w+6,h+6,12,GOLD,244);
        touchButton(x,y,w,h,r->name,r->key);
        x+=w+8;
    }
}

static void sheet(int top,int heading,int glyph,const char *name,int right,const char *badge) {
    int w=touchWidth();
    touchBox(13,top+3,w-24,471-top,19,0x040912,136);
    touchBox(11,top,w-22,468-top,19,0xbb9458,252);
    touchBox(12,top+1,w-24,466-top,18,0x101b2d,253);
    int center=top+heading/2;
    touchBox(27,center-16,32,32,10,0x304055,250);
    icon(30,center-13,26,glyph,GOLD);
    if (badge && *badge) {
        int len=(int)clamp(textWidth(badge,0),1,(right-78)*.49f);
        drawText(right-len,center-12,0,TEAL,badge,len);
        right-=len+16;
    }
    drawText(71,center-16,1,GOLD,name,right-71);
    dfPanelDivider(w,top+heading);
}

static void readPassage(const char *name,const char *badge,const char *msg,const char *note,int top,int bottom) {
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s%s%s%s%s",name,
             badge ? badge : "",badge && *badge ? ". " : "",msg,*note ? " " : "",note);
    appleDisplay.readingFrame=(DFPrompt){26,top,touchWidth()-52,bottom-top};
}

// A question goes straight to its answer. Each selection still travels
// through TOUCH_STORY or TOUCH_MEMORY and the original conversation input.
static void topics(const Game *g,bool quilt) {
    const Save *p=&g->p;
    const int reader=g->stories.reader;
    bool ready=quilt && memories[reader].site==PIP && canWeave(p);
    int count=quilt ? 2+ready : questionCount(g);
    int selected=quilt ? g->stories.question : g->stories.topic;
    int w=touchWidth(), h=replyHeight(), pitch=h+4;
    int rows=quilt ? count : dfPanelRows(182,4);
    if (rows>count) rows=count;
    int first=touchList(selected,count,rows,selected-rows/2);
    appleDisplay.list.pitch=pitch;
    int note=quilt && !ready ? 31 : 0;
    int start=455-pitch*rows-note, header=h+14, top=start-6-header;
    const char *speaker=quilt ? memories[reader].name : speakerName(g->dialog);
    bool other=quilt ? canDiscuss(p,g->dialog) : memoryIndex(g->dialog)>=0;
    int x=w-122;
    char badge[48];
    if (quilt) snprintf(badge,sizeof badge,"%d / %d voices",storyCount(heard(p)),PATCHES);
    else snprintf(badge,sizeof badge,"%d / %d",selected+1,count);
    sheet(top,header,quilt ? dfPatchGlyph(reader) : I_PEOPLE,speaker,x-(other ? 143 : 14),badge);
    touchButton(x,top+7,95,h,"Leave",B);
    if (other) touchButton(x-132,top+7,124,h,quilt ? "Questions" : "Stories",quilt ? R : X);
    dfPanelTrack(w-24,start,pitch*rows-4,first,count,rows);
    for (int k=0;k<rows;k++) {
        int i=first+k, y=start+k*pitch;
        bool active=i==selected;
        bool done;
        int glyph;
        const char *name;
        if (quilt) {
            name=i==2 ? "Sew a coat from our stories." : i ? "What did you see at sunrise?" :
                 "What do you miss about the dark?";
            glyph=i==2 ? I_PEOPLE : i ? I_SUN : I_MOON;
            done=i<2 && heardStory(p,reader,i);
        } else {
            Question q=questionAt(g,i);
            name=q.question;
            done=q.heard;
            glyph=done ? I_CHECK : I_SPARK;
        }
        int width=w-62;
        touchBox(27,y,width,h,10,active ? SELECTED : 0x21344a,255);
        icon(40,y+(h-24)/2,24,glyph,done ? TEAL : GOLD);
        drawText(77,y+(h-24)/2,0,active ? GOLD : CREAM,name,width-99);
        if (quilt && done) icon(27+width-35,y+(h-22)/2,22,I_CHECK,TEAL);
        else {
            int cx=width+5,cy=y+h/2;
            for (int j=0;j<7;++j) {
                rect(cx+j,cy-6+j,3,3,TEAL,225);
                rect(cx+j,cy+6-j,3,3,TEAL,225);
            }
        }
        touchCell(27,y,width,h,quilt ? TOUCH_MEMORY : TOUCH_STORY,i,A);
        touchName(name);
    }
    const char *hint=!note ? "" : p->woven ? "Friends   /   Read the quilt in your journal" :
                     canWeave(p) ? "Return to Pip to sew your coat." :
                     "Pip needs five voices for a quilt, including Pip's.";
    if (note) drawText(32,430,0,MUTED,hint,w-64);
    // The topic buttons are separate VoiceOver elements. Keep the
    // speaker and the quilt progress in the unoccupied header.
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s. %s",speaker,badge,hint);
    appleDisplay.readingFrame=(DFPrompt){27,top+6,x-(other ? 171 : 40),h};
}

// Pick first, then stamp or paint. Neither gesture ever commits a design
// while the player is dragging a finger across the choices.
static void stamps(const Game *g,int y,int h,bool tea) {
    int w=touchWidth();
    for (int i=0;i<2;++i) {
        int x=27+i*(w-46)/2, len=(w-62)/2;
        int mark=tea ? i+1 : i ? TABLE_DOOR : TABLE_DUCK;
        const char *name=tea ? (i ? "Two stars" : "A little sun") :
                         i ? "An open door" : "A brass duck";
        bool active=g->stories.stamp==mark;
        touchBox(x,y,len,h,10,active ? SELECTED : 0x25394e,255);
        Color tint=active ? GOLD : CREAM;
        if (tea || i) icon(x+14,y+(h-30)/2,30,tea ? (i ? I_SPARK : I_SUN) : I_HOME,tint);
        else {
            int head=y+h/2-12;
            rect(x+15,head+12,22,10,tint,255);
            rect(x+11,head+7,7,9,tint,255);
            rect(x+31,head,10,18,tint,255);
            rect(x+39,head+5,7,4,tint,255);
            rect(x+36,head+2,3,3,INK,255);
            rect(x+22,head+13,7,4,INK,255);
        }
        drawText(x+56,y+(h-24)/2,0,tint,name,len-99);
        if (active) icon(x+len-36,y+(h-24)/2,24,I_CHECK,TEAL);
        touchCell(x,y,len,h,TOUCH_STAMP,mark,0);
        touchName(name);
    }
}

void dfConversation(const Game *g) {
    const Save *p=&g->p;
    const int mode=g->stories.mode;
    if (mode==QUESTIONS || mode==ASK) return topics(g,mode==ASK);
    const char *speaker;
    char badge[112]="";
    int glyph=I_SUN;
    Answers a={0};
    bool tea=mode==SALT_TEA;
    bool choice=teaChoice(g) || tableChoice(g);
    if (!mode) {
        speaker=talkHeading(g);
        talkReceipt(g,badge,sizeof badge);
        greeting(g,&a);
    } else if (mode==QUOTE || mode==FINISHED_QUILT) {
        int i=g->stories.reader, d=g->stories.question;
        speaker=memories[i].name;
        glyph=dfPatchGlyph(i);
        if (mode==FINISHED_QUILT) {
            snprintf(badge,sizeof badge,"Patchwork");
            snprintf(a.note,sizeof a.note,"%s",p->xp==MAX_XP ?
                     "XP full     Quilt finished" : "+25 XP     +5 Crafting");
            proceed(&a,"OK");
        } else {
            snprintf(badge,sizeof badge,"%s",d ? "First morning" : "Long night");
            offer(&a,B,"Leave");
            if (d==patchSide(p,i)) snprintf(a.note,sizeof a.note,"Stitched");
            else offer(&a,X,"Stitch this");
            proceed(&a,"Ask again");
        }
    } else {
        speaker=mode==TABLE_INVITE ? "Copper Kettle" : speakerName(g->dialog);
        glyph=mode==ANSWERING ? I_PEOPLE : I_TEA;
        offer(&a,B,"Leave");
        if (mode==ANSWERING) {
            if (memoryIndex(g->dialog)>=0) offer(&a,X,"Stories");
            proceed(&a,"Questions");
        } else {
            snprintf(badge,sizeof badge,"%s",tea ? "Tea at the loft" : "A Place at the Table");
            if (choice) offer(&a,A,tea ? "Paint" : "Stamp");
            else if (mode==TABLE_INVITE) offer(&a,A,"Join them");
            else {
                if (tea && g->stories.course>=5) snprintf(a.note,sizeof a.note,"Cups for home");
                if (mode==AT_TABLE && !g->stories.returningGuest && p->breakfast)
                    snprintf(a.note,sizeof a.note,"Gift for home");
                proceed(&a,"Continue");
            }
        }
    }
    int h=replyHeight(), foot=457-h, bottom=foot-8;
    int width=touchWidth()-64;
    if (choice) bottom-=h+8;
    char msg[512];
    touchWording(g->msg,msg,sizeof msg);
    int lines=0;
    for (const char *s=msg; *s; s=nextLine(s,lineSpan(s,width))) ++lines;
    int rows=(int)clamp(lines,2,4);
    if (choice && lines==1) rows=1;
    int textTop=bottom-rows*25-(*a.note ? 29 : 0);
    int top=textTop-55;
    sheet(top,46,glyph,speaker,touchWidth()-31,badge);
    dfPanelWrap(32,textTop,width,rows,msg,CREAM);
    if (*a.note) {
        icon(32,bottom-26,22,I_CHECK,TEAL);
        drawText(63,bottom-27,0,TEAL,a.note,width-31);
    }
    readPassage(speaker,badge,msg,a.note,top+3,bottom);
    appleDisplay.tapReading=a.advance;
    if (choice) stamps(g,bottom+1,h,tea);
    replies(&a,foot,h);
}

static void patchTile(const Save *p,int i,int x,int y,int w,int h,bool picked) {
    bool heardOne=(heard(p)&memories[i].bit)!=0;
    int side=patchSide(p,i);
    Color dye=!heardOne ? 0x26364c : side ? 0x8e473b : 0x254d76;
    Color thread=!heardOne ? 0x8ca0ad : side ? 0xffde88 : 0x9ceadc;
    int u=x+w/2;
    touchBox(x+1,y+1,w-2,h-2,6,picked ? GOLD : 0x172435,255);
    touchBox(x+3,y+3,w-6,h-6,5,picked && !heardOne ? 0x4b5255 : dye,255);
    for (int d=0; d<2; ++d) {
        int a=d ? x+w-8 : x+6;
        Color c=picked ? GOLD : thread;
        for (int j=8;j<h-8;j+=8)
            rect(a,y+j,2,4,c,158);
        rect(d ? u+6 : u-12,y+6,6,1,c,184);
        icon(u-17+18*d,y+h-23,16,d ? I_SUN : I_MOON,
             heardStory(p,i,d) ? CREAM : 0x758498);
    }
    int size=(int)fminf(w-16,h-33);
    icon(u-size/2,y+9,size,dfPatchGlyph(i),picked ? GOLD : thread);
    touchCell(x,y,w,h,TOUCH_PATCH,i,0);
    touchName(memories[i].name);
}

void dfAlbum(const Game *g) {
    const Save *p=&g->p;
    int i=g->stories.reader, side=g->stories.question;
    const Memory *m=memories+i;
    bool known=heardStory(p,i,side), sewn=known && side==patchSide(p,i);
    int width=touchWidth(), min=(int)fmaxf(appleDisplay.minTap,40);
    // Keep the cloak's two rows of thirteen when the hit areas fit.
    // A smaller window wraps the same cells without changing save IDs.
    int columns=min*ROW_LENGTH<=width ? ROW_LENGTH : 9;
    int rows=(PATCHES+columns-1)/columns, pitch=(int)fminf(fmaxf(min,68),width/columns);
    int left=(width-columns*pitch)/2, high=rows==2 ? (int)fmaxf(min,70) : min;
    int nav=(int)fmaxf(min,62), foot=(int)fmaxf(min,61), prev=width-28-2*nav;
    int header=(int)fmaxf(min,50), top=header+19;
    dfPanelPaper(width);
    drawText(25,13+(header-32)/2,1,GOLD,"A Quilt of Voices",width-374);
    char count[64];
    snprintf(count,sizeof count,"%d / %d stories",storyCount(p->nightTales)+storyCount(p->dawnTales),2*PATCHES);
    drawText(prev-14-textWidth(count,0),13+(header-24)/2,0,TEAL,count,168);
    touchButton(prev,13,nav,header,"<",LEFT);
    touchName("Previous voice");
    touchButton(prev+nav+6,13,nav,header,">",RIGHT);
    touchName("Next voice");
    for (int j=0;j<PATCHES;++j) {
        int cell=quiltCell(j), x=left+cell%columns*pitch, y=top+cell/columns*high;
        patchTile(p,j,x,y,pitch,high,i==j);
    }
    int y=top+high*rows+6, h=(int)fmaxf(min,50);
    int start=width*39/100, column=(width-16-start)/2;
    drawText(26,y+(h-32)/2-(sewn ? 10 : 0),1,GOLD,m->name,start-34);
    if (sewn) {
        icon(26,y+h/2+5,20,I_CHECK,TEAL);
        drawText(52,y+h/2+3,0,TEAL,"Stitched",start-58);
    }
    const char *title[2]={"Long night","First morning"};
    for (int d=0;d<2;d++) {
        bool hot=side==d;
        int x=start+column*d;
        touchBox(x,y,column-6,h,9,hot ? GOLD : 0x3e6077,255);
        touchBox(x+1,y+1,column-8,h-3,8,hot ? (d ? 0x784036 : 0x284e79) : 0x1f354b,255);
        icon(x+10,y+(h-25)/2,25,d ? I_SUN : I_MOON,hot ? GOLD : TEAL);
        drawText(x+42,y+(h-24)/2,0,hot ? GOLD : CREAM,title[d],column-55);
        touchCell(x,y,column-6,h,TOUCH_MEMORY,d,0);
        touchName(title[d]);
    }
    y+=h+8;
    char hint[256];
    if (m->site==IRIS_WAIN && !(p->amber&IN_YARD))
        snprintf(hint,sizeof hint,"Follow The Amber Caravan. Iris is somewhere under the west road. At the wagon, look for Hobb.");
    else snprintf(hint,sizeof hint,"Find %s in %s. Tap Stories and choose %s.",m->name,
                  places[sites[m->site].area].name,title[side]);
    const char *body=known ? m->story[side] : hint;
    int lines=(470-foot-y)/25;
    dfPanelWrap(28,y,width-56,lines,body,known ? CREAM : MUTED);
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s. %s%s",
             m->name,title[side],sewn ? "Stitched. " : "",body);
    appleDisplay.readingFrame=(DFPrompt){28,y,width-56,lines*25};
    const char *find=albumAction(g);
    if (find) {
        // The original action includes its control prefix.
        while (*find && *find!=' ') ++find;
        while (*find==' ') ++find;
    }
    int n=1+!!find+(known && !sewn), col=(width-34)/n;
    touchButton(20,474-foot,col-6,foot,"Back",B);
    if (find) touchButton(20+col,474-foot,col-6,foot,find,Y);
    if (known && !sewn) touchButton(20+col*(n-1),474-foot,col-6,foot,"Stitch this",X);
}
