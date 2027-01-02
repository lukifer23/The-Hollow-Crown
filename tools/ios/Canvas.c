// Export the tables linked into this iOS build. No card, game instance,
// renderer, device connection or personal names are needed.
#include "game.h"
#include "conversations.h"
#include "fieldcraft.h"
#include "trove.h"
#include "together.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void row(const char *group,int id,const char *title,int area,const char *fmt,...) {
    if (!title || !*title || strpbrk(title,"\t\r\n") || area < -1 || area>=AREAS) {
        fprintf(stderr,"Invalid %s %d at area %d\n",group,id,area);
        exit(2);
    }
    printf("%s\t%d\t%s\t%d\t",group,id,title,area);
    va_list args;
    va_start(args,fmt);
    vprintf(fmt,args);
    va_end(args);
    putchar('\n');
}

static void geography(void) {
    connectRoads();
    for (int i=0;i<AREAS;i++) {
        const Place *p=places+i;
        row("area",i,p->name,i,"%s",outside(i) ? "landscape" : i==KITE_SEA ? "flight" :
            openAir(i) ? "open-air" : p->underground ? "interior (underground flag)" : "interior");
    }
    for (int i=0;i<SITES;i++) {
        const Site *s=sites+i;
        row("site",i,s->name,s->area,"%.2f %.2f",s->x,s->z);
        const Gate *g=gateAt(i);
        if (g) row("gate",i,s->name,s->area,"site/%d",g->other);
        const char *name=speakerName(i);
        if (*name) row("speaker",i,name,s->area,"site/%d",i);
    }
    for (int i=0;i<nlandmarks;i++) {
        const Landmark *p=landmarks+i;
        row("landmark",i,p->name,sites[p->site].area,"site/%d",p->site);
    }
    for (int i=0;i<ntrails;i++) {
        const Trail *p=trails+i;
        row("trail",i,places[p->area].name,p->area,"%.2f %.2f to %.2f %.2f",
            p->points[0].x,p->points[0].z,p->points[p->n-1].x,p->points[p->n-1].z);
    }
    for (int i=0;i<nhouses+nMarchHouses;i++) {
        bool march=i>=nhouses;
        int k=march ? i-nhouses : i;
        const House *h=march ? marchHouses+k : houses+k;
        row(march ? "march-house" : "house",k,places[march ? MARCH : FIELD].name,
            march ? MARCH : FIELD,"%.2f %.2f",h->x,h->z);
    }
    for (int i=0;i<NMARKS;i++) {
        const Waymark *w=waymarks+i;
        row("waymark",i,w->name,FIELD,"decoration/%d %.2f %.2f",w->kind,w->x,w->z);
    }
    for (int i=0;i<nsigns;i++)
        row("sign",signs[i].key,signs[i].name,FIELD,"%.2f %.2f",signs[i].x,signs[i].z);
    for (int i=0;i<nlanes;i++) {
        const Track *t=lanes+i;
        row("lane",i,t->name,FIELD,"%.2f %.2f to %.2f %.2f",
            t->path[0].x,t->path[0].z,t->path[t->count-1].x,t->path[t->count-1].z);
    }
    for (int i=0;i<nWorks;i++)
        row("watch",i,"Watch stonework",FIELD,"structure/%d %.2f %.2f",
            watchWorks[i].kind,watchWorks[i].x,watchWorks[i].z);
    for (int i=0;i<nTideHouses;i++)
        row("tide-house",i,"Tide house",FIELD,"%.2f %.2f",tideHouses[i].x,tideHouses[i].z);
    for (int i=0;i<LAKE_HOUSES;i++)
        row("lake-house",i,sites[LAKE_SIGN+i].name,OSIER_TOWN,"%.2f %.2f",lakeHouses[i].x,lakeHouses[i].z);
    for (int i=0;i<PERCHES;i++) {
        const SkyPoint p=perches[i].sky;
        row("perch",i,perches[i].name,KITE_SEA,"%.2f %.2f %.2f",p.x,p.y,p.z);
    }
}

static void inhabitants(void) {
    for (int i=0;i<RESIDENTS;i++) {
        int s=actorSite(i);
        row("resident",s,sites[s].name,sites[s].area,"site/%d",s);
    }
    for (int i=0;i<FOLK_PAGES;i++) {
        const FolkPage *p=everybody+i;
        const Site *s=sites+p->site;
        const char *name=folio[LEAF_FOLK+i].name;
        if (p->judge>=0) row("folk",i,name,s->area,"site/%d judge %d",p->site,p->judge);
        else row("folk",i,name,s->area,"site/%d%s",p->site,p->pet ? " pet" : "");
    }
    // These six share the household story and the same adoption action,
    // but each has a distinct hiding place, model and visit to the cottage.
    for (int i=0;i<KITTENS;i++)
        row("kitten",i,kittenNames[i],sites[KITTEN+i].area,"site/%d",KITTEN+i);
    const char *const animals[]={"stellum","claude","sasha"};
    _Static_assert(COUNT(animals)*TRICKS_EACH == ALL_TRICKS, "Index every trained pet");
    for (int i=0;i<ALL_TRICKS;i++)
        row("trick",i,petTricks[i].name,-1,"%s/%d",animals[i/TRICKS_EACH],petTricks[i].mood);
    for (int i=0;i<OUTINGS;i++) row("outing",i,spied[i].name,outings[i].area,"site/%d",spied[i].near);
    for (int i=0;i<3;i++)
        row("borrower",i,potName(i),FIELD,"story/%d waymark/%d",Q_POTS,HALF_HULL);
    for (int i=0;i<KINDS;i++) row("wildlife",i,kinds[i].name,kinds[i].area,"%s",kinds[i].habitat);
    for (int i=0;i<denCount;i++) {
        const Habitat *p=habitat+i;
        row("habitat",i,kinds[p->kind].name,p->area,"wildlife/%d %.2f %.2f",p->kind,p->den.x,p->den.z);
    }
    for (int i=0;i<SPECIES;i++) {
        const Species *s=species+i;
        row("species",i,"Creature",-1,
            "speed %.2f radius %.2f reach %.2f windup %d recovery %d%s%s%s%s%s",
            s->speed,s->radius,s->reach,s->windup,s->rest,
            is(i,TALL) ? " tall" : "", is(i,ROOTED) ? " rooted" : "",
            is(i,LEADER) ? " leader" : "", is(i,CHARGER) ? " charger" : "",
            is(i,RAMMER) ? " rammer" : "");
    }
    for (int i=0;i<ENCOUNTERS;i++) {
        const Encounter *e=encounters+i;
        row("foe",i,e->name,e->area,"species/%d %.2f %.2f%s",e->kind,e->x,e->z,
            is(e->kind,LEADER) ? " leader" : "");
    }
}

