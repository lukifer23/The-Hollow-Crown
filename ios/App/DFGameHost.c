#include "DFGameHost.h"
#include "platform.h"
#include "fieldmagic.h"
#include "render.h"
#include "DFPanels.h"
#include "art.h"
#include "sceneclock.h"
#include "DFMetalGL.h"
#include "DFInput.h"
#include "DFNavigation.h"
#include "DFWorldTap.h"
#include "standing.h"
#include "DFMotion.h"
#ifdef DF_MEASURE_JOURNEY
#include "DFWolves.h"
#ifdef DF_MEASURE_DEEP
#include "DFDeepVisit.h"
#endif
#ifdef DF_MEASURE_WATCH
#include "DFWatchVisit.h"
#endif
#endif
#include "DFTracks.h"
#include "manners.h"
#include "glapple.h"
#include <mach/mach.h>
#include "DFAudio.h"
#include "mixer.h"
#include <stdio.h>
#include <string.h>
#include "DFTouchInput.h"
#include <stdbool.h>

static Game g;
static DFCountryBands savedBands;
static unsigned queuedControl, strikeControl;
static FILE *profile;
static int samples, screenHz = 60, fastFrames, previewFrames;
static double nowMs(void) { return dfMonotonicTicks() * 1.e-6; }
// Measure from delivery of the oldest UIKit contact since the last
// simulation tick. At 120 Hz one display callback may draw without a tick.
static double touchReceived;
static unsigned touchCues, gripBuilds;
void dfHostNoteGripBuild(void) { if (profile) ++gripBuilds; }
void dfHostNoteCue(enum DFTouchCue cue) { if (profile) touchCues|=cue; }
void dfHostNoteTouch(bool active) {
    if (!active) touchReceived=0;
    else if (profile && !touchReceived) touchReceived=nowMs();
}
int dfHostProfile(const char *path) {
    if (profile) fclose(profile);
    profile = path ? fopen(path, "w") : NULL;
    dfMetalResetProfile(profile!=NULL);
    touchReceived=0;
    touchCues=0;
    gripBuilds=0;
    dfAudioProfile(profile!=NULL);
    samples = 0;
    if (!profile) return 0;
    fputs("frame,page,area,hz,dt_ms,ticks,sim_ms,draw_ms,present_ms,gpu_ms,presented,width,height,"
          "triangles,draws,upload_bytes,resident_draws,passes,shadow_draws,shadow_triangles,shadow_size,quality_cap,pose_lag,rss_kib,"
          "metal_kib,gpu_frame,display_frame,display_sec,display_delay_ms,audio_samples,local_lights,particles,shadow_levels,plants,plant_draws,precipitation,"
          "audio_active,audio_stereo,audio_starts,audio_errors,audio_long_gaps,audio_gap_us,audio_mix_us,"
          "rigs,actor_triangles,mesh_kib,rig_bytes,speed,heading,aim_pitch,guard,parry,dodge,"
          "draw_percent,charged_arrows,quick_arrows,staff_shots,"
          "audio_queue_us,audio_first_us,audio_peak_run,audio_peak_call,audio_peak_phase,"
          "audio_paused_calls,audio_paused_gaps,audio_paused_max_us,audio_device_io_us,right_stick,"
          "health,form,attack,opponent,opponent_hp,windup,opponent_range,stream_wait_ms,drawable_wait_ms,"
          "metal_link,budget_ms,touch_to_step_ms,touch_cues,tick_call,tick_feathers,tick_breaths,"
          "drawable_w,drawable_h,points_w,points_h,safe_left,safe_top,safe_right,safe_bottom,hud_scale,"
          "camera_follow,stick_x,stick_z,world_x,world_z,reed,cinder,crypt,coins,xp,undertow_hp,undertow_wind,undertow_attacks,undertow_phase"
          ",sail_voyage,sail_tick,sail_glance,sail_tilt,sail_centering,riding,whistle,travel_y"
          ",wing_flight,wing_speed,wing_altitude,wing_turn,wing_bank,wing_orbit,wing_goal,wing_guide,wing_loop,wing_flap,wing_home,wing_boost,wing_lift,wing_previous,wing_next,wing_labels,wing_steady"
          ",audio_events,audio_running,audio_update_us,grip_builds"
          ",audio_syncs,audio_wait_us,audio_work_us,audio_enqueue_peak_us"
          ",audio_interval_us,audio_previous_us,audio_previous_mix_us,audio_previous_enqueue_us"
          ",audio_between_game_us,audio_between_updates"
#ifdef DF_MEASURE_JOURNEY
          ",wolves,wolf_faces,kevin,hunt,wolf_wind,wolf_pounce,wolf_retreat"
          ",journey_tick,weapon,moving,brace,jump_y,first_person,visor_triangles"
          ",footprint_kib,internal_kib,external_kib,compressed_kib"
#ifdef DF_MEASURE_DEEP
          ",deep_bits,glow_left,deep_alive,dim_hp,first_waker,wakers_up,wakers_down"
          ",dim_splits,dim_wave,snuffer_puffs,dim_blots,snuffer_wind,dim_lit"
#endif
#ifdef DF_MEASURE_WATCH
          ",watch_marks,watch_pin,flag_x,flag_z,flag_set,guard_accounts,trader_accounts"
          ",sage_accounts,bess_accounts,pass_map,pass_pan"
#endif
#ifdef DF_MEASURE_SAIL
          ",sail_flags,sail_carry,sail_brace,sail_first,sail_complete"
#endif
#ifdef DF_MEASURE_BOOK
          ",second_book,thanks,red_door,draught_stun"
#endif
#ifdef DF_MEASURE_YARD
          ",hammer,spare,bench_mode,bench_time,bench_phase,bench_step,bench_note"
          ",bench_lives,bench_arrow,bench_stop,bench_won,bench_claimed"
#endif
#endif
          "\n",profile);
    return 1;
}
static int residentKiB(void) {
    mach_task_basic_info_data_t info;
    mach_msg_type_number_t n = MACH_TASK_BASIC_INFO_COUNT;
    if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO, (task_info_t)&info, &n) != KERN_SUCCESS)
        return 0;
    return (int)(info.resident_size / 1024);
}
#ifdef DF_MEASURE_JOURNEY
// Sample at the existing resident-memory cadence. Keep an unsupported
// reading distinct from a real zero, especially for compressed pages.
static struct { int footprint, internal, external, compressed; } vmSample;
static void sampleMemory(void) {
    task_vm_info_data_t info={0};
    mach_msg_type_number_t count=TASK_VM_INFO_COUNT;
    if (task_info(mach_task_self(),TASK_VM_INFO,(task_info_t)&info,&count)!=KERN_SUCCESS ||
        count<TASK_VM_INFO_REV1_COUNT) {
        vmSample.footprint=vmSample.internal=vmSample.external=vmSample.compressed=-1;
        return;
    }
    vmSample.footprint=(int)(info.phys_footprint/1024);
    vmSample.internal=(int)(info.internal/1024);
    vmSample.external=(int)(info.external/1024);
    vmSample.compressed=(int)(info.compressed/1024);
}
#endif
static Mixer mixer;
#ifdef DF_REPLAY_AUDIT
// The queue test drains the serial callback queue before inspecting this.
uint32_t dfHostMusicPosition(void) { return mixer.position; }
#endif
static bool ready,hasRenderer;
static void fillAudio(int16_t *pcm, unsigned count) { dfStereoFrames(&mixer, pcm, count); }
static void updateAudio(void *game) { mixGame(&mixer, game); }
int dfHostStartAudio(void) {
    if (!ready || artBankBytes() != bankBytes()) return 0;
    dfAudioClose();
    dfReopenMix(&mixer, &g);
    return dfAudioOpen(MIX_HZ, fillAudio);
}
static bool paused, wantsLayout;
static double acc;
static char errorText[512];

#ifdef DF_MEASURE_JOURNEY
typedef struct {
    Cmd input;
    int page, area, hp, puzzle, attack;
    float x, z;
    unsigned crypt;
    int gold,xp,captainHP,wind,attacks,phase;
    uint32_t jobs[JOB_SLOTS];
    int weapon,riding,moving,shield,brace;
    float jump,speed;
    int firstPerson;
#ifdef DF_MEASURE_DEEP
    DFDeepVisit deep;
#endif
#ifdef DF_MEASURE_WATCH
    DFWatchVisit pass;
#endif
#ifdef DF_MEASURE_YARD
    unsigned hammer,spare;
    // Keep the extra comparison out of the other embedded recordings.
    struct {
        float x,z;
        int time;
        uint8_t mode,phase,clock,step,lane,lives,cog,brake,draw,arrow,latch;
        uint8_t guard,shield,wheel,stop,hit,won,claimed,note;
    } yard;
#endif
#ifdef DF_MEASURE_BOOK
    unsigned book,thanks;
    int door,stun;
#endif
#ifdef DF_MEASURE_SAIL
    struct {
        unsigned flags;
        int voyage,tick,race,brace,missed,pulse,carry,first,centering,complete;
        float glance,tilt;
    } sail;
#endif
} DFJourneyStep;
#include "DFMeasuredJourney.h"
static int journeyTick;
static bool measuringJourney;
static char journeyError[256];
const char *dfHostJourneyName(void) { return dfJourneyName; }
int dfHostJourneyTicks(void) { return journeyTick; }
int dfHostJourneyTotal(void) { return sizeof dfJourney / sizeof *dfJourney; }
DFJourneyLayout dfHostJourneyLayout(void) {
    size_t page=vm_page_size;
    size_t first=page-(uintptr_t)dfJourney%page;
    return (DFJourneyLayout){sizeof *dfJourney,(unsigned)page,(unsigned)first};
}
const char *dfHostJourneyError(void) { return journeyError; }
void dfHostBeginJourney(void) {
    journeyError[0]=0;
    journeyTick=0;
    measuringJourney=true;
    dfAudioMeasurement(1);
}
static bool verifyJourney(void) {
    const DFJourneyStep *r=dfJourney+journeyTick++;
#ifdef DF_MEASURE_DEEP
    const DFDeepVisit d=dfDeepVisit(&g);
#define CHECK_DEEP(field) do { if (d.field!=r->deep.field) { \
        snprintf(journeyError,sizeof journeyError,"Tick %d Underdeep " #field " %d/%d", \
                 journeyTick,(int)d.field,(int)r->deep.field); \
        return false; \
    } } while (0)
    CHECK_DEEP(bits); CHECK_DEEP(glow); CHECK_DEEP(alive); CHECK_DEEP(hp);
    CHECK_DEEP(first); CHECK_DEEP(awake); CHECK_DEEP(dozing); CHECK_DEEP(splits);
    CHECK_DEEP(wave); CHECK_DEEP(puffs); CHECK_DEEP(blots); CHECK_DEEP(inhale); CHECK_DEEP(lit);
