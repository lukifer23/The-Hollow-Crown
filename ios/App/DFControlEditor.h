#import <UIKit/UIKit.h>
#import "DFGameHost.h"

typedef struct {
    DFControlPlan plan;
    int visibility;
    bool iconsOnly;
} DFControlProfile;

// Preferences belong to the local display, independently of the three
// travelers and their portable save banks.
@interface DFControlEditor : UIView
+ (DFControlProfile)profileForSpace:(DFControlSpace)space;
- (instancetype)initWithFrame:(CGRect)frame space:(DFControlSpace)space tool:(int)tool;
@property(nonatomic,copy) void (^finish)(void);
@end
