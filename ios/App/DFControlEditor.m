#import "DFControlEditor.h"
#import "DFActionButton.h"

// Bind a layout to the measured viewport. A cover, an unfolded display,
// a window and a flipped corner camera have different reachable areas.
static NSString *displayKey(DFControlSpace s) {
    NSString *domain=@"Touch";
#if TARGET_OS_SIMULATOR
    if ([NSProcessInfo.processInfo.arguments containsObject:@"--df-ui-test"])
        domain=[@"UITestTouch" stringByAppendingString:NSProcessInfo.processInfo.environment[@"DF_UI_CASE"] ?: @""];
#endif
    return [NSString stringWithFormat:@"%@.2.%.0fx%.0f.%.0f.%.0f.%.0f.%.0f",
            domain,s.hud.screenWidth,s.hud.screenHeight,s.left,s.top,s.width,s.height];
}

static DFControlProfile standardLayout(DFControlSpace s) {
    return (DFControlProfile){dfControlDefaults(s),100,false};
}

static UIColor *ink(unsigned rgb, CGFloat a) {
    return [UIColor colorWithRed:((rgb>>16)&255)/255. green:((rgb>>8)&255)/255.
                            blue:(rgb&255)/255. alpha:a];
}

static CGRect square(DFControlFrame f) {
    return CGRectMake(f.x-f.size*.5,f.y-f.size*.5,f.size,f.size);
}

static BOOL different(DFControlProfile a, DFControlProfile b) {
    if (a.iconsOnly!=b.iconsOnly || a.visibility!=b.visibility || a.plan.movementRight!=b.plan.movementRight) return YES;
    for (int i=0;i<DFControlCount;++i) {
        DFControlFrame x=a.plan.controls[i], y=b.plan.controls[i];
        if (fabs(x.x-y.x)>.001 || fabs(x.y-y.y)>.001 || x.size!=y.size) return YES;
    }
    return NO;
}

@implementation DFControlEditor {
    DFControlSpace _space;
    DFControlProfile _profile;
    NSMutableArray<NSValue *> *_history;
    UIControl *_handles[DFControlCount];
    CGPoint _grab[DFControlCount];
    UILabel *_tip, *_detail;
    UIButton *_minus, *_plus, *_undo, *_opacity, *_sides, *_names;
    UIView *_toolbar;
    UISelectionFeedbackGenerator *_feedback;
    int _selected, _drag, _swap, _tool;
}

+ (DFControlProfile)profileForSpace:(DFControlSpace)s {
    DFControlProfile result=standardLayout(s);
    NSArray *values=[NSUserDefaults.standardUserDefaults arrayForKey:displayKey(s)];
    // Older profiles saved two arrows and a final stick. Preserve the
    // positions of both shortcuts and move the stick to its current index.
    BOOL old=values.count<DFControlCount*3;
    const NSUInteger count=(DFControlCount-(old ? 2 : 0))*3;
    if (values.count<count+1 || values.count>count+3) return result;
    for (id n in values) if (![n isKindOfClass:NSNumber.class]) return result;
    DFControlProfile saved=result;
    if (values.count>=count+2 && [values[count+1] boolValue]) saved.plan=dfControlPreset(s,true);
    if (values.count==count+3) saved.iconsOnly=[values[count+2] boolValue];
    for (int i=0;i<count/3;++i) {
        int slot=old && i==DFStaffSlot ? DFJoystick : i;
        saved.plan.controls[slot]=(DFControlFrame){[values[3*i] doubleValue],
            [values[3*i+1] doubleValue],[values[3*i+2] doubleValue]};
    }
    saved.visibility=[values[count] intValue];
    if (old && !dfControlAddGear(s,&saved.plan)) return result;
    if (saved.visibility<60 || saved.visibility>100 || !dfControlValid(s,&saved.plan)) return result;
    return saved;
}

