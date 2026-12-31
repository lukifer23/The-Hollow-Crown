#include "DFPanels.h"

static void chartReading(int x,int y,int w,int h,const char *message) {
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s",message);
    appleDisplay.readingFrame = (DFPrompt){x,y,w,h};
}

void touchAtlasHeader(const Game *g,float across) {
    const MapDesk *d = &g->desk;
    bool route = d->mode==JOURNEY_MAP;
    int edge = appleDisplay.atlas.right;
    dfPanelPaper(touchWidth());
    const char *title = d->mode==TRACE_PATH ? "Trace route" :
                        route ? (d->trial.byRoad ? "By road" : "Your route") : "Waypoints";
    drawText(29,17,1,GOLD,title,164);
    char span[48];
    if (d->zoom || route) snprintf(span,sizeof span,"%.0f m across",across);
    else snprintf(span,sizeof span,"All Hearthvale");
    drawText(edge-8-textWidth(span,0),23,0,CREAM,span,164);
    snprintf(appleDisplay.chart,sizeof appleDisplay.chart,"%s, %s",title,span);
}

static const char *nearbyName(const Game *g,Point at,float limit,bool details) {
    const char *near = NULL;
    for (int i=0; i<NMARKS; ++i) {
        if (!visitedPlace(&g->p,i)) continue;
        float d = dist(waymarks[i].x-at.x,waymarks[i].z-at.z);
        if (d<limit) {
            limit = d;
            near = waymarks[i].name;
        }
    }
    if (details && g->desk.zoom>=2) {
        limit = fminf(limit,6);
        for (int i=0; i<nlandmarks; ++i) {
            if (!visibleMark(&g->p,i)) continue;
            const Site *s = sites+landmarks[i].site;
            float d = dist(at.x-s->x,at.z-s->z);
            if (d<limit) {
                limit = d;
                near = landmarks[i].name;
            }
        }
    }
    return near;
}
static void chartPair(int x,int y,int w,const char *a,int key,const char *b,int other) {
    int half = (w-6)/2;
    touchButton(x,y,half,61,a,key);
    touchButton(x+half+6,y,w-half-6,61,b,other);
}
static void chartFooter(int width,const char *action,const char *back) {
    int x = 25;
    chartPair(x,414,201,"Zoom -",L,"Zoom +",R);
    int end = width-24-(int)fmax(122,textWidth(back,0)+28);
    if (action) {
        int w = (int)fmax(174,textWidth(action,0)+36);
        touchButton(end-9-w,414,w,61,action,A);
    }
    touchButton(end,414,width-24-end,61,back,B);
}
static void tracePanel(const Game *g,Point at,float passed,int x,int w) {
    const MapDesk *d = &g->desk;
    int slot = d->beforeTrace==BELL_ROUTE ? HOME_BELL :
               d->beforeTrace==MOVE_CURSOR || d->beforeTrace==JOURNEY_MAP ? flagIndex(g) : d->slot;
    char title[112], measure[80], detail[160], read[512];
    if (slot>=0) snprintf(title,sizeof title,"To %s",flagName(slot));
    else snprintf(title,sizeof title,"Your route");
    const char *area = valleyName(at.x,at.z);
    snprintf(measure,sizeof measure,"%.0f of %.0f m",passed,d->distance);
    drawText(x,21,0,TEAL,title,w);
    drawText(x,54,1,GOLD,area,w);
    drawText(x,96,0,CREAM,measure,w);
    int progress = (int)roundf((w-28)*d->stop/d->lastStop);
    touchBox(x,122,w,61,10,0x20364b,248);
    touchBox(x+14,149,w-28,7,3,0x536a7c,255);
    if (progress>0) touchBox(x+14,149,progress,7,3,TEAL,255);
    touchBox(x+progress+1,139,26,27,13,INK,255);
    touchBox(x+progress+4,142,20,21,10,GOLD,255);
    touchCell(x,122,w,61,TOUCH_TRACE,14,0);
    touchName("Route progress");
    if (d->stop==d->lastStop) snprintf(detail,sizeof detail,"End of the path");
    else snprintf(detail,sizeof detail,"Next stretch   %s",bearing(at,tracePoint(g,(int)d->stop+1)));
    drawText(x,191,0,TEAL,detail,w);
    const char *near = nearbyName(g,at,28,false);
    char caption[160];
    if (near) snprintf(caption,sizeof caption,"Near %s",near);
    else snprintf(caption,sizeof caption,"%s",!d->stop ? "Start here. Follow the blue dots." :
        d->stop<d->lastStop ? "White dots behind you. Blue dots ahead." :
        d->beforeTrace==MOVE_CURSOR || d->beforeTrace==JOURNEY_MAP ?
        "Your route is still active." : "Go back to choose this route.");
    dfPanelWrap(x,220,w,2,caption,MUTED);
    snprintf(read,sizeof read,"%s. %s. %s. %s. %s",title,area,measure,detail,caption);
    chartReading(x,20,w,99,read);
    chartPair(x,276,w,"Previous",LEFT,"Next",RIGHT);
    chartPair(x,344,w,"Start",UP,"End",DOWN);
    chartFooter(touchWidth(),NULL,"Back to map");
}
static void journeyPanel(const Game *g,Point at,Point here,int x,int w) {
    const MapDesk *d = &g->desk;
    const char *district = valleyName(at.x,at.z);
    char goal[256];
    touchWording(mapGoal(g),goal,sizeof goal);
    if (!strcmp(district,goal))
        district = surveyAt(blockX(at.x),blockZ(at.z))==PASS_SHEET ? "The Laurel Stair" : "Hearthvale";
    float range = dist(at.x-here.x,at.z-here.z);
    bool trace = canTrace(g);
    char length[64], toward[64], read[384];
    snprintf(length,sizeof length,trace ? (d->trial.byRoad ? "%.0f m by road" : "%.0f m by path") :
             "%.0f m direct",trace ? d->distance : range);
    if (range<3) snprintf(toward,sizeof toward,"Close by");
    else snprintf(toward,sizeof toward,"Bearing   %s",bearing(here,at));
    dfPanelWrap(x,91,w,2,goal,GOLD);
    drawText(x,148,0,TEAL,district,w);
    drawText(x,180,0,CREAM,length,w);
    drawText(x,209,0,MUTED,toward,w);
    snprintf(read,sizeof read,"%s. %s. %s. %s",goal,district,length,toward);
    chartReading(x,88,w,148,read);
    rect(x,247,w,1,SELECTED,255);
    rect(x+5,268,10,10,CREAM,255);
    drawText(x+26,261,0,CREAM,"You",49);
    icon(x+84,260,26,I_PIN,TEAL);
    drawText(x+115,261,0,CREAM,"Your goal",w-115);
    discoveryDot(x+11,311,true);
    drawText(x+27,299,0,CREAM,"Read",67);
    discoveryDot(x+107,311,false);
    drawText(x+122,299,0,CREAM,"Visited",w-122);
    chartPair(x,344,w,"Regions",X,"Waypoints",SHOT);
    int width = touchWidth();
    touchButton(width-362,414,198,61,"Return to play",A);
    touchButton(width-156,414,133,61,"Journal",B);
}

