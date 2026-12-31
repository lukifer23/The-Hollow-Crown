#import <UIKit/UIKit.h>
#include "DFGameHost.h"

// DFTouchView owns finger capture and the VoiceOver elements. This view
// draws a single stationary face beneath a separately updated timing ring.
@interface DFActionButton : UIView
@property(nonatomic, readonly) int control;
@property(nonatomic, readonly) NSString *meterText;
- (instancetype)initWithControl:(int)control frame:(DFControlFrame)frame label:(NSString *)label
                         symbol:(NSString *)symbol tool:(int)tool;
- (void)press:(BOOL)pressed animated:(BOOL)animated;
- (void)show:(DFActionMeter)meter;
@end

@interface DFStickDial : UIView
- (instancetype)initWithThumb:(BOOL)thumb;
@end
