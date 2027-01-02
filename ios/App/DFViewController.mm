#import "DFViewController.h"
#import "DFMetalView.h"
#import "DFTouchView.h"
#import <QuartzCore/CAMetalDisplayLink.h>
#import <AVFAudio/AVFAudio.h>
#include "DFAudio.h"
#include "DFGameHost.h"
#include "DFMetalGL.h"
#include <string.h>

@interface DFViewController () <CAMetalDisplayLinkDelegate>
@end

@implementation DFViewController {
    DFMetalView *_metalView;
    DFTouchView *_controls;
    CGRect _safe;
    CGSize _drawable;
    CADisplayLink *_link;
    CAMetalDisplayLink *_metalLink;
    CFTimeInterval _last;
    UILabel *_errorLabel;
    BOOL _started, _interrupted, _fast, _audioWanted, _requestedIO;
    dispatch_queue_t _audioSessionQueue;
    NSUInteger _audioGeneration;
    CFTimeInterval _retryAudioAt, _restoreGraphicsAt, _retryGraphicsAt;
    int _graphicsRetries;
    CFTimeInterval _lastGraphicsFailure;
    int _memoryLimit;
    DFAudioWatch _audioWatch;
    int _targetHz;
#ifdef DF_MEASURE_JOURNEY
    NSString *_journey;
    UIButton *_stop;
    BOOL _ended, _savedIdlePolicy, _savedBatteryPolicy;
    FILE *_conditions;
    NSProcessInfoThermalState _measuredHeat;
    CFTimeInterval _startMeasurement, _nextCondition;
#if TARGET_OS_SIMULATOR
    int _pictureTick;
#endif
#endif
}

- (void)viewDidLoad {
    [super viewDidLoad];
    fprintf(stderr, "[HollowCrown] viewDidLoad\n");
    fflush(stderr);
    self.view.backgroundColor = [UIColor blackColor];
    _metalView = [[DFMetalView alloc] initWithFrame:self.view.bounds];
    _metalView.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    [self.view addSubview:_metalView];
    _controls = [[DFTouchView alloc] initWithFrame:self.view.bounds];
    [self.view addSubview:_controls];
    _errorLabel = [[UILabel alloc] initWithFrame:CGRectInset(self.view.bounds, 24, 24)];
    _errorLabel.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _errorLabel.numberOfLines = 0;
    _errorLabel.textColor = [UIColor colorWithRed:1 green:0.85 blue:0.6 alpha:1];
    _errorLabel.font = [UIFont monospacedSystemFontOfSize:12 weight:UIFontWeightRegular];
    _errorLabel.hidden = YES;
    _errorLabel.userInteractionEnabled = NO;
    [self.view addSubview:_errorLabel];
#ifdef DF_MEASURE_JOURNEY
    if ([NSProcessInfo.processInfo.arguments containsObject:@"--df-measure-journey"]) {
        NSString *key = NSProcessInfo.processInfo.environment[@"DF_MEASURE_TOKEN"];
        NSUUID *token = key ? [[NSUUID alloc] initWithUUIDString:key] : nil;
        // The empty string makes a missing token fail closed before storage opens.
        _journey = token && getenv("DF_PROFILE") ?
            [NSTemporaryDirectory() stringByAppendingPathComponent:token.UUIDString] : @"";
    }
#endif
}