static void cursorPanel(const Game *g,Point at,Point here,bool dots,int x,int w) {
    const MapDesk *d = &g->desk;
    const char *area = valleyName(at.x,at.z);
    char range[72], status[112], guide[144], read[512];
    float distance = dist(at.x-here.x,at.z-here.z);
    if (distance<1.5f) snprintf(range,sizeof range,"You are here");
    else snprintf(range,sizeof range,"%.0f m %s of you",distance,bearing(here,at));
    bool moving = d->moving>=0;
    bool occupied = d->touching>=0 && d->touching!=d->moving;
    const char *primary = moving ? "Move here" : "Place a flag";
    Color tint = TEAL;
    if (occupied && moving) {
        snprintf(status,sizeof status,"Flag already here");
        primary = NULL;
        tint = RUST;
    } else if (occupied) {
        snprintf(status,sizeof status,"%s",flagName(d->touching));
        primary = "View flag";
    } else if (!d->clear) {
        snprintf(status,sizeof status,"Choose open ground");
        primary = NULL;
        tint = RUST;
    } else if (d->adjusted) {
        float step = dist(at.x-d->proposed.x,at.z-d->proposed.z);
        snprintf(status,sizeof status,"Path %.0f m away",step);
        primary = "See nearby spot";
    } else snprintf(status,sizeof status,"Clear ground");
    const char *near = nearbyName(g,at,10,true);
    if (moving) snprintf(guide,sizeof guide,"Moving %s",flagName(d->moving));
    else if (near) snprintf(guide,sizeof guide,"%s",near);
    else snprintf(guide,sizeof guide,"%s",dots ? "Dots    Your route" : "White    You");
    drawText(x,89,1,GOLD,area,w);
    drawText(x,126,0,CREAM,range,w);
    drawText(x,155,0,tint,status,w);
    drawText(x,185,0,TEAL,guide,w);
    drawText(x,217,0,MUTED,"Tap or drag to place",w);
    drawText(x,243,0,MUTED,"Pinch to zoom",w);
    snprintf(read,sizeof read,"%s. %s. %s. %s. Tap or drag to place. Pinch to zoom.",
             area,range,status,guide);
    chartReading(x,88,w,180,read);
    if (moving) touchButton(x,344,w,61,"Find me",X);
    else {
        chartPair(x,276,w,"Find me",X,"My flags",SHOT);
        touchButton(x,344,w,61,"Back to the bell",Y);
    }
    chartFooter(touchWidth(),primary,moving ? "Cancel" : "Map");
}
static void flagPanel(const Game *g,Point at,float distance,int x,int w) {
    const MapDesk *d = &g->desk;
    int slot = d->slot;
    bool list = d->mode==LIST_FLAGS, saved = g->p.flagsOnMap[slot].set;
    MapFlag old = g->p.flagsOnMap[slot];
    bool nearest = list && saved && (d->proposed.x!=old.x || d->proposed.z!=old.z);
    const char *place = list && !saved ? "Unused flag" : valleyName(at.x,at.z);
    char range[72], read[256];
    if (list && !saved) snprintf(range,sizeof range,"Pick a spot on the map");
    else snprintf(range,sizeof range,d->trial.found ? "%.0f m on foot" : "%.0f m direct",
                  d->trial.found ? d->distance : distance);
    drawText(x,88,0,GOLD,place,w);
    drawText(x,118,0,TEAL,range,w);
    int cell = (w-6)/2;
    for (int i=0; i<MAP_FLAGS; ++i) {
        bool selected = slot==i;
        int u = x+(i%2)*(cell+6), y = 153+(i/2)*71;
        touchBox(u,y,cell,65,10,selected ? SELECTED : 0x20364b,255);
        flagSymbol(i,u+12,y+42,10);
        drawText(u+33,y+20,0,selected ? CREAM : MUTED,flagName(i),cell-38);
        if (g->p.flagsOnMap[i].set)
            icon(u+cell-22,y+3,17,flagIndex(g)==i ? I_COMPASS : I_PIN,TEAL);
        if (d->moving<0) {
            touchCell(u,y,cell,65,TOUCH_FLAG,i,0);
            touchName(flagName(i));
        }
    }
    const char *status = list ? (!saved ? "Available" : nearest ? "Nearest safe path" :
                         slot==flagIndex(g) ? "Current route" : "Saved location") :
                         !saved ? "Unused flag" : d->moving>=0 ? "Keep this new spot?" : "Already in use";
    drawText(x,303,0,!list && saved && d->moving<0 ? RUST : TEAL,status,w);
    snprintf(read,sizeof read,"%s. %s. %s. %s",flagName(slot),place,range,status);
    chartReading(x,87,w,60,read);
    if (list && saved) chartPair(x,344,w,"Move flag",X,"Remove flag",Y);
    const char *name = list ? (saved ? "Guide me there" : "Pick a spot") :
                       saved && d->moving<0 ? "Replace..." : "Save and follow";
    chartFooter(touchWidth(),name,list ? "Cursor" : "Go back");
}
void touchAtlasHelp(const Game *g,Point at,bool dots,float passed) {
    const MapDesk *d = &g->desk;
    int x = appleDisplay.atlas.right+14, w = touchWidth()-x-24;
    if (d->mode==TRACE_PATH) {
        tracePanel(g,at,passed,x,w);
        return;
    }
    Point here = {g->p.x,g->p.z};
    if (canTrace(g)) touchButton(x,16,w,61,"Trace route",SPRINT);
    else {
        int used = 0;
        for (int i=0; i<MAP_FLAGS; ++i) used += !!g->p.flagsOnMap[i].set;
        char summary[64];
        snprintf(summary,sizeof summary,"%d / %d flags saved",used,MAP_FLAGS);
        drawText(x,34,0,TEAL,summary,w);
        rect(x,74,w,1,SELECTED,255);
    }
    float distance = dist(here.x-at.x,here.z-at.z);
    if (d->mode==MOVE_CURSOR) cursorPanel(g,at,here,dots,x,w);
    else if (d->mode==JOURNEY_MAP) journeyPanel(g,at,here,x,w);
    else if (d->mode==LIST_FLAGS || d->mode==SET_FLAG) flagPanel(g,at,distance,x,w);
    else {
        bool bell = d->mode==BELL_ROUTE, erase = d->mode==ERASE_FLAG;
        MapFlag prior = bell ? (MapFlag){0} : g->p.flagsOnMap[d->slot];
        const char *name = bell ? "Brindlewick bell" : flagName(d->slot);
        char question[84], detail[256], read[448];
        if (bell) {
            snprintf(question,sizeof question,d->trial.found ? "%.0f m on foot" : "%.0f m direct",
                     d->trial.found ? d->distance : distance);
            snprintf(detail,sizeof detail,"Follow the compass home. Your four flags and your story stay in place. The white diamond shows where you are.");
        } else if (erase) {
            snprintf(question,sizeof question,"Take it down?");
            snprintf(detail,sizeof detail,"Remove the flag at %s? You keep all your discoveries.",
                     valleyName(prior.x,prior.z));
        } else {
            snprintf(question,sizeof question,"Replace this flag?");
            snprintf(detail,sizeof detail,"Your old spot at %s will be lost. Put the flag at %s?",
                     valleyName(prior.x,prior.z),valleyName(at.x,at.z));
        }
        drawText(x,94,1,GOLD,name,w);
        drawText(x,144,0,bell ? TEAL : RUST,question,w);
        dfPanelWrap(x,192,w,8,detail,CREAM);
        snprintf(read,sizeof read,"%s. %s %s",name,question,detail);
        chartReading(x,91,w,310,read);
        chartFooter(touchWidth(),bell ? "Guide me home" : erase ? "Remove" : "Replace",
                    bell ? "Cancel" : "Keep it");
    }
}

