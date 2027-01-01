#include "DFStride.h"
#include "render.h"

// Track the marks left by each boot in the world, even on ticks that are
// never drawn. A second display sample must never advance either leg.
typedef struct {
    GroundStep shoe[2];
    float x,z,yaw,height,floor;
    int area,slot,tick,air,lead,movingTicks;
    float flight,bank,effort,turn,trail;
    DFTravelCloth cloth,velocity;
    bool known,support[2],released[2],moving;
} Walker;
static Walker now,prior;

static float mix(float a,float b,float u) { return a+(b-a)*u; }
static float ease(float t) {
    t=clamp(t,0,1);
    return t*t*(3-2*t);
}

static GroundStep worldStep(GroundStep s,float x,float z,float yaw) {
    float c=cosf(yaw),b=sinf(yaw),side=s.x,fore=s.z;
    s.x=x+c*side+b*fore;
    s.z=z+c*fore-b*side;
    s.toe+=yaw;
    return s;
}
static GroundStep localStep(GroundStep s,float x,float z,float yaw) {
    float c=cosf(yaw),b=sinf(yaw),side=s.x-x,fore=s.z-z;
    s.x=c*side-b*fore;
    s.z=c*fore+b*side;
    s.toe=remainderf(s.toe-yaw,2*PI);
    return s;
}

// The contact point moves backward past the hips at the speed of travel.
// On a fast run the heel comes up early and both boots leave the ground.
// A slow walk keeps both soles down during the handoff between legs.
static GroundStep stepAt(const Game *g,int sign,float strength,float run,float clock,bool *ground) {
    float angle=remainderf(g->gait.heading-now.yaw,2*PI);
    float side=sinf(angle),forward=cosf(angle),across=fabsf(side);
    float speed=g->gait.speed;
    WalkCycle cycle=walkCycle(speed,g->stride,side,forward);
    float t=clock/(2*PI)+(sign<0 ? .5f : 0);
    t-=floorf(t);
    float support=fminf(cycle.support,(.565f+.056f*run)/
                        fmaxf(.05f,cycle.distance*(1+.9f*across)));
    // At a guarded shuffle the inside foot gathers while the
    // outside foot takes the weight. Keep the knees apart and
    // transfer the load before lifting the trailing sole.
    float shuffle=across*across*(1-ease((speed-2.36f)/.8f));
    float stable=fminf(.51f,.394f/fmaxf(cycle.distance,.05f));
    support=mix(support,fmaxf(support,stable),shuffle);
    float span=support*cycle.distance;
    float lead=mix(.437f-.115f*run,.5f,shuffle)*span;
    float start=lead-span;
    float x=sign*(.163f-.046f*strength+.5f*span*across-.048f*shuffle);
    float z=sign*(-.049f*(1-strength)-across*.071f*strength);
    float toe=sign*.138f*(1-strength)+side*.252f*strength+sign*.054f*across*strength;
    float push=.46f+.125f*run,reach=-.158f+.083f*run;
    float sweep,lift=0,heel;
    *ground=t<=support;
    if (*ground) {
        float u=t/support;
        sweep=lead-cycle.distance*t;
        heel=reach*(1-ease(u*3.5f))+push*ease((u-.58f)/.42f);
    } else {
        float u=(t-support)/(1-support),wave=sinf(PI*u);
        // Brake the advancing boot before the next strike. The ankle
        // follows through behind the body as the heel folds up.
        float follow=(.049f+.146f*run)*strength*(1-.77f*shuffle);
        sweep=start+span*ease(u)-follow*sinf(2*PI*u);
        float high=.685f+.41f*run;
        heel=push+(high-push)*ease(u/.235f)
            -(high-reach)*ease((u-.235f)/.546f);
        lift=wave*((.028f+.047f*run)+wave*(.053f+.107f*run+
                 (.083f+.231f*run)*fmaxf(0,1-2*u)));
        lift*=sqrtf(strength)*(1-.34f*across);
    }
    float bias=strength*(1-across)*forward;
    return (GroundStep){x+side*sweep,z+forward*sweep,lift,
                        heel*strength*(.14f+.86f*forward),toe+bias*sign*.018f};
}