#ifdef DF_MEASURE_JOURNEY
- (void)beginJourney {
    _controls.userInteractionEnabled = NO;
    _stop = [UIButton buttonWithType:UIButtonTypeSystem];
    [_stop setTitle:@"Stop" forState:UIControlStateNormal];
    _stop.titleLabel.font = [UIFont systemFontOfSize:14 weight:UIFontWeightSemibold];
    _stop.accessibilityLabel = @"Stop measurement";
    _stop.accessibilityHint = @"Returns to the title screen.";
    [_stop setTitleColor:UIColor.whiteColor forState:UIControlStateNormal];
    _stop.backgroundColor = [UIColor colorWithWhite:0 alpha:.7];
    _stop.layer.cornerRadius = 10;
    [_stop addTarget:self action:@selector(returnToTitle) forControlEvents:UIControlEventTouchUpInside];
    [self.view addSubview:_stop];
    _controls.measurementStop = _stop;
    [_controls setNeedsLayout];
    _savedIdlePolicy = UIApplication.sharedApplication.idleTimerDisabled;
    UIApplication.sharedApplication.idleTimerDisabled = YES;
    dfHostBeginJourney();
#if TARGET_OS_SIMULATOR
    NSString *frame=NSProcessInfo.processInfo.environment[@"DF_PICTURE_TICK"];
    if (frame) {
        NSInteger n=frame.integerValue;
        BOOL valid=n>0 && n<=dfHostJourneyTotal() &&
                   [frame isEqualToString:[NSString stringWithFormat:@"%ld",(long)n]];
        _pictureTick=valid ? (int)n : -1;
    }
#endif
    _startMeasurement=CACurrentMediaTime();
    _savedBatteryPolicy=UIDevice.currentDevice.batteryMonitoringEnabled;
    UIDevice.currentDevice.batteryMonitoringEnabled=YES;
    NSString *file=[_journey stringByAppendingPathComponent:@"device.csv"];
    _conditions=fopen(file.fileSystemRepresentation,"wx");
    if (_conditions)
        fputs("route,elapsed,tick,thermal,low_power,battery_state,battery_level,brightness,max_hz,step_bytes,page_bytes,first_bytes\n",_conditions);
}
// A small side file keeps power checks away from the per-frame profile.
// Record only device conditions, never its name, serial number or owner.
- (BOOL)recordConditions {
    if (!_conditions) return NO;
    NSProcessInfo *process=NSProcessInfo.processInfo;
    UIDevice *device=UIDevice.currentDevice;
    UIScreen *screen=self.view.window.windowScene.screen;
    CFTimeInterval now=CACurrentMediaTime();
    _nextCondition=now+5;
    _measuredHeat=process.thermalState;
    DFJourneyLayout layout=dfHostJourneyLayout();
    int n=fprintf(_conditions,"%s,%.6f,%d,%ld,%d,%ld,%.4f,%.4f,%ld,%u,%u,%u\n",
                  dfHostJourneyName(),now-_startMeasurement,dfHostJourneyTicks(),(long)_measuredHeat,
                  process.lowPowerModeEnabled,(long)device.batteryState,device.batteryLevel,
                  screen ? screen.brightness : -1.,(long)screen.maximumFramesPerSecond,
                  layout.step,layout.page,layout.first);
    return n>0 && fflush(_conditions)==0 && !ferror(_conditions);
}
- (void)endJourney:(NSString *)status {
    if (_ended) return;
    _ended = YES;
    _link.paused = YES;
    _metalLink.paused = YES;
    [_controls cancelInput];
    dfHostPause();
    [self deactivateAudio];
    dfHostProfile(NULL);
    BOOL recorded=[self recordConditions];
    if (_conditions && fclose(_conditions)!=0) recorded=NO;
    _conditions=NULL;
    UIDevice.currentDevice.batteryMonitoringEnabled=_savedBatteryPolicy;
    if ([status isEqualToString:@"PASS"] || [status isEqualToString:@"PICTURE"]) {
        if (dfHostGraphicsInterrupted()) status=@"Final GPU submission failed";
        else if (!recorded) status=@"Device recording failed";
        else if (_measuredHeat>=NSProcessInfoThermalStateSerious) status=@"Thermal stop";
    }
    UIApplication.sharedApplication.idleTimerDisabled = _savedIdlePolicy;
    NSString *result = [NSString stringWithFormat:@"%@ %d/%d\n",status,
                         dfHostJourneyTicks(),dfHostJourneyTotal()];
#if TARGET_OS_SIMULATOR
    // Keep the exact Metal frame and the UIKit grip, including Stop.
    // A picture has no paused token and can never pass a timing run.
    if ([status isEqualToString:@"PICTURE"]) {
        [result writeToFile:[_journey stringByAppendingPathComponent:@"status"] atomically:YES
                   encoding:NSUTF8StringEncoding error:NULL];
        return;
    }
#endif
    [_stop setTitle:@"Back to title" forState:UIControlStateNormal];
    _stop.accessibilityLabel = @"Back to title";
    _stop.accessibilityHint = nil;
    _controls.measurementStop = nil;
    _stop.translatesAutoresizingMaskIntoConstraints = NO;
    [NSLayoutConstraint activateConstraints:@[
        [_stop.centerXAnchor constraintEqualToAnchor:self.view.centerXAnchor],
        [_stop.topAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.topAnchor],
        [_stop.heightAnchor constraintEqualToConstant:44],
        [_stop.widthAnchor constraintEqualToConstant:140]
    ]];
    _errorLabel.hidden = NO;
    _errorLabel.text = result;
    _errorLabel.backgroundColor = [UIColor colorWithWhite:0 alpha:.65];
    // The process can resume ordinary play without changing its PID.
    // A completed run alone is insufficient evidence that it is idle.
    if ([status isEqualToString:@"PASS"])
        [result writeToFile:[_journey stringByAppendingPathComponent:@"paused"] atomically:YES
                   encoding:NSUTF8StringEncoding error:NULL];
    [result writeToFile:[_journey stringByAppendingPathComponent:@"status"] atomically:YES
               encoding:NSUTF8StringEncoding error:NULL];
}
- (void)returnToTitle {
    [self endJourney:@"Stopped"];
    [[NSFileManager defaultManager] removeItemAtPath:[_journey stringByAppendingPathComponent:@"paused"]
                                              error:NULL];
    [_stop removeFromSuperview];
    _stop = nil;
    _journey = nil;
    _errorLabel.hidden = YES;
    _errorLabel.backgroundColor = UIColor.clearColor;
    dfHostStop();
    _started = [self openGame:[self supportDirectory]];
    if (!_started) return;
    _controls.userInteractionEnabled = YES;
    _drawable = CGSizeZero;
    _safe = CGRectZero;
    _last = 0;
    [self updateDisplayPlan];
    [self activateAudio];
    _link.paused = NO;
    _metalLink.paused = NO;
}
#endif