#undef CHECK_DEEP
#endif
#ifdef DF_MEASURE_WATCH
    const DFWatchVisit v=dfWatchVisit(&g);
    if (r->pass.marks!=v.marks || r->pass.pin!=v.pin || r->pass.set!=v.set ||
        r->pass.x!=v.x || r->pass.z!=v.z || r->pass.chart!=v.chart || r->pass.pan!=v.pan) {
        snprintf(journeyError,sizeof journeyError,
                 "Tick %d marks %x/%x pin %d/%d red flag %d:%d,%d/%d:%d,%d map %d:%d/%d:%d",
                 journeyTick,v.marks,r->pass.marks,v.pin,r->pass.pin,v.set,v.x,v.z,
                 r->pass.set,r->pass.x,r->pass.z,v.chart,v.pan,r->pass.chart,r->pass.pan);
        return false;
    }
    if (r->pass.guard!=v.guard || r->pass.trader!=v.trader ||
        r->pass.sage!=v.sage || r->pass.bess!=v.bess) {
        snprintf(journeyError,sizeof journeyError,
                 "Tick %d Watch accounts %d/%d %d/%d %d/%d %d/%d",journeyTick,
                 v.guard,r->pass.guard,v.trader,r->pass.trader,v.sage,r->pass.sage,v.bess,r->pass.bess);
        return false;
    }
#endif
#ifdef DF_MEASURE_BOOK
    if (r->book!=g.p.second || r->thanks!=g.p.thanks || r->door!=g.hollow.door[0] ||
        r->stun!=g.enemy[HOLLOW_FOES+THE_DRAUGHT].stun) {
        snprintf(journeyError,sizeof journeyError,
                 "Tick %d second book %x/%x thanks %x/%x door %d/%d stun %d/%d",
                 journeyTick,g.p.second,r->book,g.p.thanks,r->thanks,g.hollow.door[0],r->door,
                 g.enemy[HOLLOW_FOES+THE_DRAUGHT].stun,r->stun);
        return false;
    }
#endif
#ifdef DF_MEASURE_YARD
    if (r->hammer!=g.p.hammer || r->spare!=g.p.spare) {
        snprintf(journeyError,sizeof journeyError,"Tick %d work %x/%x spare %x/%x",
                 journeyTick,g.p.hammer,r->hammer,g.p.spare,r->spare);
        return false;
    }
    if (g.page==WORKSHOP) {
        const Workshop *b=&g.bench;
#define CHECK_FLOOR(field) do { if (b->field!=r->yard.field) { \
            snprintf(journeyError,sizeof journeyError,"Tick %d workshop " #field " %d/%d", \
                     journeyTick,b->field,r->yard.field); \
            return false; \
        } } while (0)
        CHECK_FLOOR(mode); CHECK_FLOOR(time); CHECK_FLOOR(phase); CHECK_FLOOR(clock);
        CHECK_FLOOR(step); CHECK_FLOOR(lane); CHECK_FLOOR(lives); CHECK_FLOOR(cog);
        CHECK_FLOOR(brake); CHECK_FLOOR(draw); CHECK_FLOOR(arrow); CHECK_FLOOR(latch);
        CHECK_FLOOR(guard); CHECK_FLOOR(shield); CHECK_FLOOR(wheel); CHECK_FLOOR(stop);
        CHECK_FLOOR(hit); CHECK_FLOOR(won); CHECK_FLOOR(claimed); CHECK_FLOOR(note);
#undef CHECK_FLOOR
        if (!(fabsf(b->x-r->yard.x)<.001f && fabsf(b->z-r->yard.z)<.001f)) {
            snprintf(journeyError,sizeof journeyError,"Tick %d press x %.4f/%.4f z %.4f/%.4f",
                     journeyTick,b->x,r->yard.x,b->z,r->yard.z);
            return false;
        }
    }
#endif
#ifdef DF_MEASURE_SAIL
    const HighWind *w=&g.wind;
    if (r->sail.flags!=g.p.sail || r->sail.complete!=completed(&g.p,Q_WINGS)) {
        snprintf(journeyError,sizeof journeyError,"Tick %d discoveries %x/%x story %d/%d",
                 journeyTick,g.p.sail,r->sail.flags,completed(&g.p,Q_WINGS),r->sail.complete);
        return false;
    }
#define CHECK_WIND(field) do { if (w->field!=r->sail.field) { \
            snprintf(journeyError,sizeof journeyError,"Tick %d Sailback " #field " %d/%d", \
                     journeyTick,w->field,r->sail.field); \
            return false; \
        } } while (0)
    CHECK_WIND(voyage); CHECK_WIND(tick); CHECK_WIND(race); CHECK_WIND(brace);
    CHECK_WIND(missed); CHECK_WIND(pulse); CHECK_WIND(carry); CHECK_WIND(first);
    CHECK_WIND(centering);
#undef CHECK_WIND
    if (!(fabsf(w->glance-r->sail.glance)<.0001f && fabsf(w->tilt-r->sail.tilt)<.0001f)) {
        snprintf(journeyError,sizeof journeyError,"Tick %d Sailback glance %.5f/%.5f tilt %.5f/%.5f",
                 journeyTick,w->glance,r->sail.glance,w->tilt,r->sail.tilt);
        return false;
    }
#endif
    if (r->firstPerson!=g.opt.firstPerson) {
        snprintf(journeyError,sizeof journeyError,"Tick %d camera %d/%d",journeyTick,g.opt.firstPerson,r->firstPerson);
        return false;
    }
    if (r->weapon!=g.p.weapon || r->riding!=g.p.riding || r->moving!=g.moving ||
        r->shield!=g.shield || r->brace!=g.fight.brace ||
        !(fabsf(r->jump-g.y)<=.001f && fabsf(r->speed-g.gait.speed)<=.01f)) {
        snprintf(journeyError,sizeof journeyError,
                 "Tick %d tool %d/%d mount %d/%d moving %d/%d guard %d/%d brace %d/%d jump %.3f/%.3f speed %.3f/%.3f",
                 journeyTick,g.p.weapon,r->weapon,g.p.riding,r->riding,g.moving,r->moving,
                 g.shield,r->shield,g.fight.brace,r->brace,g.y,r->jump,g.gait.speed,r->speed);
        return false;
    }
    for (int j=0;j<JOB_SLOTS;j++) if (r->jobs[j]!=g.p.jobs[j]) {
        snprintf(journeyError,sizeof journeyError,"Tick %d, board slot %d diverged",journeyTick,j);
        return false;
    }
    const Enemy *e=g.enemy+UNDERTOW;
    if (r->crypt!=g.p.crypt || r->gold!=g.p.gold || r->xp!=g.p.xp ||
        r->captainHP!=e->hp || r->wind!=e->wind || r->attacks!=e->attacks || r->phase!=e->move) {
        snprintf(journeyError,sizeof journeyError,
                 "Tick %d crypt %u/%u gold %d/%d XP %d/%d Undertow %d/%d wind %d/%d attacks %d/%d phase %d/%d",
                 journeyTick,g.p.crypt,r->crypt,g.p.gold,r->gold,g.p.xp,r->xp,e->hp,r->captainHP,
                 e->wind,r->wind,e->attacks,r->attacks,e->move,r->phase);
        return false;
    }
    if (r->page==(int)g.page && r->area==g.p.area && r->hp==g.p.hp && r->puzzle==g.p.puzzle &&
        r->attack==g.attack && fabsf(r->x-g.p.x)<.01f && fabsf(r->z-g.p.z)<.01f) return true;
    snprintf(journeyError,sizeof journeyError,
             "Tick %d page %d/%d area %d/%d hp %d/%d puzzle %d/%d attack %d/%d at %.3f,%.3f expected %.3f,%.3f",
             journeyTick,g.page,r->page,g.p.area,r->area,g.p.hp,r->hp,g.p.puzzle,r->puzzle,g.attack,
             r->attack,g.p.x,g.p.z,r->x,r->z);
    return false;
}
#endif
static DFTouchLayout layout;
static float padX, padY;
static int surfaceW, surfaceH;
static struct { double left,top,right,bottom; } insets;
static int context(void) { return dfNavContext(&g); }

static double paperLeft(void) {
    return layout.x-(touchWidth()-640)*layout.scale*.5;
}