void dfPeoplePanel(const Game *g) {
    const Save *p = &g->p;
    static const int signs[] = {I_BELL,I_HAMMER,I_TEA,I_COIN,I_PAW,I_BOOK,I_MOON,I_SHIELD,I_BLOOM,I_COMPASS};
    int width = touchWidth(), right = width-39, count = townSize(p);
    int rows = dfPanelRows(306,6), pitch = 306/rows;
    int first = touchList(g->row,count,rows,g->row-rows/2);
    appleDisplay.list.pitch = pitch;
    dfPanelPaper(width);
    icon(29,27,32,I_PEOPLE,TEAL);
    drawText(75,24,1,GOLD,"People of Hearthvale",width-316);
    char title[80];
    int minute = localMinute(p);
    snprintf(title,sizeof title,"%d / %d     %02d:%02d",g->row+1,count,minute/60,minute%60);
    drawText(width-32-textWidth(title,0),28,0,MUTED,title,200);
    dfPanelDivider(width,77);
    for (int i=first; i<first+rows && i<count; ++i) {
        int id = residentAt(p,i), k = actorIndex(id);
        Site s = liveSite(g,id);
        const char *station = stationName(g,id);
        int y = 82+(i-first)*pitch, baseline = y+(pitch-24)/2;
        bool hot = i==g->row;
        int glyph = id==EDA ? I_HAMMER : id==JORY ? I_FISH : id==KIT ? I_LEAF :
                    id==BESS ? I_LAMP : (unsigned)id<COUNT(signs) ? signs[id] : I_PEOPLE;
        int split = width*44/100;
        touchBox(24,y+2,right-24,pitch-4,9,hot ? SELECTED : 0x1c3047,255);
        icon(37,baseline-2,28,glyph,hot ? GOLD : TEAL);
        drawText(79,baseline,0,hot ? GOLD : CREAM,s.name,split-90);
        drawText(split,baseline,0,g->folk[k].moving ? GOLD : TEAL,station,right-split-101);
        char range[32];
        snprintf(range,sizeof range,"%.0f m",dist(p->x-s.x,p->z-s.z));
        drawText(right-15-textWidth(range,0),baseline,0,CREAM,range,83);
        touchRegion(24,y,right-24,pitch,i,0,0);
        touchName(s.name);
        if (hot) {
            char detail[256];
            snprintf(detail,sizeof detail,"%s. %s. %s",s.name,station,range);
            chartReading(25,405,width-346,47,detail);
            drawText(34,416,0,TEAL,s.name,width-359);
        }
    }
    dfPanelTrack(right+10,84,rows*pitch-4,first,count,rows);
    dfPanelDivider(width,394);
    touchButton(width-306,402,151,61,"Find",A);
    touchButton(width-145,402,121,61,"Map",B);
}

