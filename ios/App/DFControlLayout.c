#include "DFGameHost.h"
#include "DFTouchInput.h"
#include <math.h>

static double bounded(double x, double a, double b) {
    return fmin(b, fmax(a,x));
}

bool dfControlSprint(double distance,double radius,bool wasRunning) {
    if (!isfinite(distance) || !isfinite(radius) || radius<=0) return false;
    // Leave the whole disc and its four-point tap slop available for walking.
    // Continue across small wobbles at the rim until the thumb comes inside.
    return distance>=(wasRunning ? .92*radius : radius+bounded(.30*radius,12,18));
}

bool dfControlBoost(double x,double forward,double radius,bool boosted) {
    // Arm in a forward cone. Once airborne at speed, allow a wider
    // banking turn until the thumb comes back inside or pulls aft.
    double reach=hypot(x,forward);
    return dfControlSprint(reach,radius,boosted) && forward >= reach*(boosted ? .42 : .78);
}

DFRunDrag dfControlRunDrag(DFRunDrag c,double x,double y,bool stick) {
    c.turn=c.tilt=0;
    if (!isfinite(x) || !isfinite(y)) return c;
    if (stick && !c.camera) {
        // Rebase before turning. Any earlier travel steered the character.
        return (DFRunDrag){.x=x,.y=y,.camera=true};
    }
    double dx=x-c.x,dy=y-c.y;
    double distance=hypot(dx,dy);
    if (!c.camera) {
        if (distance>=8) c.dragging=true;
        return c;
    }
    // Run can sit a thumb's width from the bezel. Treat its offset as
    // a rate so the player can keep turning without another swipe.
    c.dragging=distance>8;
    if (c.dragging) {
        double speed=bounded((distance-8)/18,0,1);
        // Avoid climbing into the sky during a long, nearly horizontal
        // turn. Preserve the speed through the diagonal transition.
        double ax=copysign(fmax(0,fabs(dx)-.2*fabs(dy)),dx);
        double ay=copysign(fmax(0,fabs(dy)-.2*fabs(dx)),dy);
        double scale=speed*(.5+.5*speed)/hypot(ax,ay);
        c.turn=ax*scale;
        c.tilt=ay*scale*.63;
    }
    return c;
}

// Integrate the gain over the distance of one uninterrupted sweep.
// The same stroke may arrive in two UIKit events or in thirty. A small
// reversal or a correction after holding still starts at fine gain.
static double bowSweep(double travel) {
    double x=fabs(travel),t=bounded((x-24)/84,0,1);
    return copysign(84*t*t*t*(1-.5*t)+fmax(0,x-108),travel);
}

DFBowSweep dfControlBowSweep(DFBowSweep c,double dx,double elapsed,bool drawn) {
    if (!isfinite(dx) || !isfinite(elapsed) || elapsed<0) return (DFBowSweep){0};
    double from=elapsed>.16 || dx*c.travel<0 ? 0 : c.travel;
    double to=from+dx;
    double base=drawn ? .53 : .82, lift=drawn ? .99 : .31;
    double turn=.135*(base*dx + lift*(bowSweep(to)-bowSweep(from)));
    return (DFBowSweep){bounded(to,-108,108),turn};
}

int dfControlWeapon(int slot) {
    switch (slot) {
    case DFBladeSlot: return DFBladeTool;
    case DFBowSlot:   return DFBowTool;
    case DFStaffSlot: return DFStaffTool;
    case DFMaulSlot:  return DFMaulTool;
    default:          return DFNoTool;
    }
}

bool dfControlSquare(int slot) {
    switch (slot) {
    case DFGuide: case DFGear: case DFBook: case DFPauseButton: case DFMapButton:
    case DFFace: case DFItem: case DFBladeSlot: case DFBowSlot: case DFStaffSlot: case DFMaulSlot:
        return true;
    default:
        return false;
    }
}

static const double cameraEnd=102;

