#pragma once
#import <UIKit/UIKit.h>
#import <QuartzCore/CAMetalLayer.h>

@interface DFMetalView : UIView
@property (nonatomic, readonly) CAMetalLayer *metalLayer;
@end
