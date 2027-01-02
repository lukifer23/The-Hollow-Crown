#import "DFTouchView.h"
#import "DFActionButton.h"
#import "DFControlEditor.h"
#import <GameController/GameController.h>
#include "DFGameHost.h"
#include "DFTouchInput.h"

// Each finger keeps its initial target. A weapon drag can also aim without
// releasing that weapon or activating anything along its path.
enum { Move = -1, Look = -2, MenuTap = -3, More = -4, Ignored = -5, OpenMap = -6, Scroll = -7, MapCursor = -8, Pinch = -9, Press = -10, MenuButton = -11, ReelDrag = -12, TraceDrag = -13, Rotate = -14, PlayKey = -15, PlateDrag = -16, GearChoice = -17, SceneTap = -18,
       CallRowan = -19, DismountRowan = -20, PostLook = -21, TapGrow = -22 };
static bool altitudeButton(int button) {
    return button==DF_BIT_Y || button==DF_BIT_B;
}
@interface DFContact : NSObject
@property NSInteger action;
@property BOOL choosing, bowContact;
@property DFGuardAim guardAim;
@property(nonatomic,weak) DFContact *growSource;
@property int bowDrop;
@property DFRunDrag runDrag;
@property DFBowSweep bowSweep;
@property NSTimeInterval pressedAt;
@property int hit, button;
@property DFTapTarget tapTarget;
@property DFSceneTarget scene;
@property NSInteger dragAction;
@property BOOL horizontal, steering, aiming, anchored, sprinting, mayLook, looking;
@property CGFloat remainder, mapX, mapZ, mapScale, mapRight, velocity, reelStart, reelSpan;
@property NSTimeInterval timestamp;
@property CGPoint origin, last;
@end
@implementation DFContact
@end

@interface DFMenuElement : UIAccessibilityElement
@property (nonatomic, copy) BOOL (^activate)(void);
@property (nonatomic) int menuIndex;
@property (nonatomic) DFTapTarget tapTarget;
@property (nonatomic) DFSceneTarget scene;
@property(nonatomic, weak) DFActionButton *control;
@end
@implementation DFMenuElement
- (NSString *)accessibilityValue { return self.control ? self.control.meterText : super.accessibilityValue; }
- (BOOL)accessibilityActivate { return self.activate ? self.activate() : NO; }
@end

@interface DFSliderElement : DFMenuElement
@end
@implementation DFSliderElement
- (NSString *)accessibilityValue {
    int percent = dfHostSliderPercent(self.menuIndex+1);
    return percent >= 0 ? [NSString stringWithFormat:@"%d%%",percent] : nil;
}
- (void)accessibilityIncrement {
    if (dfHostTapCurrent(self.tapTarget)) dfHostAdjustSlider(self.menuIndex+1,1);
}
- (void)accessibilityDecrement {
    if (dfHostTapCurrent(self.tapTarget)) dfHostAdjustSlider(self.menuIndex+1,-1);
}
@end

// The frame, button name and action can all stay the same while focus
// changes. Preserve VoiceOver's place on the existing accessibility element.
static void updateMenuState(DFMenuElement *element,const DFMenuItem &item) {
    if (element.accessibilityTraits&UIAccessibilityTraitAdjustable) return;
    UIAccessibilityTraits traits=UIAccessibilityTraitButton;
    if (item.selected) traits|=UIAccessibilityTraitSelected;
    if (element.accessibilityTraits!=traits) element.accessibilityTraits=traits;
    NSString *old=element.accessibilityValue;
    if (*item.status) {
        if (!old || strcmp(old.UTF8String,item.status))
            element.accessibilityValue=[NSString stringWithUTF8String:item.status];
    } else if (old) element.accessibilityValue=nil;
}

@implementation DFTouchView {
    NSMapTable<UITouch *, DFContact *> *_contacts;
    NSMutableArray<DFActionButton *> *_buttons;
    DFStickDial *_ring, *_thumb;
    CAShapeLayer *_locator;
    // UIAccessibility holds weak references to the elements it discovers.
    // Preserve their identities while the rendered rows remain the same.
    NSArray<DFMenuElement *> *_elements;
    NSUInteger _namedRows, _reachRevision, _contextRevision;
    NSArray<DFMenuElement *> *_sceneElements;
    DFMenuElement *_readouts[DFReadoutCount];
    BOOL _checkRows;
    DFTouchLayout _layout;
    DFPlayState _state;
    DFControlPlan _plan;
    CGFloat _visibility;
    DFControlEditor *_editor;
    CGPoint _rest;
    BOOL _expanded, _usingPad, _waitForRest, _iconsOnly;
    BOOL _gripDirty, _solidGrip;
    CGRect _gripBounds;
    UIEdgeInsets _gripInsets;
    BOOL _feedbackLoaded, _feedbackOn, _cameraLoaded, _cameraFollow;
    UISelectionFeedbackGenerator *_selection;
    UIImpactFeedbackGenerator *_readyCue;
    CFTimeInterval _lastSelection;
    unsigned _lastButtons;
    __weak GCController *_controller;
    __weak DFContact *_guardFinger;
    CGFloat _radius, _pinchDistance;
}

- (instancetype)initWithFrame:(CGRect)frame {
    if ((self = [super initWithFrame:frame])) {
        self.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
        self.multipleTouchEnabled = YES;
        self.isAccessibilityElement = NO;
        _contacts = [NSMapTable strongToStrongObjectsMapTable];
        _buttons = [NSMutableArray array];
        _ring = [[DFStickDial alloc] initWithThumb:NO];
        _thumb = [[DFStickDial alloc] initWithThumb:YES];
        [self addSubview:_ring];
        [self addSubview:_thumb];
        _layout.context = -1;
    }
    return self;
}

// Keep VoiceOver focus on a moving subject. The activation point follows
// the character and disappears if a wall, the traveler or a control covers it.
- (void)updateSceneElements {
    NSMutableArray *next=nil;
    int count=_expanded ? 0 : dfHostSceneCount();
    __weak DFTouchView *weakSelf=self;
    for (int i=0;i<count;++i) {
        DFMenuItem item;
        DFSceneTarget tap;
        if (!dfHostSceneItem(i,&_plan,&tap,&item)) continue;
        BOOL present=NO;
        for (DFMenuElement *seen in next)
            if (seen.scene.subject==tap.subject) { present=YES; break; }
        if (present) continue;
        DFMenuElement *element=nil;
        for (DFMenuElement *old in _sceneElements) {
            DFSceneTarget prior=old.scene;
            if (prior.subject==tap.subject && prior.context==tap.context &&
                !strcmp(prior.action,tap.action)) { element=old; break; }
        }
        if (!element) {
            element=[[DFMenuElement alloc] initWithAccessibilityContainer:self];
            element.scene=tap;
            NSString *name=[NSString stringWithUTF8String:tap.action];
            element.accessibilityIdentifier=[NSString stringWithFormat:@"crown.Scene.%d",tap.subject];
            element.accessibilityLabel=tap.subject<0 ? [@"Focus on " stringByAppendingString:name] :
                                                      [@"In scene, " stringByAppendingString:name];
            __weak DFMenuElement *weakElement=element;
            element.activate=^BOOL {
                DFTouchView *view=weakSelf;
                DFMenuElement *target=weakElement;
                if (!view || !target || view->_expanded || ![view->_sceneElements containsObject:target])
                    return NO;
                CGRect box=target.accessibilityFrameInContainerSpace;
                double x=CGRectGetMidX(box),y=CGRectGetMidY(box);
                if (dfControlHit(&view->_plan,x,y)>=0 || !dfHostSceneLift(target.scene,x,y)) return NO;
                [view selectionCue:DFSceneCue];
                return YES;
            };
        }
        element.accessibilityFrameInContainerSpace=CGRectMake(item.x,item.y,item.w,item.h);
        updateMenuState(element,item);
        if (!next) next=[NSMutableArray array];
        [next addObject:element];
    }
    if (next.count!=_sceneElements.count || (next && ![next isEqualToArray:_sceneElements])) {
        _sceneElements=[next copy];
        _elements=nil;
    }
}