// On the Duo's 678 x 466 cover the camera sits at (48,48) or its
// half-turn. A full-height inset wastes most of the open edge below
// or above it. Only relax the thumb controls on this measured display.
// Unknown screens, split views and changed insets keep UIKit's rectangle.
static double cornerMargin(DFControlSpace s) {
    if (fabs(s.hud.screenWidth-678)>.1 || fabs(s.hud.screenHeight-466)>.1) return 0;
    double l=s.left, r=s.hud.screenWidth-s.left-s.width;
    double inset=fmax(l,r);
    if (inset<77 || inset>96 || fmin(l,r)>5 || s.height<420) return 0;
    // Positive on the leading edge, negative on the trailing edge.
    return l>r ? inset-20 : -(inset-32);
}

static bool clearOfCamera(DFControlSpace space,double margin,DFControlFrame b) {
    if (margin>0) return b.y-.5*b.size>=space.top+cameraEnd;
    if (margin<0) return b.y+.5*b.size<=space.hud.screenHeight-cameraEnd;
    return true;
}

// Keep the movement half free of holds. The right thumb rests on Attack.
// Run, Guard, Jump and Dodge stay put whether a weapon is out or not.
// The upper arc groups the ranged tools outside the movement thumb.
DFControlPlan dfControlDefaults(DFControlSpace space) {
    return dfControlPreset(space,false);
}