// Ease into the tuck from the actual takeoff, then reach for the step
// the game clock will resume on. Keep the supporting leg further back.
static GroundStep jumpStep(const Game *g,int k,GroundStep ground,GroundStep last) {
    float tuck=ease(now.air/9.f),lower=ease(-g->vy/5.36f);
    bool lead=k==now.lead;
    float height=lead ? .198f : .069f;
    float rear=lead ? .201f : -.241f;
    GroundStep s={k ? .141f : -.141f,rear,height,lead ? .185f : .72f,k ? .094f : -.11f};
    float *a[]={&s.x,&s.z,&s.lift,&s.heel,&s.toe};
    const float from[]={last.x,last.z,last.lift,last.heel,last.toe};
    const float to[]={ground.x,ground.z,ground.lift,ground.heel,ground.toe};
    for (int i=0;i<COUNT(a);i++) *a[i]=mix(from[i],mix(*a[i],to[i],lower),tuck);
    return s;
}

static GroundStep followStep(GroundStep last,GroundStep mark,GroundStep goal,float speed,
                             bool *ground,bool supporting,bool fastTurn,int sign) {
    float dx=goal.x-last.x,dz=goal.z-last.z;
    float gap=hypotf(dx,dz);
    float limit=.035f+.018f*speed;
    bool lock=*ground && supporting;
    bool hold=lock && mark.x*sign>.059f && fabsf(mark.x)<.584f && fabsf(mark.z)<.411f &&
              hypotf(goal.x-mark.x,goal.z-mark.z)<(fastTurn ? .24f : .114f) &&
              fabsf(mark.toe-goal.toe)<.67f;
    if (hold) {
        goal.x=mark.x;
        goal.z=mark.z;
        goal.toe=mark.toe;
    } else {
        if (gap>limit) {
            goal.x=last.x+dx*(limit/gap);
            goal.z=last.z+dz*(limit/gap);
            goal.lift=fmaxf(goal.lift,fminf(.091f,.34f*(gap-limit)));
        }
        if (lock && hypotf(goal.x-mark.x,goal.z-mark.z)>.002f)
            goal.lift=fmaxf(goal.lift,.038f);
    }
    float launch=now.moving ? ease(now.movingTicks/5.f) : .58f;
    float rise=(.024f+.006f*speed)*(.38f+.62f*launch);
    goal.lift=last.lift+clamp(goal.lift-last.lift,now.moving ? -rise : -.034f,rise);
    float swing=.068f+(.064f+.105f*ease((speed-1.6f)/4))*launch;
    goal.heel=last.heel+clamp(goal.heel-last.heel,-swing,swing);
    // Raising the heel and lifting the sole both flex the knee.
    // Share one allowance between them on an abrupt change of pace.
    float fold=goal.lift-last.lift+.21f*(goal.heel-last.heel);
    float limitY=.023f+.011f*speed;
    // Gathering the wide foot into a backstep already folds the
    // knee. Spend less of that bend on raising the heel as well.
    float wide=sign*last.x-.12f;
    if (wide>.21f && fold>0)
        limitY=fmaxf(.014f,limitY-fmaxf(0,sign*(last.x-goal.x))*ease((wide-.21f)/.19f)*.68f);
    if (fabsf(fold)>limitY) {
        float t=limitY/fabsf(fold);
        goal.lift=mix(last.lift,goal.lift,t);
        goal.heel=mix(last.heel,goal.heel,t);
    }
    if (!hold) goal.toe=last.toe+clamp(goal.toe-last.toe,-.16f,.16f);
    *ground=*ground && goal.lift<.0001f;
    return goal;
}

