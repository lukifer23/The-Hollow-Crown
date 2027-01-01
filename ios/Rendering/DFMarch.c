#include "DFMarch.h"
#include "pelt.h"

static float curve(float u) {
    u=clamp(u,0,1);
    return u*u*(3-2*u);
}
static float mix(float a,float b,float t) {
    return a+(b-a)*t;
}
static float mixTurn(float a,float b,float t) {
    return a+remainderf(b-a,2*PI)*t;
}
static Point between(Point a,Point b,float t) {
    return (Point){mix(a.x,b.x,t),mix(a.z,b.z,t)};
}
static float length(Point a) {
    return hypotf(a.x,a.z);
}
static float separation(Point a,Point b) {
    return hypotf(a.x-b.x,a.z-b.z);
}
static DFSole rest(Point center,float bearing,int side,float scale) {
    float sign=side ? 1 : -1, width=sign*.244f*scale;
    return (DFSole){.spot={center.x+width*cosf(bearing),center.z-width*sinf(bearing)},
                    .yaw=bearing+sign*.114f};
}

// Choose which foot must take the next step by how far the body has
// moved over each planted sole. Include turns on the spot. Never slide
// the other foot forward just to meet the next pose.
void dfMarchStep(DFMarch *m,Point at,float bearing,float scale,bool continuous,bool falling) {
    dfMarchStride(m,at,bearing,scale,continuous,falling,0);
}