DFControlPlan dfControlPreset(DFControlSpace space, bool movementRight) {
    DFControlPlan plan = {.movementRight=movementRight};
    DFControlFrame *at = plan.controls;
    DFTouchLayout hud = space.hud;
    double scale=hud.scale;
    if (!(scale>0)) return plan;
    double left=space.left, right=left+space.width, top=space.top, bottom=top+space.height;
    double d=bounded(fmin(space.height/8.55,space.width/11.5),44,62);
    double reach=bounded((space.height-320)*.12,0,31);
    double side=bounded((space.width-450)*.024,0,15);
    double margin=cornerMargin(space);
    double fromLeft=left-fmax(0,margin), fromRight=right+fmin(.90*d,fmax(0,-margin));
    double xs=movementRight ? fromRight-1.34*d-side : fromLeft+1.34*d+side;
    double ys=bottom-1.37*d-reach;
    double direction=movementRight ? -1 : 1;
    if (movementRight && margin<0) xs=right-.9*d-1;
    at[DFJoystick]=(DFControlFrame){xs,ys,1.80*d};

    double radius=1.37*d, dy=radius*sqrt(.75);
    double tx=movementRight ? fromLeft+.75*d+radius+side : fromRight-.75*d-radius-side;
    double ty=bottom-.75*d-dy-reach;
    if (!movementRight && margin<0) ty=fmin(ty,hud.screenHeight-104-.5*d);
    radius*=direction;
    at[DFAttack]=(DFControlFrame){tx,ty,1.5*d};
    at[DFRun]=(DFControlFrame){tx+radius,ty,d};
    at[DFGuard]=(DFControlFrame){tx-radius,ty,d};
    at[DFJump]=(DFControlFrame){tx+.5*radius,ty+dy,d};
    at[DFDodge]=(DFControlFrame){tx-.5*radius,ty+dy,d};

    // The thumb sweeps a shallower arc towards the edge. Keep Use next
    // to Run and the two distinct bow actions together. Reserve all four
    // even when the current weapon can use the larger center button.
    double step=direction*d;
    at[DFUse]=(DFControlFrame){tx+1.29*step,ty-1.15*d,d};
    at[DFCast]=(DFControlFrame){tx+.19*step,ty-1.53*d,d};
    at[DFDraw]=(DFControlFrame){tx-.94*step,ty-1.33*d,d};
    at[DFShoot]=(DFControlFrame){tx-2.05*step,ty-1.02*d,d};

    // Weapon changes belong to the free thumb, including while the
    // movement thumb is already steering. Keep Gear above the action
    // arc with a short slide to Sword, Bow, Staff or the earned Maul.
    double nav=fmin(55,d), pitch=nav+7, pad=.205*nav;
    double status=hud.y+105*scale+.5*nav+4;
    double gearY=ty-2.68*d;
    bool compact=gearY-pitch<status;
    if (compact) {
        // Fit the three menu shortcuts and six action-side controls
        // even in the narrowest 426-point viewport.
        pitch=fmin(pitch,nav+(space.width-9*nav-6)/8);
        // Keep the far weapon under the action thumb on older 568 pt
        // phones too. The pause target still has at least three points
        // of separation from its neighbour.
        pitch=fmin(pitch,fmax(nav+5,(space.width*.5-pad-.5*nav-1)/5));
        pad=fmin(pad,(space.width-8*pitch-nav)*.5);
    }
    double l=left+pad+.5*nav, r=right-pad-.5*nav;
    double high=top+pad+.5*nav;
    double menuRoom=movementRight ? right-hud.x-640*scale : hud.x-left;
    double bookRoom=movementRight ? hud.x-left : right-hud.x-640*scale;
    double guide=menuRoom>=3*pitch ? high : fmax(high,status);
    double pause=bookRoom>=pitch ? high : fmax(high,status);
    // Compact phones need the row for Gear. Where a side margin
    // already fits all three, the row stays clear of the scenery.
    bool column=!compact && menuRoom<3*pitch &&
                guide+2*pitch+nav*.5<=ys-1.5*d;
    // The Bell board is behind the column at the inner edge of the
    // cover's safe area. Use the same clear strip beside the camera
    // as the stick. Keep a common height when switching hands and
    // reserve the forward throw plus the gap above the stick.
    if (column && margin) {
        double y=fmax(guide,top+cameraEnd+4+.5*nav);
        if (y+2*pitch+.5*nav<=ys-.9*d-30) {
            guide=y;
            l+=movementRight ? right-fromRight : fromLeft-left;
        }
    }
    double across=column ? 0 : pitch, down=column ? pitch : 0;
    at[DFGuide]=(DFControlFrame){l,guide,nav};
    at[DFMapButton]=(DFControlFrame){l+across,guide+down,nav};
    at[DFBook]=(DFControlFrame){l+2*across,guide+2*down,nav};
    at[DFPauseButton]=(DFControlFrame){r,pause,nav};
    if (compact) {
        at[DFGear]=(DFControlFrame){r-3*pitch,gearY,nav};
        at[DFBladeSlot]=(DFControlFrame){r-4*pitch,gearY,nav};
        at[DFBowSlot]=(DFControlFrame){r-2*pitch,gearY,nav};
        at[DFStaffSlot]=(DFControlFrame){r-pitch,gearY,nav};
        at[DFMaulSlot]=(DFControlFrame){r-5*pitch,gearY,nav};
        double row=fmax(guide+pitch,status);
        at[DFFace]=(DFControlFrame){l,row,nav};
        at[DFItem]=(DFControlFrame){l+pitch,row,nav};
    } else {
        at[DFGear]=(DFControlFrame){r-pitch,gearY,nav};
        at[DFBladeSlot]=(DFControlFrame){r-2*pitch,gearY,nav};
        at[DFBowSlot]=(DFControlFrame){r,gearY,nav};
        at[DFStaffSlot]=(DFControlFrame){r-pitch,gearY-pitch,nav};
        at[DFMaulSlot]=(DFControlFrame){r-2*pitch,gearY-pitch,nav};
        at[DFFace]=(DFControlFrame){r-3*pitch,gearY-pitch,nav};
        at[DFItem]=(DFControlFrame){r-3*pitch,gearY,nav};
    }
    if (movementRight) {
        for (int i=0;i<DFControlCount;++i)
            if (dfControlSquare(i)) at[i].x=left+right-at[i].x;
    }

    // Reserve one stationary strip even when a weapon is put away. The HUD
    // and accessibility hit frames must agree before the first drawn frame.
    int h=(int)ceil(fmax(44/scale,42));
    int y=(int)fmin(475-h,floor((ty+dy-hud.y)/scale-h*.5));
    int x=10, end=630;
    for (int i=0; i<DFControlCount; ++i) {
        DFControlFrame b=at[i];
        double margin=.5*b.size+6;
        if (!b.size || b.y+margin<=hud.y+scale*y || b.y-margin>=hud.y+scale*(y+h)) continue;
        if (b.x<left+space.width*.5)
            x=(int)fmax(x,ceil((b.x+margin-hud.x)/scale));
        else
            end=(int)fmin(end,floor((b.x-margin-hud.x)/scale));
    }
    plan.promptX=x;
    plan.promptY=y;
    plan.promptWidth=end-x;
    plan.promptHeight=h;
    return plan;
}