- (DFMenuElement *)elementForButton:(DFActionButton *)button {
    __weak DFTouchView *weakSelf=self;
    int context=_layout.context;
    NSUInteger revision=_reachRevision, visit=_contextRevision;
    DFMenuElement *element = [[DFMenuElement alloc] initWithAccessibilityContainer:self];
    element.control=button;
    element.accessibilityLabel = button.accessibilityLabel;
    if (button.control==DFGuard) {
        NSMutableArray *choices=[NSMutableArray array];
        for (int slot=0;slot<DFJoystick;++slot) {
            int skill=_state.skill[slot];
            if (!skill || !_plan.controls[slot].size) continue;
            NSString *name=[DFActionButton skillName:skill];
            [choices addObject:[[UIAccessibilityCustomAction alloc] initWithName:name
                actionHandler:^BOOL(UIAccessibilityCustomAction *action) {
                    DFTouchView *view=weakSelf;
                    if (!view || view->_layout.context!=context || view->_contextRevision!=visit ||
                        view->_state.skill[slot]!=skill || ![view->_buttons containsObject:button])
                        return NO;
                    dfTouchTap(DF_BIT_L|dfGuardButton(skill));
                    return YES;
                }]];
        }
        element.accessibilityCustomActions=choices;
    }
    element.accessibilityHint = button.accessibilityHint;
    element.accessibilityIdentifier = button.accessibilityIdentifier;
    element.accessibilityTraits = UIAccessibilityTraitButton | (button.accessibilityTraits & UIAccessibilityTraitSelected);
    element.accessibilityFrameInContainerSpace = CGRectMake(button.center.x-button.bounds.size.width*.5,
        button.center.y-button.bounds.size.height*.5,button.bounds.size.width,button.bounds.size.height);
    element.activate = ^BOOL{
        DFTouchView *view = weakSelf;
        if (!view || view->_layout.context!=context || view->_contextRevision!=visit ||
            ![view->_buttons containsObject:button] ||
            (button.control==DFUse && view->_reachRevision!=revision))
            return NO;
        if (button.tag==CallRowan || button.tag==DismountRowan) return [view useRowan:button.tag];
        if (dfControlWeapon(button.control)) [view chooseWeapon:button];
        else if (button.tag == OpenMap) dfHostMap();
        else if (button.tag == More) {
            view->_expanded = !view->_expanded;
            if (!view->_expanded) dfTouchStopWhistle();
            [view invalidateGrip];
        } else dfTouchTap((unsigned)button.tag);
        return YES;
    };
    return element;
}

// Walking past a door changes the hand's caption, never the grip. Retire
// its old activation even when two adjacent sites both say “Use”.
- (void)refreshReach:(int)target {
    for (DFActionButton *button in _buttons) {
        if (button.control!=DFUse) continue;
        if (!target || !_layout.target) [button setSiteInReach:target!=0];
        for (NSUInteger i=0;i<_elements.count;i++) {
            if (_elements[i].control!=button) continue;
            NSMutableArray *items=[_elements mutableCopy];
            items[i]=[self elementForButton:button];
            _elements=[items copy];
            break;
        }
        break;
    }
}

- (NSArray *)accessibilityElements {
    if (_usingPad || _editor) return @[];
    if (_elements && !_checkRows) return _elements;
    _checkRows = NO;
    [self updateSceneElements];
    DFMenuItem item;
    for (int kind=0; kind<DFReadoutCount; ++kind) {
        if (!dfHostReadout(kind,&item)) {
            if (_readouts[kind]) _elements = nil;
            _readouts[kind] = nil;
            continue;
        }
        if (!_readouts[kind]) {
            _elements = nil;
            _readouts[kind] = [[DFMenuElement alloc] initWithAccessibilityContainer:self];
            _readouts[kind].accessibilityIdentifier = kind>=DFAlert ?
                [NSString stringWithFormat:@"crown.Alert.%d",kind-DFAlert] : kind == DFVitals ? @"crown.Vitals" :
                kind == DFReading ? @"crown.Reading" : kind == DFChart ? @"crown.Chart" : @"crown.Objective";
            _readouts[kind].accessibilityTraits = UIAccessibilityTraitStaticText | UIAccessibilityTraitUpdatesFrequently;
        }
        DFMenuElement *readout = _readouts[kind];
        if (!readout.accessibilityLabel || strcmp(readout.accessibilityLabel.UTF8String,item.name))
            readout.accessibilityLabel = [NSString stringWithUTF8String:item.name];
        readout.accessibilityFrameInContainerSpace = CGRectMake(item.x,item.y,item.w,item.h);
    }
    if (_elements) {
        NSUInteger row = 0;
        for (int i=0; dfHostMenuItem(i, &item); ++i) {
            if (!*item.name) continue;
            if (row >= _namedRows ||
                _elements[row].menuIndex != i ||
                !dfHostTapCurrent(_elements[row].tapTarget) ||
                !CGRectEqualToRect(_elements[row].accessibilityFrameInContainerSpace,
                    CGRectMake(item.x,item.y,item.w,item.h))) {
                _elements = nil;
                break;
            }
            updateMenuState(_elements[row],item);
            ++row;
        }
        if (_elements && row == _namedRows) return _elements;
    }
    NSMutableArray *items = [NSMutableArray array];
    __weak DFTouchView *weakSelf = self;
    int context = _layout.context;
    NSUInteger visit=_contextRevision;
    for (int i=0; dfHostMenuItem(i, &item); ++i) {
        if (!*item.name) continue;
        BOOL slider = dfHostSliderPercent(i+1)>=0;
        DFMenuElement *element = slider ? [[DFSliderElement alloc] initWithAccessibilityContainer:self] :
                                        [[DFMenuElement alloc] initWithAccessibilityContainer:self];
        element.menuIndex = i;
        element.tapTarget=dfHostTapTarget(i+1);
        NSString *name = [NSString stringWithUTF8String:item.name];
        element.accessibilityLabel = name;
        element.accessibilityIdentifier = [@"crown." stringByAppendingString:name];
        element.accessibilityTraits = slider ? UIAccessibilityTraitAdjustable : UIAccessibilityTraitButton;
        updateMenuState(element,item);
        element.accessibilityFrameInContainerSpace = CGRectMake(item.x,item.y,item.w,item.h);
        if (slider) {
            [items addObject:element];
            continue;
        }
        CGFloat x = item.x+item.w*.5, y = item.y+item.h*.5;
        __weak DFMenuElement *weakElement=element;
        element.activate = ^BOOL{
            DFTouchView *view=weakSelf;
            DFMenuElement *button=weakElement;
            if (!view || !button || view->_layout.context!=context || view->_contextRevision!=visit)
                return NO;
            return dfHostLift(button.tapTarget,x,y);
        };
        [items addObject:element];
    }
    _namedRows = items.count;
    for (int kind=0; kind<DFReadoutCount; ++kind)
        if (_readouts[kind]) [items addObject:_readouts[kind]];
    for (DFActionButton *button in _buttons)
        [items addObject:[self elementForButton:button]];
    if (_layout.screen==DFPlay && _radius>0) {
        DFMenuElement *stick=[[DFMenuElement alloc] initWithAccessibilityContainer:self];
        stick.accessibilityLabel=@"Movement stick";
        stick.accessibilityIdentifier=@"crown.Movement";
        stick.accessibilityTraits=UIAccessibilityTraitAllowsDirectInteraction;
        stick.accessibilityHint=_state.stickRun ?
            @"Drag to walk. Push beyond the rim to sprint. Pull back to walk or lift to stop." :
            @"Drag to move. Lift to stop.";
        if (_state.canLook) {
            NSString *hint=dfTouchCameraFollow() ?
                @" Hold a direction to face it. Hold the center, then drag to look in place." :
                @" Hold the center, then drag to look in place.";
            stick.accessibilityHint=[stick.accessibilityHint stringByAppendingString:hint];
        }
        stick.accessibilityFrameInContainerSpace=CGRectMake(_rest.x-_radius,_rest.y-_radius,
                                                              _radius*2,_radius*2);
        [items addObject:stick];
    }
    if (_sceneElements.count) [items addObjectsFromArray:_sceneElements];
    _elements = [items copy];
    return _elements;
}
- (NSInteger)accessibilityElementCount { return self.accessibilityElements.count; }
- (id)accessibilityElementAtIndex:(NSInteger)index {
    NSArray *elements = self.accessibilityElements;
    return (NSUInteger)index < elements.count ? elements[index] : nil;
}
- (NSInteger)indexOfAccessibilityElement:(id)element {
    return [self.accessibilityElements indexOfObjectIdenticalTo:element];
}
- (BOOL)accessibilityScroll:(UIAccessibilityScrollDirection)direction {
    if (_usingPad || _layout.screen == DFPlay) return NO;
    BOOL horizontal = direction == UIAccessibilityScrollDirectionLeft ||
                      direction == UIAccessibilityScrollDirectionRight;
    dfHostScroll(horizontal, direction == UIAccessibilityScrollDirectionRight ||
                             direction == UIAccessibilityScrollDirectionUp ? -1 : 1);
    return YES;
}