- (BOOL)prefersStatusBarHidden { return YES; }
- (BOOL)prefersHomeIndicatorAutoHidden { return YES; }
- (UIInterfaceOrientationMask)supportedInterfaceOrientations {
    return UIInterfaceOrientationMaskLandscape;
}

- (NSString *)supportDirectory {
    NSArray<NSString *> *dirs = NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES);
    NSString *base = dirs.firstObject;
    NSString *dir = [base stringByAppendingPathComponent:@"Dawnforge/HollowCrown"];
#ifdef DF_MEASURE_JOURNEY
    if (_journey) {
        if (!_journey.length || [NSFileManager.defaultManager fileExistsAtPath:_journey] ||
            [NSProcessInfo.processInfo.arguments containsObject:@"--df-ui-test"]) return nil;
        dir = _journey;
    }
#endif
#if TARGET_OS_SIMULATOR
    if ([NSProcessInfo.processInfo.arguments containsObject:@"--df-ui-test"]) {
        dir = [base stringByAppendingPathComponent:@"Dawnforge/UI-Tests"];
        // Keep autosaves across a cold relaunch, never across unrelated journeys.
        NSString *test = NSProcessInfo.processInfo.environment[@"DF_UI_CASE"];
        if (test.length) {
            if (![test hasPrefix:@"test"] || [test rangeOfCharacterFromSet:
                NSCharacterSet.alphanumericCharacterSet.invertedSet].location != NSNotFound)
                return nil;
            dir = [dir stringByAppendingPathComponent:test];
        }
    }
#endif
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