// Apply edits relative to each grip's own reference positions. The camera
// cutout stays put when switching sides, so reflecting absolute x would
// put a control over it. Preserve adjustments relative to the new grip.
bool dfControlSwitchSides(DFControlSpace space, DFControlPlan *plan) {
    DFControlPlan before=dfControlPreset(space,plan->movementRight);
    DFControlPlan after=dfControlPreset(space,!plan->movementRight);
    // A saved row can cross the camera's height. Mirror such a group
    // within the safe rectangle in both directions. This also covers
    // a user who moved a single shortcut higher in the editor.
    const int travel[]={DFGuide,DFMapButton,DFBook};
    double margin=cornerMargin(space);
    bool inside=false;
    for (int i=0;i<3;i++)
        if (!clearOfCamera(space,margin,plan->controls[travel[i]])) inside=true;
    for (int i=0;i<DFControlCount;++i) {
        DFControlFrame f=plan->controls[i];
        after.controls[i].x-=f.x-before.controls[i].x;
        after.controls[i].y+=f.y-before.controls[i].y;
        after.controls[i].size=f.size;
    }
    if (inside) for (int i=0;i<3;i++) {
        int k=travel[i];
        after.controls[k].x=2*space.left+space.width-plan->controls[k].x;
    }
    if (!dfControlValid(space,&after)) return false;
    *plan=after;
    return true;
}

DFControlPlan dfControlVisible(DFControlPlan plan, DFTouchLayout hud, bool expanded) {
    DFControlFrame *at=plan.controls;
    if (hud.home) at[DFRoom]=at[DFAttack];
    if (hud.home || !hud.armed) {
        at[DFDraw]=at[DFShoot]=at[DFCast]=(DFControlFrame){0};
        if (!hud.home) at[DFUse]=at[DFAttack];
        at[DFAttack]=(DFControlFrame){0};
    }
    if (!expanded) at[DFFace]=at[DFItem]=(DFControlFrame){0};
    if (!expanded || !hud.armed)
        at[DFBladeSlot]=at[DFBowSlot]=at[DFStaffSlot]=at[DFMaulSlot]=(DFControlFrame){0};
    return plan;
}

void dfControlEquipment(DFControlPlan *plan,const DFPlayState *state,bool expanded) {
    DFControlFrame *at=plan->controls;
    if (state->riding) {
        if (at[DFAttack].size) at[DFUse]=at[DFAttack];
        at[DFGuard]=at[DFAttack]=at[DFDraw]=at[DFShoot]=at[DFCast]=(DFControlFrame){0};
        at[DFBladeSlot]=at[DFBowSlot]=at[DFStaffSlot]=at[DFMaulSlot]=(DFControlFrame){0};
        return;
    }
    if (state->rail) {
        // Tick makes the attacks. Every call is an immediate tap, whatever
        // weapon the traveler brought into the training yard.
        at[DFGear]=at[DFDraw]=at[DFItem]=at[DFFace]=(DFControlFrame){0};
        at[DFBladeSlot]=at[DFBowSlot]=at[DFStaffSlot]=at[DFMaulSlot]=(DFControlFrame){0};
        return;
    }
    if (!state->maul) at[DFMaulSlot]=(DFControlFrame){0};
    if (expanded || !at[DFAttack].size) return;
    // Keep Draw separate. Releasing a held shot and firing successive
    // arrows on hold are different gestures. Likewise, a learned Heal
    // still needs a stable target when sliding from Guard.
    // After the enchanted machine comes to rest there is no second
    // enemy. Gear still reveals all three shortcuts in their saved
    // positions. The current weapon keeps every gesture, including
    // bow aim, and Guard keeps the slide into Mend.
    bool quiet=state->settledHollow;
    if (quiet || state->tool==DFBowTool) at[DFShoot]=(DFControlFrame){0};
    if (quiet && state->tool!=DFBowTool) at[DFDraw]=(DFControlFrame){0};
    if ((quiet || state->tool==DFStaffTool) && !state->skill[DFCast])
        at[DFCast]=(DFControlFrame){0};
}

DFControlPlan dfPlayLayout(DFTouchLayout hud, double left, double top, double width,
                           double height, bool expanded) {
    DFControlSpace space={hud,left,top,width,height};
    return dfControlVisible(dfControlDefaults(space),hud,expanded);
}

