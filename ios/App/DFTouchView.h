#import <UIKit/UIKit.h>

@interface DFTouchView : UIView
@property(nonatomic,readonly,getter=isEditingControls) BOOL editingControls;
- (void)refreshControls;
- (void)pollController;
- (void)cancelInput;
@end