DFTouchLayout dfHostLayout(void) {
    layout.context = context();
    layout.row = g.row;
    int offered = dfOfferedSite(&g);
    layout.target = offered < 0 ? 0 : offered+1;
    layout.armed = (g.p.weapon && !g.p.riding) || (g.bout.running && g.bout.rail);
    layout.home = g.p.area == HOME;
    layout.titleSettings = g.shelf.settings;
    layout.zoom = g.page == MAP && !g.far.look && !appleDisplay.nearby.count && (g.desk.mode == MOVE_CURSOR || g.desk.mode == TRACE_PATH);
    bool riding = g.page == PLAY && (g.cart.active || g.line.active || g.p.area == KITE_SEA);
    int wings=dfWingMode(&g);
    layout.flight = !wings ? DFNoFlight : wings==DFGuardWings ? DFGuardFlight : DFCruiseFlight;
    bool crossing = g.page == CASE_PAGE && !g.file.pause &&
                    (g.file.mode == FILE_DUEL || g.file.mode == FILE_CHASE);
    bool fishing = g.page == ANGLING && g.rod.mode != LANDED && g.rod.mode != SLIPPED;
    layout.analog = onActionFloor(&g) || crossing || riding ||
                    (g.page == FARSTEP_PAGE && g.foot.mode == STEP_BOUT) || fishing ||
                    (g.page == ROOT_RUN && (g.leaf.state == CARVING || g.leaf.state == MAP_OF_MARCH)) ||
                    g.page == SKY_LIFT || g.page == HILL_GLIDE || g.page == POT_FLIGHT ||
                    layout.flight!=DFNoFlight ||
                    g.page == FAIR_GAME || g.page == LOCK_PILOT || g.page == SURVEY_GLASS ||
                    g.page == STAR_SCOPE;
    layout.plateStep = g.page==STAR_SCOPE && g.p.area!=HOME ? (double)DF_PLATE_STEP*layout.scale : 0;
    layout.plateX = g.scope.x;
    layout.plateY = g.scope.y;
    layout.lesson = !g.pen.open && g.page==MOVES;
    layout.portrait = !g.pen.open && dfFriendPortrait(&g);
    layout.preview = !g.pen.open && (layout.portrait || g.page==KEEPSAKES || g.page==CREATE || g.page==DRESSING || packView(&g) || outfitView(&g) || g.page==FINERY_BOX);
    layout.rotatable = !g.pen.open && (layout.portrait || g.page==KEEPSAKES || g.page==MOVES || fittingRoom(&g));
    layout.scrollable = appleDisplay.nearby.count > touchNearbyRows() || appleDisplay.list.count > appleDisplay.list.rows;
    layout.rowPitch = appleDisplay.list.pitch*layout.scale;
    layout.atlasX = appleDisplay.atlas.left;
    layout.atlasZ = appleDisplay.atlas.top;
    layout.atlasScale = appleDisplay.atlas.scale;
    layout.atlasRight = appleDisplay.atlas.right;
    layout.screen = DFMenu;
    if (!g.pen.open) switch (g.page) {
        case PLAY: if (!riding) layout.screen = DFPlay; break;
        case ANGLING: if (fishing) layout.screen = DFReel; break;
        case TALK: if (!g.stories.mode) layout.screen = DFTalk; break;
        case PAUSE: layout.screen = DFPause; break;
        case OPTIONS: layout.screen = DFOptions; break;
        case BAND_PAGE: layout.screen = DFBand; break;
        case SKATING: layout.screen = DFSkate; break;
    }
    DFTouchLayout result = layout;
    result.x = paperLeft();
    return result;
}

// Visual feedback follows the same clock as the move. In particular, an
// interrupted hold cannot leave a timer running on the button.
static void guardSkills(DFPlayState *s) {
    const Save *p=&g.p;
    if (p->riding || g.line.active || g.cart.active || g.parade.active || p->area==KITE_SEA) return;
    // Techniques advances the parry clock before reading the attack.
    if (g.fight.action.counter>1 && !g.attack && !g.dodge)
        s->skill[DFAttack]=DFGuardReply;
    else if (p->weapon==SWORD && rank(p,BLADES)>=2)
        s->skill[DFAttack]=DFGuardWheel;
    else if (p->weapon==STAFF && rank(p,SORCERY)>=2)
        s->skill[DFAttack]=DFGuardWeave;
    if (bears(p,HEARTHFIRE)) s->skill[DFCast]=DFGuardHeal;
    // In Windmere the pip needs a light even without a nearby foe.
    // The game owns the decision, including pulses that require Jump.
    if (glowAvailable(&g)) s->skill[DFJump]=DFGuardGlow;
    // Action can still mean talk, study or a song. Follow combat cues.
    if (appleDisplay.page!=PLAY) return;
    for (int i=0;i<appleDisplay.count;++i) {
        const TouchRegion *r=appleDisplay.regions+i;
        if (r->target!=TOUCH_PRESS) continue;
        if (r->button==(L|A)) {
            if (!strcmp(r->name,"Frost")) s->skill[DFUse]=DFGuardFrost;
            if (!strcmp(r->name,"Dot's song")) s->skill[DFUse]=DFGuardLull;
        }
    }
}

DFPlayState dfHostPlayState(void) {
    DFPlayState s={0};
    if (g.page!=PLAY) return s;
    s.tool = g.p.weapon==MAUL ? DFMaulTool : g.p.weapon==STAFF ? DFStaffTool :
             g.p.weapon==BOW ? DFBowTool : g.p.weapon==SWORD ? DFBladeTool : DFNoTool;
    s.maul=g.p.maul && s.tool!=DFNoTool;
    s.riding=g.p.riding!=0;
    s.callRowan=dfInputCanCallRowan(&g);
    s.walkButton=g.opt.running==RUN_ALWAYS;
    s.toggleRun=g.opt.running==RUN_PRESSED;
    s.stickRun=g.opt.running==RUN_HELD && !g.cart.active && !g.line.active &&
               g.p.area!=KITE_SEA && g.p.area!=HOME;
    s.steady=g.opt.steady;
    s.canLook=!g.cart.active && !g.line.active && !g.wild.progress && g.p.area!=KITE_SEA &&
              !(g.bout.running && g.bout.rail) && !rowing(&g);
    if (g.bout.running && g.bout.rail) {
        const Bout *b=&g.bout;
        s.rail=true;
        s.tool=DFBladeTool;
        int slot=b->guard ? DFGuard : b->called==BY_ARROW ? DFShoot :
                 b->called==BY_SPARK ? DFCast : DFAttack;
        if (b->guard || b->called) {
            float remaining=b->guard ? b->guard/(float)TICK_GUARD : b->calledFor/(float)TICK_MOVE;
            s.meter[DFAttack]=s.meter[DFGuard]=s.meter[DFCast]=s.meter[DFShoot]=
                (DFActionMeter){DFAwaitCall,0};
            s.meter[slot]=(DFActionMeter){DFCalling,remaining};
        }
        return s;
    }
    s.bowDrop=dfInputBowChoice(&g);
    const Fight *f=&g.fight;
    const Sequence *a=&f->action;
    DFActionMeter *m=s.meter;
    if (g.tired) m[DFRun]=(DFActionMeter){DFBlocked,1};
    else if (g.jog.on && s.toggleRun) m[DFRun]=(DFActionMeter){DFCharged,1};
    else if (g.gait.speed>5.6f && !g.dodge && !g.p.riding && !g.attack && !s.walkButton)
        m[DFRun]=(DFActionMeter){DFCharge,clamp(g.energy*.01f,0,1)};
    if (s.riding) {
        if (g.gait.speed>7.81f && !s.walkButton && !m[DFRun].signal)
            m[DFRun]=(DFActionMeter){DFCharge,clamp(g.energy*.01f,0,1)};
        return s;
    }
    if (s.callRowan && g.whistle)
        m[DFRoom]=(DFActionMeter){DFCharge,g.whistle/25.f};
    if (g.dodge) m[DFDodge]=(DFActionMeter){DFTimingWindow,g.dodge/(float)EVADE_TICKS};
    if (f->broken || g.energy<guardCost(&g.p)) m[DFGuard]=(DFActionMeter){DFBlocked,1};
    else if (f->parry)
        m[DFGuard]=(DFActionMeter){DFTimingWindow,clamp(f->parry/(float)parryWindow(&g),0,1)};
    else if (g.shield && f->brace) m[DFGuard]=(DFActionMeter){DFCharge,f->brace/(float)BRACE_TICKS};
    // Cress teaches Growing to peaceful travelers too. Dodge stays
    // within sliding distance of Guard even without a weapon. Keep
    // the bow's cancellation target free while holding a drawn shot.
    if (!g.line.active && !g.cart.active && !g.parade.active && !rowing(&g) &&
        g.p.area!=KITE_SEA && g.p.area!=TRAINING && g.p.area!=MERIDIAN) {
        if ((g.p.school&BED_LESSON) && !s.bowDrop) s.skill[DFDodge]=DFGuardGrow;
        if (canCool(&g) && !g.magic.vent && !g.y && !g.attack && !g.dodge)
            s.skill[DFUse]=DFGuardFrost;
    }
    if (!s.tool || g.p.area==HOME) return s;
    guardSkills(&s);
    int k=hollowOf(g.p.area);
    if (k>=0 && settledIt(&g.p,k)) {
        const Enemy *foe=g.enemy+HOLLOW_FOES+k;
        s.settledHollow=foe->hp<=0 && !foe->fading;
    }
    if (g.attack) {
        const Technique *move=forms+a->form;
        int age=move->duration-g.attack;
        int key=g.attackId==STAFF ? DFCast : g.attackId==BOW ? DFShoot : DFAttack;
        DFActionMeter active=age<move->contact ?
            (DFActionMeter){DFCharge,age/(float)move->contact} :
            age<=move->through ? (DFActionMeter){DFTimingWindow,1} :
            (DFActionMeter){DFRecover,g.attack/(float)(move->duration-move->through)};
        if (a->form==SUNSTRING) {
            key=DFDraw;
            if (drawing(&g))
                active=(DFActionMeter){a->tension==STRING_POWER ? DFCharged : DFCharge,
                                       (fminf(age,NOCKED)+a->tension)/(float)TAUT};
        } else if (a->form==GREAT_TOLL && !a->released && age<NOTE_CLOSE) {
            active=age+1<NOTE_OPEN ? (DFActionMeter){DFCharge,(age+1)/(float)NOTE_OPEN} :
                    (DFActionMeter){DFTimingWindow,(NOTE_CLOSE-age)/(float)(NOTE_CLOSE-NOTE_OPEN+1)};
        }
        if (key==DFDraw && active.signal==DFCharged) s.chargeCue=DFBowReady;
        if (a->form==GREAT_TOLL && !a->released && age+1>=NOTE_OPEN && age<NOTE_CLOSE)
            s.chargeCue=DFMaulReady;
        if (key!=DFDraw && g.attackId==g.p.weapon && !(strikeControl&(SHOT|R))) key=DFAttack;
        m[key]=active;
    }
    if (a->counter && !g.attack && !g.dodge) m[DFAttack]=(DFActionMeter){DFTimingWindow,1};
    else if (a->poised && a->window && !g.attack)
        m[DFAttack]=(DFActionMeter){DFTimingWindow,clamp(a->window/(float)CHAIN_TICKS,0,1)};
    if (!m[DFCast].signal && g.mana<spellCost(&g.p)) m[DFCast]=(DFActionMeter){DFBlocked,1};
    if (s.tool==DFStaffTool && !m[DFAttack].signal && m[DFCast].signal==DFBlocked)
        m[DFAttack]=m[DFCast];
    return s;
}

