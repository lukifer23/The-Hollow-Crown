#import "DFMetalView.h"

@implementation DFMetalView
+ (Class)layerClass {
    return [CAMetalLayer class];
}
- (CAMetalLayer *)metalLayer {
    return (CAMetalLayer *)self.layer;
}
- (instancetype)initWithFrame:(CGRect)frame {
    if ((self = [super initWithFrame:frame])) {
        self.contentMode = UIViewContentModeScaleToFill;
        self.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
        CAMetalLayer *l = self.metalLayer;
        l.pixelFormat = MTLPixelFormatBGRA8Unorm;
        l.framebufferOnly = YES;
        l.contentsScale = [UIScreen mainScreen].scale;
        l.magnificationFilter = kCAFilterLinear;
    }
    return self;
}
- (void)layoutSubviews {
    [super layoutSubviews];
    CGFloat scale = self.window ? self.window.screen.scale : [UIScreen mainScreen].scale;
    self.metalLayer.contentsScale = scale;
    CGSize size = self.bounds.size;
    CGSize drawable = CGSizeMake(size.width * scale, size.height * scale);
    if (drawable.width > 0 && drawable.height > 0)
        self.metalLayer.drawableSize = drawable;
}
@end