static void equipment(void) {
    for (int i=0;i<COUNT(gear);i++) row("weapon",gear[i].id,gear[i].name,-1,"damage %d",gear[i].damage);
    for (int i=0;i<ARMS;i++) row("arm",i,armTrails[i].name,-1,"steps %d",ARM_STEPS);
    for (int i=0;i<ODDITIES;i++) row("oddity",i,oddities[i].name,-1,"%s","");
    for (int i=0;i<noutfits;i++) {
        const Outfit *o=outfits+i;
        row("outfit",o->id,o->name,-1,"%s",o->benefit);
    }
    for (int i=0;i<ngoods;i++) row("item",goods[i].id,goods[i].name,-1,"%s","");
    for (int i=0;i<FORMS;i++) {
        const Technique *t=forms+i;
        row("form",i,t->name,-1,"weapon/%d duration %d contact %d through %d",
            formWeapon(i),t->duration,t->contact,t->through);
    }
    for (int i=0;i<SKILL_COUNT;i++) {
        row("discipline",i,disciplines[i].name,-1,"%s","");
        row("mark",marks[i].id,marks[i].name,-1,"discipline/%d",i);
    }
    for (int i=0;i<FIELD_STYLES;i++) row("style",i,fieldStyles[i].name,-1,"discipline/%d",fieldStyles[i].skill);
}

static void activities(void) {
    for (int i=0;i<SPOTS;i++) {
        const FishingSpot *p=fishingSpots+i;
        row("fishing-spot",i,sites[p->site].name,p->area,"site/%d %.2f %.2f",p->site,p->x,p->z);
    }
    for (int i=0;i<FISH_KINDS;i++)
        row("fish",i,fishes[i].name,-1,"water/%d bite/%d",fishes[i].water,fishes[i].when);
    for (int i=1;i<=CROPS;i++) row("crop",i,crops[i].name,-1,"%d nights",crops[i].nights);
    for (int i=1;i<=DISHES;i++) row("dish",i,dishes[i].name,-1,"%d coins",dishes[i].coins);
    for (int i=0;i<CURIOS;i++) row("curio",i,curios[i].name,-1,"%s","");
    for (int i=0;i<SPOORS;i++) row("spoor",i,spoorBook[i].name,-1,"%s",spoorBook[i].gift);
    for (int i=0;i<BENCH_JOBS;i++) row("bench",i,benchJobs[i].name,-1,"%d coins",benchJobs[i].coins);
    for (int i=0;i<COTTAGE_WORKS;i++) row("improvement",i,cottageWorks[i].name,HOME,"%d coins",cottageWorks[i].price);
    for (int i=0;i<FINERY_COUNT;i++) row("finery",i,finery[i].name,-1,"wear/%d",finery[i].place);
    for (int i=0;i<TRADES_OPEN;i++) row("counter",i,counters[i].title,-1,"%s",counters[i].keeper);
    for (int i=0;i<INSTRUMENTS;i++) row("instrument",i,instrumentNames[i],-1,"%s","");
    for (int i=0;i<TUNE_KINDS;i++)
        row("lesson",i,bandTunes[i].name,sites[bandTunes[i].teacher].area,"site/%d",bandTunes[i].teacher);
    for (int i=0;i<BOATS;i++) row("pupil",i,classRoll[i].name,-1,"%s","");
    for (int i=0;i<ROADS;i++) row("night-road",i,nightRoads[i].name,-1,"%d posts",nightRoads[i].posts);
    for (int i=0;i<HOLLOWS;i++) {
        const Nuisance *n=nuisances+i;
        row("nuisance",i,n->name,n->area,"trail from area/%d",n->land);
    }
    for (int i=0;i<DIVE_GOALS;i++)
        row("dive",i,diveGoals[i].name,-1,"%.2f %.2f depth %.2f",diveGoals[i].x,diveGoals[i].z,diveGoals[i].depth);
}

int main(void) {
    geography();
    inhabitants();
    equipment();
    activities();
    for (int i=0;i<SHOP_COUNT;i++) row("stall",i,stalls[i].title,-1,"%s",stalls[i].verb);
    for (int i=0;i<QUEST_COUNT;i++) row("story",i,questTitle(i),-1,"%s","");
    for (int i=NO_JOB+1;i<JOB_END;i++) row("job",i,jobAt(i)->title,-1,"%s",jobAt(i)->client);
    for (int i=0;i<SKIES;i++) row("sky",i,skyNames[i],-1,"%s","");
    for (int i=0;i<THEMES;i++) row("music",i,tuneNames[i],-1,"%s","");
    printf("counts\t%d\t%d\t%d\n",BUTTON_PAGE+1,SPECIES,BAND_NOTE);
    return ferror(stdout)!=0;
}