static bool intersects(DFControlFrame b, DFTouchLayout h, double x, double y, double w, double v,
                       double gap) {
    double r=b.size*.5+gap;
    return b.x+r>h.x+x*h.scale && b.x-r<h.x+(x+w)*h.scale &&
           b.y+r>h.y+y*h.scale && b.y-r<h.y+(y+v)*h.scale;
}

// Use the same rounded silhouettes for spacing and picking. In particular,
// a tap near a square menu button's corner must not start a camera pan.
static double arc(int slot, double size) {
    return size*(dfControlSquare(slot) ? .31 : .50);
}

_Static_assert(DFControlCount<=32,"Control layout mask");
static bool validExcept(DFControlSpace space, const DFControlPlan *plan, unsigned omitted,
                        bool temporary) {
    const DFControlFrame *at=plan->controls;
    for (int i=0;i<DFControlCount;++i) {
        DFControlFrame b=at[i];
        double r=.5*b.size;
        if (omitted&(1u<<i)) continue;
        if (i==DFRoom && !temporary) {
            if (r!=0) return false;
            continue;
        }
        double margin=cornerMargin(space);
        double l=space.left, u=l+space.width;
        if (clearOfCamera(space,margin,b)) {
            if (margin>0) l-=margin;
            if (margin<0) u-=margin;
        }
        if (!isfinite(b.x) || !isfinite(b.y) || !isfinite(r) ||
            r<(i==DFJoystick ? 35 : 22) || r>(i==DFJoystick ? 76 : 50) ||
            b.x-r<l || b.x+r>u ||
            b.y-r<space.top || b.y+r>space.top+space.height) return false;
        // Keep the editor's controls available even on a short screen.
        if (b.y-r<space.top+47 && b.x+r>space.hud.x+12*space.hud.scale &&
            b.x-r<space.hud.x+628*space.hud.scale) return false;
        if (intersects(b,space.hud,13,12,171,93,0) || intersects(b,space.hud,199,12,428,93,0) ||
            intersects(b,space.hud,plan->promptX,plan->promptY,plan->promptWidth,plan->promptHeight,4))
            return false;
        for (int j=0;j<i;++j) {
            if (omitted&(1u<<j)) continue;
            DFControlFrame a=at[j];
            if (!a.size) continue;
            double corner=arc(i,b.size)+arc(j,a.size);
            double strip=r+a.size*.5-corner;
            double dx=fmax(0,fabs(b.x-a.x)-strip), dy=fmax(0,fabs(b.y-a.y)-strip);
            if (dx*dx+dy*dy<(corner+3)*(corner+3)) return false;
        }
    }
    return true;
}

bool dfControlValid(DFControlSpace space, const DFControlPlan *plan) {
    return validExcept(space,plan,0,false);
}

// Two more weapon buttons must fit around any saved edits. Never move an
// old control to make room. Search out from the preferred corner of the
// weapon group in small rings, keeping the full 44-point minimum size.
static bool fitSlot(DFControlSpace space, DFControlPlan *plan, int slot, unsigned omitted) {
    if (validExcept(space,plan,omitted,slot==DFRoom)) return true;
    DFControlFrame preferred=plan->controls[slot];
    double extent=fmax(space.width,space.height);
    for (int r=0;r<=extent+4;r+=4) {
        for (int d=-r;d<=r;d+=4) {
            const int dx[]={d,d,r,-r},dy[]={-r,r,d,d};
            for (int k=0;k<4;k++) {
                double x=preferred.x+dx[k], y=preferred.y+dy[k];
                if (x<space.left+22 || x>space.left+space.width-22 ||
                    y<space.top+22 || y>space.top+space.height-22) continue;
                plan->controls[slot]=(DFControlFrame){x,y,44};
                if (validExcept(space,plan,omitted,slot==DFRoom)) return true;
            }
        }
    }
    return false;
}

bool dfControlAddGear(DFControlSpace space, DFControlPlan *plan) {
    if (!validExcept(space,plan,(1u<<DFStaffSlot)|(1u<<DFMaulSlot),false)) return false;
    DFControlPlan copy=*plan;
    if (!fitSlot(space,&copy,DFStaffSlot,1u<<DFMaulSlot) ||
        !fitSlot(space,&copy,DFMaulSlot,0)) return false;
    *plan=copy;
    return true;
}