void dfMarchStride(DFMarch *m,Point at,float bearing,float scale,bool continuous,bool falling,float support) {
    DFSole home[]={rest(at,bearing,0,scale),rest(at,bearing,1,scale)};
    if (!continuous || separation(m->center,at)>.32f*scale) {
        *m=(DFMarch){.center=at,.now={.foot={home[0],home[1]},.heading=bearing}};
        m->last=m->now;
        return;
    }
    DFStance *pose=&m->now;
    m->last=*pose;
    Point delta={at.x-m->center.x,at.z-m->center.z};
    m->center=at;
    float travel=length(delta)/scale;
    bool moving=travel>.0005f && travel<.074f && !falling;
    float effort=moving ? clamp(travel*34,.21f,1) : 0;
    pose->pace+=clamp(effort-pose->pace,-.083f,.128f);
    m->velocity=between(m->velocity,moving ? delta : (Point){0},moving ? .45f : .66f);
    float span=length(m->velocity)/scale;
    // A quick glance or guard may turn faster than either planted
    // leg can. Lead a sidestep with the hips but keep the breastplate
    // free to face the attacker.
    float targetYaw=bearing;
    if (moving && span>.004f) {
        float aim=atan2f(m->velocity.x,m->velocity.z);
        float away=remainderf(aim-bearing,2*PI);
        if (fabsf(away)<1.61f) targetYaw+=clamp(.71f*away,-.79f,.79f);
    }
    float rotation=remainderf(targetYaw-pose->heading,2*PI);
    // Share a reversal between feet. Let the hips wait for the lifted
    // boot to turn before twisting the support knee any farther.
    float pivotStep=clamp(rotation,-.105f,.105f);
    for (int i=0;i<2;++i) {
        float twist=remainderf(pose->heading-pose->foot[i].yaw,2*PI);
        pivotStep=clamp(pivotStep,fminf(0,-1.14f-twist),fmaxf(0,1.14f-twist));
    }
    pose->heading=remainderf(pose->heading+pivotStep,2*PI);
    bearing=pose->heading;
    bool pivot=fabsf(rotation)>.09f;
    for (int i=0;i<2;++i) home[i]=rest(at,bearing,i,scale);
    float ahead[2]={0},drag[2],projected[2]={0};
    for (int i=0;i<2;++i) {
        float twist=fabsf(remainderf(home[i].yaw-pose->foot[i].yaw,2*PI));
        Point diff={pose->foot[i].spot.x-home[i].spot.x,pose->foot[i].spot.z-home[i].spot.z};
        drag[i]=length(diff)/scale+.138f*twist;
        if (moving && support>0) {
            // On short legs choose the heel that would be farthest
            // behind the pelvis by mid-step. One tick's steering can
            // point backwards while rounding an obstacle.
            Point lag={diff.x-6*m->velocity.x,diff.z-6*m->velocity.z};
            projected[i]=length(lag)/scale;
        }
        if (moving) ahead[i]=(diff.x*delta.x+diff.z*delta.z)/(scale*scale*travel);
    }
    float pace=fmaxf(span,travel);
    float reach=clamp(9.4f*pace,.124f,.285f);
    // Let a short-legged runner settle onto both feet after braking,
    // before lifting a heel again to square up for the blow.
    bool settling=support>0 && !moving && !pivot && pose->pace>.35f;
    if (!m->period && !falling && !settling) {
        int side=drag[0]>drag[1] ? 0 : 1;
        if (moving && !pivot && fabsf(drag[0]-drag[1])<.34f) {
            // In a steady march the trailing leg moves next. A sharp
            // reversal can require a step with the same foot again.
            side=fabsf(ahead[0]-ahead[1])<.065f ? 1-m->side : ahead[0]<ahead[1] ? 0 : 1;
        }
        if (moving && support>0 && fmaxf(projected[0],projected[1])>support &&
            fabsf(projected[0]-projected[1])>.051f)
            side=projected[0]>projected[1] ? 0 : 1;
        for (int i=0;i<2;++i) {
            float twist=remainderf(bearing-pose->foot[i].yaw,2*PI);
            if (fabsf(twist)>.81f && rotation*twist>0) side=i;
        }
        if (drag[side]>(moving ? .022f : pivot ? .05f : .23f) || (moving && ahead[side]<-.01f)) {
            m->side=side;
            m->start=pose->foot[side];
            float spanTicks=(ahead[1-side]+reach)/fmaxf(.012f,pace);
            m->period=moving ? (int)clamp(spanTicks+.5f,11,22) : 14;
            if (pivot) m->period=moving ? (int)clamp(spanTicks+.5f,13,17) : 12;
            if (moving && support>0) {
                int safe=(int)clamp((ahead[1-side]+support)/pace+.5f,8,17);
                if (safe<m->period) m->period=safe;
            }
            m->progress=0;
        }
    }
    float weight=0;
    if (m->period) {
        int side=m->side;
        float sign=side ? 1 : -1;
        DFSole *foot=&pose->foot[side];
        float speed=1.f/m->period;
        if (moving && ahead[1-side]<-.25f) {
            // If the body accelerates before the sole arrives, finish
            // the step before the other leg runs out of extension.
            float ticks=(.423f+ahead[1-side])/travel;
            float maxRate=pivot ? .092f : .127f;
            speed=fmaxf(speed,fminf(maxRate,(1-m->progress)/fmaxf(1,ticks)));
        }
        if (moving && support>0 && projected[1-side]>support) {
            float ticks=(support+ahead[1-side])/travel;
            speed=fmaxf(speed,fminf(.134f,(1-m->progress)/fmaxf(1,ticks)));
        }
        if (pivot && speed<.079f) speed=.079f;
        bool started=m->progress==0;
        float u=m->progress+speed;
        // Don't leave a sliver of a swing with essentially zero lift.
        m->progress=u=(u>=1-.25f*speed) ? 1 : u;
        float left=(1-u)*m->period;
        float lead=moving ? fminf(.84f,left*span+reach)*scale : 0;
        lead*=1-.42f*curve(fabsf(rotation)*1.5f);
        DFSole goal=rest(at,bearing+clamp(rotation,-.54f,.54f),side,scale);
        Point target=goal.spot;
        if (span>.0001f) {
            target.x+=lead*m->velocity.x/(span*scale);
            target.z+=lead*m->velocity.z/(span*scale);
        }
        // Limit the lateral lead so a circling enemy will not cut one
        // boot underneath the other. A step can land wider than neutral
        // when moving out of a turn.
        Point right={cosf(bearing),-sinf(bearing)};
        float width=sign*((target.x-at.x)*right.x+(target.z-at.z)*right.z)/scale;
        float spread=sign*scale*(clamp(width,.155f,.493f)-width);
        target.x+=spread*right.x;
        target.z+=spread*right.z;
        // A pivot, stagger or attack can invalidate the forecast. Ease a
        // correction into the moving foot. Keep the support foot planted.
        if (started) {
            m->landing=goal;
            m->landing.yaw=m->start.yaw+remainderf(goal.yaw-m->start.yaw,2*PI);
            m->landing.spot=target;
        } else {
            float gap=separation(m->landing.spot,target)/scale;
            float limit=mix(.076f,.018f,curve(u));
            float change=fminf(.51f,limit/fmaxf(.0001f,gap));
            m->landing.spot=between(m->landing.spot,target,change);
            float dt=remainderf(goal.yaw-m->landing.yaw,2*PI);
            m->landing.yaw+=clamp(dt,-.12f,.12f);
        }
        float turn=m->landing.yaw-m->start.yaw;
        m->landing.yaw=m->start.yaw+clamp(turn,-1.58f,1.58f);
        float rise=sinf(PI*u);
        float weightShift=rise*rise;
        float distance=separation(m->start.spot,m->landing.spot)/scale;
        float step=clamp(distance,.46f,1);
        Point to=between(m->start.spot,m->landing.spot,curve(u));
        float out=sign*.047f*scale*weightShift;
        foot->spot=(Point){to.x+out*cosf(bearing),to.z-out*sinf(bearing)};
        foot->yaw=mix(m->start.yaw,m->landing.yaw,curve(u));
        foot->pitch=.226f*step*sinf(2*PI*u)*rise;
        // Heel peels off first. As the toe rises, the heel leads home.
        float rock=sinf(foot->pitch);
        foot->lift=.139f*step*weightShift+fmaxf(.341f*rock,-.153f*rock);
        weight=-sign*rise*step;
        if (u>=1) {
            *foot=m->landing;
            foot->yaw=remainderf(foot->yaw,2*PI);
            m->period=0;
        }
        // The unloaded leg sweeps around the support boot. Preserve
        // clearance as the pelvis turns, including the new contact.
        Point planted=pose->foot[1-side].spot;
        float gap=sign*((foot->spot.x-planted.x)*right.x+(foot->spot.z-planted.z)*right.z);
        float apart=sign*fmaxf(0,.327f*scale-gap);
        foot->spot.x+=apart*right.x;
        foot->spot.z+=apart*right.z;
    }
    pose->weight+=clamp(weight-pose->weight,-.24f,.24f);
}