void dfPlacesPanel(const Game *g) {
    const Save *p = &g->p;
    const PlaceList *list = &g->desk.stops;
    const char *tabs[] = {"Nearest","Road signs","Look closer","Read"};
    int width = touchWidth(), right = width-40;
    dfPanelPaper(width);
    drawText(24,26,1,GOLD,"Places",103);
    int tabWidth = (width-141)/PLACE_FILTERS;
    for (int i=0; i<PLACE_FILTERS; ++i) {
        int x = 127+i*tabWidth;
        bool on = i==list->filter;
        touchBox(x,15,tabWidth-6,61,10,on ? SELECTED : 0x22374d,255);
        drawText(-x-(tabWidth-6)/2,33,0,on ? GOLD : CREAM,tabs[i],tabWidth-16);
        touchCell(x,15,tabWidth-6,61,TOUCH_PLACE_FILTER,i,0);
        touchName(tabs[i]);
    }
    dfPanelDivider(width,82);
    touchButton(width-146,401,122,61,"Back",B);
    if (!list->count) {
        const char *help = list->filter==IN_BOOK ?
            "No notes yet. Use a nearby landmark to keep its story." :
            "Nothing missed. Places you reach without stopping to look will appear here.";
        icon(width/2-24,143,48,I_BOOK,TEAL);
        dfPanelWrap(65,219,width-130,4,help,CREAM);
        chartReading(65,218,width-130,110,help);
        return;
    }
    Point here = {p->x,p->z};
    int rows = dfPanelRows(244,5), pitch = 244/rows;
    int first = touchList(list->row,list->count,rows,list->row-rows/2);
    appleDisplay.list.pitch = pitch;
    for (int i=first; i<first+rows && i<list->count; ++i) {
        int id = list->id[i], y = 86+(i-first)*pitch, baseline = y+(pitch-24)/2;
        bool hot = i==list->row, read = seenPlace(p,id), visit = visitedPlace(p,id);
        const char *name = id==SIGN_BELL ? "Brindlewick bell" : onSign(p,id) ?
                           destinations[id+1].name : waymarks[id].name;
        int split = width*54/100;
        touchBox(24,y+2,right-24,pitch-4,9,hot ? SELECTED : 0x1c3047,255);
        if (visit) discoveryDot(51,baseline+12,read);
        else icon(38,baseline-1,26,I_COMPASS,TEAL);
        drawText(74,baseline,0,hot ? GOLD : CREAM,name,split-85);
        const char *status = id==SIGN_BELL ? "Home" : read ? "Read" : visit ? "Visited" : "Sign";
        drawText(split,baseline,0,read ? GOLD : visit ? CREAM : TEAL,status,right-split-151);
        Point at = signPoint(p,id);
        float d = dist(at.x-here.x,at.z-here.z);
        char range[40];
        snprintf(range,sizeof range,"%.0f m   %s",d,d<3 ? "Here" : bearing(here,at));
        drawText(right-15-textWidth(range,0),baseline,0,CREAM,range,130);
        touchCell(24,y,right-24,pitch,TOUCH_STOP,i,0);
        touchName(name);
        if (hot) {
            const char *clue = id==SIGN_BELL ? "Return to Brindlewick and the notice board." :
                               read ? waymarks[id].name : visit ? "Go back and tap Use to make a note." :
                               destinations[id+1].clue;
            char hint[384], detail[640];
            touchWording(clue,hint,sizeof hint);
            const char *area = valleyName(at.x,at.z);
            drawText(29,337,0,TEAL,area,width-68);
            drawText(29,364,0,CREAM,hint,width-68);
            snprintf(detail,sizeof detail,"%s. %s. %s. %s",name,range,area,hint);
            chartReading(26,334,width-60,56,detail);
        }
    }
    dfPanelTrack(right+10,88,pitch*rows-4,first,list->count,rows);
    dfPanelDivider(width,393);
    char pos[40];
    snprintf(pos,sizeof pos,"%d / %d",list->row+1,list->count);
    drawText(31,419,0,MUTED,pos,width-493);
    touchButton(width-457,401,176,61,"Follow + map",A);
    touchButton(width-273,401,119,61,"Follow",X);
}