int dfHostMenuItem(int index, DFMenuItem *item) {
    if (!ready || paused || !appleDisplay.touch || !item || index < 0 || index >= appleDisplay.count)
        return 0;
    const TouchRegion *r = &appleDisplay.regions[index];
    *item = (DFMenuItem){paperLeft()+r->x*layout.scale,layout.y+r->y*layout.scale,
                         r->w*layout.scale,r->h*layout.scale,r->name,r->status,r->selected};
    return 1;
}

int dfHostReadout(int kind, DFMenuItem *item) {
    if (!ready || paused || !appleDisplay.touch || !item) return 0;
    double s = layout.scale;
    if (kind == DFChart && appleDisplay.chart[0]) {
        *item = (DFMenuItem){paperLeft()+28*s,layout.y+61*s,(appleDisplay.atlas.right-28)*s,
                             352*s,appleDisplay.chart,NULL,false};
        return 1;
    }
    if (kind == DFReading && appleDisplay.reading[0]) {
        DFPrompt f = appleDisplay.readingFrame;
        *item = (DFMenuItem){paperLeft()+f.x*s,layout.y+f.y*s,f.w*s,f.h*s,appleDisplay.reading,NULL,false};
        return 1;
    }
    if (g.page != PLAY) return 0;
    if (kind>=DFAlert && kind<DFAlert+appleDisplay.overlay.displayed) {
        int i=kind-DFAlert;
        DFPrompt f=appleDisplay.overlay.messages[i].frame;
        *item=(DFMenuItem){layout.x+f.x*s,layout.y+f.y*s,f.w*s,f.h*s,appleDisplay.overlay.messages[i].text,NULL,false};
        return 1;
    }
    if (kind == DFVitals)
        *item = (DFMenuItem){layout.x+13*s,layout.y+12*s,171*s,93*s,appleDisplay.vitals,NULL,false};
    else if (kind == DFObjective)
        *item = (DFMenuItem){layout.x+199*s,layout.y+12*s,428*s,36*s,appleDisplay.objective,NULL,false};
    else return 0;
    return !!*item->name;
}

static bool localPoint(double *x, double *y) {
    if (!ready || paused || !appleDisplay.touch || !layout.scale) return false;
    *x = (*x - paperLeft()) / layout.scale;
    *y = (*y - layout.y) / layout.scale;
    return *x >= 0 && *y >= 0 && *x < touchWidth() && *y < 480;
}
int dfHostHit(double x, double y) {
    return localPoint(&x, &y) ? dfNavHit(x,y)+1 : 0;
}
DFTapTarget dfHostTapTarget(int hit) {
    if (!ready || paused || hit<=0 || hit>appleDisplay.count) return (DFTapTarget){0};
    const TouchRegion *r=&appleDisplay.regions[hit-1];
    DFTapTarget target={.hit=hit, .context=context(), .site=g.page==PLAY ? dfOfferedSite(&g) : -1,
                        .kind=r->target, .value=r->value, .button=r->button,
                        .rotates=r->target==TOUCH_TURN_RELIC};
    // A second finger must not put down the first finger's pan or
    // toggle crystals after a neighbor changed. Also protect the footer.
    if (g.page==PAN_STACK) {
        const PanPanel *p=&g.pans;
        target.row=p->state;
        target.choice=p->moves;
        target.variant=p->hook+3*(p->from+3*(p->holding+5*p->help));
    } else if (g.page==LAKE_LIGHTS) {
        target.row=g.lake.state;
        target.choice=g.lake.touches;
        target.variant=g.lake.at+8*g.lake.help;
    }
    // Keep the selection on the action itself. Putting the row in the
    // page context would cancel the finger scrolling through the list.
    if (r->target==TOUCH_ACTION || r->target==TOUCH_ORDER ||
        r->target==TOUCH_INGREDIENT || r->target==TOUCH_MEMORY ||
        r->target==TOUCH_PLAYBACK) {
        switch (g.page) {
        case CONTENTS: {
            const QuestList *q=&g.index;
            if (q->work) {
                int job=q->reply ? q->reply : shownJob(&g.p,q->slip);
                target.value=job*VARIANTS+jobVariant(&g.p,q->slip);
            } else if (q->count) target.value=q->ids[q->cursor];
            break;
        }
        case SUPPLIES: case BOOK: case FINERY_BOX: target.row=g.row; break;
        case SHOP: target.row=g.row; target.choice=g.shopNeeds; break;
        case MONEY: target.row=g.row; target.choice=g.money.repair; break;
        case PANTRY:
            target.row=g.hamper.count ? g.hamper.run : g.row;
            target.choice=g.hamper.count;
            target.variant=g.hamper.count ? g.hamper.wagon : g.take;
            break;
        case WAYBILL: target.row=g.row; target.choice=g.deskBook.working; break;
        case INN_BOOK:
            target.row=g.row;
            target.choice=g.lodge.repair;
            target.variant=g.lodge.barter;
            break;
        case COTTAGE_BOOK: target.row=g.drawing.row; break;
        case WORKSHOP:
            if (g.bench.mode<FLOOR_FIGHT) {
                target.row=g.bench.row;
                target.choice=g.bench.choice;
                target.variant=g.bench.page;
            }
            break;
        case MOVES: target.row=g.lesson.form; break;
        case ALBUM: target.row=g.stories.reader; target.choice=g.stories.question; break;
        }
    }
    _Static_assert(sizeof target.name==sizeof r->name, "A tap keeps the whole action name");
    memcpy(target.name,r->name,sizeof target.name);
    return target;
}

bool dfHostTapCurrent(DFTapTarget start) {
    if (!start.hit) return false;
    DFTapTarget end=dfHostTapTarget(start.hit);
    return end.hit && end.context==start.context && end.kind==start.kind &&
           end.site==start.site && end.value==start.value && end.button==start.button &&
           end.row==start.row && end.choice==start.choice && end.variant==start.variant &&
           !strcmp(end.name,start.name);
}

bool dfHostLift(DFTapTarget start,double x,double y) {
    return dfHostHit(x,y)==start.hit && dfHostTapCurrent(start) && dfHostTap(x,y);
}

static const char *sceneName(int subject) {
    if (subject<0) {
        int foe=-subject-1;
        return dfCanFocus(&g,foe) && foesNear(&g,SIGHT_FOE)>=2 ? encounters[foe].name : NULL;
    }
    if (dfPedalInReach(&g,subject-1)) return sites[subject-1].name;
    if (subject>0 && subject==dfOfferedSite(&g)+1)
        for (int i=0;i<appleDisplay.count;++i) {
            const TouchRegion *r=appleDisplay.regions+i;
            if (r->target==TOUCH_ACTION && r->button==A && *r->name) return r->name;
        }
    return NULL;
}

int dfHostSceneCount(void) {
    return ready && !paused && appleDisplay.touch && appleDisplay.page==PLAY &&
           g.page==PLAY && !g.pen.open ? dfWorldCount() : 0;
}

DFSceneTarget dfHostSceneHit(double x,double y) {
    DFSceneTarget empty={0};
    if (!dfHostSceneCount() || dfHostHit(x,y)) return empty;
    int subject=dfWorldHit(&g,layout.screenWidth,layout.screenHeight,x,y);
    if (!subject) return empty;
    DFMenuItem readout;
    for (int i=0;i<DFReadoutCount;++i)
        if (dfHostReadout(i,&readout) && x>=readout.x && x<readout.x+readout.w &&
            y>=readout.y && y<readout.y+readout.h) return empty;
    // Combat strips and message panels can cover a face in tight quarters.
    const DFPlayOverlay *o=&appleDisplay.overlay;
    double u=(x-layout.x)/layout.scale,v=(y-layout.y)/layout.scale;
    for (int i=o->controls;i<o->count;++i) {
        DFPrompt r=o->occupied[i];
        if (u>=r.x && u<r.x+r.w && v>=r.y && v<r.y+r.h) return empty;
    }
    const char *name=sceneName(subject);
    if (!name) return empty;
    DFSceneTarget result={.subject=subject,.context=context()};
    snprintf(result.action,sizeof result.action,"%s",name);
    return result;
}

bool dfHostSceneLift(DFSceneTarget start,double x,double y) {
    if (!start.subject) return false;
    DFSceneTarget end=dfHostSceneHit(x,y);
    return start.context==end.context && start.subject==end.subject &&
           !strcmp(start.action,end.action) && dfNavScene(end.subject,end.context);
}