- (void)saveChanges {
    if (_drag>=0 || !dfControlValid(_space,&_profile.plan)) return;
    NSString *key=displayKey(_space);
    if (different(standardLayout(_space),_profile)) {
        NSMutableArray *values=[NSMutableArray arrayWithCapacity:DFControlCount*3+3];
        for (int i=0;i<DFControlCount;++i) {
            DFControlFrame f=_profile.plan.controls[i];
            [values addObjectsFromArray:@[@(f.x),@(f.y),@(f.size)]];
        }
        [values addObject:@(_profile.visibility)];
        [values addObject:@(_profile.plan.movementRight)];
        [values addObject:@(_profile.iconsOnly)];
        [NSUserDefaults.standardUserDefaults setObject:values forKey:key];
    } else {
        [NSUserDefaults.standardUserDefaults removeObjectForKey:key];
    }
    [self closeEditor];
}

- (void)closeEditor {
    [self removeFromSuperview];
    if (self.finish) self.finish();
    UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification,nil);
}

- (BOOL)accessibilityPerformEscape {
    [self closeEditor];
    return YES;
}

- (UIButton *)button:(NSString *)title symbol:(NSString *)icon action:(SEL)action {
    UIButton *b=[UIButton buttonWithType:UIButtonTypeSystem];
    b.accessibilityLabel=title;
    b.accessibilityIdentifier=[@"crown." stringByAppendingString:title];
    b.titleLabel.font=[UIFont systemFontOfSize:14 weight:UIFontWeightSemibold];
    b.titleLabel.adjustsFontSizeToFitWidth=YES;
    b.titleLabel.minimumScaleFactor=.78;
    b.tintColor=ink(0xffe7ae,1);
    if (icon) {
        UIImageSymbolConfiguration *c=[UIImageSymbolConfiguration configurationWithPointSize:17
            weight:UIImageSymbolWeightSemibold];
        [b setImage:[UIImage systemImageNamed:icon withConfiguration:c] forState:UIControlStateNormal];
    } else {
        [b setTitle:title forState:UIControlStateNormal];
    }
    b.backgroundColor=ink(0x234054,.92);
    b.layer.cornerRadius=12;
    b.layer.cornerCurve=kCACornerCurveContinuous;
    b.exclusiveTouch=YES;
    [b addTarget:self action:action forControlEvents:UIControlEventTouchUpInside];
    [_toolbar addSubview:b];
    return b;
}

- (void)buildToolbar {
    DFTouchLayout h=_space.hud;
    CGFloat w=MIN(_space.width,MIN(626,MAX(420,616*h.scale)));
    CGFloat x0=h.x+320*h.scale-w*.5;
    // The toolbar touches the very top edge. Round display corners can
    // extend farther inward here than the ordinary landscape side insets.
    CGFloat lo=MAX(60,x0),hi=MIN(h.screenWidth-60,x0+w);
    if (hi-lo>=412) { x0=lo; w=hi-lo; }
    _toolbar=[[UIView alloc] initWithFrame:CGRectMake(x0,_space.top+4,w,44)];
    [self addSubview:_toolbar];
    UIButton *cancel=[self button:@"Cancel" symbol:nil action:@selector(closeEditor)];
    _undo=[self button:@"Undo" symbol:@"arrow.uturn.backward" action:@selector(undoChange)];
    _minus=[self button:@"Smaller" symbol:@"minus" action:@selector(smaller)];
    _plus=[self button:@"Larger" symbol:@"plus" action:@selector(larger)];
    _sides=[self button:@"Switch sides" symbol:@"arrow.left.arrow.right" action:@selector(switchSides)];
    _sides.accessibilityHint=@"Moves the stick and combat buttons to opposite sides. The camera drag area follows.";
    _names=[self button:@"Button names" symbol:@"textformat" action:@selector(toggleNames)];
    _names.accessibilityHint=@"Show or hide the names on the travel controls.";
    _opacity=[self button:@"Visibility" symbol:nil action:@selector(toggleOpacity)];
    _opacity.enabled=!UIAccessibilityIsReduceTransparencyEnabled();
    UIButton *reset=[self button:@"Reset" symbol:nil action:@selector(resetAll)];
    UIButton *done=[self button:@"Done" symbol:nil action:@selector(saveChanges)];
    done.backgroundColor=ink(0x28695e,1);
    done.tintColor=ink(0xfcf3d1,1);
    NSArray<UIButton *> *row=@[cancel,_undo,_minus,_plus,_sides,_names,_opacity,reset,done];
    CGFloat gap=MIN(8,MAX(0,(w-408)/8)), unit=(w-gap*8-44*5)/4;
    CGFloat x=0;
    for (UIButton *b in row) {
        CGFloat width=(b==_minus || b==_plus || b==_undo || b==_sides || b==_names) ? 44 : unit;
        b.frame=CGRectMake(x,0,width,44);
        x+=width+gap;
    }
    if (unit>=71) {
        UIImageSymbolConfiguration *config=[UIImageSymbolConfiguration configurationWithPointSize:13
            weight:UIImageSymbolWeightSemibold];
        [_opacity setImage:[UIImage systemImageNamed:@"eye" withConfiguration:config]
                  forState:UIControlStateNormal];
    }
    _opacity.titleLabel.font=[UIFont monospacedDigitSystemFontOfSize:13 weight:UIFontWeightSemibold];
    _opacity.accessibilityHint=@"Changes how visible the controls are at rest.";
}