- (BOOL)openGame:(NSString *)support {
    NSString *res = [[[NSBundle mainBundle] resourcePath] stringByAppendingPathComponent:@"DawnforgeData"];
    if (!support || !dfHostStart(support.UTF8String, res.UTF8String)) {
        fprintf(stderr, "[HollowCrown] start failed: %s (support=%s res=%s)\n",
                dfHostError(), support ? "ok" : "nil", res ? res.UTF8String : "nil");
        fflush(stderr);
        _errorLabel.text = [NSString stringWithFormat:@"The Hollow Crown could not start:\n%s",
                            dfHostError()];
        _errorLabel.hidden = NO;
        return NO;
    }
    fprintf(stderr, "[HollowCrown] host started, renderer=%s\n", dfGLRendererName());
    fflush(stderr);
    // One Metal device for both the renderer and its presentation layer.
    id<MTLDevice> metalDevice = (__bridge id<MTLDevice>)dfGLDevice();
    if (!metalDevice) {
        _errorLabel.text = @"The Hollow Crown could not start:\nno Metal device";
        _errorLabel.hidden = NO;
        return NO;
    }
    _metalView.metalLayer.device = metalDevice;
    _metalView.metalLayer.pixelFormat = MTLPixelFormatBGRA8Unorm;
    _metalView.metalLayer.framebufferOnly = YES;
    _metalView.metalLayer.contentsScale = self.view.window.windowScene.screen.scale;
    _metalView.metalLayer.drawableSize = CGSizeMake(_metalView.bounds.size.width * _metalView.metalLayer.contentsScale,
                                                    _metalView.bounds.size.height * _metalView.metalLayer.contentsScale);
    return YES;
}

- (void)startIfNeeded {
    if (_started) return;
    NSString *support = [self supportDirectory];
    if (![self openGame:support]) return;
    if ([NSProcessInfo.processInfo.arguments containsObject:@"--df-scout"])
        dfHostSelectScout();
    if (getenv("DF_PROFILE")) {
        NSString *capture = [NSTemporaryDirectory() stringByAppendingPathComponent:@"Dawnforge-frames.csv"];
#if TARGET_OS_SIMULATOR
        if ([NSProcessInfo.processInfo.arguments containsObject:@"--df-ui-test"]) {
            NSString *record = [NSString stringWithFormat:@"trace-%@-%@.csv",support.lastPathComponent,NSUUID.UUID.UUIDString];
            capture = [support stringByAppendingPathComponent:record];
        }
#endif
#ifdef DF_MEASURE_JOURNEY
        if (_journey) capture = [_journey stringByAppendingPathComponent:@"frames.csv"];
#endif
        if (!dfHostProfile(capture.fileSystemRepresentation)) {
            NSLog(@"Unable to open frame profile");
#ifdef DF_MEASURE_JOURNEY
            if (_journey) {
                _errorLabel.hidden = NO;
                _errorLabel.text = @"Unable to record the journey.";
                dfHostStop();
                return;
            }
#endif
        }
#ifdef DF_MEASURE_JOURNEY
        if (_journey) [self beginJourney];
#endif
    }
    _started = YES;
    _audioSessionQueue = dispatch_queue_create("com.dawnforge.audio.session", DISPATCH_QUEUE_SERIAL);
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(audioRouteChanged:)
                                              name:AVAudioSessionRouteChangeNotification object:nil];
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(audioInterrupted:)
                                                 name:AVAudioSessionInterruptionNotification object:nil];
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(audioReset:)
                                                 name:AVAudioSessionMediaServicesWereResetNotification object:nil];
    [self activateAudio];
    _last = 0;
    // Compare a Metal-supplied drawable with late layer acquisition
    // in a profiling session. Keep the measured cover path for play.
    NSInteger latency=[NSProcessInfo.processInfo.environment[@"DF_METAL_LINK"] integerValue];
    if (getenv("DF_PROFILE") && (latency==1 || latency==2)) {
        _metalLink = [[CAMetalDisplayLink alloc] initWithMetalLayer:_metalView.metalLayer];
        _metalLink.delegate = self;
        _metalLink.preferredFrameLatency = (float)latency;
    }
    if (!_metalLink)
        _link = [CADisplayLink displayLinkWithTarget:self selector:@selector(displayTick:)];
    [self updateDisplayPlan];
    for (NSNotificationName name in @[NSProcessInfoThermalStateDidChangeNotification,
                                      NSProcessInfoPowerStateDidChangeNotification])
        [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(powerChanged:)
                                                 name:name object:nil];
    [_metalLink addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    [_link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(willResign:)
                                                 name:UIApplicationWillResignActiveNotification object:nil];
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(didBecome:)
                                                 name:UIApplicationDidBecomeActiveNotification object:nil];
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(enterBackground:)
                                                 name:UIApplicationDidEnterBackgroundNotification object:nil];
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(enterForeground:)
                                                 name:UIApplicationWillEnterForegroundNotification object:nil];
}