// Supply VoiceOver with a point on the visible body. A villager's chest
// may be behind a shoulder or a control while their face is clear.
bool dfHostSceneItem(int index,const DFControlPlan *plan,DFSceneTarget *target,DFMenuItem *item) {
    if ((unsigned)index>=(unsigned)dfHostSceneCount()) return false;
    // A shoulder, tree or hovering companion can cover the middle of
    // a door. Try each side of the upper panel before giving up. Every
    // candidate must still pass the normal game, control and ray checks.
    static const float points[][2]={
        {DF_SCENE_FOCUS,0},{.81f,0},{.4f,0},{.53f,.55f},{.53f,-.55f},{.23f,0},
        {.76f,.68f},{.76f,-.68f},{.29f,.68f},{.29f,-.68f},
        {.92f,0},{.92f,-.54f},{.92f,.54f}
    };
    int samples=COUNT(points);
    for (int i=0;i<samples;++i) {
        Point p;
        int id=i<COUNT(points) ?
            dfWorldCenter(index,layout.screenWidth,layout.screenHeight,points[i][0],points[i][1],&p) :
            dfWorldJamb(index,layout.screenWidth,layout.screenHeight,i-COUNT(points),&p);
        if (!i && (!id || !sceneName(id))) return false;
        if (!i && id>HOLLOW_DOOR && id<=HOLLOW_DOOR+LAIR_PROPS) samples+=DFJambSamples;
        if (!id || p.x<22 || p.x>layout.screenWidth-22 || p.z<22 || p.z>layout.screenHeight-22 ||
            (plan && dfControlHit(plan,p.x,p.z)>=0)) continue;
        DFSceneTarget tap=dfHostSceneHit(p.x,p.z);
        if (tap.subject!=id) continue;
        *target=tap;
        *item=(DFMenuItem){p.x-22,p.z-22,44,44,target->action,"",id<0 && g.fight.chosen==-id};
        return true;
    }
    return false;
}

bool dfHostPostLook(double x,double y) {
    if (!ready || paused || !appleDisplay.touch || !dfPostCard(&g) ||
        dfInputControllerActive() || x<insets.left || y<insets.top ||
        x>layout.screenWidth-insets.right || y>layout.screenHeight-insets.bottom ||
        dfHostHit(x,y)) return false;
    DFMenuItem paper;
    return dfHostReadout(DFReading,&paper) && (y<paper.y-4 || y>paper.y+paper.h+4);
}

// Keep the post fixed under the rider. Use the same per-tick turn and
// inversion as the free flight camera, without running its autopilot.
static bool lookFromPost(Cmd c) {
    if (!dfPostCard(&g) || dfInputControllerActive() || !appleDisplay.touch ||
        c.hit || (!c.turn && !c.tilt)) return false;
    if (!appleDisplay.air.postEdge)
        appleDisplay.air.postEdge=appleDisplay.readingFrame.y<100 ? 1 : -1;
    float gain=.016f+.006f*g.opt.speed;
    Flight *f=&g.flight;
    f->orbit=remainderf(f->orbit+gain*c.turn,2*PI);
    g.pitch=clamp(g.pitch+gain*c.tilt*(g.opt.invert ? -1 : 1),-.21f,.94f);
    f->looking=82;
    return true;
}

int dfHostReadingTap(double x,double y) {
    if (!localPoint(&x,&y) || g.page!=TALK || !appleDisplay.tapReading) return 0;
    DFPrompt f=appleDisplay.readingFrame;
    return x>=f.x && x<f.x+f.w && y>=f.y && y<f.y+f.h;
}
int dfHostPress(double x, double y) {
    return localPoint(&x, &y) ? dfNavPress(&g,x,y) : 0;
}
// No scrolling on the maintenance floor. Keep a resting thumb on
// Brake or Guard anywhere inside its target, even after a long drift.
// Crossing a boundary (including Brake becoming Turn) drops ownership.
bool dfHostKeepPress(int button,double x,double y,double distance) {
    if (!button || dfHostPress(x,y)!=button) return false;
    return distance<=18 || button==SHOT || (g.page==LOW_SONG && button==A) ||
           (g.page==WORKSHOP && onActionFloor(&g));
}
// Rise and Dive form a single track. Keep a four-point seam on each
// side so a resting thumb can cross the painted gap without oscillating.
// Use the actual hit frames in points, including mirrored and short layouts.
int dfHostAltitude(int held,double x,double y) {
    if ((held!=Y && held!=B) || !isfinite(x) || !isfinite(y)) return 0;
    DFMenuItem rise={0}, dive={0};
    for (int i=0;i<appleDisplay.count;i++) {
        const TouchRegion *r=appleDisplay.regions+i;
        if (r->target!=TOUCH_PRESS) continue;
        if (r->button==Y && !dfHostMenuItem(i,&rise)) return 0;
        if (r->button==B && !dfHostMenuItem(i,&dive)) return 0;
    }
    if (!rise.w || !dive.w || x<fmax(rise.x,dive.x) || x>=fmin(rise.x+rise.w,dive.x+dive.w) ||
        y<rise.y || y>=dive.y+dive.h) return 0;
    return y>=dive.y+4 ? B : y<rise.y+rise.h-4 ? Y : held;
}
// UIKit can coalesce a fast sweep across several keys into one movement.
// Hit cells cover the entire playing surface, including the key seams.
int dfHostKey(int prior, double x, double y) {
    if (appleDisplay.page!=BAND_PAGE || !localPoint(&x,&y)) return 0;
    int key=dfNavHit(x,y);
    if (key<0 || appleDisplay.regions[key].target!=TOUCH_PRESS) return 0;
    int first=key;
    if (prior>0 && prior<=appleDisplay.count && appleDisplay.regions[prior-1].target==TOUCH_PRESS) {
        if (key==prior-1) return prior;
        first=prior-1+(key>prior-1 ? 1 : -1);
    }
    for (int i=first;;i+=key>i ? 1 : -1) {
        TouchRegion *r=&appleDisplay.regions[i];
        if (r->target==TOUCH_PRESS) dfInputKey(r->button);
        if (i==key) break;
    }
    return key+1;
}
int dfHostSliderPercent(int hit) {
    if (!ready || paused || hit<=0 || hit>appleDisplay.count || !layout.scale || !appleDisplay.touch ||
        appleDisplay.regions[hit-1].target!=TOUCH_TRACE) return -1;
    if (g.page==MOVES) return (int)lround(100.*g.lesson.time/touchLessonEnd(&g));
    if (g.page!=MAP || g.desk.mode!=TRACE_PATH || g.desk.lastStop<1) return -1;
    return (int)lround(100.*g.desk.stop/g.desk.lastStop);
}
void dfHostAdjustSlider(int hit,int direction) {
    if (dfHostSliderPercent(hit)<0 || !direction) return;
    if (g.page==MAP) {
        dfHostScroll(1,direction);
        return;
    }
    const TouchRegion *r = appleDisplay.regions+hit-1;
    int end = touchLessonEnd(&g);
    double t = clamp(g.lesson.time+(direction>0 ? 3 : -3),0,end)/end;
    dfNavQueue(hit-1,r->x+r->value+t*(r->w-2*r->value),0);
}
int dfHostScrub(int hit, double x) {
    if (dfHostSliderPercent(hit) < 0 || !isfinite(x)) return 0;
    dfNavQueue(hit-1,(x-paperLeft())/layout.scale,0);
    return 1;
}
int dfHostReelStart(int hit, double x, double *cursor, double *span) {
    if (!ready || paused || g.page != ANGLING || hit <= 0 || hit > appleDisplay.count ||
        !layout.scale || !appleDisplay.touch) return 0;
    const TouchRegion *r = &appleDisplay.regions[hit-1];
    if (r->target != TOUCH_PRESS || r->button != A ||
        (r->value != REEL_FLOAT && r->value != REEL_BAND)) return 0;
    *span = 188 * layout.scale;
    *cursor = r->value == REEL_FLOAT ? g.rod.cursor : (x-layout.x-320*layout.scale)/(*span);
    return 1;
}
int dfHostTap(double x, double y) {
    if (!localPoint(&x, &y)) return 0;
    int hit = dfNavHit(x, y);
    if (hit < 0) return 0;
    if (appleDisplay.regions[hit].target==TOUCH_ADJUST) {
        if (g.page!=PAD_CHECK) return 0;
        if (appleDisplay.regions[hit].value==TOUCH_FEEDBACK)
            dfHostSetFeedback(!dfHostFeedback());
        else if (appleDisplay.regions[hit].value==TOUCH_CAMERA)
            dfTouchSetCameraFollow(!dfTouchCameraFollow());
        else if (appleDisplay.regions[hit].value==TOUCH_PLACE_BUTTONS)
            wantsLayout=true;
        else return 0;
        return 1;
    }
    dfNavQueue(hit, x, y);
    return 1;
}
bool dfHostFeedback(void) { return !appleDisplay.quietFeedback; }
void dfHostSetFeedback(bool on) { appleDisplay.quietFeedback=!on; }
bool dfHostTakeLayoutRequest(void) {
    bool show=wantsLayout && ready && !paused && g.page==PAD_CHECK;
    wantsLayout=false;
    return show;
}
void dfHostScroll(int horizontal, int steps) { if (!paused) dfNavScroll(horizontal, steps); }
void dfHostSetReduceMotion(bool enabled) { appleDisplay.reduceMotion=enabled; }
void dfHostTurn(double radians) {
    if (!ready || paused || !appleDisplay.touch || (!fittingRoom(&g) && g.page!=MOVES && g.page!=KEEPSAKES && !dfFriendPortrait(&g)) || g.pen.open ||
        !isfinite(radians) || !radians) return;
    DFMirrorState *m = &appleDisplay.mirror;
    if (fittingRoom(&g) && m->key && m->offset) {
        // Grab the angle currently visible, even midway through a button turn.
        // Discard the old target before the next interpolation snapshot.
        g.spin = m->target = remainderf(m->angle,2*PI);
        m->offset = 0;
        dfMotionReset();
    }
    dfNavTurn(&g,radians);
}
void dfHostPoint(float x, float z) { if (!paused) dfNavPoint(x,z); }
void dfHostSlide(double x,double y,double span,double dx,double dy) {
    if (ready && !paused && g.page==STAR_SCOPE && g.p.area!=HOME && span>0)
        dfNavPoint(x+dx/span,y+dy/span);
}
void dfHostZoom(int steps) { if (!paused) dfNavZoom(steps); }
void dfHostMap(void) { if (!paused) dfNavMap(); }
void dfHostCancel(void) { dfNavCancel(); }

