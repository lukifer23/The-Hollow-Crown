#import "DFActionButton.h"
#include "DFTouchInput.h"

static UIColor *paint(int rgb, CGFloat alpha) {
    return [UIColor colorWithRed:((rgb>>16)&255)/255. green:((rgb>>8)&255)/255.
                            blue:(rgb&255)/255. alpha:alpha];
}

static void wash(CGContextRef c, CGRect box, UIColor *high, UIColor *low) {
    CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
    NSArray *colors=@[(__bridge id)high.CGColor,(__bridge id)low.CGColor];
    CGGradientRef gradient=CGGradientCreateWithColors(space,(__bridge CFArrayRef)colors,NULL);
    CGContextDrawLinearGradient(c,gradient,CGPointMake(0,0),
                                 CGPointMake(0,CGRectGetMaxY(box)),0);
    CGGradientRelease(gradient);
    CGColorSpaceRelease(space);
}

static void gem(CGContextRef c,CGFloat x,CGFloat y,CGFloat w,CGFloat h) {
    CGContextMoveToPoint(c,x,y-h);
    CGContextAddLineToPoint(c,x+w,y);
    CGContextAddLineToPoint(c,x,y+h);
    CGContextAddLineToPoint(c,x-w,y);
    CGContextClosePath(c);
    CGContextFillPath(c);
}

static void line(CGContextRef c,CGFloat x,CGFloat y,CGFloat u,CGFloat v) {
    CGContextMoveToPoint(c,x,y);
    CGContextAddLineToPoint(c,u,v);
    CGContextStrokePath(c);
}

// Rowan's forked antlers, pale blaze and muzzle on the same grid as Gear.
static void sunhart(CGContextRef c) {
    CGContextTranslateCTM(c,12,0);
    CGContextSetLineCap(c,kCGLineCapRound);
    CGContextSetLineWidth(c,1.9);
    [paint(0xffd477,1) setStroke];
    for (int k=-1;k<=1;k+=2) {
        CGContextMoveToPoint(c,k*2,12);
        CGContextAddCurveToPoint(c,k*2.7,7,k*10,9,k*10,1.2);
        CGContextStrokePath(c);
        line(c,k*6.5,7,k*5.7,2.4);
        [paint(0xf0ac60,1) setFill];
        CGContextMoveToPoint(c,k*2,13);
        CGContextAddQuadCurveToPoint(c,k*6,9,k*11,10.6);
        CGContextAddQuadCurveToPoint(c,k*8,15,k*3,14.3);
        CGContextFillPath(c);
    }
    [paint(0xffe2ad,1) setFill];
    CGContextMoveToPoint(c,-5.6,12);
    CGContextAddQuadCurveToPoint(c,0,8,5.6,12);
    CGContextAddLineToPoint(c,2.4,21.4);
    CGContextAddQuadCurveToPoint(c,0,24,-2.4,21.4);
    CGContextFillPath(c);
    [paint(0x573639,1) setFill];
    gem(c,-3.1,14,1.15,1.4);
    gem(c,3.1,14,1.15,1.4);
    gem(c,0,21.6,2.1,1.55);
    [paint(0xfffef6,1) setFill];
    gem(c,0,14,1.6,4.8);
}