// Main charts share the same command layout below the descriptive text.
// The chart itself keeps its authored projection and discovery state.
void dfMapButtons(const Game *g,bool regional,bool selected,bool route) {
    chartPair(390,281,224,regional ? "Village" : "Regions",X,"People",Y);
    chartPair(390,347,224,"Waypoints",SHOT,"Places",RIGHT);
    const char *goal = selected ? (regional ? "Guide me there" : "Mark this place") :
                       g->pin ? "Clear pin" : completed(&g->p,g->p.tracked) ? "Explore" : "Follow quest";
    int x = 25;
    if (route) {
        touchButton(x,414,146,61,"Show route",SPRINT);
        x += 153;
    }
    touchButton(x,414,363-x,61,goal,A);
    touchButton(371,414,122,61,"Journal",B);
    touchButton(501,414,114,61,"World",START);
}

void dfRegionCard(const Game *g,const char *name,const char *text,float range) {
    char body[512], detail[704];
    touchWording(text,body,sizeof body);
    int y = dfPanelWrap(391,64,218,2,name,GOLD);
    dfPanelWrap(391,y+5,218,(246-y-5)/25,body,CREAM);
    label(391,248,0,TEAL,"%.0f m from here",range);
    snprintf(detail,sizeof detail,"%s. %s %.0f m from here",name,body,range);
    chartReading(391,64,218,210,detail);
    dfMapButtons(g,true,true,false);
}