// Follow-through is in local angles. Advance each spring once on the
// fixed clock. The cap limits a single impulse as well as repeated input.
static float followAngle(float previous,float speed,float goal,float stiffness,float drag,
                    float limit,float *next) {
    *next=clamp(drag*speed+stiffness*(goal-previous),-limit,limit);
    return previous+*next;
}
static Point swing(Point from,Point speed,Point goal,float spring,float drag,float limit,Point *next) {
    return (Point){followAngle(from.x,speed.x,goal.x,spring,drag,limit,&next->x),
                   followAngle(from.z,speed.z,goal.z,spring,drag,limit,&next->z)};
}
static Point sampleSwing(Point a,Point b,float t) {
    return (Point){mix(a.x,b.x,t),mix(a.z,b.z,t)};
}
static void followTravel(const Game *g,bool linked) {
    const DFTravelCloth *last=&prior.cloth,*speed=&prior.velocity;
    DFTravelCloth *pos=&now.cloth,*v=&now.velocity;
    float drive=clamp(g->gait.speed/6.6f,0,1);
    float spin=linked ? clamp(remainderf(now.yaw-prior.yaw,2*PI)*5.f,-1,1) : 0;
    float airflow=now.air ? clamp(.63f-.095f*g->vy,.3f,1) : 0;
    float foot=now.effort*cosf(g->walk-.184f);
    float bob=now.effort*sinf(2*g->walk-.63f);
    float drag=clamp(g->gait.swish.x,-1,1);
    float wind=clamp(g->gait.swish.z,0,1);
    // The upper fold takes the wind first. The heavier edge responds
    // to the moving fold, keeping some of its speed on a sudden stop.
    Point cape={.107f*drag+.10f*spin+.042f*foot,
                .20f*drive+.143f*wind+.039f*bob+.25f*airflow};
    pos->cape=linked ? swing(last->cape,speed->cape,cape,.14f,.57f,.042f,&v->cape) : cape;
    Point hem={.91f*pos->cape.x+.071f*foot+.05f*drag,
               .36f*pos->cape.z+.052f*bob-.055f*airflow};
    pos->hem=linked ? swing(last->hem,speed->hem,hem,.092f,.66f,.044f,&v->hem) : hem;
    // The hair tie follows the head immediately. Let the tuft bend
    // behind it, then carry the ends on through the change of direction.
    Point bend={-.124f*foot+.167f*spin-.145f*drag,
                .147f*drive+.114f*wind+.048f*bob+.125f*airflow};
    pos->tuft=linked ? swing(last->tuft,speed->tuft,bend,.155f,.54f,.055f,&v->tuft) : bend;
    Point tips={.62f*pos->tuft.x-.042f*foot,.56f*pos->tuft.z+.051f*bob};
    pos->ends=linked ? swing(last->ends,speed->ends,tips,.079f,.672f,.045f,&v->ends) : tips;
}