// The tools use a 24-point grid aligned along the shaft. Keep the edge
// light on one side so Sunsteel, a nocked arrow and a staff stay distinct.
static void insignia(CGContextRef c,int tool,BOOL charged) {
    CGContextTranslateCTM(c,12,12);
    CGContextRotateCTM(c,M_PI*.218);
    CGContextSetLineCap(c,kCGLineCapRound);
    CGContextSetLineJoin(c,kCGLineJoinRound);
    [paint(0xffd58a,1) setStroke];
    [paint(0xffdc92,1) setFill];
    CGContextSetLineWidth(c,2.2);
    switch (tool) {
        case DFBladeTool:
            line(c,0,5,0,10.5);
            gem(c,0,11,1.7,1.8);
            [paint(0x9ae3ea,1) setFill];
            CGContextMoveToPoint(c,-2.5,5);
            CGContextAddLineToPoint(c,-2.5,-7);
            CGContextAddLineToPoint(c,0,-13.5);
            CGContextAddLineToPoint(c,2.5,-7);
            CGContextAddLineToPoint(c,2.5,5);
            CGContextFillPath(c);
            [paint(0xfff4da,1) setFill];
            CGContextMoveToPoint(c,-2.5,4);
            CGContextAddLineToPoint(c,-2.5,-7);
            CGContextAddLineToPoint(c,0,-13.5);
            CGContextAddLineToPoint(c,0,4);
            CGContextFillPath(c);
            line(c,-5,3,0,5);
            line(c,5,3,0,5);
            [paint(0x54d3bc,1) setFill];
            gem(c,0,5,2,2.1);
            break;
        case DFMaulTool:
            line(c,0,-5,0,11);
            line(c,-7,-5,7,-5);
            gem(c,0,11,1.8,1.8);
            [paint(0x7be3d2,1) setFill];
            CGContextFillRect(c,CGRectMake(-6,-9,12,8));
            [paint(0xffda8a,1) setFill];
            for (int i=-1;i<=1;i+=2) CGContextFillRect(c,CGRectMake(7*i-1.6,-10,3.2,10));
            gem(c,0,-5,2.3,3.7);
            break;
        case DFStaffTool:
            line(c,0,-3,0,11.8);
            CGContextMoveToPoint(c,-5,-7.5);
            CGContextAddQuadCurveToPoint(c,0,3,5,-7.5);
            CGContextStrokePath(c);
            [paint(0xd3beff,1) setFill];
            gem(c,0,-9,3.2,5.2);
            [UIColor.whiteColor setFill];
            gem(c,0,-9,1.3,2.7);
            gem(c,-6,-1,1.2,2.4);
            gem(c,6,-10,1,2);
            break;
        case DFBowTool: {
            if (charged) {
                CGContextSetLineWidth(c,1.2);
                [paint(0xdaffe4,.9) setStroke];
                line(c,-10,1,0,10);
                line(c,10,1,0,10);
                [paint(0xffcc76,1) setStroke];
                CGContextSetLineWidth(c,2.25);
                CGContextMoveToPoint(c,-10,1);
                CGContextAddCurveToPoint(c,-7,-1,-7,-6,0,-6);
                CGContextAddCurveToPoint(c,7,-6,7,-1,10,1);
                CGContextStrokePath(c);
            } else {
                CGContextSetLineWidth(c,2.5);
                line(c,-4,5,0,8.7);
                line(c,4,5,0,8.7);
                line(c,-4,9,0,12.7);
                line(c,4,9,0,12.7);
            }
            [paint(0xa8f6dc,1) setStroke];
            [paint(0xc1ffe4,1) setFill];
            CGContextSetLineWidth(c,2);
            line(c,0,10,0,-9);
            gem(c,0,-9,3.65,5.35);
            break;
        }
    }
}

@implementation DFActionButton {
    NSString *_symbol;
    int _tool;
    BOOL _down, _nav, _equipped, _hart;
    CAShapeLayer *_meter, *_glow;
    DFActionMeter _value;
}