DFStance dfMarchSample(const DFMarch *m,float back) {
    DFStance sample=m->now;
    if (back<=0) return sample;
    sample.heading=mixTurn(sample.heading,m->last.heading,back);
    sample.weight=mix(sample.weight,m->last.weight,back);
    sample.pace=mix(sample.pace,m->last.pace,back);
    for (int i=0;i<2;++i) {
        DFSole *f=&sample.foot[i];
        const DFSole *was=&m->last.foot[i];
        f->spot=between(f->spot,was->spot,back);
        f->yaw=mixTurn(f->yaw,was->yaw,back);
        f->pitch=mix(f->pitch,was->pitch,back);
        f->lift=mix(f->lift,was->lift,back);
    }
    return sample;
}

// Intersect the upper and lower segments in the requested bend plane.
// The caller places the shoulder or pelvis within reach.
V dfBend(V root,V end,V pole,float upper,float lower) {
    V line=add(end,root,-1);
    float reach=fmaxf(.001f,sqrtf(dot3(line,line)));
    V axis=scaleV(line,1/reach);
    V bend=unit(add(pole,axis,-dot3(pole,axis)));
    float along=(upper*upper-lower*lower+reach*reach)/(2*reach);
    float front=sqrtf(fmaxf(.0036f,upper*upper-along*along));
    return add(add(root,axis,along),bend,front);
}