float dfStrideAdvance(const Game *g) {
    if (!g || g->page!=PLAY || g->p.riding || g->cart.active || g->line.active ||
        g->sitting || g->dodge || g->gait.gliding) {
        now.known=false;
        return g ? g->face : 0;
    }
    bool same=now.known && g->p.area==now.area && g->slot==now.slot &&
              hypotf(g->p.x-now.x,g->p.z-now.z)<.6f;
    if (same && g->poseTime==now.tick) return now.yaw;
    bool linked=same && g->poseTime==now.tick+1;
    prior=now;
    now=(Walker){.known=true,.slot=g->slot,.area=g->p.area,.tick=g->poseTime,
                 .x=g->p.x,.z=g->p.z,.yaw=g->face,.moving=g->moving};
    // A stick reversal changes direction immediately. Let the hips
    // follow the turn in steps instead of dragging both boots and the
    // whole length of a blade around together. No lag in a timed strike.
    if (linked && !g->attack && !g->opt.firstPerson) {
        float delta=remainderf(g->face-prior.yaw,2*PI);
        float rate=g->shield ? .36f : .226f;
        float step=clamp(delta*(.54f+.46f*(1-ease(fabsf(delta)/.28f))),-rate,rate);
        now.yaw=g->face-clamp(delta-step,-1.08f,1.08f);
    }
    now.movingTicks=g->moving ? (linked && prior.movingTicks<10 ? prior.movingTicks+1 : 10) : 0;
    float floor=renderedFloor(now.area,now.x,now.z);
    now.floor=linked && fabsf(floor-prior.floor)<.18f ? mix(prior.floor,floor,.37f) : floor;
    float strength=clamp(g->stride*2.76f,0,1);
    float speed=g->gait.speed,run=ease((speed-1.55f)/4.35f);
    bool turning=linked && fabsf(remainderf(now.yaw-prior.yaw,2*PI))>.087f;
    if (g->y>0) {
        now.air=linked && prior.air<20 ? prior.air+1 : 20;
        now.lead=!linked ? sinf(g->walk)<0 : prior.air ? prior.lead :
                 prior.shoe[1].lift>=prior.shoe[0].lift;
        now.flight=ease(now.air/9.f)*(1-ease(-g->vy/5.36f));
    }
    float side=sinf(g->gait.heading-now.yaw)*strength;
    // Sideways momentum crosses the chest before it reaches the
    // elbows. Avoid an instant full tilt on a left/right reversal.
    now.bank=linked ? mix(prior.bank,side,.28f) : side;
    now.effort=linked ? mix(prior.effort,g->stride,.38f) : g->stride;
    float steady=ease(g->gait.trail);
    now.trail=steady;
    if (linked && !g->attack) {
        float spin=clamp(remainderf(now.yaw-prior.yaw,2*PI)/.226f,-1,1);
        now.turn=mix(prior.turn,spin,.238f);
        now.trail=prior.trail+clamp(.31f*(steady-prior.trail),-.081f,.081f);
    }
    float transfer=cosf(2*g->walk-(.55f-.34f*run)*2*PI);
    float high=.781f+strength*(-.032f-.015f*run+(.017f-.049f*run)*transfer);
    high-=.032f*side*side;
    if (now.air) high=mix(high,.785f,now.flight);
    if (!g->moving && !now.air) high=.781f;
    now.height=linked ? mix(prior.height,high,.54f) : high;

    for (int k=0;k<2;k++) {
        int sign=k ? 1 : -1;
        bool ground;
        GroundStep step=stepAt(g,sign,strength,run,g->walk,&ground);
        // Step into guard with the same boot that will bear weight
        // when the stick moves again. A change of grip or movement
        // cannot instantly remove a pose offset from a planted sole.
        if (!g->moving && !now.air) {
            step=sign<0 && g->shield ? (GroundStep){-.265f,.263f,0,0,-.311f} :
                                      (GroundStep){sign*.163f,-sign*.049f,0,0,sign*.138f};
            ground=true;
        }
        bool due=ground;
        GroundStep last=linked ? localStep(prior.shoe[k],prior.x,prior.z,prior.yaw) : step;
        if (now.air) {
            step=jumpStep(g,k,step,last);
            ground=false;
        } else if (linked) {
            GroundStep from=localStep(prior.shoe[k],now.x,now.z,now.yaw);
            if (!g->moving) {
                // Set one boot down before lifting the other into a
                // resting stance. A release never moves the game root.
                bool bearing=prior.support[k] || last.lift<prior.shoe[1-k].lift ||
                             (k==0 && last.lift==prior.shoe[1-k].lift);
                if (bearing && !prior.support[1-k]) {
                    step=last;
                    // The back boot is often still pushing through
                    // its toe. Flattening it here would pull the whole
                    // pelvis down to the heel as the runner stops.
                    step.lift=0;
                    step.heel=fmaxf(0,last.heel)*ease((-last.z-.126f)/.24f);
                } else {
                    float gap=hypotf(step.x-last.x,step.z-last.z);
                    if (gap>.001f) step.lift=fminf(.045f,gap*.31f);
                }
                ground=true;
                step=followStep(last,from,step,0,&ground,false,false,sign);
            } else {
                step=followStep(last,from,step,speed,&ground,prior.support[k],turning,sign);
                // An early push-off in a pivot must be a real step.
                // Keep lifting through the next tick even when the
                // old contact clock still requests the same stance.
                if (prior.released[k]) {
                    step.lift=fmaxf(step.lift,.025f);
                    ground=false;
                }
                // A pivot can put the swinging toe back beneath the
                // hips early. Catch it on its way down, never midair.
                if (turning && step.lift<.012f && last.lift>step.lift &&
                    step.heel>0 && !prior.released[k]) {
                    step.lift=0;
                    ground=true;
                }
                now.released[k]=due && prior.support[k] && !ground;
            }
        }
        now.support[k]=ground;
        now.shoe[k]=worldStep(step,now.x,now.z,now.yaw);
    }
    // If a slow change of direction sends both feet after new
    // marks, keep the last supporting boot down while within reach.
    // A running stride and an actual jump still have a flight phase.
    bool shuffle=speed<=2.42f && g->shield;
    if (linked && !now.air && !prior.air && !now.support[0] && !now.support[1] &&
        g->moving && (shuffle || turning)) {
        for (int k=0;k<2;k++) if (prior.support[k]) {
            GroundStep at=localStep(prior.shoe[k],now.x,now.z,now.yaw);
            int sign=k ? 1 : -1;
            float reach=shuffle ? .39f : .275f;
            if (sign*at.x<.056f || fabsf(at.toe)>.68f || hypotf(at.x-.12f*sign,at.z)>reach) continue;
            if (!shuffle && at.heel<=0) continue;
            now.shoe[k]=prior.shoe[k];
            now.support[k]=true;
            now.released[k]=false;
            break;
        }
    }
    followTravel(g,linked);
    if (!linked) prior=now;
    return now.yaw;
}