- (instancetype)initWithControl:(int)control frame:(DFControlFrame)frame tool:(int)tool
                         target:(BOOL)target expanded:(BOOL)expanded walk:(BOOL)walk {
    // Keep live buttons and their movable counterparts identical, including
    // their VoiceOver names and artwork for each equipped weapon.
    static NSString *const names[]={
        [DFGuide]=@"Guide", [DFGear]=@"Gear", [DFBook]=@"Book", [DFPauseButton]=@"Pause",
        [DFMapButton]=@"Map", [DFDodge]=@"Dodge", [DFJump]=@"Jump",
        [DFRun]=@"Run", [DFGuard]=@"Guard", [DFRoom]=@"Room", [DFAttack]=@"Attack",
        [DFCast]=@"Cast", [DFShoot]=@"Shoot", [DFFace]=@"Face", [DFItem]=@"Item",
        [DFBladeSlot]=@"Sword", [DFBowSlot]=@"Bow", [DFDraw]=@"Draw",
        [DFStaffSlot]=@"Staff", [DFMaulSlot]=@"Maul"
    };
    static NSString *const badges[DFJoystick]={
        [DFGuide]=@"location.north.fill", [DFGear]=@"square.grid.2x2.fill", [DFBook]=@"book.fill",
        [DFPauseButton]=@"pause.fill", [DFMapButton]=@"map.fill", [DFUse]=@"hand.tap.fill",
        [DFDodge]=@"wind", [DFJump]=@"arrow.up", [DFRun]=@"figure.run", [DFGuard]=@"shield.fill",
        [DFRoom]=@"house.fill", [DFAttack]=@"burst.fill", [DFCast]=@"sparkles", [DFShoot]=@"arrow.up.right",
        [DFFace]=@"scope", [DFItem]=@"cross.case.fill", [DFDraw]=@"scope"
    };
    NSParameterAssert(control>=0 && control<DFJoystick);
    CGFloat size=frame.size;
    self=[super initWithFrame:CGRectMake(frame.x-size*.5,frame.y-size*.5,size,size)];
    if (self) {
        self.opaque=NO;
        self.userInteractionEnabled=NO;
        _control=control;
        if (control==DFUse) [self setSiteInReach:target];
        else {
            NSString *label=control==DFGear && expanded ? @"Hide" :
                            control==DFRun && walk ? @"Walk" : names[control];
            self.accessibilityLabel=label;
            self.accessibilityIdentifier=[@"crown." stringByAppendingString:label];
        }
        _restingAlpha=1;
        _symbol=control==DFGear && expanded ? @"chevron.up" :
                control==DFRun && walk ? @"figure.walk" : badges[control];
        _nav=dfControlSquare(control);
        int weapon=dfControlWeapon(control);
        _equipped=weapon && weapon==tool;
        if (_equipped) self.accessibilityTraits|=UIAccessibilityTraitSelected;
        _tool=weapon ? weapon : control==DFAttack ? tool : control==DFCast ? DFStaffTool :
              control==DFDraw || control==DFShoot ? DFBowTool : DFNoTool;
        UIBezierPath *shape=[self shape:1];
        self.layer.shadowOpacity=.26;
        self.layer.shadowOffset=CGSizeMake(0,1.7);
        self.layer.shadowRadius=2.4;
        self.layer.shadowPath=shape.CGPath;
        _glow=[CAShapeLayer layer];
        _glow.path=shape.CGPath;
        _glow.fillColor=paint(0x89ffe5,.23).CGColor;
        _glow.opacity=0;
        [self.layer addSublayer:_glow];
        _meter=[CAShapeLayer layer];
        _meter.path=[UIBezierPath bezierPathWithArcCenter:CGPointMake(size*.5,size*.5)
            radius:size*.5-1.7 startAngle:-M_PI_2 endAngle:M_PI*1.5 clockwise:YES].CGPath;
        _meter.lineWidth=2.8;
        _meter.lineCap=kCALineCapRound;
        _meter.fillColor=nil;
        _meter.hidden=YES;
        [self.layer addSublayer:_meter];
    }
    return self;
}

- (void)setSiteInReach:(BOOL)inReach {
    NSAssert(_control==DFUse,@"Only the hand follows an offered site");
    self.accessibilityLabel=inReach ? @"Use" : @"Action";
    self.accessibilityIdentifier=inReach ? @"crown.Use" : @"crown.Action";
    if (!_iconsOnly) [self setNeedsDisplay];
}