- (void)cancelInput {
    dfHostNoteTouch(false);
    [_contacts removeAllObjects];
    [_locator removeAllAnimations];
    dfHostCancel();
    dfTouchCancel();
    dfControllerCancel();
    _lastButtons = 0;
    _guardFinger=nil;
    _waitForRest = YES;
    _usingPad = NO;
    _expanded = NO;
    _layout.context = -1;
    _sceneElements=nil;
    _elements=nil;
    [self invalidateGrip];
}

- (void)pollController {
    if (_editor) return;
    GCController *device = GCController.current ?: GCController.controllers.firstObject;
    GCExtendedGamepad *p = device.extendedGamepad;
    if (device != _controller) {
        [self cancelInput];
        _controller = device;
    }
    if (!p) {
        if (_usingPad) [self cancelInput];
        dfHostSetController(0,0,0,0,0,0,0,0);
        return;
    }
    unsigned bits = 0;
#define KEY(control, name) if (p.control.isPressed) bits |= DF_BIT_##name
    KEY(buttonA,A); KEY(buttonB,B); KEY(buttonX,X); KEY(buttonY,Y);
    KEY(leftShoulder,L); KEY(rightShoulder,R); KEY(buttonMenu,START); KEY(buttonOptions,SELECT);
    KEY(leftThumbstickButton,WONDER); KEY(rightThumbstickButton,WONDER);
    KEY(dpad.up,UP); KEY(dpad.down,DOWN); KEY(dpad.left,LEFT); KEY(dpad.right,RIGHT);
#undef KEY
    float lx=p.leftThumbstick.xAxis.value, ly=p.leftThumbstick.yAxis.value;
    float rx=p.rightThumbstick.xAxis.value, ry=p.rightThumbstick.yAxis.value;
    float lt=p.leftTrigger.value, rt=p.rightTrigger.value;
    if (lt > ((_lastButtons & DF_BIT_SPRINT) ? .26f : .44f)) bits |= DF_BIT_SPRINT;
    if (rt > ((_lastButtons & DF_BIT_SHOT) ? .26f : .44f)) bits |= DF_BIT_SHOT;
    _lastButtons = bits;
    BOOL moving = bits || hypotf(lx,ly) > .24f || hypotf(rx,ry) > .24f;
    if (!moving) _waitForRest = NO;
    if (moving && !_usingPad && !_waitForRest && !_contacts.count) {
        _usingPad = YES;
        [self invalidateGrip];
    }
    if (_usingPad) dfHostSetController(1,bits,lx,ly,rx,ry,lt,rt);
    else dfHostSetController(0,0,0,0,0,0,0,0);
}

- (BOOL)isEditingControls { return _editor!=nil; }

- (DFControlSpace)playSpace {
    CGRect safe=UIEdgeInsetsInsetRect(self.bounds,self.safeAreaInsets);
    DFTouchLayout hud=_layout;
    // Menus can use the full width. Gameplay centers a 640-unit HUD.
    hud.x=CGRectGetMidX(safe)-320*hud.scale;
    return {hud,safe.origin.x,safe.origin.y,safe.size.width,safe.size.height};
}

- (void)arrange {
    [self cancelInput];
    DFControlSpace space=[self playSpace];
    _editor=[[DFControlEditor alloc] initWithFrame:self.frame space:space tool:_state.tool];
    __weak DFTouchView *weak=self;
    _editor.finish=^{
        DFTouchView *view=weak;
        if (!view) return;
        view->_editor=nil;
        [view cancelInput];
        [view invalidateGrip];
    };
    [self.superview addSubview:_editor];
    UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification,_editor);
}

// These preferences belong to the device. The player can change grip,
// fold the display or change travelers without losing them. Simulator journeys
// already use separate settings domains for their layout checks.
static NSString *preferenceKey(NSString *name) {
#if TARGET_OS_SIMULATOR
    if ([NSProcessInfo.processInfo.arguments containsObject:@"--df-ui-test"])
        return [NSString stringWithFormat:@"UITest%@.%@", name, NSProcessInfo.processInfo.environment[@"DF_UI_CASE"] ?: @""];
#endif
    return [@"Touch." stringByAppendingString:name];
}

- (void)selectionCue:(DFTouchCue)cue {
    if (!_selection || _usingPad) return;
    CFTimeInterval now=CACurrentMediaTime();
    if (now-_lastSelection<.075) return;
    _lastSelection=now;
    [_selection selectionChanged];
    dfHostNoteCue(cue);
}

