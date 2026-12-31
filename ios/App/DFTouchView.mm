#import "DFTouchView.h"
#import <GameController/GameController.h>
#include "DFGameHost.h"
#include "DFTouchInput.h"

// Track each finger by identity. Button presses never turn into camera moves,
// and a drag through a button never activates it.
enum { Move = -1, Look = -2, MenuTap = -3, More = -4, Ignored = -5, OpenMap = -6, Scroll = -7, MapCursor = -8, Pinch = -9, Press = -10, MenuButton = -11, ReelDrag = -12, TraceDrag = -13 };
@interface DFContact : NSObject
@property NSInteger action;
@property int hit, button;
@property BOOL horizontal;
@property CGFloat remainder, mapX, mapZ, mapScale, mapRight, velocity, reelStart, reelSpan;
@property NSTimeInterval timestamp;
@property CGPoint origin, last;
@end
@implementation DFContact
@end

@interface DFMenuElement : UIAccessibilityElement
@property (nonatomic, copy) BOOL (^activate)(void);
@property (nonatomic) int menuIndex;
@end
@implementation DFMenuElement
- (BOOL)accessibilityActivate { return self.activate ? self.activate() : NO; }
@end

@interface DFRouteElement : DFMenuElement
@end
@implementation DFRouteElement
- (NSString *)accessibilityValue {
    int percent = dfHostTracePercent(self.menuIndex+1);
    return percent >= 0 ? [NSString stringWithFormat:@"%d%%",percent] : nil;
}
- (void)accessibilityIncrement {
    if (dfHostTracePercent(self.menuIndex+1) >= 0) dfHostScroll(1,1);
}
- (void)accessibilityDecrement {
    if (dfHostTracePercent(self.menuIndex+1) >= 0) dfHostScroll(1,-1);
}
@end

static UIColor *ink(CGFloat alpha) {
    return [UIColor colorWithRed:.045 green:.078 blue:.14 alpha:alpha];
}
static UIColor *gold(void) {
    return [UIColor colorWithRed:1 green:.85 blue:.55 alpha:1];
}
static UIColor *mint(void) {
    return [UIColor colorWithRed:.59 green:.96 blue:.87 alpha:1];
}

@implementation DFTouchView {
    NSMapTable<UITouch *, DFContact *> *_contacts;
    NSMutableArray<UIButton *> *_buttons;
    UIView *_ring, *_thumb;
    // UIAccessibility holds weak references to the elements it discovers.
    // Preserve their identities while the rendered rows remain the same.
    NSArray<DFMenuElement *> *_elements;
    NSUInteger _namedRows;
    DFMenuElement *_readouts[DFReadoutCount];
    BOOL _checkRows;
    DFTouchLayout _layout;
    BOOL _expanded, _usingPad, _waitForRest;
    unsigned _lastButtons;
    __weak GCController *_controller;
    CGFloat _radius, _pinchDistance;
}

- (instancetype)initWithFrame:(CGRect)frame {
    if ((self = [super initWithFrame:frame])) {
        self.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
        self.multipleTouchEnabled = YES;
        self.isAccessibilityElement = NO;
        _contacts = [NSMapTable strongToStrongObjectsMapTable];
        _buttons = [NSMutableArray array];
        _ring = [UIView new];
        _thumb = [UIView new];
        for (UIView *v in @[_ring, _thumb]) {
            v.userInteractionEnabled = NO;
            v.layer.borderWidth = 1.5;
            v.layer.borderColor = gold().CGColor;
            v.backgroundColor = v == _ring ? ink(.38) : [mint() colorWithAlphaComponent:.6];
            [self addSubview:v];
        }
        _layout.context = -1;
    }
    return self;
}

