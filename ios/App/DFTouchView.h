#import <UIKit/UIKit.h>

@interface DFTouchView : UIView
@property(nonatomic,readonly,getter=isEditingControls) BOOL editingControls;
#ifdef DF_MEASURE_JOURNEY
@property(nonatomic,weak) UIButton *measurementStop;
#endif
- (void)refreshControls;
- (void)pollController;
- (void)cancelInput;
@end