- (UILabel *)message:(CGRect)rect color:(unsigned)color size:(CGFloat)size {
    UILabel *label=[[UILabel alloc] initWithFrame:rect];
    label.textColor=ink(color,1);
    label.font=[UIFont systemFontOfSize:size weight:UIFontWeightSemibold];
    label.textAlignment=NSTextAlignmentCenter;
    label.adjustsFontSizeToFitWidth=YES;
    label.minimumScaleFactor=.63;
    [self addSubview:label];
    return label;
}

- (instancetype)initWithFrame:(CGRect)frame space:(DFControlSpace)s tool:(int)tool {
    self=[super initWithFrame:frame];
    if (!self) return nil;
    _space=s;
    _profile=[DFControlEditor profileForSpace:s];
    _tool=tool ? tool : DFBladeTool;
    _selected=DFAttack;
    _drag=_swap=-1;
    _history=[NSMutableArray array];
    if (dfHostFeedback()) {
        if (@available(iOS 17.5,*)) _feedback=[UISelectionFeedbackGenerator feedbackGeneratorForView:self];
        else _feedback=[UISelectionFeedbackGenerator new];
    }
    self.backgroundColor=ink(0x0d1b2d,1);
    self.accessibilityViewIsModal=YES;
    self.accessibilityIdentifier=@"crown.ControlEditor";
    [self buildToolbar];
    DFControlPlan p=_profile.plan;
    _tip=[self message:CGRectZero color:0xffdb94 size:15];
    _detail=[self message:CGRectZero color:0xd8eee6 size:13];
    for (int i=0;i<DFControlCount;++i) {
        if (!p.controls[i].size) continue;
        UIControl *handle=[[UIControl alloc] initWithFrame:square(p.controls[i])];
        _handles[i]=handle;
        handle.tag=i;
        handle.isAccessibilityElement=YES;
        handle.accessibilityTraits=UIAccessibilityTraitButton;
        handle.exclusiveTouch=YES;
        [handle addTarget:self action:@selector(grab:forEvent:) forControlEvents:UIControlEventTouchDown];
        [handle addTarget:self action:@selector(selectControl:) forControlEvents:UIControlEventTouchUpInside];
        UIPanGestureRecognizer *pan=[[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(moveControl:)];
        pan.maximumNumberOfTouches=1;
        [handle addGestureRecognizer:pan];
        [self addSubview:handle];
        [self drawControl:i];
    }
    [self refresh];
    return self;
}

- (void)drawRect:(CGRect)rect {
    CGContextRef c=UIGraphicsGetCurrentContext();
    CGColorSpaceRef cs=CGColorSpaceCreateDeviceRGB();
    NSArray *colors=@[(__bridge id)ink(0x224758,1).CGColor,(__bridge id)ink(0x0c192e,1).CGColor];
    CGGradientRef g=CGGradientCreateWithColors(cs,(__bridge CFArrayRef)colors,NULL);
    CGPoint center=CGPointMake(CGRectGetMidX(self.bounds),CGRectGetMidY(self.bounds));
    CGContextDrawRadialGradient(c,g,center,0,center,self.bounds.size.width*.59,0);
    CGGradientRelease(g);
    CGColorSpaceRelease(cs);
    [ink(0xd7e4c9,.16) setFill];
    for (CGFloat x=12;x<self.bounds.size.width;x+=18)
        for (CGFloat y=12;y<self.bounds.size.height;y+=18)
            CGContextFillEllipseInRect(c,CGRectMake(x,y,1.6,1.6));
    // Mark the actual reserved extents of the HUD, including the narrowest
    // prompt. A placement cannot move over an active task or conversation.
    DFControlPlan p=_profile.plan;
    DFTouchLayout h=_space.hud;
    CGFloat k=h.scale;
    CGRect reserved[]={
        CGRectMake(h.x+13*k,h.y+12*k,171*k,93*k),CGRectMake(h.x+199*k,h.y+12*k,428*k,93*k),
        CGRectMake(h.x+p.promptX*k,h.y+p.promptY*k,p.promptWidth*k,p.promptHeight*k)
    };
    for (int i=0;i<3;++i) {
        CGFloat start=MAX(CGRectGetMaxY(_toolbar.frame)+3,CGRectGetMinY(reserved[i]));
        CGFloat visible=CGRectGetMaxY(reserved[i])-start;
        if (visible<14) continue;
        CGRect zone=CGRectMake(reserved[i].origin.x,start,reserved[i].size.width,visible);
        UIBezierPath *shape=[UIBezierPath bezierPathWithRoundedRect:zone cornerRadius:10];
        [ink(0x0a1628,.74) setFill];
        [shape fill];
        [ink(0x8ce5c9,.31) setStroke];
        [shape stroke];
    }
    if (CGRectGetMaxY(reserved[0])>_space.top+65) {
        NSDictionary *style=@{NSForegroundColorAttributeName:ink(0xb8eadd,.9),
            NSFontAttributeName:[UIFont systemFontOfSize:13 weight:UIFontWeightSemibold]};
        for (int i=0;i<2;++i) {
            NSString *label=i ? @"Objective and combat" : @"Status";
            CGSize size=[label sizeWithAttributes:style];
            [label drawAtPoint:CGPointMake(CGRectGetMidX(reserved[i])-size.width*.5,
                     (_space.top+51+CGRectGetMaxY(reserved[i])-size.height)*.5) withAttributes:style];
        }
    }
}

- (void)drawControl:(int)i {
    UIControl *handle=_handles[i];
    for (UIView *child in handle.subviews) [child removeFromSuperview];
    DFControlFrame f=_profile.plan.controls[i];
    handle.frame=square(f);
    if (i==DFJoystick) {
        DFStickDial *ring=[[DFStickDial alloc] initWithThumb:NO], *thumb=[[DFStickDial alloc] initWithThumb:YES];
        ring.frame=handle.bounds;
        thumb.frame=CGRectInset(handle.bounds,f.size*.2925,f.size*.2925);
        [handle addSubview:ring];
        [handle addSubview:thumb];
        handle.accessibilityLabel=@"Stick";
    } else {
        DFActionButton *b=[[DFActionButton alloc] initWithControl:i frame:f tool:_tool
            target:YES expanded:NO walk:NO];
        b.iconsOnly=_profile.iconsOnly;
        b.frame=handle.bounds;
        [handle addSubview:b];
        handle.accessibilityLabel=b.accessibilityLabel;
    }
    handle.accessibilityIdentifier=[@"crown.Adjust " stringByAppendingString:handle.accessibilityLabel];
    handle.accessibilityHint=@"Select for sizing, or use the Actions menu to move.";
    handle.layer.cornerRadius=f.size*(dfControlSquare(i) ? .31 : .5);
    NSMutableArray *actions=[NSMutableArray array];
    __weak DFControlEditor *weak=self;
    for (NSString *name in @[@"Left",@"Right",@"Up",@"Down"]) {
        int dx=[name isEqualToString:@"Left"] ? -4 : [name isEqualToString:@"Right"] ? 4 : 0;
        int dy=[name isEqualToString:@"Up"] ? -4 : [name isEqualToString:@"Down"] ? 4 : 0;
        [actions addObject:[[UIAccessibilityCustomAction alloc] initWithName:name
                    actionHandler:^BOOL(UIAccessibilityCustomAction *action) {
            return [weak nudge:i dx:dx dy:dy];
        }]];
    }
    handle.accessibilityCustomActions=actions;
}

- (BOOL)canResizeBy:(int)delta {
    DFControlPlan p=_profile.plan;
    p.controls[_selected].size+=delta;
    return dfControlValid(_space,&p);
}

- (void)refresh {
    DFControlPlan layout=_profile.plan;
    CGFloat k=_space.hud.scale,line=k*layout.promptHeight*.5;
    CGFloat x=_space.hud.x+k*layout.promptX,y=_space.hud.y+k*layout.promptY;
    _tip.frame=CGRectMake(x+5,y,k*layout.promptWidth-10,line);
    _detail.frame=CGRectMake(x+4,y+line-2,k*layout.promptWidth-8,line);
    _names.accessibilityValue=_profile.iconsOnly ? @"Hidden" : @"Shown";
    _names.backgroundColor=ink(_profile.iconsOnly ? 0x234054 : 0x23685d,.92);
    _sides.accessibilityValue=layout.movementRight ? @"Stick on right" : @"Stick on left";
    _sides.backgroundColor=ink(layout.movementRight ? 0x23685d : 0x234054,.92);
    [self setNeedsDisplay];
    for (int i=0;i<DFControlCount;++i) {
        UIControl *h=_handles[i];
        if (!h) continue;
        DFControlFrame f=_profile.plan.controls[i];
        if (i!=DFJoystick) {
            DFActionButton *face=(DFActionButton *)h.subviews.firstObject;
            face.iconsOnly=_profile.iconsOnly;
        }
        if (!CGRectEqualToRect(h.frame,square(f))) {
            if (fabs(h.bounds.size.width-f.size)>.01) [self drawControl:i];
            else h.center=CGPointMake(f.x,f.y);
        }
        h.accessibilityValue=[NSString stringWithFormat:@"%.0f points, %.0f across, %.0f down",
                              f.size,f.x,f.y];
        h.accessibilityTraits=UIAccessibilityTraitButton|(i==_selected ? UIAccessibilityTraitSelected : 0);
        h.layer.borderWidth=i==_selected ? 2.5 : 0;
        h.layer.borderColor=ink(0xffd583,1).CGColor;
        h.alpha=UIAccessibilityIsReduceTransparencyEnabled() ? 1 : _profile.visibility*.01;
    }
    _minus.enabled=[self canResizeBy:-4];
    _plus.enabled=[self canResizeBy:4];
    _undo.enabled=_history.count>0;
    int percent=_opacity.enabled ? _profile.visibility : 100;
    NSString *value=[NSString stringWithFormat:@"%d%%",percent];
    [_opacity setTitle:_opacity.currentImage ? [@" " stringByAppendingString:value] : value
              forState:UIControlStateNormal];
    _opacity.accessibilityValue=value;
    _tip.text=[NSString stringWithFormat:@"%@   ·   %.0f pt",_handles[_selected].accessibilityLabel,
               _profile.plan.controls[_selected].size];
    _detail.text=@"Drag to move or swap. Tap to resize.";
}

- (void)apply:(DFControlProfile)next {
    if (!dfControlValid(_space,&next.plan)) {
        [self refresh];
        _detail.text=@"Keep buttons clear of each other and the status bars.";
        return;
    }
    if (different(_profile,next)) {
        if (_history.count>=32) [_history removeObjectAtIndex:0];
        [_history addObject:[NSValue valueWithBytes:&_profile objCType:@encode(DFControlProfile)]];
        _profile=next;
        [_feedback selectionChanged];
    }
    [self refresh];
}

- (void)undoChange {
    if (!_history.count || _drag>=0) return;
    [_history.lastObject getValue:&_profile size:sizeof _profile];
    [_history removeLastObject];
    [self refresh];
}

- (void)resetAll {
    if (_drag<0) [self apply:standardLayout(_space)];
}

- (void)switchSides {
    if (_drag>=0) return;
    DFControlProfile p=_profile;
    if (!dfControlSwitchSides(_space,&p.plan)) {
        _detail.text=@"No room to switch. Undo a move or reset.";
    } else {
        [self apply:p];
        _detail.text=p.plan.movementRight ? @"Move on the right. Look on the left." :
                                            @"Move on the left. Look on the right.";
    }
    UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification,_detail.text);
}