- (void)ridingAction {
    NSString *label;
    if (_control==DFRoom) {
        _hart=YES;
        label=@"Rowan";
        self.accessibilityHint=@"Whistle for Rowan. Tap again to cancel.";
    } else if (_control==DFDodge) {
        label=@"Dismount";
        _symbol=@"arrow.down.to.line";
        self.accessibilityHint=@"Get down from Rowan.";
    } else if (_control==DFRun) {
        label=@"Gallop";
        _symbol=@"forward.fill";
    } else return;
    self.accessibilityLabel=label;
    self.accessibilityIdentifier=[@"crown." stringByAppendingString:label];
    [self setNeedsDisplay];
}

- (UIBezierPath *)shape:(CGFloat)inset {
    CGRect r=CGRectInset(self.bounds,inset,inset);
    if (_nav)
        return [UIBezierPath bezierPathWithRoundedRect:r cornerRadius:r.size.width*.31];
    return [UIBezierPath bezierPathWithOvalInRect:r];
}

+ (NSString *)skillName:(int)skill {
    switch (skill) {
        case DFGuardWheel: return @"Sunwheel";
        case DFGuardWeave: return @"Starweave";
        case DFGuardReply: return @"Counter";
        case DFGuardHeal: return @"Mend";
        case DFGuardFrost: return @"Frost";
        case DFGuardLull: return @"Dot's song";
        case DFGuardGlow: return @"Glow";
        case DFGuardGrow: return @"Grow";
        default: return nil;
    }
}

- (void)setIconsOnly:(BOOL)iconsOnly {
    if (_iconsOnly==iconsOnly) return;
    _iconsOnly=iconsOnly;
    [self setNeedsDisplay];
}

- (void)setBowDrop:(int)drop {
    if (_bowDrop==drop) return;
    _bowDrop=drop;
    [self setNeedsDisplay];
}

- (void)setGuardSkill:(int)skill {
    if (_guardSkill==skill) return;
    _guardSkill=skill;
    [self setNeedsDisplay];
    [self refreshOpacity];
}

