#import <UIKit/UIKit.h>
#include "DFGameHost.h"

// DFTouchView owns finger capture and the VoiceOver elements. This view
// draws a single stationary face beneath a separately updated timing ring.
@interface DFActionButton : UIView
@property(nonatomic, readonly) int control;
@property(nonatomic) CGFloat restingAlpha;
@property(nonatomic) int guardSkill, bowDrop;
@property(nonatomic) BOOL iconsOnly;
+ (NSString *)skillName:(int)skill;
@property(nonatomic, readonly) NSString *meterText;
- (instancetype)initWithControl:(int)control frame:(DFControlFrame)frame tool:(int)tool
                         target:(BOOL)target expanded:(BOOL)expanded walk:(BOOL)walk;
- (void)setSiteInReach:(BOOL)inReach;
- (void)ridingAction;
- (void)press:(BOOL)pressed animated:(BOOL)animated;
- (void)show:(DFActionMeter)meter;
@end

@interface DFStickDial : UIView
@property(nonatomic) BOOL sprinting, looking, flight;
- (instancetype)initWithThumb:(BOOL)thumb;
@end