- (NSArray *)accessibilityElements {
    if (_usingPad) return @[];
    if (_elements && !_checkRows) return _elements;
    _checkRows = NO;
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
            _readouts[kind].accessibilityIdentifier = kind == DFVitals ? @"crown.Vitals" :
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
                strcmp(_elements[row].accessibilityLabel.UTF8String,item.name) ||
                !CGRectEqualToRect(_elements[row].accessibilityFrameInContainerSpace,
                    CGRectMake(item.x,item.y,item.w,item.h))) {
                _elements = nil;
                break;
            }
            ++row;
        }
        if (_elements && row == _namedRows) return _elements;
    }
    NSMutableArray *items = [NSMutableArray array];
    __weak DFTouchView *weakSelf = self;
    int context = _layout.context;
    for (int i=0; dfHostMenuItem(i, &item); ++i) {
        if (!*item.name) continue;
        BOOL route = dfHostTracePercent(i+1)>=0;
        DFMenuElement *element = route ? [[DFRouteElement alloc] initWithAccessibilityContainer:self] :
                                        [[DFMenuElement alloc] initWithAccessibilityContainer:self];
        element.menuIndex = i;
        NSString *name = [NSString stringWithUTF8String:item.name];
        element.accessibilityLabel = name;
        element.accessibilityIdentifier = [@"crown." stringByAppendingString:name];
        element.accessibilityTraits = route ? UIAccessibilityTraitAdjustable : UIAccessibilityTraitButton;
        element.accessibilityFrameInContainerSpace = CGRectMake(item.x,item.y,item.w,item.h);
        if (route) {
            [items addObject:element];
            continue;
        }
        CGFloat x = item.x+item.w*.5, y = item.y+item.h*.5;
        element.activate = ^BOOL{
            DFTouchView *view = weakSelf;
            DFMenuItem current;
            if (!view || view->_layout.context != context || !dfHostMenuItem(i,&current) ||
                strcmp(name.UTF8String,current.name)) return NO;
            return dfHostTap(x,y) != 0;
        };
        [items addObject:element];
    }
    _namedRows = items.count;
    for (int kind=0; kind<DFReadoutCount; ++kind)
        if (_readouts[kind]) [items addObject:_readouts[kind]];
    for (UIButton *button in _buttons) {
        DFMenuElement *element = [[DFMenuElement alloc] initWithAccessibilityContainer:self];
        element.accessibilityLabel = button.accessibilityLabel;
        element.accessibilityIdentifier = button.accessibilityIdentifier;
        element.accessibilityTraits = UIAccessibilityTraitButton;
        element.accessibilityFrameInContainerSpace = button.frame;
        element.activate = ^BOOL{
            DFTouchView *view = weakSelf;
            if (!view || view->_layout.context != context || ![view->_buttons containsObject:button])
                return NO;
            if (button.tag == OpenMap) dfHostMap();
            else if (button.tag == More) {
                view->_expanded = !view->_expanded;
                [view setNeedsLayout];
            } else dfTouchTap((unsigned)button.tag);
            return YES;
        };
        [items addObject:element];
    }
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
    [_contacts removeAllObjects];
    dfHostCancel();
    dfTouchCancel();
    dfControllerCancel();
    _lastButtons = 0;
    _waitForRest = YES;
    _usingPad = NO;
    _expanded = NO;
    _layout.context = -1;
    [self setNeedsLayout];
}

- (void)pollController {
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
        [self setNeedsLayout];
    }
    if (_usingPad) dfHostSetController(1,bits,lx,ly,rx,ry,lt,rt);
    else dfHostSetController(0,0,0,0,0,0,0,0);
}

- (void)refreshControls {
    _checkRows = YES;
    DFTouchLayout now = dfHostLayout();
    BOOL changed = now.context != _layout.context || now.screen != _layout.screen;
    if (changed) {
        [_contacts removeAllObjects];
        dfTouchCancel();
        _expanded = NO;
    }
    if (changed || now.trims != _layout.trims || now.target != _layout.target ||
        now.armed != _layout.armed || now.home != _layout.home ||
        now.closeUp != _layout.closeUp || now.scale != _layout.scale ||
        now.x != _layout.x || now.y != _layout.y)
        [self setNeedsLayout];
    _layout = now;
}