// Footprints and scuffs are emitted at fixed ticks. The current
// display fraction may still belong to the previous picture.
bool dfStrideContact(const Game *g,int k,GroundStep *foot) {
    if (!now.known || now.area!=g->p.area || now.slot!=g->slot || now.tick!=g->poseTime ||
        now.x!=g->p.x || now.z!=g->p.z || k<0 || k>1) return false;
    *foot=now.shoe[k];
    return true;
}

bool dfStrideSample(const Game *g,float yaw,DFWalkPose *out) {
    if (!now.known || g->page!=PLAY || g->p.area!=now.area || g->slot!=now.slot ||
        g->poseTime!=now.tick || hypotf(g->p.x-now.x,g->p.z-now.z)>.6f) return false;
    float t=appleDisplay.poseBack;
    out->area=now.area;
    out->bank=mix(now.bank,prior.bank,t);
    out->effort=mix(now.effort,prior.effort,t);
    out->turn=mix(now.turn,prior.turn,t);
    out->trail=mix(now.trail,prior.trail,t);
    out->flight=mix(now.flight,prior.flight,t);
    out->cloth=(DFTravelCloth){sampleSwing(now.cloth.cape,prior.cloth.cape,t),
        sampleSwing(now.cloth.hem,prior.cloth.hem,t),
        sampleSwing(now.cloth.tuft,prior.cloth.tuft,t),
        sampleSwing(now.cloth.ends,prior.cloth.ends,t)};
    out->floor=mix(now.floor,prior.floor,t);
    out->height=mix(now.height,prior.height,t);
    for (int k=0;k<2;k++) {
        GroundStep a=now.shoe[k],b=prior.shoe[k];
        GroundStep step={mix(a.x,b.x,t),mix(a.z,b.z,t),mix(a.lift,b.lift,t),mix(a.heel,b.heel,t),
                         a.toe+remainderf(b.toe-a.toe,2*PI)*t};
        out->shoe[k]=localStep(step,g->p.x,g->p.z,yaw);
    }
    return true;
}

static float shortest(float a,float b) {
    return remainderf(b-a,2*PI);
}

// Turn with one boot flat. Choose a landing mark at push-off. Keep it
// even if the traveler doubles back before the foot has come down.
void dfPivotAdvance(DFPivot *feet,float face,float spin,float goal) {
    DFPivotPose *p=&feet->to;
    if (!p->active) {
        *p=(DFPivotPose){.active=true,.body=face,.heading={face,face}};
        feet->from=*p;
        return;
    }
    feet->from=*p;
    p->body=face;
    if (!feet->ticks) {
        float left=shortest(p->heading[0],face),right=shortest(p->heading[1],face);
        int k=fabsf(fabsf(left)-fabsf(right))<.02f ? spin>0 : fabsf(right)>fabsf(left);
        float drift=k ? right : left;
        if (fabsf(drift)<.10f) return;
        float ahead=shortest(face,goal);
        int ticks=15-(int)clamp(1.55f*fabsf(spin),0,6);
        float extra=clamp(spin*DT*(ticks+2),fminf(ahead,0),fmaxf(ahead,0));
        feet->lead=k;
        feet->start=p->heading[k];
        feet->arc=drift+extra;
        feet->age=0;
        feet->ticks=ticks;
    }
    int k=feet->lead;
    float t=(float)++feet->age/feet->ticks;
    float arc=sinf(PI*t);
    p->heading[k]=remainderf(feet->start+feet->arc*ease(t),2*PI);
    p->lift[k]=arc*arc*clamp(.013f+.076f*fabsf(feet->arc),.021f,.073f);
    if (feet->age>=feet->ticks) {
        p->lift[k]=0;
        feet->ticks=0;
    }
}

DFPivotPose dfPivotSample(const DFPivot *feet,float back) {
    DFPivotPose p=feet->to;
    if (back>0) {
        p.body+=back*shortest(p.body,feet->from.body);
        for (int k=0;k<2;k++) {
            p.heading[k]+=back*shortest(p.heading[k],feet->from.heading[k]);
            p.lift[k]=mix(p.lift[k],feet->from.lift[k],back);
        }
    }
    return p;
}