- (void)toggleNames {
    if (_drag>=0) return;
    DFControlProfile next=_profile;
    next.iconsOnly=!next.iconsOnly;
    [self apply:next];
    _detail.text=next.iconsOnly ? @"Icons only. Skill names still appear." : @"Button names shown.";
    UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification,_detail.text);
}

- (void)toggleOpacity {
    if (_drag>=0) return;
    DFControlProfile p=_profile;
    p.visibility=p.visibility==60 ? 100 : p.visibility-20;
    [self apply:p];
}

- (void)resizeBy:(int)delta {
    if (_drag>=0 || ![self canResizeBy:delta]) return;
    DFControlProfile p=_profile;
    p.plan.controls[_selected].size+=delta;
    [self apply:p];
}

- (void)smaller { [self resizeBy:-4]; }
- (void)larger { [self resizeBy:4]; }

- (BOOL)nudge:(int)i dx:(int)dx dy:(int)dy {
    DFControlProfile p=_profile;
    p.plan.controls[i].x+=dx;
    p.plan.controls[i].y+=dy;
    if (!dfControlValid(_space,&p.plan)) return NO;
    _selected=i;
    [self apply:p];
    return YES;
}

- (void)selectControl:(UIControl *)h {
    if (_drag>=0) return;
    _selected=(int)h.tag;
    [self refresh];
    if (_selected==DFAttack) _detail.text=@"Also used for Room and unarmed actions.";
}