- (void)drawRect:(CGRect)rect {
    CGContextRef c=UIGraphicsGetCurrentContext();
    CGFloat size=self.bounds.size.width;
    BOOL use=_control==DFUse || _equipped;
    BOOL warm=_control==DFAttack;
    NSString *technique=_bowDrop==DFBowRoll ? @"Roll" : _bowDrop==DFBowLower ? @"Lower" :
                        [DFActionButton skillName:_guardSkill];
    int color=technique ? 0xffe090 : use || warm ? 0xffd98a : _nav ? 0xffebba : 0xacffe6;
    UIBezierPath *face=[self shape:1.1];
    CGContextSaveGState(c);
    [face addClip];
    BOOL solid=UIAccessibilityIsReduceTransparencyEnabled();
    wash(c,self.bounds,paint(technique ? 0x664791 : use ? 0x28796e : warm ? 0x584040 : 0x1f3947,solid ? 1 : use ? .96 : .85),
         paint(use ? 0x104248 : 0x0e1529,solid ? 1 : .94));
    CGContextRestoreGState(c);
    [paint(color,use ? .95 : warm ? .84 : .58) setStroke];
    face.lineWidth=technique ? 2.1 : use ? 1.8 : 1.1;
    [face stroke];
    if (_equipped) {
        // Keep the active weapon legible in icon mode and in grayscale.
        [paint(0xffefaa,1) setStroke];
        CGContextSetLineWidth(c,2);
        CGContextSetLineJoin(c,kCGLineJoinRound);
        CGContextSetLineCap(c,kCGLineCapRound);
        CGContextMoveToPoint(c,size*.724,size*.213);
        CGContextAddLineToPoint(c,size*.785,size*.274);
        CGContextAddLineToPoint(c,size*.885,size*.144);
        CGContextStrokePath(c);
    }
    if (!_nav) {
        [paint(color,.27) setStroke];
        CGContextSetLineWidth(c,.9);
        CGContextAddArc(c,size*.5,size*.5,size*.5-3.45,M_PI*1.12,M_PI*1.88,0);
        CGContextStrokePath(c);
    }
    // Always name temporary learned moves. Permanent controls retain
    // their full accessibility labels even in the smaller visual style.
    BOOL compact=_iconsOnly && !technique;
    CGFloat side=size*(compact ? (_tool ? .615 : .505) : .43);
    CGFloat center=size*(compact ? .5 : .345);
    if ((_hart || _tool!=DFNoTool) && !technique) {
        CGContextSaveGState(c);
        CGContextTranslateCTM(c,(size-side)/2,center-side/2);
        CGContextScaleCTM(c,side/24.,side/24.);
        // Draw depicts the string under tension. Quick shots retain
        // the arrow symbol when they move to the center.
        if (_hart) sunhart(c);
        else insignia(c,_tool,_control==DFDraw);
        CGContextRestoreGState(c);
    } else {
        UIImageSymbolConfiguration *config=[UIImageSymbolConfiguration
            configurationWithPointSize:size*.323 weight:UIImageSymbolWeightSemibold];
        static NSString *const symbols[]={
            [DFGuardWheel]=@"sun.max.fill", [DFGuardWeave]=@"sparkles",
            [DFGuardReply]=@"arrow.uturn.backward", [DFGuardHeal]=@"heart.fill",
            [DFGuardFrost]=@"snowflake", [DFGuardLull]=@"music.note", [DFGuardGlow]=@"lightbulb.fill",
            [DFGuardGrow]=@"leaf.fill"
        };
        NSString *symbol=_bowDrop==DFBowLower ? @"arrow.down.to.line" :
                         _guardSkill ? symbols[_guardSkill] : _symbol;
        UIImage *icon=[[UIImage systemImageNamed:symbol withConfiguration:config]
                       imageWithTintColor:paint(color,1) renderingMode:UIImageRenderingModeAlwaysOriginal];
        CGFloat scale=side/MAX(1,MAX(icon.size.width,icon.size.height));
        CGSize sz=CGSizeMake(icon.size.width*scale,icon.size.height*scale);
        [icon drawInRect:CGRectMake((size-sz.width)/2,center-sz.height*.5,sz.width,sz.height)];
    }
    if (compact) return;
    NSString *title=technique ?: self.accessibilityLabel;
    CGFloat fontSize=MIN(14,MAX(10.3,size*.235));
    UIFont *font=[UIFont systemFontOfSize:fontSize weight:UIFontWeightSemibold];
    CGFloat cap=size*(_nav ? .89 : .82);
    CGFloat label=[title sizeWithAttributes:@{NSFontAttributeName:font}].width;
    // Keep the cap height readable on small controls such as Dismount.
    // Use the family's narrower shapes before reducing the point size.
    if (label>cap*1.08) {
        UIFontWidth width=label>cap*1.24 ? UIFontWidthCompressed : UIFontWidthCondensed;
        font=[UIFont systemFontOfSize:fontSize weight:UIFontWeightSemibold width:width];
        label=[title sizeWithAttributes:@{NSFontAttributeName:font}].width;
    }
    if (label>cap) font=[font fontWithSize:fontSize*cap/label];
    NSDictionary *style=@{NSForegroundColorAttributeName:paint(use ? 0xffedbc : 0xfffaf0,1),
                          NSFontAttributeName:font};
    CGSize text=[title sizeWithAttributes:style];
    [title drawAtPoint:CGPointMake((size-text.width)/2,size*.681-text.height/2) withAttributes:style];
}

- (void)refreshOpacity {
    BOOL bright=_down || _guardSkill || UIAccessibilityIsReduceTransparencyEnabled() ||
        (_value.signal!=DFUnlit && _value.signal!=DFBlocked && _value.signal!=DFAwaitCall);
    self.alpha=bright ? 1 : _restingAlpha*(_value.signal==DFAwaitCall ? .59 : _value.signal==DFBlocked ? .82 : 1);
}