- (void)refreshFeedback {
    if (!_feedbackLoaded) {
        if (!dfHostReady()) return;
        _feedbackOn=![NSUserDefaults.standardUserDefaults boolForKey:preferenceKey(@"QuietFeedback")];
        dfHostSetFeedback(_feedbackOn);
    } else {
        if (_feedbackOn==dfHostFeedback()) return;
        _feedbackOn=dfHostFeedback();
        [NSUserDefaults.standardUserDefaults setBool:!_feedbackOn forKey:preferenceKey(@"QuietFeedback")];
    }
    if (!_feedbackOn) {
        _selection=nil;
        _readyCue=nil;
    } else if (@available(iOS 17.5,*)) {
        _selection=[UISelectionFeedbackGenerator feedbackGeneratorForView:self];
        _readyCue=[UIImpactFeedbackGenerator feedbackGeneratorWithStyle:UIImpactFeedbackStyleMedium forView:self];
    } else {
        _selection=[UISelectionFeedbackGenerator new];
        _readyCue=[[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleMedium];
    }
    if (_feedbackLoaded && _feedbackOn) [self selectionCue:DFEnableCue];
    _feedbackLoaded=YES;
}

- (void)refreshCamera {
    if (!_cameraLoaded) {
        if (!dfHostReady()) return;
        NSNumber *saved=[NSUserDefaults.standardUserDefaults objectForKey:preferenceKey(@"CameraFollow")];
        _cameraFollow=saved ? saved.boolValue : !UIAccessibilityIsReduceMotionEnabled();
        dfTouchSetCameraFollow(_cameraFollow);
        _cameraLoaded=YES;
    } else if (_cameraFollow!=dfTouchCameraFollow()) {
        _cameraFollow=dfTouchCameraFollow();
        [NSUserDefaults.standardUserDefaults setBool:_cameraFollow forKey:preferenceKey(@"CameraFollow")];
    }
}

- (void)refreshControls {
    [self refreshCamera];
    [self refreshFeedback];
    _checkRows = YES;
    DFTouchLayout now = dfHostLayout();
    if (now.preview) dfHostSetReduceMotion(UIAccessibilityIsReduceMotionEnabled());
    if (_editor) {
        // A viewport change may select another stored profile. Never
        // commit a partial drag to either display during the transition.
        if (now.x==_layout.x && now.y==_layout.y && now.scale==_layout.scale &&
            now.screenWidth==_layout.screenWidth && now.screenHeight==_layout.screenHeight &&
            now.screen==_layout.screen) return;
        [_editor removeFromSuperview];
        _editor=nil;
        [self cancelInput];
    }
    if (dfHostTakeLayoutRequest()) {
        _layout=now;
        [self arrange];
        return;
    }
    BOOL modeChanged=now.screen!=_layout.screen || now.analog!=_layout.analog ||
                     now.flight!=_layout.flight;
    BOOL changed=modeChanged || now.context!=_layout.context;
    // A doorway cancels every command on the old side. It may leave the
    // same arrangement on the new side. Never keep an expanded tray,
    // a cancelled layout, or a controller's hidden grip.
    BOOL crossing=changed && !modeChanged && now.screen==DFPlay && _layout.context>=0 &&
                  !_expanded && !_usingPad && _buttons.count;
    if (changed) {
        ++_contextRevision;
        _elements=nil;
        _sceneElements=nil;
        _guardFinger=nil;
        [_contacts removeAllObjects];
        [_locator removeAllAnimations];
        dfTouchCancel();
        _expanded = NO;
    }
    DFPlayState state=now.screen==DFPlay ? dfHostPlayState() : DFPlayState{};
    // Let the player finish the attack or draw that settled a hollow.
    // Only fold shortcuts away between touches. An arriving threat
    // always gets its full layout immediately.
    if (state.settledHollow && !_state.settledHollow && _contacts.count)
        state.settledHollow=false;
    BOOL seatChange=!changed && state.riding!=_state.riding;
    if (seatChange) {
        // Keep the traveling fingers down. None of the replaced buttons
        // may inherit a press or release from the previous stance.
        _expanded=NO;
        _guardFinger=nil;
        _elements=nil;
        for (DFContact *c in _contacts.objectEnumerator) {
            if (c.action==Move || c.action==Look || c.action==DF_BIT_SPRINT) continue;
            if (c.steering) dfTouchSetMove(0,0);
            c.action=Ignored;
            c.steering=c.mayLook=c.looking=c.sprinting=NO;
        }
        if (state.riding && _state.callRowan) [self selectionCue:DFGearCue];
    }
    BOOL newReach=now.screen==DFPlay && now.target!=_layout.target;
    if (newReach) ++_reachRevision;
    BOOL rebuild=(changed && !crossing) || state.riding!=_state.riding ||
        state.callRowan!=_state.callRowan || state.settledHollow!=_state.settledHollow ||
        state.rail!=_state.rail || state.tool!=_state.tool || state.maul!=_state.maul || state.skill[DFCast]!=_state.skill[DFCast] ||
        state.walkButton!=_state.walkButton ||
        state.toggleRun!=_state.toggleRun || state.stickRun!=_state.stickRun ||
        now.armed != _layout.armed || now.home != _layout.home ||
        now.scale != _layout.scale || now.x != _layout.x || now.y != _layout.y ||
        now.screenWidth!=_layout.screenWidth || now.screenHeight!=_layout.screenHeight;
    if (rebuild) [self invalidateGrip];
    else if (newReach) [self refreshReach:now.target];
    if (_readyCue && !changed && !_usingPad && state.chargeCue && state.chargeCue!=_state.chargeCue) {
        // An attack in the save or an interrupted touch must never buzz.
        for (DFContact *c in _contacts.objectEnumerator) {
            BOOL bow=state.chargeCue==DFBowReady && c.action==DF_DRAW_CHORD && !c.bowDrop;
            BOOL maul=state.chargeCue==DFMaulReady && c.action==DF_BIT_X;
            if (bow || maul) {
                [_readyCue impactOccurred];
                dfHostNoteCue(bow ? DFDrawCue : DFTollCue);
                _lastSelection=CACurrentMediaTime();
                break;
            }
        }
    }
    if (state.rail && !changed) {
        // A contact during Tick's last move can be too early. Confirm only
        // when the game starts the call, never just because a button was hit.
        for (int i=0; i<DFControlCount; ++i)
            if (state.meter[i].signal==DFCalling && _state.meter[i].signal!=DFCalling)
                [self selectionCue:DFCallCue];
    }
    BOOL skillsChanged=memcmp(_state.skill,state.skill,sizeof state.skill)!=0;
    BOOL bowChanged=state.bowDrop!=_state.bowDrop;
    if (skillsChanged) {
        _elements=nil;
        // A bow draw can briefly reclaim this spot. Never revive a
        // second finger that stayed down across the change.
        if (state.skill[DFDodge]!=DFGuardGrow)
            for (DFContact *c in _contacts.objectEnumerator)
                if (c.action==TapGrow) c.action=Ignored;
    }
    _state=state;
    _layout = now;
    if (skillsChanged && _guardFinger.choosing) {
        CGPoint p=_guardFinger.last;
        _guardFinger.guardAim=dfGuardAim(&_plan,&_state,_guardFinger.guardAim,p.x,p.y);
    }
    if (bowChanged) {
        // The shot can begin, stamina can recover or the archer can
        // land while the aiming thumb stays still.
        for (DFContact *c in _contacts.objectEnumerator)
            if (c.action==DF_DRAW_CHORD)
                c.bowDrop=dfBowTarget(&_plan,&_state,c.bowDrop,c.last.x,c.last.y);
    }
    if (crossing && !rebuild) [self parkStick];
    if ((crossing && !rebuild) || seatChange || bowChanged ||
        (_guardFinger && (skillsChanged || [self offerGuardSkills:_guardFinger])))
        [self updateButtons];
    if (!_usingPad && now.screen==DFPlay && _contacts.count) {
        for (DFContact *c in _contacts.objectEnumerator) {
            if (!c.mayLook) continue;
            if (_contacts.count>1 || !state.canLook) c.mayLook=NO;
            else if (NSProcessInfo.processInfo.systemUptime-c.pressedAt>=.37) {
                c.mayLook=NO;
                c.looking=YES;
                [self updateStick:c];
                [self updateButtons];
                [self selectionCue:DFEyeCue];
            }
        }
    }
    if (!_usingPad && now.screen==DFPlay)
        for (DFActionButton *b in _buttons) [b show:state.meter[b.control]];
}

- (BOOL)useRowan:(NSInteger)action {
    if (_layout.screen!=DFPlay || _usingPad) return NO;
    if (action==CallRowan && (!_expanded || !_state.callRowan || !_plan.controls[DFRoom].size)) return NO;
    if (action==DismountRowan && !_state.riding) return NO;
    dfTouchRowan(action==DismountRowan);
    return YES;
}

- (void)chooseWeapon:(DFActionButton *)button {
    if (button.tag==CallRowan) {
        [self useRowan:CallRowan];
        return;
    }
    if (!_expanded || _layout.screen!=DFPlay || !dfControlWeapon(button.control)) return;
    dfTouchStopWhistle();
    dfTouchTap((unsigned)button.tag);
    _expanded=NO;
    _elements=nil;
    [self invalidateGrip];
}

- (void)add:(int)slot bit:(NSInteger)bit frame:(DFControlFrame)frame {
    DFActionButton *b=[[DFActionButton alloc] initWithControl:slot frame:frame tool:_state.tool
        target:(_layout.target!=0) expanded:_expanded walk:_state.walkButton];
    b.tag=bit;
    if (slot==DFGear) b.accessibilityHint=_expanded ? @"Close Gear." :
        _state.settledHollow ? @"Show every attack shortcut, or drag to a weapon and lift." :
        _state.riding ? @"Show Face and Item." : _state.callRowan ? @"Open Gear or slide to a weapon or Rowan and lift." :
        @"Tap to show equipment or drag to a weapon and lift.";
    if (dfControlWeapon(slot)) b.accessibilityHint=@"Equip this weapon and close Gear.";
    b.restingAlpha=_visibility;
    b.iconsOnly=_iconsOnly;
    // Keep the center button's identity while its displayed verb follows
    // the equipped weapon. Gear exposes every shortcut in its saved place.
    BOOL quickShot=slot==DFAttack && _state.tool==DFBowTool && !_plan.controls[DFShoot].size;
    BOOL quickCast=slot==DFAttack && _state.tool==DFStaffTool && !_plan.controls[DFCast].size;
    if (quickShot) b.accessibilityLabel=@"Shoot";
    if (quickCast) b.accessibilityLabel=@"Cast";
    if (slot==DFCast || quickCast) b.accessibilityHint=@"Cast with the staff. Keep holding to repeat or drag to aim.";
    if (slot==DFDraw) b.accessibilityHint=@"Hold and drag to aim. Lift over Dodge to put the arrow away and roll if able. Lift elsewhere to fire.";
    if (slot==DFShoot || quickShot) b.accessibilityHint=@"Quick shot. Keep holding to repeat or drag to aim.";
    if (slot==DFGuard) b.accessibilityHint=@"Hold to guard. Drag immediately to move. Slide to a highlighted skill and lift, or use the Actions menu.";
    if (slot==DFRun) b.accessibilityHint=_state.walkButton ? @"Hold and drag to walk. With the stick down, drag and hold to turn." :
        _state.toggleRun ? @"Tap to toggle running. Drag to steer, or hold off center to turn while using the stick." :
        _state.stickRun ? @"Hold and drag to run. With the stick down, drag and hold to turn. Push the stick past the rim to run one-handed." :
                          @"Hold and drag to run. With the stick down, drag and hold to turn.";
    if (slot==DFRoom && _state.callRowan) {
        b.tag=CallRowan;
        [b ridingAction];
    } else if (slot==DFDodge && _state.riding) {
        b.tag=DismountRowan;
        [b ridingAction];
    } else if (slot==DFRun && _state.riding && !_state.walkButton) {
        [b ridingAction];
        b.accessibilityHint=_state.toggleRun ? @"Tap to toggle galloping. Drag to steer." :
            @"Hold and drag to gallop. Or push the movement stick beyond the rim.";
    }
    if (_state.rail && (slot==DFAttack || slot==DFGuard || slot==DFShoot || slot==DFCast)) {
        NSString *name=slot==DFAttack ? @"Cut" : slot==DFShoot ? @"Arrow" :
                       slot==DFCast ? @"Spark" : @"Guard";
        b.accessibilityLabel=name;
        b.accessibilityIdentifier=[@"crown.Call " stringByAppendingString:name];
        b.accessibilityHint=[NSString stringWithFormat:@"Ask Tick to use %@.",name];
    }
    [b show:_state.meter[slot]];
    [self addSubview:b];
    [_buttons addObject:b];
}

- (void)setStickRadius:(CGFloat)size {
    _ring.flight=_layout.flight==DFCruiseFlight;
    _radius=size;
    _ring.bounds=CGRectMake(0,0,2*size,2*size);
    _ring.layer.cornerRadius=size;
    _thumb.bounds=CGRectMake(0,0,size*.83,size*.83);
    _thumb.layer.cornerRadius=size*.415;
}

- (void)parkStick {
    _ring.looking=_thumb.looking=NO;
    _ring.sprinting=_thumb.sprinting=NO;
    if (_layout.screen!=DFPlay) {
        _ring.hidden = _thumb.hidden = YES;
        return;
    }
    _ring.center=_thumb.center=_rest;
    _ring.alpha=UIAccessibilityIsReduceTransparencyEnabled() ? 1 : .49*_visibility;
    _thumb.alpha=UIAccessibilityIsReduceTransparencyEnabled() ? 1 : .73*_visibility;
}

- (void)invalidateGrip {
    _gripDirty=YES;
    [self setNeedsLayout];
}

- (void)layoutSubviews {
    [super layoutSubviews];
#ifdef DF_MEASURE_JOURNEY
    UIButton *stop = self.measurementStop;
    if (stop) {
        CGRect safe = self.safeAreaLayoutGuide.layoutFrame;
        CGRect frame = CGRectMake(CGRectGetMaxX(safe)-60, safe.origin.y+8, 52, 44);
        stop.frame = [self convertRect:frame toView:stop.superview];
    }
#endif
    // A pressed button can cause UIKit to lay out its parent while
    // the control frames stay put. Preserve the views and finger feedback.
    BOOL solid=UIAccessibilityIsReduceTransparencyEnabled();
    if (!_gripDirty && _buttons.count && _layout.screen==DFPlay &&
        CGRectEqualToRect(_gripBounds,self.bounds) &&
        UIEdgeInsetsEqualToEdgeInsets(_gripInsets,self.safeAreaInsets) &&
        _solidGrip==solid) return;
    _gripDirty=NO;
    _gripBounds=self.bounds;
    _gripInsets=self.safeAreaInsets;
    _solidGrip=solid;
    _elements = nil;
    for (DFActionButton *b in _buttons) [b removeFromSuperview];
    [_buttons removeAllObjects];
    _ring.hidden = _thumb.hidden = YES;
    _plan={};
    if (_usingPad || !_layout.scale) return;
    switch (_layout.screen) {
        case DFPlay: {
            dfHostNoteGripBuild();
            DFControlProfile profile=[DFControlEditor profileForSpace:[self playSpace]];
            _visibility=profile.visibility*.01;
            _iconsOnly=profile.iconsOnly;
            if (_expanded && _state.callRowan) dfControlAddRowan([self playSpace],&profile.plan);
            _plan=dfControlVisible(profile.plan,_layout,_expanded);
            dfControlEquipment(&_plan,&_state,_expanded);
            dfHostSetControlFrames(&_plan);
            const DFControlFrame *at = _plan.controls;
            static const NSInteger actions[]={
                DF_BIT_WONDER,More,DF_BIT_SELECT,DF_BIT_START,OpenMap,DF_BIT_A,DF_BIT_B,
                DF_BIT_Y,DF_BIT_SPRINT,DF_BIT_L,DF_BIT_R,DF_BIT_X,DF_BIT_R,DF_BIT_SHOT,
                DF_BIT_UP,DF_BIT_DOWN,DF_BIT_BLADE,DF_BIT_BOW,DF_DRAW_CHORD,
                DF_BIT_STAFF,DF_BIT_MAUL
            };
            static_assert(sizeof actions/sizeof actions[0]==DFJoystick,"Missing touch action");
            for (int slot=0;slot<DFJoystick;++slot) {
                if (!at[slot].size) continue;
#ifdef DF_MEASURE_JOURNEY
                // Input is disabled during the run. Reuse the pause target
                // so the stop button cannot cover the objective or puzzle.
                if (slot==DFPauseButton && stop) {
                    CGFloat d=MAX(44,at[slot].size);
                    CGRect frame=CGRectMake(at[slot].x-d*.5,at[slot].y-d*.5,d,d);
                    stop.frame=[self convertRect:frame toView:stop.superview];
                    continue;
                }
#endif
                [self add:slot bit:actions[slot] frame:at[slot]];
            }
            [self setStickRadius:at[DFJoystick].size*.5];
            _rest=CGPointMake(at[DFJoystick].x,at[DFJoystick].y);
            _ring.hidden = _thumb.hidden = NO;
            [self parkStick];
            for (DFContact *c in _contacts.objectEnumerator)
                if (c.steering) [self updateStick:c];
            break;
        }
        default:
            // The renderer paints the activity buttons. Only steering and
            // looking use the grip. Hidden travel buttons cannot take a tap.
            if (_layout.analog) {
                DFControlProfile profile=[DFControlEditor profileForSpace:[self playSpace]];
                _plan.movementRight=profile.plan.movementRight;
                dfHostSetControlFrames(&profile.plan);
                [self setStickRadius:profile.plan.controls[DFJoystick].size*.5];
                for (DFContact *c in _contacts.objectEnumerator)
                    if (c.steering) [self updateStick:c];
            }
            break;
    }
    [self updateButtons];
}

- (void)updateStick:(DFContact *)c {
    CGPoint d = CGPointMake((c.last.x-c.origin.x)/_radius,(c.last.y-c.origin.y)/_radius);
    CGFloat span=hypot(d.x,d.y);
    // Once the thumb leaves the center, even a later pause over the
    // hub is ordinary walking. The same is true of a floating stick.
    if (span>.21) c.mayLook=NO;
    _ring.looking=_thumb.looking=c.looking;
    BOOL running=c.sprinting;
    c.sprinting=!c.looking && c.action==Move &&
        (_layout.flight==DFCruiseFlight
            ? dfControlBoost(d.x*_radius,-d.y*_radius,_radius,running)
            : _layout.screen==DFPlay && _state.stickRun && dfControlSprint(span*_radius,_radius,running));
    if (!running && c.sprinting && !_guardFinger && _state.meter[DFRun].signal!=DFBlocked)
        [self selectionCue:DFStickCue];
    CGFloat m=MAX(1.,span);
    d.x /= m; d.y /= m;
    if (c.looking) dfTouchSetStickLook((float)d.x,(float)d.y);
    else if (c.mayLook) dfTouchSetMove(0,0);
    else if (c.action==Move && _layout.screen==DFPlay) dfTouchSetStick((float)d.x,(float)-d.y);
    else dfTouchSetMove((float)d.x,(float)-d.y);
    // Dragging a held Guard or Run steers the resting stick. Moving the
    // dial over that button would cover its timing and stamina rings.
    CGPoint base=c.anchored || c.action>0 ? _rest : c.origin;
    _ring.center = base;
    _thumb.center = CGPointMake(base.x+d.x*_radius*.76,base.y+d.y*_radius*.76);
    if (_layout.analog) {
        _ring.hidden=_thumb.hidden=(_layout.screen==DFReel || c.action==Press);
        _ring.alpha=UIAccessibilityIsReduceTransparencyEnabled() ? 1 : .56;
        _thumb.alpha=1;
    } else _ring.alpha = _thumb.alpha = 1;
}

// A moving thumb keeps the stick. With just one finger, an immediate
// guard drag still walks. A deliberate hold reveals learned moves.
// Once a contact owns one of these gestures it cannot slip into the other.
- (BOOL)offerGuardSkills:(DFContact *)guard {
    if (guard.choosing || guard.steering || _layout.screen!=DFPlay) return NO;
    BOOL otherThumb=NO;
    for (DFContact *finger in _contacts.objectEnumerator)
        if (finger!=guard && finger.steering) otherThumb=YES;
    if (!otherThumb && NSProcessInfo.processInfo.systemUptime-guard.pressedAt<.30) return NO;
    for (int i=0;i<DFJoystick;++i) {
        if (_state.skill[i] && _plan.controls[i].size) {
            guard.choosing=YES;
            return YES;
        }
    }
    return NO;
}

- (void)updateButtons {
    unsigned held = 0;
    int drop=DFBowNoDrop;
    BOOL looking=NO, draw=NO;
    for (DFContact *c in _contacts.objectEnumerator) {
        if (c.looking || c.action==Look || (c.action==DF_BIT_SPRINT && c.runDrag.camera)) looking=YES;
        if (c.action==DF_DRAW_CHORD) {
            draw=YES;
            drop=c.bowDrop;
        } else if (c.action > 0) held |= (unsigned)c.action;
        else if (c.action == Press || c.action == ReelDrag) held |= c.button;
        if (c.sprinting && (_state.stickRun || _layout.flight==DFCruiseFlight)) held |= DF_BIT_SPRINT;
    }
    dfTouchSetContacts(held,draw);
    dfTouchSetLooking(looking || draw);
    dfTouchBowHover(drop);
    BOOL running=!draw && ((_layout.screen==DFPlay && _state.stickRun) || _layout.flight==DFCruiseFlight) &&
                 (held&DF_BIT_SPRINT) && !(held&DF_BIT_L);
    _ring.sprinting=_thumb.sprinting=running;
    DFContact *guard=_guardFinger;
    if (guard) [self offerGuardSkills:guard];
    BOOL animated=!_state.steady && !UIAccessibilityIsReduceMotionEnabled();
    for (DFActionButton *b in _buttons) {
        b.guardSkill=guard.choosing ? _state.skill[b.control] : DFGuardNone;
        b.bowDrop=b.control==DFDodge ? drop : DFBowNoDrop;
        BOOL down=b.bowDrop || (running && b.control==DFRun) ||
                  (b.guardSkill && b.guardSkill==guard.guardAim.skill);
        for (DFContact *c in _contacts.objectEnumerator)
            if (c.action==b.tag || ((c.action==GearChoice || c.action==TapGrow ||
                                    c.action==MenuButton) && c.hit==b.control)) { down=YES; break; }
        [b press:down animated:animated];
    }
}

// A small, broken ring leaves the subject visible around a fingertip.
// Its fade ends with the tap window. A pan or movement cancels it at once.
- (void)locateSubject:(DFContact *)finger {
    if (!_locator) {
        _locator=[CAShapeLayer layer];
        UIBezierPath *path=[UIBezierPath bezierPath];
        for (int i=0;i<4;++i) {
            CGFloat a=i*M_PI_2;
            UIBezierPath *mark=[UIBezierPath bezierPathWithArcCenter:CGPointMake(30,30)
                radius:26 startAngle:a-.36 endAngle:a+.36 clockwise:YES];
            [path appendPath:mark];
        }
        _locator.bounds=CGRectMake(0,0,60,60);
        _locator.path=path.CGPath;
        _locator.fillColor=nil;
        _locator.lineCap=kCALineCapRound;
        _locator.lineWidth=2;
        _locator.opacity=0;
        _locator.shadowColor=UIColor.blackColor.CGColor;
        _locator.shadowOpacity=.88;
        _locator.shadowRadius=1;
        _locator.shadowOffset=CGSizeMake(0,1);
        [self.layer addSublayer:_locator];
    }
    [_selection prepare];
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    _locator.position=finger.origin;
    _locator.contentsScale=self.window.screen.scale;
    _locator.strokeColor=(finger.scene.subject<0 ?
        [UIColor colorWithRed:1 green:.84 blue:.49 alpha:1] :
        [UIColor colorWithRed:.63 green:1 blue:.9 alpha:1]).CGColor;
    [_locator removeAllAnimations];
    CAKeyframeAnimation *alpha=[CAKeyframeAnimation animationWithKeyPath:@"opacity"];
    alpha.values=@[@1,@1,@0];
    alpha.keyTimes=@[@0,@.66,@1];
    alpha.duration=.45;
    [_locator addAnimation:alpha forKey:@"tap"];
    if (!UIAccessibilityIsReduceMotionEnabled()) {
        CABasicAnimation *scale=[CABasicAnimation animationWithKeyPath:@"transform.scale"];
        scale.fromValue=@1.19;
        scale.toValue=@1;
        scale.duration=.12;
        [_locator addAnimation:scale forKey:@"focus"];
    }
    [CATransaction commit];
}

- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    dfHostNoteTouch(true);
    if (_usingPad) {
        [self cancelInput];
        dfHostSetController(0,0,0,0,0,0,0,0);
        [self refreshControls];
        [self layoutIfNeeded];
        return;
    }
    for (UITouch *touch in touches) {
        DFContact *c = [DFContact new];
        c.origin = c.last = [touch locationInView:self];
        c.timestamp = touch.timestamp;
        if (_layout.scrollable) dfHostScroll(0,0);
        int slot=dfControlHit(&_plan,c.origin.x,c.origin.y);
        for (DFActionButton *b in _buttons) {
            if (b.control==slot) {
                c.action = b.tag;
                // Grow temporarily replaces Dodge. A second tap on the
                // visible leaf must never roll, even if Guard lifts first.
                if (b.guardSkill==DFGuardGrow) {
                    c.action=TapGrow;
                    c.hit=slot;
                    c.growSource=_guardFinger;
                    for (DFContact *other in _contacts.objectEnumerator)
                        if (other.action==TapGrow) c.action=Ignored;
                    break;
                }
                if (_state.rail && (slot==DFAttack || slot==DFGuard || slot==DFShoot || slot==DFCast)) {
                    dfTouchTap((unsigned)b.tag);
                    c.action=Ignored;
                }
                // The three travel shortcuts sit above the stick. A
                // brush on the way to movement should never interrupt
                // play. Keep the first shortcut finger through lift.
                if (slot==DFGuide || slot==DFBook || slot==DFMapButton) {
                    c.action=MenuButton;
                    c.hit=slot;
                    c.button=(int)b.tag;
                    for (DFContact *other in _contacts.objectEnumerator)
                        if (other.action==MenuButton) c.action=Ignored;
                }
                break;
            }
        }
        if (c.action==CallRowan || c.action==DismountRowan) {
            c.hit=slot;
            for (DFContact *other in _contacts.objectEnumerator)
                if (other.action==c.action || other.action==GearChoice) c.action=Ignored;
        }
        // Draw, the shortcut and the equipped bow share one string.
        // A later contact cannot keep the first arrow nocked on lift.
        if (c.action==DF_DRAW_CHORD || c.action==DF_BIT_SHOT ||
            (c.action==DF_BIT_X && _state.tool==DFBowTool)) {
            for (DFContact *other in _contacts.objectEnumerator)
                if (other.bowContact) c.action=Ignored;
            c.bowContact=c.action!=Ignored;
        }
        if (c.action==DF_BIT_SPRINT && _layout.screen==DFPlay) {
            BOOL stick=NO;
            for (DFContact *other in _contacts.objectEnumerator)
                if (other.steering) stick=YES;
            c.runDrag=(DFRunDrag){c.last.x,c.last.y,0,0,(bool)stick,false};
        }
        if (c.action==DF_BIT_L && !_guardFinger) {
            c.pressedAt=NSProcessInfo.processInfo.systemUptime;
            _guardFinger=c;
        }
        if (c.action==More || (dfControlWeapon(slot) && _layout.screen==DFPlay)) {
            BOOL busy=NO;
            for (DFContact *other in _contacts.objectEnumerator)
                if (other.action==GearChoice || other.action==CallRowan || other.action==DismountRowan) busy=YES;
            if (busy) c.action=Ignored;
            else if (c.action==More) {
                _expanded=!_expanded;
                if (!_expanded) dfTouchStopWhistle();
                c.action=_expanded ? GearChoice : Ignored;
                c.hit=-1;
                [self invalidateGrip];
            } else {
                c.action=GearChoice;
                c.hit=slot;
            }
        } else if (!c.action && _layout.scale) {
            CGPoint p = c.origin;
            c.hit = dfHostHit(p.x,p.y);
            c.button = dfHostPress(p.x,p.y);
            CGFloat x = (p.x-_layout.x)/_layout.scale, y = (p.y-_layout.y)/_layout.scale;
            double cursor,span;
            if (c.button && _layout.screen == DFBand) c.action = PlayKey;
            else if (c.button && _layout.screen == DFReel && dfHostReelStart(c.hit,p.x,&cursor,&span)) {
                c.action = ReelDrag;
                c.reelStart = cursor;
                c.reelSpan = span;
            } else if (c.button) c.action = Press;
            else if (!_contacts.count && dfHostScrub(c.hit,p.x)) c.action = TraceDrag;
            else if (!_contacts.count && _layout.plateStep && !c.hit && x>=10 && x<=378 && y>=27 && y<=397) {
                c.action=PlateDrag;
                c.mapX=_layout.plateX;
                c.mapZ=_layout.plateY;
                c.mapScale=_layout.plateStep;
            } else if (_layout.atlasScale && x >= 28 && x < _layout.atlasRight && y >= 61 && y < 413) {
                c.action = MapCursor;
                c.mapX = _layout.atlasX;
                c.mapZ = _layout.atlasZ;
                c.mapScale = _layout.atlasScale;
                c.mapRight = _layout.atlasRight;
            } else if (!c.hit && (_layout.screen == DFPlay || _layout.analog)) {
                BOOL onRight=p.x>=CGRectGetMidX(self.bounds);
                c.action = slot==DFJoystick || onRight==_plan.movementRight ? Move : Look;
                if (slot<0 && _layout.screen==DFPlay && !_expanded) {
                    c.scene=dfHostSceneHit(p.x,p.y);
                    if (c.scene.subject) {
                        c.pressedAt=touch.timestamp;
                        c.dragAction=c.action;
                        c.action=SceneTap;
                    }
                }
                if (slot==DFJoystick && _layout.screen==DFPlay) {
                    // Touching the rim moves immediately. A new contact
                    // elsewhere on the left still creates a floating stick.
                    c.anchored=YES;
                    c.origin=_rest;
                    if (_state.canLook && !_contacts.count &&
                        hypot(c.last.x-_rest.x,c.last.y-_rest.y)<=_radius*.21) {
                        c.mayLook=YES;
                        c.pressedAt=NSProcessInfo.processInfo.systemUptime;
                        [_selection prepare];
                    }
                }
            } else if (!c.hit && dfHostPostLook(p.x,p.y)) c.action=PostLook;
            else if (!c.hit && _layout.lesson) c.action = Rotate;
            else if (!c.hit && _layout.portrait && x>=0 && x<284 && y>=137 && y<406)
                c.action=Rotate;
            else if (!c.hit && _layout.rotatable && !_layout.portrait && x < 260)
                c.action = _layout.preview ? Rotate : Look;
            else {
                c.action = MenuTap;
                c.tapTarget = dfHostTapTarget(c.hit);
            }
            for (DFContact *old in _contacts.objectEnumerator) {
                if (old.action==PostLook || c.action==PostLook) {
                    // Never accept the post or landing with a second thumb mid-pan.
                    c.action=Ignored;
                    break;
                }
                if (_layout.zoom && _contacts.count == 1 && c.action != Press) {
                    old.action = c.action = Pinch;
                    _pinchDistance = MAX(1,hypot(old.last.x-p.x,old.last.y-p.y));
                } else if (old.action == PlayKey && c.action == PlayKey) {
                    continue;
                } else if (old.action == Press && c.action == Press && old.button != c.button) {
                    // One altitude track has one owner. A stray second
                    // thumb on the other end must not cancel the climb.
                    if (_layout.flight && altitudeButton(old.button) && altitudeButton(c.button))
                        c.action=Ignored;
                    continue;
                } else if (c.action==Move && old.steering && _layout.screen==DFPlay &&
                           (old.action==DF_BIT_SPRINT || old.action==DF_BIT_L)) {
                    // A steering thumb can join even after the other thumb has
                    // wandered on a hold. Transfer direction, keep the hold.
                    old.steering=NO;
                } else if (old.action == c.action || (c.action==Move && old.steering) ||
                           (_layout.screen != DFPlay && !_layout.analog))
                    c.action = Ignored;
            }
            if (c.action == PlayKey) c.hit = dfHostKey(0,p.x,p.y);
            if (c.action == ReelDrag) dfTouchSetReel(1,c.reelStart);
            if (c.action == Move) {
                if (_layout.screen==DFPlay) {
                    for (DFContact *old in _contacts.objectEnumerator) {
                        if (old.action==DF_BIT_SPRINT && !old.runDrag.camera)
                            old.runDrag=dfControlRunDrag(old.runDrag,old.last.x,old.last.y,true);
                    }
                }
                c.steering=YES;
                [self updateStick:c];
            }
        }
        if (c.action==SceneTap) [self locateSubject:c];
        if (c.action==DF_DRAW_CHORD || (c.action==DF_BIT_X && _state.tool==DFMaulTool))
            [_readyCue prepare];
        if (c.action==GearChoice || c.action==DF_BIT_L || (c.action==Move && (_state.stickRun || _layout.flight==DFCruiseFlight)))
            [_selection prepare];
        [_contacts setObject:c forKey:touch];
    }
    [self updateButtons];
}

