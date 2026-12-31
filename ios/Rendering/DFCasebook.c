#include "DFPanels.h"
#include <stdio.h>

// Each notebook has six pieces of evidence and three deductions. A tap
// turns the page. Only the named footer action pins or compares a clue.
void dfCaseNotes(const Game *g,unsigned bits,const char *title,const int symbols[],
                 const char *const links[],const char *action) {
    const FileView *f=&g->file;
    const CaseNote *clues=cluesFor(f->kind);
    int w=touchWidth(),right=271+(w-640)*38/100,room=w-right-22;
    int rows=dfPanelRows(317,RIVER_NOTES), pitch=317/rows;
    int first=touchList(f->row,RIVER_NOTES,rows,f->row-rows/2);
    bool pair=f->mode==FILE_PAIR;
    appleDisplay.list.pitch=pitch;
    dfPanelPaper(w);
    icon(26,21,34,I_BOOK,GOLD);
    drawText(74,17,1,GOLD,title,w-298);
    label(w-196,26,0,TEAL,"%d of %d notes",__builtin_popcount(bits/CASE_NOTE&CASE_NOTES),RIVER_NOTES);
    dfPanelDivider(w,65);
    for (int i=first;i<first+rows;++i) {
        int y=74+pitch*(i-first), cy=y+pitch/2-2;
        bool pinned=pair && i==f->first, selected=i==f->row, have=bits&(CASE_NOTE<<i);
        Color tint=pinned || selected ? GOLD : have ? CREAM : MUTED;
        touchBox(20,y,right-40,pitch-4,10,selected ? SELECTED : 0x1b2b43,255);
        icon(30,cy-13,26,pinned ? I_PIN : have ? I_CHECK : I_COMPASS,
             pinned ? GOLD : have ? TEAL : MUTED);
        drawText(66,cy-12,0,tint,clues[i].tab,right-96);
        touchCell(20,y,right-40,pitch,TOUCH_EVIDENCE,i,0);
        char name[160];
        snprintf(name,sizeof name,"%s, %s",clues[i].tab,pinned ? "pinned" : have ? "found" : "missing");
        touchName(name);
    }
    dfPanelTrack(right-13,75,pitch*rows-5,first,RIVER_NOTES,rows);
    int k=f->row;
    bool got=bits&(CASE_NOTE<<k);
    const char *heading=got ? clues[k].tab : "Where to look";
    const char *text=got ? clues[k].note : clues[k].lead;
    touchBox(right,74,room,266,10,0xf4e3be,255);
    rect(right+11,81,2,252,0xa37153,130);
    icon(right+24,85,31,got ? symbols[k] : I_COMPASS,0x733d34);
    drawText(right+69,90,0,0x743a34,heading,room-84);
    rect(right+24,125,room-45,2,0xa57755,180);
    dfPanelWrap(right+24,134,room-43,8,text,0x2e2431);
    appleDisplay.readingFrame=(DFPrompt){right,74,room,266};
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s. %s",title,heading,text);
    if (pair) {
        icon(right+3,352,26,I_PIN,GOLD);
        char pinned[160];
        snprintf(pinned,sizeof pinned,"Pinned    /    %s",clues[f->first].tab);
        drawText(right+39,353,0,GOLD,pinned,room-42);
    } else for (int i=0;i<3;++i) {
        int x=right+i*room/3;
        bool found=bits&(CASE_ROUTE<<i);
        icon(x,352,24,found ? I_CHECK : I_BOOK,found ? TEAL : MUTED);
        drawText(x+31,353,0,found ? TEAL : MUTED,links[i],room/3-34);
    }
    dfPanelDivider(w,390);
    bool same=pair && k==f->first;
    touchButton(20,400,108,62,pair ? "Unpin" : "Back",B);
    touchButton(134,400,99,62,"Hint",Y);
    int x=pair ? 239 : w-197;
    if (!pair) touchButton(239,400,x-245,62,action,X);
    if (same) drawText(-(239+w-20)/2,418,0,MUTED,"Select a second note",w-268);
    else touchButton(x,400,w-x-20,62,!got ? "Follow clue" : pair ? "Compare" : "Pin note",A);
}

// The same selection strip serves theories and invitations. A separate
// action beneath it accepts the answer, even in the short two-choice cases.
void dfCaseChoices(const char *const names[],int n,int row,int y) {
    for (int i=0;i<n;++i) {
        int x=29+588*i/n,w=588*(i+1)/n-588*i/n-6;
        touchBox(x,y,w,64,12,row==i ? 0x417370 : 0x243750,255);
        if (row==i) rect(x+12,y+57,w-24,3,GOLD,255);
        drawText(-(x+w/2),y+18,0,row==i ? GOLD : CREAM,names[i],w-14);
        touchCell(x,y,w,64,TOUCH_EVIDENCE,i,0);
        touchName(names[i]);
    }
}