- (void)powerChanged:(NSNotification *)note {
    if (!NSThread.isMainThread) {
        dispatch_async(dispatch_get_main_queue(), ^{ [self powerChanged:note]; });
        return;
    }
#ifdef DF_MEASURE_JOURNEY
    _nextCondition=0;
#endif
    [self updateDisplayPlan];
}
- (void)updateDisplayPlan {
    NSProcessInfo *process = NSProcessInfo.processInfo;
    UIScreen *screen = self.view.window.windowScene.screen;
    _fast = dfHostFastMotion();
    int maximum = (int)screen.maximumFramesPerSecond;
    if (!_fast && maximum > 60) maximum = 60;
    DFDisplayPlan plan = dfHostDisplayPlan(maximum, (int)process.thermalState, process.lowPowerModeEnabled);
    if (_restoreGraphicsAt>0) {
        plan.hz=MIN(60,plan.hz);
        plan.qualityCap=MIN(_memoryLimit,plan.qualityCap);
    }
    dfHostConfigureDisplay(plan.hz, plan.qualityCap);
    if (_targetHz != plan.hz) {
        _targetHz = plan.hz;
        CAFrameRateRange range=CAFrameRateRangeMake(MIN(60,plan.hz),plan.hz,plan.hz);
        _link.preferredFrameRateRange = range;
        _metalLink.preferredFrameRateRange = range;
    }
}
// Discard size-dependent surfaces between frames. A second warning
// during recovery drops one more tier. User settings remain unchanged.
- (void)reduceGraphicsMemory {
    if (!_started) return;
    _memoryLimit=_restoreGraphicsAt ? 0 : 1;
    _restoreGraphicsAt=CACurrentMediaTime()+60;
    dfHostReleaseFrames();
    [self updateDisplayPlan];
}
- (void)didReceiveMemoryWarning {
    [super didReceiveMemoryWarning];
    [self reduceGraphicsMemory];
}
// AVAudioSession can block during a Bluetooth or speaker route change.
// Serialize its state changes away from UIKit. Only the main thread may
// snapshot the game, start the mixer or resume a paused output queue.
- (void)activateAudio {
    if (!_started || _interrupted || _audioWanted ||
        UIApplication.sharedApplication.applicationState != UIApplicationStateActive) return;
    _audioWanted = YES;
    dfAudioNote(DFSessionRequest);
    NSUInteger generation = ++_audioGeneration;
    BOOL requestIO = !_requestedIO;
    _requestedIO = YES;
    __weak DFViewController *owner = self;
    dispatch_async(_audioSessionQueue, ^{
        AVAudioSession *session = AVAudioSession.sharedInstance;
        NSError *error = nil;
        BOOL ready = [session.category isEqualToString:AVAudioSessionCategoryAmbient] ||
                     [session setCategory:AVAudioSessionCategoryAmbient error:&error];
        // One 256-frame source block lasts 11.61 ms. Ask for a shorter
        // device interval before activation, so a pair of hardware wakeups
        // fits inside the queue. Ambient routes may keep another duration.
        if (ready && requestIO) {
            NSError *preference = nil;
            if (![session setPreferredIOBufferDuration:.010 error:&preference])
                NSLog(@"Keeping the current audio buffer duration %@",preference.localizedDescription);
        }
        ready = ready && [session setActive:YES error:&error];
        double duration = ready ? session.IOBufferDuration : 0;
        dispatch_async(dispatch_get_main_queue(), ^{
            DFViewController *view = owner;
            if (!view || generation != view->_audioGeneration || !view->_started) return;
            dfAudioNote(ready ? DFSessionReady : DFSessionDenied);
            dfAudioDeviceIO(duration);
            view->_audioWatch = {};
            if (!ready) {
                view->_audioWanted = NO;
                NSLog(@"Audio session unavailable %@",error.localizedDescription);
            } else if (dfAudioResume()) {
                dfAudioNote(DFQueueResumed);
            } else if (dfHostStartAudio()) {
                dfAudioNote(DFQueueOpened);
            } else {
                dfAudioNote(DFQueueUnavailable);
                view->_audioWanted = NO;
                NSLog(@"Could not start Dawnforge audio");
            }
        });
    });
}
// A route can disappear after session activation succeeds. Some drivers
// stop returning buffers without sending another route notification.
// Watch only a running queue. Leave activation retries at one per second.
// A muted output is healthy whenever its packet count still advances.
- (void)checkAudio:(CFTimeInterval)now {
    if (_interrupted || !_started) return;
    if (!_audioWanted) {
        if (now<_retryAudioAt) return;
        _retryAudioAt = now+1;
        [self activateAudio];
        return;
    }
    if (!dfAudioIsRunning()) return;
    BOOL error = dfAudioHasFailed();
    if (error || dfAudioStalled(&_audioWatch,now,dfAudioSamples())) {
        // A failing route can also reject a freshly reopened queue.
        if (now<_retryAudioAt) return;
        _retryAudioAt=now+1;
        dfAudioNote(error ? DFQueueError : DFQueueStalled);
        ++_audioGeneration;
        _audioWanted = NO;
        dfAudioClose();
        [self activateAudio];
    }
}
- (void)deactivateAudio {
    if (!_audioWanted) return;
    _audioWanted = NO;
    ++_audioGeneration;
    dispatch_async(_audioSessionQueue, ^{
        NSError *error = nil;
        if (![AVAudioSession.sharedInstance setActive:NO error:&error])
            NSLog(@"Could not release audio session %@",error.localizedDescription);
    });
}
- (void)audioInterrupted:(NSNotification *)note {
    if (!NSThread.isMainThread) {
        dispatch_async(dispatch_get_main_queue(), ^{ [self audioInterrupted:note]; });
        return;
    }
    if (!_started) return;
    _interrupted = [note.userInfo[AVAudioSessionInterruptionTypeKey] unsignedIntegerValue] ==
                   AVAudioSessionInterruptionTypeBegan;
    dfAudioNote(_interrupted ? DFInterruptBegin : DFInterruptEnd);
    if (_interrupted) {
        ++_audioGeneration;
        _audioWanted = NO;
        dfAudioPause();
    } else [self activateAudio];
}
- (void)audioRouteChanged:(NSNotification *)note {
    if (!NSThread.isMainThread) {
        dispatch_async(dispatch_get_main_queue(), ^{ [self audioRouteChanged:note]; });
        return;
    }
    if (!_started) return;
    NSUInteger reason = [note.userInfo[AVAudioSessionRouteChangeReasonKey] unsignedIntegerValue];
    if (reason != AVAudioSessionRouteChangeReasonNewDeviceAvailable &&
        reason != AVAudioSessionRouteChangeReasonOldDeviceUnavailable &&
        reason != AVAudioSessionRouteChangeReasonRouteConfigurationChange) return;
    dfAudioNote(reason == AVAudioSessionRouteChangeReasonNewDeviceAvailable ? DFDeviceAdded :
                reason == AVAudioSessionRouteChangeReasonOldDeviceUnavailable ? DFDeviceLost :
                DFRouteReconfigured);
    dfAudioPause();
    _audioWanted = NO;
    ++_audioGeneration;
    [self activateAudio];
}
- (void)audioReset:(NSNotification *)note {
    if (!NSThread.isMainThread) {
        dispatch_async(dispatch_get_main_queue(), ^{ [self audioReset:note]; });
        return;
    }
    if (!_started) return;
    ++_audioGeneration;
    dfAudioNote(DFMediaReset);
    _audioWanted = _interrupted = _requestedIO = NO;
    dfAudioClose();
    [self activateAudio];
}
- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    fprintf(stderr, "[HollowCrown] viewDidAppear\n");
    fflush(stderr);
    [self startIfNeeded];
}
- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    [_metalView setNeedsLayout];
    [_metalView layoutIfNeeded];
}
// A failed command may have written only part of a resident upload.
// Stop accepting fingers and let the failed resources go before asking
// Metal for new ones. Retry between callbacks without stepping the game
// or sleeping on the main thread.
- (void)recoverSceneAt:(CFTimeInterval)now {
#ifdef DF_MEASURE_JOURNEY
    if (_journey) {
        const char *error=dfHostError();
        [self endJourney:*error ? @(error) : @"Interrupted Metal command"];
        return;
    }
#endif
    if (!_retryGraphicsAt) {
        [_controls cancelInput];
        _controls.userInteractionEnabled=NO;
        BOOL pressure=dfHostGraphicsPressure();
        dfHostReleaseRenderer();
        if (pressure) [self reduceGraphicsMemory];
        _errorLabel.text=@"Restoring the scene…\nYour journey is paused.";
        _errorLabel.hidden=NO;
        if (now-_lastGraphicsFailure>30) _graphicsRetries=0;
        _lastGraphicsFailure=now;
        _retryGraphicsAt=now+.25*(1<<_graphicsRetries);
        _graphicsRetries=MIN(5,_graphicsRetries+1);
        return;
    }
    if (now<_retryGraphicsAt) return;
    if (!dfHostRestoreRenderer()) {
        NSLog(@"[HollowCrown] %s",dfHostError());
        _retryGraphicsAt=now+.25*(1<<_graphicsRetries);
        _graphicsRetries=MIN(5,_graphicsRetries+1);
        return;
    }
    id<MTLDevice> device=(__bridge id<MTLDevice>)dfGLDevice();
    if (_metalView.metalLayer.device!=device) _metalView.metalLayer.device=device;
    _retryGraphicsAt=0;
    _last=0;
    _errorLabel.hidden=YES;
    _controls.userInteractionEnabled=YES;
    [_controls cancelInput];
    [self updateDisplayPlan];
}