- (void)setRestingAlpha:(CGFloat)restingAlpha {
    _restingAlpha=restingAlpha;
    [self refreshOpacity];
}

- (void)press:(BOOL)pressed animated:(BOOL)animated {
    if (_down==pressed) return;
    _down=pressed;
    [self refreshOpacity];
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    _glow.opacity=pressed ? 1 : 0;
    [CATransaction commit];
    [UIView animateWithDuration:animated ? (pressed ? .066 : .115) : 0 delay:0
         options:UIViewAnimationOptionBeginFromCurrentState|UIViewAnimationOptionAllowUserInteraction
         animations:^{
        self.transform=pressed && animated ? CGAffineTransformMakeScale(.93,.93) : CGAffineTransformIdentity;
    } completion:nil];
}

- (void)show:(DFActionMeter)meter {
    if (_value.progress==meter.progress && _value.signal==meter.signal) return;
    int old=_value.signal;
    _value=meter;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    _meter.hidden=meter.signal==DFUnlit || meter.signal==DFAwaitCall;
    if (old!=meter.signal) {
        _meter.strokeColor=(meter.signal==DFTimingWindow || meter.signal==DFCalling ? paint(0xffd067,1) :
            meter.signal==DFBlocked ? paint(0xf4947b,.88) : meter.signal==DFRecover ?
            paint(0xb3c2df,.76) : meter.signal==DFCharged ? paint(0xfff1a6,1) : paint(0x6af4d2,1)).CGColor;
        [self refreshOpacity];
    }
    _meter.strokeEnd=MAX(.01,MIN(1,meter.progress));
    [CATransaction commit];
}

- (NSString *)meterText {
    if (_bowDrop) return _bowDrop==DFBowRoll ? @"Lift to roll" : @"Lift to lower the bow";
    if (_guardSkill) return [DFActionButton skillName:_guardSkill];
    switch (_value.signal) {
        case DFCharged: return _control==DFRun ? @"On" : @"Fully drawn";
        case DFCalling: return @"Tick is acting";
        case DFAwaitCall: return @"Wait for Tick";
        case DFBlocked: return @"Resting";
        case DFCharge: return [NSString stringWithFormat:@"%d%%",(int)round(100*_value.progress)];
        case DFRecover: return @"Recovering";
        case DFTimingWindow: return _control==DFGuard ? @"Parry" : @"Active";
        default: return nil;
    }
}
@end

@implementation DFStickDial {
    BOOL _thumb;
}
- (void)setLooking:(BOOL)active {
    if (_looking==active) return;
    _looking=active;
    [self setNeedsDisplay];
}
- (void)setFlight:(BOOL)active {
    if (_flight==active) return;
    _flight=active;
    [self setNeedsDisplay];
}
- (void)setSprinting:(BOOL)active {
    if (_sprinting==active) return;
    _sprinting=active;
    [self setNeedsDisplay];
}
- (instancetype)initWithThumb:(BOOL)thumb {
    self=[super initWithFrame:CGRectZero];
    if (self) {
        _thumb=thumb;
        self.contentMode=UIViewContentModeRedraw;
        self.userInteractionEnabled=NO;
        self.opaque=NO;
    }
    return self;
}