int dfHostSelectScout(void) {
    if (!ready || g.page != TITLE || g.shelf.mode || g.slotState[2] <= 0) return 0;
    const Save *p = &g.shelf.traveler[2];
    char name[NAME_LETTERS+1];
    travelerName(p, name);
    if (strcmp(name, "Scout") || weaponCount(p) < 3 || pageCount(finishedStories(p)) < 2)
        return 0;
    g.row = 2;
    return 1;
}

void dfHostSetController(int active, unsigned buttons, float lx, float ly, float rx, float ry,
                         float lt, float rt) {
    if (paused) return;
    if (active != dfInputControllerActive()) {
        if (active && g.page==MOVES) g.lesson.paused = false;
        dfInputFocusLost();
        dfControllerSetActive(active);
        dfNavCancel();
    }
    appleDisplay.touch = !active;
    g.pad = (PadState){.connected = active, .buttons = buttons, .axes = {lx,-ly,rx,-ry,lt,rt}};
    padX = rx;
    padY = -ry;
    if (active) {
        dfControllerSetMove(lx, ly);
        dfControllerSetHeld(buttons);
    }
}

const char *dfHostError(void) { return errorText; }
int dfHostPage(void) { return ready ? (int)g.page : 0; }
int dfHostReady(void) { return ready ? 1 : 0; }
const void *dfHostGame(void) { return &g; }

int dfHostStart(const char *dataDir, const char *resourcesDir) {
    if (ready)
        return 1;
    errorText[0] = 0;
    if (!dataDir || !*dataDir || !resourcesDir || !*resourcesDir) {
        snprintf(errorText, sizeof errorText, "missing data or resource directory");
        return 0;
    }
    if (!storage(dataDir)) {
        snprintf(errorText, sizeof errorText, "cannot lock save directory: %s", dataDir);
        return 0;
    }
    if (!artLoad(resourcesDir)) {
        snprintf(errorText, sizeof errorText, "art: %s", artLoadError());
        appleStorageClose();
        return 0;
    }
    if (!dfGLInit()) {
        snprintf(errorText, sizeof errorText, "metal: %s", dfGLLastError());
        artUnload();
        appleStorageClose();
        return 0;
    }
    world();
    init(&g);
    if (!renderer(&g)) {
        snprintf(errorText, sizeof errorText, "renderer initialization failed. %.450s", dfGLLastError());
        dfGLDrain();
        shutdownGL();
        dfGLShutdown();
        artUnload();
        appleStorageClose();
        return 0;
    }
    // The score cursor, voice envelopes and intentional rests belong to
    // this session. Route and media-service repairs replace only the queue.
    mixInit(&mixer);
    dfInputInit();
    queuedControl=strikeControl=0;
    dfMotionReset();
    dfMotionClearAction();
    // Hand and foot interpolation belong to the running game. A new
    // Metal device can resume in the middle of a step or a swing.
    appleResetManners();
    dfTracksReset();
    fastFrames = previewFrames = 0;
    dfNavCancel();
    appleDisplay.touch = true;
    paused = false;
    acc = 0;
    ready = hasRenderer = true;
    return 1;
}

void dfHostStop(void) {
    if (!ready)
        return;
    dfGLDrain();
#ifdef DF_MEASURE_JOURNEY
    measuringJourney=false;
    dfAudioMeasurement(0);
#endif
    dfHostProfile(NULL);
    dfAudioClose();
    if (hasRenderer) {
        shutdownGL();
        dfGLShutdown();
        hasRenderer=false;
    }
    artUnload();
    appleStorageClose();
    dfInputFocusLost();
    dfNavCancel();
    layout = (DFTouchLayout){0};
    wantsLayout=false;
    appleDisplay = (AppleDisplay){.wide = 1, .qualityCap = 3};
    surfaceW = surfaceH = 0;
    padX = padY = 0;
    ready = false;
}

DFDisplayPlan dfHostDisplayPlan(int maxHz, int thermal, bool lowPower) {
    int hz = maxHz > 0 ? maxHz : 60;
    int limit = thermal >= 3 ? 30 : (thermal || lowPower) ? 60 : 120;
    int quality = thermal >= 3 ? 0 : (thermal >= 2 || lowPower) ? 1 : thermal ? 2 : 3;
    return (DFDisplayPlan){hz < limit ? hz : limit, quality};
}

static bool cityModel(void) {
    return g.page==ROOT_RUN && g.leaf.state==MAP_OF_MARCH;
}

bool dfHostFastMotion(void) {
    // Sample the Warden's moving reply at gameplay cadence. Once the
    // final word has settled, use the usual rate for waiting on a tap.
    if (ready && g.page==TALK && g.speaking>=152) return false;
    if (ready && cityModel()) return g.leaf.tick<360 || previewFrames>0;
    if (ready && g.page==KEEPSAKES) return previewFrames>0;
    if (ready && dfPostCard(&g) && previewFrames>0) return true;
    return ready && (g.page==PLAY || g.page==ANGLING || dfMotionFlight(&g) || dfMotionActivity(&g) ||
                     (g.page==MOVES && !g.lesson.paused) ||
                     (previewFrames>0 && !g.pen.open && (fittingRoom(&g) || dfFriendPortrait(&g))));
}

void dfHostConfigureDisplay(int hz, int qualityCap) {
    if (hz <= 0 || hz > 120 || qualityCap < 0 || qualityCap > 3) return;
    if (screenHz != hz) {
        dfMotionReset();
        fastFrames = 0;
    }
    screenHz = hz;
    appleDisplay.qualityCap = qualityCap;
}

void dfHostSetControlFrames(const DFControlPlan *visible) {
    DFPlayOverlay *o=&appleDisplay.overlay;
    _Static_assert(DFControlCount+10<=COUNT(o->occupied),"Control and message capacity");
    _Static_assert(DFReadoutCount-DFAlert==COUNT(o->messages),"Message readouts");
    o->controls=0;
    o->movementRight=visible->movementRight;
    if (layout.scale<=0) return;
    appleDisplay.prompt=(DFPrompt){visible->promptX,visible->promptY,
                                  visible->promptWidth,visible->promptHeight};
    for (int i=0;i<DFControlCount;++i) {
        DFControlFrame b=visible->controls[i];
        if (!b.size) continue;
        double r=.5*b.size;
        int x=(int)floor((b.x-r-layout.x)/layout.scale);
        int y=(int)floor((b.y-r-layout.y)/layout.scale);
        int right=(int)ceil((b.x+r-layout.x)/layout.scale);
        int bottom=(int)ceil((b.y+r-layout.y)/layout.scale);
        if (x<640 && right>0 && bottom>0 && y<480)
            o->occupied[o->controls++]=(DFPrompt){x,y,right-x,bottom-y};
    }
}

void dfHostSetSurfaceSize(double pointW, double pointH, double drawableW, double drawableH,
                          double scale, double safeLeft, double safeRight, double safeTop,
                          double safeBottom) {
    (void)scale;
    if (pointW <= 0 || pointH <= 0 || drawableW < 1 || drawableH < 1) return;
    // UI and presentation always match the screen. The scene alone
    // scales with the selected quality and per-frame pixel budget.
    surfaceW = (int)round(drawableW);
    surfaceH = (int)round(drawableH);
    double w = pointW - safeLeft - safeRight, h = pointH - safeTop - safeBottom;
    if (w <= 0 || h <= 0) return;
    // UIKit has cancelled the old contacts. Re-evaluate which half
    // of the new view is clear without turning the rider or taking a choice.
    if (pointW!=layout.screenWidth || pointH!=layout.screenHeight ||
        safeLeft!=insets.left || safeTop!=insets.top ||
        safeRight!=insets.right || safeBottom!=insets.bottom)
        appleDisplay.air.postEdge=0;
    insets.left=safeLeft;
    insets.top=safeTop;
    insets.right=safeRight;
    insets.bottom=safeBottom;
    layout.screenWidth=pointW;
    layout.screenHeight=pointH;
    layout.scale = fmin(w / 640., h / 480.);
    appleDisplay.panelLimit = 2*(int)floor(fmin(460.,w*.5/layout.scale));
    appleDisplay.minTap = (int)ceil(44./layout.scale);
    layout.x = safeLeft + fmax(0,w - 640 * layout.scale) * .5;
    layout.y = safeTop + fmax(0,h - 480 * layout.scale) * .5;
    appleDisplay.width = surfaceW;
    appleDisplay.height = surfaceH;
    appleDisplay.x = (int)round(layout.x * surfaceW / pointW);
    appleDisplay.y = (int)round(layout.y * surfaceH / pointH);
    appleDisplay.hudWidth = (int)round(640 * layout.scale * surfaceW / pointW);
    appleDisplay.hudHeight = (int)round(480 * layout.scale * surfaceH / pointH);
    // Use the complete button set to avoid jumping when a weapon unfolds.
    DFTouchLayout full = layout;
    full.home = 0;
    full.armed = 1;
    DFControlPlan plan = dfPlayLayout(full,safeLeft,safeTop,w,h,true);
    dfHostSetControlFrames(&plan);
}
// A failed submission can include a streamed terrain cell, atlas
// replacement or room. The CPU cache no longer knows which writes made
// it to the GPU. Stop time and discard only the renderer. The live game,
// storage lock, loaded art and mixer remain owned by this host.
void dfHostReleaseRenderer(void) {
    if (!ready || !hasRenderer) return;
    dfRememberCountryBands(&savedBands);
    dfNavCancel();
    dfInputFocusLost();
    padX=padY=0;
    dfMotionReset();
    fastFrames=previewFrames=0;
    acc=0;
    dfGLDrain();
    shutdownGL();
    dfGLShutdown();
    hasRenderer=false;
}
int dfHostRestoreRenderer(void) {
    if (!ready || paused || hasRenderer) return 0;
    if (!dfGLInit()) {
        snprintf(errorText,sizeof errorText,"Metal recovery failed. %.450s",dfGLLastError());
        return 0;
    }
    bool built=renderer(&g);
    // Include the actual material uploads and first landscape draws
    // in recovery. Keep the player paused if this queue also fails.
    dfGLDrain();
    if (built && !dfMetalInterrupted() && !*dfGLLastError()) built=dfRestoreCountry(&g);
    if (!built || *dfGLLastError() || dfMetalInterrupted()) {
        snprintf(errorText,sizeof errorText,"Scene recovery failed. %.450s",dfGLLastError());
        shutdownGL();
        dfGLShutdown();
        return 0;
    }
    // Prime views travel across every district. Bring back the player's
    // horizon only after a successful rebuild, including on a later retry.
    dfResumeCountryBands(&savedBands);
    hasRenderer=true;
    errorText[0]=0;
    dfInputContextChanged();
    dfMetalResetProfile(profile!=NULL);
    return 1;
}
int dfHostGraphicsInterrupted(void) {
    return ready && (!hasRenderer || dfMetalInterrupted());
}
void dfHostReleaseFrames(void) {
    if (ready && hasRenderer) dfDiscardTargets();
}
int dfHostGraphicsPressure(void) {
    return ready && hasRenderer && dfMetalMemoryPressure();
}
void dfHostPause(void) {
    if (paused) return;
    paused = true;
    if (profile) fflush(profile);
    dfNavCancel();
    padX = padY = 0;
    dfAudioPause();
    dfGLDrain();
    dfInputFocusLost();
    dfMotionReset();
    fastFrames = previewFrames = 0;
    appleDisplay.mirror.key = 0;
    acc = 0;
}
void dfHostResume(void) {
    paused = false;
    dfInputContextChanged();
    acc = 0;
}