- (void)displayTick:(CADisplayLink *)link {
    [self drawForTime:link.targetTimestamp deadline:link.targetTimestamp drawable:nil];
}
- (void)metalDisplayLink:(CAMetalDisplayLink *)link needsUpdate:(CAMetalDisplayLinkUpdate *)update {
    if (link!=_metalLink || link.paused) return;
    [self drawForTime:update.targetPresentationTimestamp deadline:update.targetTimestamp
              drawable:update.drawable];
}
- (void)drawForTime:(CFTimeInterval)now deadline:(CFTimeInterval)deadline
          drawable:(id<CAMetalDrawable>)drawable {
    double dt = _last > 0 ? now-_last : 1./MAX(1,_targetHz);
    _last = now;
    if (!_started) {
        _errorLabel.text = [NSString stringWithFormat:@"The Hollow Crown could not start:\n%s", dfHostError()];
        _errorLabel.hidden = NO;
        return;
    }
#ifdef DF_MEASURE_JOURNEY
    if (_journey && now>=_nextCondition) {
        if (![self recordConditions]) {
            [self endJourney:@"Device recording failed"];
            return;
        }
        if (_measuredHeat>=NSProcessInfoThermalStateSerious) {
            [self endJourney:@"Thermal stop"];
            return;
        }
    }
#endif
    if (dfHostGraphicsInterrupted()) {
        [self recoverSceneAt:now];
        return;
    }
    CAMetalLayer *layer = _metalView.metalLayer;
    CGSize ds = layer.drawableSize;
    if (ds.width < 1 || ds.height < 1 || !layer.device) {
        _errorLabel.text = @"The Hollow Crown is waiting for a valid Metal drawable.";
        _errorLabel.hidden = NO;
        return;
    }
    UIEdgeInsets insets = self.view.safeAreaInsets;
    CGRect safe = UIEdgeInsetsInsetRect(self.view.bounds, insets);
    if (!CGSizeEqualToSize(_drawable, ds) || !CGRectEqualToRect(_safe, safe)) {
        [_controls cancelInput];
        [self updateDisplayPlan];
        _safe = safe;
        _drawable = ds;
        CGSize size = self.view.bounds.size;
        dfHostSetSurfaceSize(size.width,size.height,ds.width,ds.height,layer.contentsScale,
                             insets.left,insets.right,insets.top,insets.bottom);
    }
    if (_restoreGraphicsAt>0 && now>=_restoreGraphicsAt) {
        _restoreGraphicsAt=0;
        [self updateDisplayPlan];
    }
    [self checkAudio:now];
    if (_controls.editingControls) {
        // UIKit owns the entire screen during layout changes. A covered
        // Metal layer may hold all its drawables. Keep the audio watchdog,
        // surface changes and clock alive without waiting for nextDrawable.
        [_controls refreshControls];
        return;
    }
#ifdef DF_MEASURE_JOURNEY
    if (!_journey) [_controls pollController];
#if TARGET_OS_SIMULATOR
    else if (_pictureTick<0) {
        [self endJourney:@"Invalid picture tick"];
        return;
    } else if (_pictureTick) {
        // One real step and one draw per callback. No skipping the
        // requested step, including during a change in menu cadence.
        dt=1./60.;
    }
#endif
#else
    [_controls pollController];
#endif
    dfHostFrame(dt, (__bridge void *)layer, (__bridge void *)drawable,
                (deadline-CACurrentMediaTime())*1000.);
    if (dfHostGraphicsInterrupted()) {
        [self recoverSceneAt:now];
        return;
    }
    if (dfHostGraphicsPressure()) [self reduceGraphicsMemory];
    if (_fast != dfHostFastMotion()) [self updateDisplayPlan];
    [_controls refreshControls];
    const char *err = dfHostError();
#ifdef DF_MEASURE_JOURNEY
    if (_journey) {
        if (err && *err) [self endJourney:@(err)];
        else if (*dfHostJourneyError()) [self endJourney:@(dfHostJourneyError())];
#if TARGET_OS_SIMULATOR
        else if (_pictureTick && dfHostJourneyTicks()>=_pictureTick)
            [self endJourney:dfHostJourneyTicks()==_pictureTick ? @"PICTURE" : @"Missed picture tick"];
#endif
        else if (dfHostJourneyTicks()==dfHostJourneyTotal()) [self endJourney:@"PASS"];
        return;
    }
#endif
    if (err && *err) {
        _errorLabel.text = [NSString stringWithFormat:@"The Hollow Crown could not continue:\n%s", err];
        _errorLabel.hidden = NO;
    } else if (!_errorLabel.hidden) {
        _errorLabel.hidden = YES;
    }
}
- (void)willResign:(NSNotification *)n {
    (void)n;
    dfAudioNote(DFSessionResign);
#ifdef DF_MEASURE_JOURNEY
    if (_journey && _started && !_ended) [self endJourney:@"Interrupted"];
#endif
    _link.paused = YES;
    _metalLink.paused = YES;
    [_controls cancelInput];
    if (_started) dfHostPause();
    [self deactivateAudio];
}
- (void)didBecome:(NSNotification *)n {
    (void)n;
    dfAudioNote(DFSessionActive);
#ifdef DF_MEASURE_JOURNEY
    if (_journey && _ended) return;
#endif
    if (_started) { dfHostResume(); [self updateDisplayPlan]; }
    [self activateAudio];
    _last = 0;
    _link.paused = NO;
    _metalLink.paused = NO;
}
- (void)enterBackground:(NSNotification *)n {
    (void)n;
    _link.paused = YES;
    _metalLink.paused = YES;
    [_controls cancelInput];
    if (_started) {
        dfHostPause();
        dfHostReleaseFrames();
    }
    [self deactivateAudio];
}
- (void)enterForeground:(NSNotification *)n {
    (void)n;
    _last = 0; // wait for didBecomeActive
}
- (void)dealloc {
#ifdef DF_MEASURE_JOURNEY
    if (_journey && !_ended && _started) {
        if (_conditions) fclose(_conditions);
        UIDevice.currentDevice.batteryMonitoringEnabled=_savedBatteryPolicy;
        UIApplication.sharedApplication.idleTimerDisabled=_savedIdlePolicy;
    }
#endif
    [[NSNotificationCenter defaultCenter] removeObserver:self];
    [_link invalidate];
    [_metalLink invalidate];
    if (_started) dfHostStop();
    [self deactivateAudio];
}
@end