- (void)drawRect:(CGRect)rect {
    CGContextRef c=UIGraphicsGetCurrentContext();
    CGFloat r=self.bounds.size.width*.5;
    UIBezierPath *disc=[UIBezierPath bezierPathWithOvalInRect:CGRectInset(self.bounds,1,1)];
    BOOL solid=UIAccessibilityIsReduceTransparencyEnabled();
    CGContextSaveGState(c);
    [disc addClip];
    wash(c,self.bounds,paint(_thumb ? 0x98edcf : 0x162e3d,solid ? 1 : _thumb ? .93 : .34),
                       paint(_thumb ? 0x156763 : 0x11192c,solid ? 1 : _thumb ? .97 : .63));
    CGContextRestoreGState(c);
    [paint(_looking ? 0x88ffe4 : _sprinting ? 0xffcf64 : 0xffe5a7,.96) setStroke];
    disc.lineWidth=_sprinting || _looking ? 2.4 : _thumb ? 1.6 : 1.24;
    [disc stroke];
    CGContextTranslateCTM(c,r,r);
    [paint(0xffefbe,.88) setFill];
    if (_thumb && _looking) {
        [paint(0x9ffde8,1) setFill];
        CGContextMoveToPoint(c,-.65*r,0);
        CGContextAddCurveToPoint(c,-.28*r,-.58*r,.28*r,-.58*r,.65*r,0);
        CGContextAddCurveToPoint(c,.28*r,.58*r,-.28*r,.58*r,-.65*r,0);
        CGContextFillPath(c);
        [paint(0x102b41,1) setFill];
        CGContextFillEllipseInRect(c,CGRectMake(-.29*r,-.29*r,.58*r,.58*r));
        [paint(0xffefbe,1) setFill];
        CGContextFillEllipseInRect(c,CGRectMake(-.16*r,-.2*r,.18*r,.18*r));
    } else if (!_thumb && _looking) {
        [paint(0x93fce5,.95) setStroke];
        CGContextSetLineWidth(c,2.3);
        for (int i=0;i<4;++i) {
            CGContextMoveToPoint(c,-.13*r,-r+11);
            CGContextAddLineToPoint(c,0,-r+5);
            CGContextAddLineToPoint(c,.13*r,-r+11);
            CGContextStrokePath(c);
            CGContextRotateCTM(c,M_PI*.5);
        }
    } else if (!_thumb && _flight) {
        // The double chevron at the nose points out the fast end.
        // Keep the braking end open, even after a boost.
        [paint(_sprinting ? 0xffce61 : 0xffedbb,1) setStroke];
        CGContextSetLineCap(c,kCGLineCapRound);
        CGContextSetLineJoin(c,kCGLineJoinRound);
        CGContextSetLineWidth(c,2);
        for (int i=0;i<2;i++) {
            CGFloat y=(-.74+.14*i)*r;
            CGContextMoveToPoint(c,-.21*r,y);
            CGContextAddLineToPoint(c,0,y-.12*r);
            CGContextAddLineToPoint(c,.21*r,y);
            CGContextStrokePath(c);
        }
        for (int side=-1;side<=1;side+=2) gem(c,side*(r-6),0,3,2);
        gem(c,0,r-6,2,3);
    } else if (_thumb && _sprinting) {
        [paint(0xffefbc,1) setStroke];
        CGContextSetLineCap(c,kCGLineCapRound);
        CGContextSetLineJoin(c,kCGLineJoinRound);
        CGContextSetLineWidth(c,MAX(2,r*.15));
        for (int i=0;i<2;++i) {
            CGFloat y=r*(i*.4-.1);
            CGContextMoveToPoint(c,-.38*r,y);
            CGContextAddLineToPoint(c,0,y-.27*r);
            CGContextAddLineToPoint(c,.38*r,y);
            CGContextStrokePath(c);
        }
    } else if (_thumb) {
        gem(c,0,0,r*.31,r*.44);
        [paint(0x297872,1) setFill];
        gem(c,0,0,r*.15,r*.235);
    } else {
        [paint(0xfff0c5,.48) setStroke];
        CGContextSetLineWidth(c,1);
        for (int i=0;i<8;++i) {
            gem(c,0,-r+6,i%2 ? 1.4 : 2.1,i%2 ? 2.1 : 4);
            CGContextAddArc(c,0,0,r-6,.115,M_PI*.25-.115,0);
            CGContextStrokePath(c);
            CGContextRotateCTM(c,M_PI*.25);
        }
    }
}
@end