void dfRegionGuide(const Game *g,bool routed,bool sky,const char *sheet,int dest,Point at) {
    const Save *p = &g->p;
    char heading[320], detail[768];
    touchWording(routed ? mapGoal(g) : valleyName(p->x,p->z),heading,sizeof heading);
    int y = dfPanelWrap(391,65,218,2,heading,GOLD);
    if (sheet) {
        char jump[52];
        snprintf(jump,sizeof jump,"See %s",sheet);
        touchBox(391,120,218,61,9,0x274558,245);
        drawText(-500,138,0,TEAL,jump,199);
        touchCell(391,120,218,61,TOUCH_SHEET,dest,0);
        touchName(jump);
        const char *name = valleyName(at.x,at.z);
        float distance = dist(at.x-p->x,at.z-p->z);
        dfPanelWrap(391,190,218,2,name,CREAM);
        label(391,244,0,MUTED,"%.0f m direct",distance);
        snprintf(detail,sizeof detail,"%s. %s. %.0f m direct",heading,name,distance);
    } else {
        const char *info = sky ?
            "Gold wings mark the sailback perches. Open Village and choose the high or low perch." :
            p->garland>=VOWS_ALIGHT ? (roadOpen(p) ?
                "Pink dots show the wedding post. Green dots show the towpath. Look for Mallow's flower." :
                "Pink dots show the wedding post. Mallow's flower visits each stop every six hours.") :
            roadOpen(p) ? "Green dots trace the towpath past the Toll House, farm and mill." :
            "The white arrow shows your position. Gold dots mark your route. Open Waypoints to find the bell.";
        dfPanelWrap(391,y+7,218,(273-y-7)/25,info,CREAM);
        snprintf(detail,sizeof detail,"%s. %s",heading,info);
    }
    chartReading(391,65,218,sheet ? 50 : 207,detail);
    dfMapButtons(g,true,false,routed);
}

