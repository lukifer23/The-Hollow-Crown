#import <UIKit/UIKit.h>
#import "DFAppDelegate.h"

int main(int argc, char *argv[]) {
    @autoreleasepool {
        fprintf(stderr, "[HollowCrown] main entry\n");
        fflush(stderr);
        int rc = UIApplicationMain(argc, argv, nil, NSStringFromClass([DFAppDelegate class]));
        fprintf(stderr, "[HollowCrown] UIApplicationMain returned %d\n", rc);
        fflush(stderr);
        return rc;
    }
}