- (void)moveCursor:(DFContact *)c {
    CGFloat x = (c.last.x-_layout.x)/_layout.scale, y = (c.last.y-_layout.y)/_layout.scale;
    // Freeze the transform at contact time. The chart recenters around the
    // cursor at close zooms and must not feed that motion back into a drag.
    dfHostPoint(c.mapX+(MIN(c.mapRight,MAX(28,x))-28)/c.mapScale,
                c.mapZ-(MIN(413,MAX(61,y))-61)/c.mapScale);
}

- (void)moveContact:(DFContact *)c withTouch:(UITouch *)touch {
    CGPoint p = [touch locationInView:self];
    double elapsed = touch.timestamp - c.timestamp;
    c.timestamp = touch.timestamp;
    CGPoint prev = c.last;
    c.last = p;
    CGFloat dx=p.x-c.origin.x, dy=p.y-c.origin.y;
    CGFloat distance = hypot(dx,dy);
    if (c.action==CallRowan || c.action==DismountRowan || c.action==TapGrow) {
        if (dfControlHit(&_plan,p.x,p.y)!=c.hit ||
            (c.action==TapGrow && (!_guardFinger || c.growSource!=_guardFinger ||
             !_guardFinger.choosing || _guardFinger.guardAim.skill || _state.skill[c.hit]!=DFGuardGrow))) {
            c.action=Ignored;
            [self updateButtons];
        }
        return;
    }
    if (c.action==SceneTap) {
        // Keep both thumbs independent. A second finger can point even
        // on the movement side, but cannot steal a held stick or pan.
        if (distance<=7) return;
        [_locator removeAllAnimations];
        c.action=c.dragAction;
        for (DFContact *other in _contacts.objectEnumerator) {
            if (other==c) continue;
            if (other.action==c.action || (c.action==Move && other.steering)) {
                c.action=Ignored;
                return;
            }
        }
        if (c.action==Move) {
            c.steering=YES;
            for (DFContact *other in _contacts.objectEnumerator)
                if (other.action==DF_BIT_SPRINT && !other.runDrag.camera)
                    other.runDrag=dfControlRunDrag(other.runDrag,other.last.x,other.last.y,true);
        }
        prev=CGPointMake(c.origin.x+7*dx/distance,c.origin.y+7*dy/distance);
    }
    if (c.action==GearChoice) {
        // A fast flick can end before UIKit's next layout pass. The
        // newly exposed slots must participate in that final hit test.
        [self layoutIfNeeded];
        int slot=dfControlHit(&_plan,p.x,p.y);
        BOOL offered=dfControlWeapon(slot) || (_state.callRowan && slot==DFRoom);
        int choice=_expanded && offered ? slot : -1;
        if (choice!=c.hit) {
            if (choice>=0) [self selectionCue:DFGearCue];
            c.hit=choice;
            [self updateButtons];
        }
        return;
    }
    if (c.action>0 && _layout.screen==DFPlay) {
        if (c.action==DF_BIT_SPRINT) {
            BOOL otherSteering=NO;
            for (DFContact *other in _contacts.objectEnumerator)
                if (other!=c && other.steering) otherSteering=YES;
            DFRunDrag drag=dfControlRunDrag(c.runDrag,p.x,p.y,otherSteering);
            c.runDrag=drag;
            c.steering=drag.dragging && !drag.camera;
            if (c.steering) [self updateStick:c];
            else if (drag.camera) dfTouchSetRunLook(drag.turn,drag.tilt);
        } else if (c.action==DF_BIT_L) {
            if (c==_guardFinger && ([self offerGuardSkills:c] || c.choosing)) {
                DFGuardAim previous=c.guardAim;
                c.guardAim=dfGuardAim(&_plan,&_state,previous,p.x,p.y);
                if (previous.skill!=c.guardAim.skill) {
                    if (c.guardAim.skill) [self selectionCue:DFSkillCue];
                    [self updateButtons];
                }
                return;
            }
            if (!c.steering && distance>=8) {
                for (DFContact *other in _contacts.objectEnumerator)
                    if (other!=c && other.steering) return;
                c.steering=YES;
            }
            if (c.steering) [self updateStick:c];
        } else if (c.action==DF_BIT_X || c.action==DF_BIT_SHOT ||
                   c.action==(DF_DRAW_CHORD) || (c.action==DF_BIT_R && !_layout.home)) {
            if (c.action==DF_DRAW_CHORD) {
                int drop=dfBowTarget(&_plan,&_state,c.bowDrop,p.x,p.y);
                if (drop!=c.bowDrop) {
                    if (drop) [self selectionCue:DFLowerCue];
                    c.bowDrop=drop;
                    [self updateButtons];
                }
                if (drop) {
                    c.bowSweep=DFBowSweep{};
                    return;
                }
            }
            if (!c.aiming) {
                // A small thumb tremor while pressing must not turn the
                // camera. Keep the part of the first drag outside the slop.
                if (distance<=7) return;
                c.aiming=YES;
                prev=CGPointMake(c.origin.x+7*dx/distance,c.origin.y+7*dy/distance);
            }
            BOOL drawn=c.action==DF_DRAW_CHORD;
            double turn=(p.x-prev.x)*.135*.82;
            if (c.bowContact) {
                c.bowSweep=dfControlBowSweep(c.bowSweep,p.x-prev.x,elapsed,drawn);
                turn=c.bowSweep.turn;
            }
            dfTouchAddLook(turn,(p.y-prev.y)*.10*(drawn ? .53 : .82));
        }
        return;
    }
    switch (c.action) {
    case Move:
        [self updateStick:c];
        break;
    case Rotate:
        // A drag across the pedestal turns the live model through half
        // a circle independently of the player's world camera sensitivity.
        dfHostTurn((p.x-prev.x)*M_PI/(210*_layout.scale));
        break;
    case PostLook:
        if (!c.looking) {
            if (distance<=6) break;
            c.looking=YES;
            prev=CGPointMake(c.origin.x+dx*6/distance,c.origin.y+dy*6/distance);
        }
        dfTouchAddLook((p.x-prev.x)*.135,(p.y-prev.y)*.10);
        break;
    case Look:
        dfTouchAddLook((p.x-prev.x)*.135,(p.y-prev.y)*.10);
        break;
    case TraceDrag:
        dfHostScrub(c.hit,p.x);
        break;
    case PlateDrag:
        // The plate sits under the finger. Keep the contact-time origin
        // even as the game consumes one horizontal and vertical step.
        if (distance>=3 || c.anchored) {
            c.anchored=YES;
            dfHostSlide(c.mapX,c.mapZ,c.mapScale,dx,dy);
        }
        break;
    case MapCursor:
        if (distance>5) [self moveCursor:c];
        break;
    case Pinch:
        for (DFContact *other in _contacts.objectEnumerator) {
            if (other == c || other.action != Pinch) continue;
            CGFloat pinch = hypot(other.last.x-p.x,other.last.y-p.y);
            if (pinch > _pinchDistance*1.30 || pinch < _pinchDistance*.76) {
                dfHostZoom(pinch > _pinchDistance ? 1 : -1);
                _pinchDistance = MAX(pinch,1);
            }
        }
        break;
    case ReelDrag:
        dfTouchSetReel(1,c.reelStart+dx/c.reelSpan);
        break;
    case PlayKey:
        c.hit = dfHostKey(c.hit,p.x,p.y);
        break;
    case Press:
        // A thumb dragging off Boost or Swift can keep steering while
        // the other thumb holds altitude, just like Run on foot.
        if (_layout.analog && c.button==DF_BIT_SPRINT && (c.steering || distance>=8)) {
            if (!c.steering) {
                for (DFContact *other in _contacts.objectEnumerator)
                    if (other!=c && other.steering) return;
                c.steering=YES;
            }
            [self updateStick:c];
            break;
        }
        if (_layout.flight && altitudeButton(c.button)) {
            int next=dfHostAltitude(c.button,p.x,p.y);
            if (next!=c.button) {
                if (!next) c.action=Ignored;
                c.button=next;
                [self updateButtons];
            }
            break;
        }
        // A slight drift within Shoot is still a held bow. Moving off
        // the button lowers it. Only an intentional lift inside fires.
        if (!dfHostKeepPress(c.button,p.x,p.y,distance)) {
            if (c.button==DF_BIT_SHOT) dfTouchCancelShot();
            c.action = Ignored;
            [self updateButtons];
        }
        break;
    case MenuButton:
        if (distance>13 || dfControlHit(&_plan,p.x,p.y)!=c.hit) {
            c.action=Ignored;
            [self updateButtons];
        }
        break;
    case MenuTap: {
        if (c.tapTarget.rotates) {
            if (distance<6) break;
            // The model takes the whole horizontal stroke. Moving back
            // over its starting position cannot turn the lift into a tap.
            if (fabs(dx)>=fabs(dy)) {
                c.action=Rotate;
                dfHostTurn(dx*M_PI/(210*_layout.scale));
                break;
            }
        }
        if (distance < 10) break;
        if (_layout.screen==DFSkate) {
            // One stroke starts one glide. Leave buttons to normal lift-to-tap.
            if (distance>=18) {
                if (!c.hit) dfTouchTap(fabs(dx)>fabs(dy) ? (dx>0?DF_BIT_RIGHT:DF_BIT_LEFT) :
                                                             (dy>0?DF_BIT_DOWN:DF_BIT_UP));
                c.action=Ignored;
            }
            break;
        }
        if (_layout.screen == DFPlay || _layout.screen == DFReel) {
            c.action = Ignored;
            break;
        }
        c.action = Scroll;
        c.horizontal = fabs(dx)>fabs(dy)*1.25;
        prev = c.origin;
        // The first row follows the finger after a short, deliberate drag.
        CGFloat lead = _layout.rowPitch > 0 ? .4*_layout.rowPitch : 14*_layout.scale;
        c.remainder = (c.horizontal ? 45*_layout.scale : lead) *
                      ((c.horizontal ? dx : dy) < 0 ? 1 : -1);
        [[fallthrough]];
    }
    case Scroll: {
        CGFloat step = c.horizontal ? MAX(72,105*_layout.scale) :
                       (_layout.rowPitch>0 ? _layout.rowPitch : MAX(29,37*_layout.scale));
        if (!c.horizontal && elapsed > 0 && _layout.scrollable) {
            double weight = MIN(1., elapsed * 22.);
            c.velocity += weight * ((prev.y-p.y)/(step*elapsed) - c.velocity);
        }
        c.remainder += c.horizontal ? prev.x-p.x : prev.y-p.y;
        int rows = (int)(c.remainder/step);
        if (rows) {
            c.remainder -= rows*step;
            dfHostScroll(c.horizontal,rows);
        }
        break;
    }
    }
}

- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    dfHostNoteTouch(true);
    for (UITouch *touch in touches) {
        DFContact *c = [_contacts objectForKey:touch];
        if (c) {
            BOOL wasRunning=c.sprinting;
            [self moveContact:c withTouch:touch];
            if (wasRunning!=c.sprinting) [self updateButtons];
        }
    }
}

- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    dfHostNoteTouch(true);
    for (UITouch *touch in touches) {
        DFContact *c = [_contacts objectForKey:touch];
        if (!c) continue;
        CGPoint p = [touch locationInView:self];
        [self moveContact:c withTouch:touch];
        if (c.action==TapGrow) {
            dfTouchGuardRelease(dfGuardButton(DFGuardGrow));
        } else if (c.action==CallRowan || c.action==DismountRowan) {
            [self useRowan:c.action];
        } else if (c.action==SceneTap) {
            if (!_expanded && touch.timestamp-c.pressedAt<=.45 && dfControlHit(&_plan,p.x,p.y)<0 &&
                dfHostSceneLift(c.scene,p.x,p.y))
                [self selectionCue:DFSceneCue];
            else [_locator removeAllAnimations];
        } else if (c.action==GearChoice) {
            // Releasing in empty space leaves the equipment open. It
            // never passes a tap through to an attack or the camera.
            for (DFActionButton *b in _buttons)
                if (b.control==c.hit) { [self chooseWeapon:b]; break; }
        } else if (c.action == ReelDrag) {
            dfTouchSetReel(0,0);
        } else if (c.steering) {
            dfTouchSetMove(0,0);
            [self parkStick];
        } else if (c.action == Scroll && !c.horizontal && _layout.scrollable) {
            // Decelerate a flick over a few more ticks. The next contact,
            // page change or screen edge stops momentum immediately.
            if (fabs(c.velocity) > 5.) {
                int extra = (int)round(MAX(-8.,MIN(8.,c.velocity*.19)));
                if (extra) dfHostScroll(0, extra);
            }
        } else if (c.action == MenuButton) {
            if (c.button==OpenMap) dfHostMap();
            else dfTouchTap((unsigned)c.button);
        } else if (c.action == MapCursor) [self moveCursor:c];
        else if (c.action == MenuTap) {
            if (c.hit) dfHostLift(c.tapTarget,p.x,p.y);
            else if (!c.hit && dfHostReadingTap(c.origin.x,c.origin.y) && dfHostReadingTap(p.x,p.y))
                dfTouchTap(DF_BIT_A);
        }
        if (c.action==DF_DRAW_CHORD && c.bowDrop)
            dfTouchBowRelease(c.bowDrop);
        // Stick extension can keep the Sprint bit down after Run lifts.
        if (c.action==DF_BIT_SPRINT) dfTouchSetRunLook(0,0);
        if (c==_guardFinger) {
            if (c.choosing && c.guardAim.skill) dfTouchGuardRelease(dfGuardButton(c.guardAim.skill));
            _guardFinger=nil;
        }
        [_contacts removeObjectForKey:touch];
    }
    [self updateButtons];
}
- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    [self cancelInput];
}
@end