typedef int (*Coordinate)(float);

// The same landmark and live-site order used by mapRows, with one
// enumeration per draw even in a busy village. Stops off the edge of
// this sheet are still available by name in the local index.
static void localEntry(int row,const char *name,Site site,Coordinate x,Coordinate y) {
    if (!x) {
        if (appleDisplay.nearby.count>=COUNT(appleDisplay.nearby.points)) return;
        TouchRegion *r = &appleDisplay.nearby.points[appleDisplay.nearby.count++];
        *r = (TouchRegion){.target=TOUCH_MARK,.value=row};
        snprintf(r->name,sizeof r->name,"%s",name);
        return;
    }
    int u=x(site.x), v=y(site.z);
    if (u<31 || v<66 || u>=366 || v>=405) return;
    touchMapCell(u,v,TOUCH_MARK,row);
    touchName(name);
}

void dfLocalPoints(const Game *g,Coordinate x,Coordinate y) {
    const Save *p=&g->p;
    int row=1;
    if (outside(p->area) || p->area==HOME || p->area==INN) {
        for (int i=0; i<nlandmarks; ++i) {
            if (!visibleMark(p,i)) continue;
            const Landmark *l=landmarks+i;
            localEntry(row++,l->name,liveSite(g,l->site),x,y);
        }
    }
    short ids[SPOTS_MAX];
    int count=spotList(g,ids);
    for (int i=0; i<count; ++i) {
        Site s=liveSite(g,ids[i]);
        localEntry(row++,s.name,s,x,y);
    }
}

void dfLocalIndex(Game *g) {
    appleDisplay.nearby.count=0;
    appleDisplay.nearby.directory=true;
    appleDisplay.nearby.current=g->row;
    int half=touchNearbyRows()/2;
    appleDisplay.nearby.first=g->row>half ? g->row-half : 0;
    localEntry(0,"Overview",(Site){0},NULL,NULL);
    dfLocalPoints(g,NULL,NULL);
}

void dfLocalActions(const Game *g,bool selected) {
    bool plan=ownMap(g->p.area);
    if (g->far.look) {
        touchButton(21,413,62,61,"<",L);
        touchName("Previous area");
        touchButton(90,413,118,61,"World",B);
        touchChoiceButton(215,413,125,61,"Stops",TOUCH_SITE_LIST,0,0);
        touchButton(347,413,203,61,selected ? "Pin this spot" : "Choose area",A);
        touchButton(557,413,62,61,">",R);
        touchName("Next area");
        return;
    }
    const char *action=selected ? "Take me there" : g->pin ? "Clear pin" :
                       plan ? "Play" : completed(&g->p,g->p.tracked) ? "Explore" : "Follow quest";
    touchButton(22,413,125,61,"Journal",B);
    if (g->p.area==TRAINING) {
        touchButton(154,413,156,61,"World",START);
        touchButton(317,413,301,61,g->pin ? "Clear pin" : "Continue",A);
    } else {
        touchButton(154,413,111,61,"World",START);
        touchChoiceButton(272,413,128,61,"Stops",TOUCH_SITE_LIST,0,0);
        touchButton(407,413,211,61,action,A);
    }
}

void dfSpotNote(const Game *g,int site,int left,int top,const char *title,const char *kind,bool danger) {
    int w=605-left;
    int y=dfPanelWrap(left,top,w,3,title,danger ? RUST : GOLD)+10;
    if (*kind) y=dfPanelWrap(left,y,w,3,kind,wayTo(site)>=0 || danger ? TEAL : CREAM)+10;
    char distance[64]={0}, note[384];
    if (!g->far.look) {
        Site s=liveSite(g,site);
        snprintf(distance,sizeof distance,"%.0f m from here",dist(s.x-g->p.x,s.z-g->p.z));
        drawText(left,y,0,CREAM,distance,w);
    }
    int total=mapRows(g)-1;
    label(left,337,0,MUTED,"%d of %d",g->row,total);
    drawText(left,368,0,TEAL,"Tap Stops to browse",w);
    snprintf(note,sizeof note,"%s. %s %s. %d of %d",title,kind,distance,g->row,total);
    chartReading(left,top,w,398-top,note);
    dfLocalActions(g,true);
}