- (void)add:(NSInteger)bit label:(NSString *)label symbol:(NSString *)symbol
         x:(CGFloat)x y:(CGFloat)y size:(CGFloat)size {
    BOOL primary = bit == DF_BIT_A;
    UIButton *b = [UIButton buttonWithType:UIButtonTypeCustom];
    b.userInteractionEnabled = NO;
    b.tag = bit;
    b.accessibilityLabel = label;
    b.accessibilityIdentifier = [@"crown." stringByAppendingString:label];
    b.frame = CGRectMake(x-size/2, y-size/2, size, size);
    b.backgroundColor = primary ? [UIColor colorWithRed:.06 green:.31 blue:.32 alpha:.93] : ink(.70);
    b.layer.cornerRadius = size/2;
    b.layer.borderColor = [gold() colorWithAlphaComponent:primary ? .95 : .51].CGColor;
    b.layer.borderWidth = primary ? 1.7 : 1;
    b.layer.shadowColor = UIColor.blackColor.CGColor;
    b.layer.shadowOpacity = .24;
    b.layer.shadowOffset = CGSizeMake(0,2);
    b.layer.shadowRadius = 3;
    b.layer.shadowPath = [UIBezierPath bezierPathWithOvalInRect:b.bounds].CGPath;
    UIImage *image = symbol ? [UIImage systemImageNamed:symbol] : nil;
    if (image) {
        UIImageView *v = [[UIImageView alloc] initWithImage:image];
        v.contentMode = UIViewContentModeScaleAspectFit;
        v.tintColor = primary ? gold() : mint();
        v.frame = CGRectMake(7, size*.15, size-14, size*.39);
        [b addSubview:v];
    }
    UILabel *text = [UILabel new];
    text.text = label;
    text.textColor = primary ? gold() : UIColor.whiteColor;
    text.textAlignment = NSTextAlignmentCenter;
    text.font = [UIFont systemFontOfSize:image ? (primary ? 12 : 10) : 14 weight:UIFontWeightSemibold];
    text.adjustsFontSizeToFitWidth = YES;
    text.minimumScaleFactor = .68;
    text.frame = image ? CGRectMake(4,size*.55,size-8,size*.30) : b.bounds;
    [b addSubview:text];
    [self addSubview:b];
    [_buttons addObject:b];
}

- (void)layoutSubviews {
    [super layoutSubviews];
    _elements = nil;
    for (UIButton *b in _buttons) [b removeFromSuperview];
    [_buttons removeAllObjects];
    _ring.hidden = _thumb.hidden = YES;
    if (_usingPad || !_layout.scale) return;
    CGRect safe = UIEdgeInsetsInsetRect(self.bounds, self.safeAreaInsets);
    CGFloat left = CGRectGetMinX(safe), right = CGRectGetMaxX(safe);
    CGFloat top = CGRectGetMinY(safe), bottom = CGRectGetMaxY(safe);
    CGFloat w = safe.size.width, h = safe.size.height;
    CGFloat unit = MIN(64, MAX(46, MIN(h/7.2, w/13.)));
    CGFloat gap = unit+6, l = left+gap*.55, r = right-gap*.55;
    CGFloat low = bottom-gap*.56, high = top+gap*.56;
#define BUTTON(bit,txt,icon,px,py) [self add:DF_BIT_##bit label:@txt symbol:@icon x:(px) y:(py) size:unit]
#define MAIN(txt,icon,px,py) [self add:DF_BIT_A label:(txt) symbol:@icon x:(px) y:(py) size:unit+8]
    switch (_layout.screen) {
        case DFCreate:
        case DFDress:
            BUTTON(B,"Back","chevron.left",l,high);
            BUTTON(X,"Zoom","magnifyingglass",l,low);
            BUTTON(Y,"Turn","arrow.triangle.2.circlepath",l+gap,low);
            if (_layout.screen == DFCreate) BUTTON(START,"Name","pencil",l+gap*2,low);
            [self add:DF_BIT_SELECT label:_layout.trims ? @"Style" : @"Details"
               symbol:@"paintbrush.fill" x:r-gap y:low size:unit];
            MAIN(_layout.screen == DFCreate ? @"Begin" : @"Keep","checkmark",r-2,low);
            break;
        case DFPlay: {
            DFControlPlan plan = dfPlayLayout(_layout,left,top,w,h,_expanded);
            const DFControlFrame *at = plan.controls;
#define PLAY_BUTTON(slot,bit,txt,icon) do { \
                DFControlFrame button = at[slot]; \
                if (button.size) [self add:(bit) label:(txt) symbol:@icon \
                                        x:button.x y:button.y size:button.size]; \
            } while (0)
            PLAY_BUTTON(DFPauseButton,DF_BIT_START,@"Pause","pause.fill");
            PLAY_BUTTON(DFBook,DF_BIT_SELECT,@"Book","book.fill");
            PLAY_BUTTON(DFMapButton,OpenMap,@"Map","map.fill");
            PLAY_BUTTON(DFGuide,DF_BIT_WONDER,@"Guide","location.north.fill");
            PLAY_BUTTON(DFGear,More,_expanded ? @"Hide" : @"Gear","square.grid.2x2.fill");
            PLAY_BUTTON(DFUse,DF_BIT_A,_layout.target ? @"Use" : @"Action","hand.tap.fill");
            PLAY_BUTTON(DFDodge,DF_BIT_B,@"Dodge","wind");
            PLAY_BUTTON(DFJump,DF_BIT_Y,@"Jump","arrow.up");
            PLAY_BUTTON(DFRun,DF_BIT_SPRINT,@"Run","figure.run");
            PLAY_BUTTON(DFGuard,DF_BIT_L,@"Guard","shield.fill");
            PLAY_BUTTON(DFRoom,DF_BIT_R,@"Room","house.fill");
            PLAY_BUTTON(DFAttack,DF_BIT_X,@"Attack","burst.fill");
            PLAY_BUTTON(DFCast,DF_BIT_R,@"Cast","sparkles");
            PLAY_BUTTON(DFShoot,DF_BIT_SHOT,@"Shoot","arrow.up.right");
            PLAY_BUTTON(DFFace,DF_BIT_UP,@"Face","scope");
            PLAY_BUTTON(DFItem,DF_BIT_DOWN,@"Item","cross.case.fill");
            PLAY_BUTTON(DFPrevious,DF_BIT_LEFT,@"Prev","chevron.left");
            PLAY_BUTTON(DFNext,DF_BIT_RIGHT,@"Next","chevron.right");
#undef PLAY_BUTTON
            _radius = at[DFJoystick].size*.5;
            _ring.bounds = CGRectMake(0,0,2*_radius,2*_radius);
            _ring.layer.cornerRadius = _radius;
            _thumb.bounds = CGRectMake(0,0,_radius*.83,_radius*.83);
            _thumb.layer.cornerRadius = _radius*.415;
            _ring.center = _thumb.center = CGPointMake(at[DFJoystick].x,at[DFJoystick].y);
            _ring.hidden = _thumb.hidden = NO;
            _ring.alpha = _thumb.alpha = .64;
            for (DFContact *c in _contacts.objectEnumerator)
                if (c.action == Move) [self updateStick:c];
            break;
        }
        default:
            // The renderer paints and hit-tests the controls in each panel.
            break;
    }