static void stepper(int x,int y,int key,int row,const char *name) {
    int at=appleDisplay.count;
    dfArrowButton(x,y,63,key,name);
    if (appleDisplay.count>at) {
        appleDisplay.regions[at].target=TOUCH_EVIDENCE;
        appleDisplay.regions[at].value=row;
    }
}
void dfCaseClock(const FileView *f,int hour,int minute,const char *hint) {
    // Preserve the animated shadow dial on the left. The two separate
    // steppers select and move the corresponding hand in the same tick.
    panel(312,16,311,389);
    drawText(-468,33,1,GOLD,"Shadow clock",274);
    label(-468,83,1,CREAM,"%d : %02d",hour ? hour : 12,minute);
    for (int i=0;i<2;++i) {
        int y=140+72*i;
        stepper(326,y,LEFT,i,i ? "Five minutes earlier" : "One hour earlier");
        stepper(546,y,RIGHT,i,i ? "Five minutes later" : "One hour later");
        drawText(-468,y+19,0,i==f->row ? GOLD : CREAM,i ? "Long hand" : "Short hand",142);
    }
    dfPanelWrap(333,290,270,4,hint,TEAL);
    touchButton(22,410,169,62,"Leave",B);
    touchButton(197,410,170,62,"Hint",Y);
    touchButton(373,410,245,62,"Open",A);
}
void dfCaseRoom(const FileView *f,const char *shade,const char *cloth) {
    panel(16,254,608,152);
    for (int i=0;i<2;++i) {
        int y=264+70*i;
        if (i==f->row) touchBox(27,y,244,63,12,SELECTED,255);
        drawText(44,y+19,0,i==f->row ? GOLD : CREAM,i ? "Bedcover" : "Window light",211);
        stepper(288,y,LEFT,i,i ? "Previous cover" : "Previous light");
        stepper(548,y,RIGHT,i,i ? "Next cover" : "Next light");
        drawText(-450,y+19,0,CREAM,i ? cloth : shade,182);
    }
    touchButton(22,411,295,62,"Undo",B);
    touchButton(323,411,295,62,"Keep",A);
}

static void puzzleFooter(const char *goal) {
    touchButton(20,410,125,62,"Back",B);
    touchButton(151,410,125,62,"Reset",X);
    touchButton(282,410,116,62,"Hint",Y);
    touchButton(404,410,216,62,goal,A);
}
void dfPanControls(const Game *g,int hint) {
    panel(16,276,608,130);
    const char *guide=hint==A ? "Both blocks are lined up. Tap Catch." :
        g->file.text==1 ? hint==LEFT ? "Pull the left rope next." : "Pull the right rope next." :
        g->file.text==2 ? "One block is still out of line." :
        "Line up both blocks with the pins. After 3 comes 0.";
    drawText(-320,289,0,hint==A ? GOLD : CREAM,guide,565);
    touchButton(28,327,289,64,"Left    /    Both +1",LEFT);
    touchButton(323,327,289,64,"Right    /    +1 and +2",RIGHT);
    puzzleFooter("Catch");
}
void dfBirthday(const Game *g,int next) {
    const FileView *f=&g->file;
    const char *guide,*accept;
    panel(16,264,608,142);
    if (!f->point) {
        bool across=g->p.thirdCup&OLD_ABOVE;
        label(-320,275,0,GOLD,"Pencil    %d    /    Tallest at 3",f->row);
        guide=next==A ? "Ready to mark the door." : f->text ?
            next==UP ? "A little higher." : next==DOWN ? "A little lower." :
            next==RIGHT ? "A little to the right." : "A little to the left." :
            across ? "Line up the pencil with the farthest mark." : "Find the highest mark.";
        touchButton(27,331,290,63,across ? "Move left" : "Lower",across ? LEFT : DOWN);
        touchButton(323,331,290,63,across ? "Move right" : "Raise",across ? RIGHT : UP);
        accept="Draw the line";
    } else if (f->point==1) {
        label(-320,275,0,GOLD,"Gusts    %d / 3      %s",f->step,
              next==A ? "Steady!" : next==LEFT ? "Wind blowing right" : "Wind blowing left");
        guide=next==A ? "Tie the string for Kit." : f->text ?
            next==LEFT ? "Pull left." : "Pull right." : "Pull against the wind to keep the fish up.";
        touchButton(27,331,290,63,"Pull left",LEFT);
        touchButton(323,331,290,63,"Pull right",RIGHT);
        accept="Tie the string";
    } else {
        label(-320,275,0,GOLD,"Boat %d      Load   %d / %d",f->step+1,f->row,cargoWeight(f));
        guide=next==A ? "The boat is loaded." : next==X ? "Tap Reset to unload and try again." :
            f->text ? next==LEFT ? "Add 2 on the left." : "Add 5 on the right." : "Match the load on each boat.";
        touchButton(27,331,290,63,"Add 2",LEFT);
        touchButton(323,331,290,63,"Add 5",RIGHT);
        accept="Send the boat";
    }
    drawText(-320,303,0,CREAM,guide,558);
    puzzleFooter(accept);
}