void dfHostFrame(double dt, void *metalLayer, void *drawable, double budgetMs) {
    if (!ready || paused || !hasRenderer) return;
    if (dfMetalInterrupted()) {
        snprintf(errorText,sizeof errorText,"GPU interrupted. %.450s",dfGLLastError());
        return;
    }
    double start = nowMs();
    if (!(dt > 0))
        dt = 1.0 / 60.0;
    double frameMs = dt*1000.;
    stats.frame = stats.frame ? stats.frame + (frameMs-stats.frame)*.075 : frameMs;
    if (dt > 0.1)
        dt = 0.1; // never fast-forward after a stall or resume
    visitFrame(&g, dt * 1000., true);
    // targetTimestamp differences can be nanoseconds short of a tick.
    // Only correct round-off at the boundary, preserving fractional time.
    double whole = round((dt + acc) * 60.) / 60.;
    if (whole > 0 && fabs(dt+acc-whole) < 1.e-7) dt = whole-acc;
    if (screenHz > 60 && dfHostFastMotion() && dt < .0159)
        fastFrames = 3;
    else if (fastFrames > 0)
        fastFrames--;
    if (!fastFrames) dfMotionReset();
    int n = ticks(&acc, dt);
#ifdef DF_MEASURE_JOURNEY
    if (measuringJourney && n>dfHostJourneyTotal()-journeyTick)
        n=dfHostJourneyTotal()-journeyTick;
#endif
    unsigned flightHeld=0, previousCourse=0, nextCourse=0;
    double touchToStep = -1;
    uint64_t audioTime = 0;
    DFAudioStep audioStep;
    if (profile) audioStep=(DFAudioStep){0};
    if (n && touchReceived) {
        touchToStep = nowMs() - touchReceived;
        touchReceived = 0;
    }
    for (int j = 0; j < n; j++) {
        if (fastFrames && j == n-1) dfMotionBeforeStep(&g);
        Cmd c = dfInputBuild(&g, 1);
        if (dfInputControllerActive()) {
            Point look = shapeStick(padX, padY, deadPercent(g.opt.deadzone) * .01f);
            c.turn = look.x;
            c.tilt = look.z;
        }
        int before = context();
        float spin = g.spin, turn = g.leaf.turn;
        bool close = g.closeUp;
        int portrait = dfFriendPage(&g) ? g.row : -1;
        if (appleDisplay.touch) dfNavApply(&g, &c);
#ifdef DF_MEASURE_JOURNEY
        if (measuringJourney) c=dfJourney[journeyTick].input;
#endif
        if (profile && dfWingMode(&g)) {
            flightHeld=c.held;
            // Keep short course taps even if a later tick shares this frame.
            previousCourse+=!!(c.hit&LEFT);
            nextCourse+=!!(c.hit&RIGHT);
        }
        visitInput(&g, c);
        // A tap may be over by the time a queued swing starts. Keep the
        // timing ring on the initiating control through the follow-through.
        unsigned intent=c.hit&(X|R|SHOT);
        if (!intent) intent=g.fight.action.queued ? queuedControl : c.held&(X|R|SHOT);
        bool atRail=g.bout.running && g.bout.rail;
        bool pan=lookFromPost(c);
        dfMotionStep(&g, c);
        if (!dfPostCard(&g)) appleDisplay.air.postEdge=0;
        // Each sitter greets you face on. Keep its rotation through Notes,
        // and leave the next outfit or other animal at its own starting pose.
        if (portrait!=(dfFriendPage(&g) ? g.row : -1)) g.spin=0;
        if (appleDisplay.touch && !atRail && g.bout.running && g.bout.rail) {
            // The start interaction faces the stool. Turn toward the ring
            // once, then give every subsequent pan back to the player.
            Enemy *owl=g.enemy+CAPTAIN;
            g.p.yaw=atan2f(.5f*(g.bout.pupil.x+owl->x)-g.p.x,
                           .5f*(g.bout.pupil.z+owl->z)-g.p.z);
            g.face=g.p.yaw;
            g.pitch=g.opt.firstPerson ? .099f : .174f;
            updateCamera(&g,true);
            dfMotionReset();
        }
        queuedControl=g.fight.action.queued ? intent : 0;
        if (g.page==PLAY && g.attack && g.attack==forms[g.fight.action.form].duration)
            strikeControl=intent;
        dfMotionAdvance(&g);
        dfTracksStep(&g);
        dfNavAfterStep(&g);
        if (dfPostCard(&g)) {
            if (pan) previewFrames=12;
            else if (previewFrames>0) --previewFrames;
        } else if (cityModel()) {
            if (turn!=g.leaf.turn) previewFrames=24;
            else if (previewFrames>0) --previewFrames;
        } else if (g.page==KEEPSAKES) {
            appleDisplay.mirror.key=0;
            if (g.spin!=spin) previewFrames=24;
            else if (previewFrames>0) --previewFrames;
        } else if ((!fittingRoom(&g) && !dfFriendPortrait(&g)) || g.pen.open) {
            previewFrames = 0;
            appleDisplay.mirror.key = 0;
        } else if (g.spin!=spin || g.closeUp!=close) previewFrames = 24;
        else if (previewFrames>0) --previewFrames;
        if (!j || g.sound) {
            uint64_t begin = profile ? dfMonotonicTicks() : 0;
            dfAudioSync(&g, updateAudio, profile ? &audioStep : NULL);
            if (profile) audioTime += dfMonotonicTicks() - begin;
        }
        if (g.save) finishSave(&g);
        if (g.page == TITLE && !g.shelf.mode && g.row > TRAVELERS)
            g.row = (c.hit & UP) ? TRAVELERS : 0;
        if (before != context()) {
            // A transition blocks already-held actions until lifted and drops
            // stale camera motion; a new tap may latch for the next tick.
            dfInputContextChanged();
            dfNavCancel();
        }
#ifdef DF_MEASURE_JOURNEY
        if (measuringJourney && !verifyJourney()) {
            n=j+1;
            break;
        }
#endif

    }
    double renderStart = nowMs();
    stats.sim = renderStart-start;
    if (!dfGLBeginFrame(surfaceW ? surfaceW : 640, surfaceH ? surfaceH : 480, metalLayer)) {
        snprintf(errorText, sizeof errorText, "surface: %s", dfGLLastError());
        return;
    }
    errorText[0] = 0;
    if (drawable) dfGLUseDrawable(drawable);
    // At 120 Hz a half-step of history is enough. At other cadences a
    // full step spans each display interval without predicting a collision.
    float phase = (float)(acc*60.);
    if (screenHz == 120 && fabs(dt-1./120.) < .0001) phase += .5f;
    Game *picture = fastFrames ? dfMotionSample(&g,phase) : &g;
#ifdef DF_MEASURE_JOURNEY
    dfWolfFrame=(DFWolfFrame){0};
#endif
    if (!dfMotionDraw(picture,&g)) {
        snprintf(errorText, sizeof errorText, "frame failed in %s", places[g.p.area].name);
        return;
    }
    double presentStart = nowMs();
    stats.render = presentStart - renderStart;
    if (metalLayer) {
        if (!dfGLPresent(profile ? samples : -1))
            snprintf(errorText, sizeof errorText, "present: %s", dfGLLastError());
    }
#ifdef DF_REPLAY_AUDIT
    if (!metalLayer) {
        // Attribute a failed offscreen command to the frame that
        // submitted it. No further simulated input before the result.
        dfGLDrain();
        if (dfMetalInterrupted())
            snprintf(errorText,sizeof errorText,"GPU interrupted. %.450s",dfGLLastError());
    }
#endif
    stats.present = nowMs() - presentStart;
    if ((profile || g.opt.stats) && samples%60 == 0) stats.rss = residentKiB();
    if (profile) {
        DFAudioMetrics audio = dfAudioMetrics();
        DFMetalMetrics m = dfMetalMetrics();
        int charged=0,quick=0,spells=0;
        if (g.page==PLAY) for (int i=0;i<PROJECTILES;++i) {
            const Missile *b=g.fight.shots+i;
            if (b->left<=0 || b->owner>=0) continue;
            if (b->weapon==STAFF) ++spells;
            if (b->weapon==BOW) {
                if (b->charged) ++charged;
                else ++quick;
            }
        }
        int opponent=g.page==PLAY ? frameOpponent(&g) : -1;
        const Enemy *target=opponent>=0 ? g.enemy+opponent : NULL;
        const Bout *rail=g.bout.running && g.bout.rail ? &g.bout : NULL;
        Point stick=dfInputTouchVector();
        fprintf(profile, "%d,%d,%d,%d,%.3f,%d,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%d,%.3f,%d,%u,%d,%d,%.6f,%.3f,%llu,%u,%u,%u,%u,%u,%u,"
                "%llu,%llu,%u,%u,%u,%u,%u,%u,%u,%u,%u,%.3f,%.4f,%.4f,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%d,%.3f,%.3f,%u,%d,%d,%d,"
                "%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.6f,%d,%.4f,%.4f,%.5f,%.5f,%d,%d,%u,%d,%d,%d,%d,%d,%d"
                ",%d,%d,%.6f,%.6f,%d,%d,%d,%.5f",
                samples, g.page, g.p.area, screenHz, frameMs, n, stats.sim, stats.render,
                stats.present, m.gpuMs, m.presented, appleDisplay.sceneWidth, appleDisplay.sceneHeight,
                m.triangles, m.draws, m.uploadBytes, m.residentDraws, m.passes,
                m.shadowDraws, m.shadowTriangles, m.shadowSize, appleDisplay.qualityCap,
                appleDisplay.poseBack, stats.rss, m.allocatedKiB, m.gpuFrame, m.displayFrame,
                m.displaySeconds, m.displayDelayMs,
                (unsigned long long)dfAudioSamples(), m.localLights, m.particles, m.shadowLevels, m.plants, m.plantDraws, m.precipitation,
                (unsigned long long)audio.audible,(unsigned long long)audio.stereo,
                audio.starts,audio.failures,audio.longGaps,audio.maxGapUS,audio.maxMixUS,
                m.figureRigs,m.figureTriangles,m.figureStoreKiB,m.figureUploadBytes,
                g.gait.speed,g.p.yaw,g.view.pitch,g.shield,g.fight.parry,g.dodge,
                drawing(&g) ? 100*g.fight.action.tension/STRING_POWER : -1,charged,quick,spells,
                audio.queueUS,audio.firstUS,audio.peakRun,audio.peakCall,audio.peakPhase,
                audio.inactiveCalls,audio.inactiveGaps,audio.inactiveMaxUS,audio.deviceIO,
                appleDisplay.overlay.movementRight,
                g.p.hp, g.attack ? g.fight.action.form : -1, g.attack, opponent,
                target ? target->hp : 0, target ? target->wind : 0,
                target ? dist(target->x-g.p.x,target->z-g.p.z) : 0,
                m.streamWaitMs, m.drawableWaitMs, drawable!=NULL, budgetMs, touchToStep, touchCues,
                rail ? (rail->guard ? BY_ANSWER : rail->called) : 0,
                rail ? rail->feathers : -1, rail ? rail->breaths : -1,
                surfaceW,surfaceH,layout.screenWidth,layout.screenHeight,
                insets.left,insets.top,insets.right,insets.bottom,layout.scale,
                dfTouchCameraFollow(),stick.x,stick.z,g.p.x,g.p.z,
                g.party.pet[HARE].active,g.party.pet[BELLWING].active,g.p.crypt,g.p.gold,g.p.xp,
                g.enemy[UNDERTOW].hp,g.enemy[UNDERTOW].wind,g.enemy[UNDERTOW].attacks,
                g.enemy[UNDERTOW].move,g.wind.voyage,g.wind.tick,g.wind.glance,g.wind.tilt,
                g.wind.centering,g.p.riding,g.whistle,g.y);
        // Report the last delivered command on frames with ticks. A
        // presentation-only sample carries the pose without fresh input.
        const WindTrip *w=&g.winds;
        const Flight *f=&g.flight;
        int flight=dfWingMode(&g);
        bool sea=flight==DFRimeWings;
        if (flight)
            fprintf(profile,",%d,%.4f,%.4f,%.5f,%.5f,%.5f,%d,%d,%d,%d,%d,%d,%d",
                    flight,sea ? f->speed : w->speed,sea ? f->altitude : w->y,sea ? f->turn : w->turn,
                    sea ? f->bank : w->bank,sea ? f->orbit : w->orbit,sea ? f->goal : w->goal,
                    sea ? f->steer : w->steer,sea ? 0 : w->loop,sea ? 0 : w->flap,sea ? f->recall : w->home,
                    !!(flightHeld&SPRINT),!!(flightHeld&Y)-!!(flightHeld&B));
        else fputs(",0,0,0,0,0,0,0,0,0,0,0,0,0",profile);
        fprintf(profile,",%u,%u,%u,%d",previousCourse,nextCourse,
                (unsigned)(g.p.winds&EVERY_LABEL)/LABEL_GOT,flight==DFRoundWings ? w->hold : 0);
        fprintf(profile,",%u,%d,%llu,%u",dfAudioTakeEvents(),dfAudioIsRunning(),
                (unsigned long long)(audioTime/1000),gripBuilds);
        DFAudioGap gap=audioStep.gap;
        fprintf(profile,",%u,%llu,%llu,%u,%u,%u,%u,%u,%u,%u",audioStep.calls,
                (unsigned long long)(audioStep.waitNS/1000),(unsigned long long)(audioStep.workNS/1000),
                audioStep.maxEnqueueUS,gap.intervalUS,gap.previousUS,gap.mixUS,gap.enqueueUS,
                gap.gameUS,gap.updates);
#ifndef DF_MEASURE_JOURNEY
        fputc('\n',profile);
#else
        if (samples%60==0) sampleMemory();
        int wind=0,pounce=0,retreat=0;
        for (int i=ASH_WOLVES;i<CRYPT_FOES;i++) {
            if (!(dfWolfFrame.actors&(1u<<(6+i-ASH_WOLVES)))) continue;
            const Enemy *wolf=g.enemy+i;
            wind+=!!wolf->wind;
            pounce+=!wolf->fading && !!wolf->pounce;
            retreat+=!!wolf->fading;
        }
        fprintf(profile,",%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.5f,%d,%d",dfWolfFrame.actors,dfWolfFrame.triangles,
                heldJob(&g.p,ESCORT)==KEVIN_HOME ? jobProgress(&g.p,ESCORT) : -1,
                heldJob(&g.p,HUNT) ? jobProgress(&g.p,HUNT) : -1,wind,pounce,retreat,
                journeyTick,g.p.weapon,g.moving,g.fight.brace,g.y,g.opt.firstPerson,stats.visorTris);
        fprintf(profile,",%d,%d,%d,%d",vmSample.footprint,vmSample.internal,
                vmSample.external,vmSample.compressed);
#ifdef DF_MEASURE_DEEP
        DFDeepVisit v=dfDeepVisit(&g);
        fprintf(profile,",%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
                v.bits,v.glow,v.alive,v.hp,v.first,v.awake,v.dozing,
                v.splits,v.wave,v.puffs,v.blots,v.inhale,v.lit);
#endif
#ifdef DF_MEASURE_WATCH
        DFWatchVisit visit=dfWatchVisit(&g);
        fprintf(profile,",%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",visit.marks,visit.pin,visit.x,visit.z,
                visit.set,visit.guard,visit.trader,visit.sage,visit.bess,visit.chart,visit.pan);
#endif
#ifdef DF_MEASURE_SAIL
        fprintf(profile,",%u,%d,%d,%d,%d",g.p.sail,g.wind.carry,g.wind.brace,
                g.wind.first,completed(&g.p,Q_WINGS));
#endif
#ifdef DF_MEASURE_BOOK
        fprintf(profile,",%u,%u,%d,%d",g.p.second,g.p.thanks,
                g.hollow.door[0],g.enemy[HOLLOW_FOES+THE_DRAUGHT].stun);
#endif
#ifdef DF_MEASURE_YARD
        const Workshop *b=&g.bench;
        fprintf(profile,",%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",g.p.hammer,g.p.spare,
                g.page==WORKSHOP ? b->mode : -1,b->time,b->phase,b->step,b->note,
                b->lives,b->arrow,b->stop,b->won,b->claimed);
#endif
        fputc('\n',profile);
#endif
        touchCues=0;
        if (samples%60 == 59) fflush(profile);
        // Bound the cache even if a profiling launch is left running overnight.
        int sampleLimit=36000;
#ifdef DF_MEASURE_JOURNEY
        // The 6½ minute homestead recording can exceed 36k callbacks at
        // 120 Hz. Reserve three refreshes per tick for measured routes.
        if (measuringJourney && dfHostJourneyTotal()*3>sampleLimit)
            sampleLimit=dfHostJourneyTotal()*3;
        if (measuringJourney && samples+1>=sampleLimit && journeyTick<dfHostJourneyTotal())
            snprintf(journeyError,sizeof journeyError,"Profile exhausted at tick %d",journeyTick);
#endif
        if (samples+1>=sampleLimit) dfHostProfile(NULL);
    }
    ++samples;
}