#undef BUTTON
#undef MAIN
    [self updateButtons];
}

- (void)updateStick:(DFContact *)c {
    CGPoint d = CGPointMake((c.last.x-c.origin.x)/_radius,(c.last.y-c.origin.y)/_radius);
    CGFloat m = MAX(1.,hypot(d.x,d.y));
    d.x /= m; d.y /= m;
    dfTouchSetMove((float)d.x,(float)-d.y);
    _ring.center = c.origin;
    _thumb.center = CGPointMake(c.origin.x+d.x*_radius*.76,c.origin.y+d.y*_radius*.76);
    _ring.alpha = _thumb.alpha = 1;
}

- (void)updateButtons {
    unsigned held = 0;
    for (DFContact *c in _contacts.objectEnumerator)
        if (c.action > 0) held |= (unsigned)c.action;
        else if (c.action == Press || c.action == ReelDrag) held |= c.button;
    dfTouchSetHeld(held);
    for (UIButton *b in _buttons) {
        BOOL down = b.tag > 0 && (held & b.tag);
        if (b.selected == down) continue;
        b.selected = down;
        b.backgroundColor = down ? [UIColor colorWithRed:.11 green:.47 blue:.46 alpha:.94] :
            b.tag == DF_BIT_A ? [UIColor colorWithRed:.06 green:.31 blue:.32 alpha:.93] : ink(.70);
        [UIView animateWithDuration:UIAccessibilityIsReduceMotionEnabled() ? 0 : .09
                              delay:0 options:UIViewAnimationOptionBeginFromCurrentState animations:^{
            b.transform = down ? CGAffineTransformMakeScale(.90,.90) : CGAffineTransformIdentity;
        } completion:nil];
    }
}

- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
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
        for (UIButton *b in _buttons.reverseObjectEnumerator) {
            if (hypot(c.origin.x-b.center.x,c.origin.y-b.center.y) <= b.bounds.size.width/2+3) {
                c.action = b.tag;
                if (_layout.screen != DFPlay && _layout.screen != DFReel) {
                    c.action = MenuButton;
                    c.button = (int)b.tag;
                }
                break;
            }
        }
        if (c.action == More) {
            _expanded = !_expanded;
            [self setNeedsLayout];
        } else if (!c.action && _layout.scale) {
            CGPoint p = c.origin;
            c.hit = dfHostHit(p.x,p.y);
            c.button = dfHostPress(p.x,p.y);
            CGFloat x = (p.x-_layout.x)/_layout.scale, y = (p.y-_layout.y)/_layout.scale;
            double cursor,span;
            if (c.button && _layout.screen == DFReel && dfHostReelStart(c.hit,p.x,&cursor,&span)) {
                c.action = ReelDrag;
                c.reelStart = cursor;
                c.reelSpan = span;
            } else if (c.button) c.action = Press;
            else if (!_contacts.count && dfHostScrub(c.hit,p.x)) c.action = TraceDrag;
            else if (_layout.atlasScale && x >= 28 && x < _layout.atlasRight && y >= 61 && y < 413) {
                c.action = MapCursor;
                c.mapX = _layout.atlasX;
                c.mapZ = _layout.atlasZ;
                c.mapScale = _layout.atlasScale;
                c.mapRight = _layout.atlasRight;
            } else if (!c.hit && (_layout.screen == DFPlay || _layout.analog)) {
                c.action = p.x < CGRectGetMidX(self.bounds) ? Move : Look;
            } else if (!c.hit && _layout.rotatable && x < 260)
                c.action = Look;
            else c.action = MenuTap;
            for (DFContact *old in _contacts.objectEnumerator) {
                if (_layout.zoom && _contacts.count == 1 && c.action != Press) {
                    old.action = c.action = Pinch;
                    _pinchDistance = MAX(1,hypot(old.last.x-p.x,old.last.y-p.y));
                } else if (old.action == Press && c.action == Press && old.button != c.button) {
                    // Two distinct notes or a held guard and a second action.
                    continue;
                } else if (old.action == c.action || (_layout.screen != DFPlay && !_layout.analog))
                    c.action = Ignored;
            }
            if (c.action == ReelDrag) dfTouchSetReel(1,c.reelStart);
            if (c.action == Move) {
                if (_layout.analog) _radius = 48;
                [self updateStick:c];
                if (_layout.analog) _ring.hidden = _thumb.hidden = YES;
            }
        }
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
    switch (c.action) {
    case Move:
        [self updateStick:c];
        break;
    case Look:
        dfTouchAddLook((p.x-prev.x)*.135,(p.y-prev.y)*.10);
        break;
    case TraceDrag:
        dfHostScrub(c.hit,p.x);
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
    case Press:
        if (dfHostPress(p.x,p.y) != c.button || distance > 18) {
            c.action = Ignored;
            [self updateButtons];
        }
        break;
    case MenuButton:
    case OpenMap:
        if (distance>13) c.action = Ignored;
        break;
    case MenuTap: {
        if (distance < 10) break;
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
    for (UITouch *touch in touches) {
        DFContact *c = [_contacts objectForKey:touch];
        if (c) [self moveContact:c withTouch:touch];
    }
}

- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    for (UITouch *touch in touches) {
        DFContact *c = [_contacts objectForKey:touch];
        if (!c) continue;
        CGPoint p = [touch locationInView:self];
        [self moveContact:c withTouch:touch];
        if (c.action == ReelDrag) {
            dfTouchSetReel(0,0);
        } else if (c.action == Move) {
            dfTouchSetMove(0,0);
            [self setNeedsLayout];
        } else if (c.action == Scroll && !c.horizontal && _layout.scrollable) {
            // Decelerate a flick over a few more ticks. The next contact,
            // page change or screen edge stops momentum immediately.
            if (fabs(c.velocity) > 5.) {
                int extra = (int)round(MAX(-8.,MIN(8.,c.velocity*.19)));
                if (extra) dfHostScroll(0, extra);
            }
        } else if (c.action == MenuButton) dfTouchTap(c.button);
        else if (c.action == OpenMap) dfHostMap();
        else if (c.action == MapCursor) [self moveCursor:c];
        else if (c.action == MenuTap) {
            if (c.hit && dfHostHit(p.x,p.y)==c.hit) dfHostTap(p.x,p.y);
            else if (!c.hit && _layout.screen == DFTalk && p.y > _layout.y+292*_layout.scale &&
                     p.y < _layout.y+431*_layout.scale)
                dfTouchTap(DF_BIT_A);
        }
        [_contacts removeObjectForKey:touch];
    }
    [self updateButtons];
}
- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    [self cancelInput];
}
@end
