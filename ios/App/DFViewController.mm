#import "DFViewController.h"
#import "DFMetalView.h"
#include "DFGameHost.h"
#include <string.h>

@implementation DFViewController {
    DFMetalView *_metalView;
    CADisplayLink *_link;
    CFTimeInterval _last;
    UILabel *_errorLabel;
    BOOL _started;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = [UIColor blackColor];
    _metalView = [[DFMetalView alloc] initWithFrame:self.view.bounds];
    _metalView.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    [self.view addSubview:_metalView];
    _errorLabel = [[UILabel alloc] initWithFrame:CGRectInset(self.view.bounds, 24, 24)];
    _errorLabel.numberOfLines = 0;
    _errorLabel.textColor = [UIColor colorWithRed:1 green:0.85 blue:0.6 alpha:1];
    _errorLabel.font = [UIFont monospacedSystemFontOfSize:12 weight:UIFontWeightRegular];
    _errorLabel.hidden = YES;
    _errorLabel.userInteractionEnabled = NO;
    [self.view addSubview:_errorLabel];
}

- (BOOL)prefersStatusBarHidden { return YES; }
- (BOOL)prefersHomeIndicatorAutoHidden { return YES; }
- (UIInterfaceOrientationMask)supportedInterfaceOrientations {
    return UIInterfaceOrientationMaskLandscape;
}

- (NSString *)supportDirectory {
    NSArray<NSString *> *dirs = NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES);
    NSString *base = dirs.firstObject;
    NSString *dir = [base stringByAppendingPathComponent:@"Dawnforge/HollowCrown"];
    NSFileManager *fm = [NSFileManager defaultManager];
    NSError *err = nil;
    if (![fm createDirectoryAtPath:dir withIntermediateDirectories:YES attributes:nil error:&err]) {
        return nil;
    }
    // Writable after first unlock so a background save/notification completion
    // can still reach the directory; never treat protected data as missing.
    [fm setAttributes:@{NSFileProtectionKey: NSFileProtectionCompleteUntilFirstUserAuthentication}
         ofItemAtPath:dir error:NULL];
    return dir;
}

- (void)startIfNeeded {
    if (_started)
        return;
    NSString *support = [self supportDirectory];
    NSString *res = [[[NSBundle mainBundle] resourcePath] stringByAppendingPathComponent:@"Resources"];
    if (!support || !dfHostStart(support.UTF8String, res.UTF8String)) {
        _errorLabel.text = [NSString stringWithFormat:@"The Hollow Crown could not start:\n%s",
                            dfHostError()];
        _errorLabel.hidden = NO;
        return;
    }
    _started = YES;
    _last = CACurrentMediaTime();
    _link = [CADisplayLink displayLinkWithTarget:self selector:@selector(displayTick:)];
    _link.preferredFramesPerSecond = 60;
    if (@available(iOS 15.0, *))
        _link.preferredFrameRateRange = CAFrameRateRangeMake(60, 60, 60);
    [_link addToRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(willResign:)
                                                 name:UIApplicationWillResignActiveNotification object:nil];
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(didBecome:)
                                                 name:UIApplicationDidBecomeActiveNotification object:nil];
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(enterBackground:)
                                                 name:UIApplicationDidEnterBackgroundNotification object:nil];
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(enterForeground:)
                                                 name:UIApplicationWillEnterForegroundNotification object:nil];
}

- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    [self startIfNeeded];
}
- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    [_metalView layoutSubviews];
}
- (void)displayTick:(CADisplayLink *)link {
    CFTimeInterval now = CACurrentMediaTime();
    double dt = now - _last;
    _last = now;
    if (!_started) {
        _errorLabel.text = [NSString stringWithFormat:@"The Hollow Crown could not start:\n%s", dfHostError()];
        _errorLabel.hidden = NO;
        return;
    }
    CAMetalLayer *layer = _metalView.metalLayer;
    CGSize ds = layer.drawableSize;
    dfHostFrame(dt, (__bridge void *)layer, (int)ds.width, (int)ds.height);
}
- (void)willResign:(NSNotification *)n {
    (void)n;
    if (_started) dfHostPause();
    _link.paused = YES;
}
- (void)didBecome:(NSNotification *)n {
    (void)n;
    if (_started) dfHostResume();
    _last = CACurrentMediaTime();
    _link.paused = NO;
}
- (void)enterBackground:(NSNotification *)n {
    (void)n;
    if (_started) dfHostPause();
    _link.paused = YES;
}
- (void)enterForeground:(NSNotification *)n {
    (void)n;
    _last = CACurrentMediaTime();
    if (_started) dfHostResume();
    _link.paused = NO;
}
- (void)dealloc {
    [[NSNotificationCenter defaultCenter] removeObserver:self];
    [_link invalidate];
    if (_started) dfHostStop();
}
@end