// The Room slot is never in use in open country. Borrow it on a
// scratch copy before hiding weapons, so putting a blade away never
// moves the whistle onto the blade's spot. Never save this transient plan.
bool dfControlAddRowan(DFControlSpace space, DFControlPlan *profile) {
    DFControlFrame *at=profile->controls,gear=at[DFGear];
    if (space.hud.home || at[DFRoom].size || !at[DFFace].size || !gear.size) return false;
    // Try the open sides first, matching the other Gear buttons.
    const int offsets[][2]={{-1,0},{1,0},{0,-1},{-1,-1},{1,-1},{0,1},{-2,0},{2,0},{-3,0},{-3,-1}};
    double pitch=gear.size+7,dir=profile->movementRight ? -1 : 1;
    for (int k=0;k<(int)(sizeof offsets/sizeof offsets[0]);k++) {
        at[DFRoom]=(DFControlFrame){gear.x+dir*offsets[k][0]*pitch,gear.y+offsets[k][1]*pitch,gear.size};
        if (validExcept(space,profile,0,true)) return true;
    }
    at[DFRoom]=gear;
    if (fitSlot(space,profile,DFRoom,0)) return true;
    at[DFRoom]=(DFControlFrame){0};
    return false;
}

int dfControlHit(const DFControlPlan *plan, double x, double y) {
    int hit=-1;
    double best=4;
    for (int i=0;i<DFControlCount;++i) {
        DFControlFrame b=plan->controls[i];
        if (!b.size) continue;
        double dx=fabs(x-b.x), dy=fabs(y-b.y), r=.5*b.size;
        if (dx>r+4 || dy>r+4) continue;
        double corner=arc(i,b.size);
        double gap=hypot(fmax(0,dx-r+corner),fmax(0,dy-r+corner))-corner;
        // A camera drag can start just outside a weapon or Dodge.
        // The whole visible circle is active (at least 44 pt), with
        // no invisible extension into the surrounding world.
        if (gap>0 && i!=DFJoystick && !dfControlSquare(i)) continue;
        if (gap<best) { hit=i; best=gap; }
    }
    return hit;
}

int dfGuardButton(int skill) {
    switch (skill) {
    case DFGuardWeave: case DFGuardWheel: case DFGuardReply: return DF_BIT_X;
    case DFGuardHeal: return DF_BIT_R;
    case DFGuardFrost: case DFGuardLull: return DF_BIT_A;
    case DFGuardGlow: return DF_BIT_Y;
    case DFGuardGrow: return DF_BIT_WONDER;
    default: return 0;
    }
}

// The nocked arrow can be put away over Dodge, including after a
// layout edit. Allow slight drift once the thumb enters the control.
int dfBowTarget(const DFControlPlan *plan,const DFPlayState *state,int selected,double x,double y) {
    if (!state->bowDrop || !isfinite(x) || !isfinite(y)) return DFBowNoDrop;
    DFControlFrame f=plan->controls[DFDodge];
    if (f.size<=0 || !plan->controls[DFDraw].size) return DFBowNoDrop;
    int hit=dfControlHit(plan,x,y);
    if (hit==DFDodge || (selected && hit<0 && hypot(x-f.x,y-f.y)<=f.size*.56))
        return state->bowDrop;
    return DFBowNoDrop;
}

DFGuardAim dfGuardAim(const DFControlPlan *plan,const DFPlayState *state,DFGuardAim aim,double x,double y) {
    DFGuardAim clear={0};
    if (!isfinite(x) || !isfinite(y)) return clear;
    int slot=dfControlHit(plan,x,y);
    if (slot<0) return clear;
    DFControlFrame f=plan->controls[slot];
    int skill=state->skill[slot];
    // A parry can expire underneath a stationary finger. Require leaving
    // that button before its replacement can consume stamina or mana.
    bool same=(aim.skill || aim.expired) && aim.slot==slot;
    if (same && (aim.expired || aim.skill!=skill))
        return (DFGuardAim){slot,DFGuardNone,true};
    // Allow a little thumb wobble after entering a target.
    if (!skill || hypot(x-f.x,y-f.y)>f.size*(same ? .51 : .43)) return clear;
    return (DFGuardAim){slot,skill,false};
}
