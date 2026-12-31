#import "DFAppDelegate.h"
#import "DFViewController.h"

@implementation DFAppDelegate
- (BOOL)application:(UIApplication *)application didFinishLaunchingWithOptions:(NSDictionary *)launchOptions {
    (void)application; (void)launchOptions;
    fprintf(stderr, "[HollowCrown] didFinishLaunching (scene lifecycle)\n");
    fflush(stderr);
    return YES;
}
- (void)applicationWillTerminate:(UIApplication *)application {
    fprintf(stderr, "[HollowCrown] applicationWillTerminate\n");
    fflush(stderr);
}
@end