- (void)grab:(UIControl *)button forEvent:(UIEvent *)event {
    // UIPanGestureRecognizer starts accumulating after its recognition
    // threshold. Capture the actual finger offset before those first points.
    UITouch *touch=[event touchesForView:button].anyObject;
    CGPoint point=touch ? [touch locationInView:self] : button.center;
    _grab[button.tag]=CGPointMake(point.x-button.center.x,point.y-button.center.y);
}

- (void)moveControl:(UIPanGestureRecognizer *)pan {
    int index=(int)pan.view.tag;
    if (pan.state==UIGestureRecognizerStateBegan && _drag<0) {
        _selected=_drag=index;
        [self refresh];
        [self bringSubviewToFront:pan.view];
        [_feedback prepare];
    }
    if (_drag!=index) return;
    if (pan.state==UIGestureRecognizerStateCancelled || pan.state==UIGestureRecognizerStateFailed) {
        _drag=_swap=-1;
        [self refresh];
        return;
    }
    DFControlProfile p=_profile;
    DFControlFrame *a=p.plan.controls;
    CGPoint point=[pan locationInView:self];
    a[index].x=round(point.x-_grab[index].x);
    a[index].y=round(point.y-_grab[index].y);
    pan.view.center=CGPointMake(a[index].x,a[index].y);
    int other=dfControlHit(&_profile.plan,a[index].x,a[index].y);
    // A deliberate drop near another center exchanges its role. Keep
    // the physical target sizes in place, including the large center.
    if (other>=0 && other!=index && other!=DFJoystick && index!=DFJoystick &&
        hypot(a[other].x-a[index].x,a[other].y-a[index].y)<.35*a[other].size) {
        a[index]=a[other];
        a[other]=_profile.plan.controls[index];
    } else other=-1;
    BOOL valid=dfControlValid(_space,&p.plan);
    if (_swap!=other) {
        _swap=other;
        if (valid && other>=0) [_feedback selectionChanged];
    }
    if (pan.state==UIGestureRecognizerStateEnded) {
        _drag=_swap=-1;
        [self apply:p];
        return;
    }
    pan.view.alpha=1;
    pan.view.layer.borderColor=ink(valid ? 0x6bffcd : 0xff886a,1).CGColor;
    _detail.text=!valid ? @"Choose a clear spot" :
        other>=0 ? [@"Swap with " stringByAppendingString:_handles[other].accessibilityLabel] :
                   @"Lift to place";
}
@end
