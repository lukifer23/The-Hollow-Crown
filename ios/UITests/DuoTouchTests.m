#import <XCTest/XCTest.h>

// Run only in a disposable simulator container prepared by tools/ios/ui-test.sh.
@interface DuoTouchTests : XCTestCase
@property(nonatomic,strong) XCUIApplication *game;
@end

@implementation DuoTouchTests
- (void)setUp {
#if !TARGET_OS_SIMULATOR
    XCTFail(@"Run this suite on the dedicated simulator only.");
    return;
#endif
    self.continueAfterFailure = NO;
    self.game = [[XCUIApplication alloc] init];
    self.game.launchArguments = @[@"--df-ui-test", @"--df-scout"];
    self.game.launchEnvironment = @{@"DF_AUDIO_SILENT":@"1", @"DF_PROFILE":@"1"};
    [self.game launch];
}
- (void)tearDown {
    [self.game terminate];
}
- (XCUIElement *)button:(NSString *)name {
    NSString *identifier = [@"crown." stringByAppendingString:name];
    XCUIElement *b = self.game.buttons[identifier].firstMatch;
    XCTAssertTrue([b waitForExistenceWithTimeout:8], @"Missing %@ on %@", name, self.game.debugDescription);
    return b;
}
- (void)tap:(NSString *)name {
    [[self button:name] tap];
}
- (void)capture:(NSString *)name {
    XCTAttachment *image = [XCTAttachment attachmentWithScreenshot:XCUIScreen.mainScreen.screenshot];
    image.name = name;
    image.lifetime = XCTAttachmentLifetimeKeepAlways;
    [self addAttachment:image];
}
- (void)testScoutJournalAndNotices {
    [self button:@"Slot 3, Scout"];
    [self capture:@"Scout title"];
    [self tap:@"Continue"];
    [self button:@"Room"];
    [self capture:@"Hillside cottage"];
    [self tap:@"Book"];
    [self tap:@"Pack"];
    [self tap:@"Ash bow"];
    [self capture:@"Ash bow"];
    [self tap:@"Equip"];
    [self tap:@"Close"];
    [self tap:@"Pause"];
    [self capture:@"Pause menu"];
    [self tap:@"Settings"];
    [[self button:@"Music"] swipeUp];
    [[self button:@"Steady camera"] swipeUp];
    [self button:@"Running"];
    [self capture:@"Scrolled settings"];
    [self tap:@"Save and back"];
    [self tap:@"Quests"];
    XCUIElement *notices = [self.game.buttons matchingPredicate:
                            [NSPredicate predicateWithFormat:@"label BEGINSWITH %@",@"Notices"]].firstMatch;
    XCTAssertTrue([notices waitForExistenceWithTimeout:4]);
    [notices tap];
    [self tap:@"Work"];
    [self button:@"Accept + follow"];
    [self capture:@"Work"];
    [self tap:@"Accept + follow"];
    [self button:@"Give back"];
    [self capture:@"Accepted job"];
    [self tap:@"Give back"];
    [self tap:@"Yes, give it back"];
    [self button:@"Accept + follow"];
    [self tap:@"Notices"];
    [self button:@"Follow + map"];
    XCUICoordinate *start = [self.game coordinateWithNormalizedOffset:CGVectorMake(.46,.43)];
    [start pressForDuration:.08 thenDragToCoordinate:[self.game coordinateWithNormalizedOffset:CGVectorMake(.46,.19)]];
    [self button:@"Follow + map"];
    [self capture:@"Notices after drag"];
}
- (void)testTravelSaveAndRecover {
    [self tap:@"Slot 2, New journey"];
    [self tap:@"Name"];
    for (NSString *letter in @[@"R",@"I",@"O"]) [self tap:letter];
    [self tap:@"Keep"];
    [self tap:@"Begin"];
    [self button:@"Map"];
    XCUICoordinate *left = [self.game coordinateWithNormalizedOffset:CGVectorMake(.34,.73)];
    XCUICoordinate *up = [self.game coordinateWithNormalizedOffset:CGVectorMake(.34,.45)];
    [left pressForDuration:.08 thenDragToCoordinate:up withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:1.3];
    [self tap:@"Jump"];
    [self capture:@"Travel"];
    XCUICoordinate *right = [self.game coordinateWithNormalizedOffset:CGVectorMake(.60,.44)];
    [right pressForDuration:.06 thenDragToCoordinate:[self.game coordinateWithNormalizedOffset:CGVectorMake(.79,.49)]];
    [self tap:@"Gear"];
    [self button:@"Face"];
    [self capture:@"Camera and gear"];
    [self tap:@"Hide"];
    // The Duo has multiple displays. Launch a second full-screen app on
    // the test display to drive a real scene transition on that display.
    XCUIApplication *settings = [[XCUIApplication alloc] initWithBundleIdentifier:@"com.apple.Preferences"];
    [settings activate];
    XCTAssertTrue([settings waitForState:XCUIApplicationStateRunningForeground timeout:8]);
    // iOS may suspend the game before the other scene has finished opening.
    NSPredicate *away = [NSPredicate predicateWithBlock:^BOOL(XCUIApplication *app, NSDictionary *bindings) {
        XCUIApplicationState state = app.state;
        return state == XCUIApplicationStateRunningBackground ||
               state == XCUIApplicationStateRunningBackgroundSuspended;
    }];
    [self expectationForPredicate:away evaluatedWithObject:self.game handler:nil];
    [self waitForExpectationsWithTimeout:6 handler:nil];
    [self.game activate];
    [self tap:@"Pause"];
    [self tap:@"Save and return to title"];
    [self button:@"Slot 2, Rio"];
    [self.game terminate];
    [self.game launch];
    [self tap:@"Slot 2, Rio"];
    [self tap:@"Continue"];
    [self button:@"Map"];
    [self capture:@"Resumed travel"];
    [self tap:@"Pause"];
    [self tap:@"Save and return to title"];
    [self tap:@"Erase"];
    [self tap:@"Hold to erase"];
    [[self button:@"Hold to erase"] pressForDuration:.35];
    [self button:@"Keep this traveler"];
    [self capture:@"Hold confirmation"];
    [[self button:@"Hold to erase"] pressForDuration:2.45];
    [self button:@"Slot 2, Restore"];
    [self tap:@"Restore"];
    [self capture:@"Recovery"];
    [self tap:@"Bring them back"];
    [self button:@"Slot 2, Rio"];
    [self button:@"Slot 3, Scout"];
}
- (void)testFreshJourneyAndMap {
    [self tap:@"Slot 1, New journey"];
    [self tap:@"Name"];
    [self tap:@"D"];
    [self tap:@"U"];
    [self tap:@"O"];
    [self tap:@"Keep"];
    [self capture:@"New traveler"];
    [self tap:@"Begin"];
    [self button:@"Map"];
    [self capture:@"Brindlewick"];
    [self tap:@"Map"];
    [self tap:@"Regions"];
    [self tap:@"Waypoints"];
    [self capture:@"Waypoints"];
    XCUICoordinate *cursor = [self.game coordinateWithNormalizedOffset:CGVectorMake(.34,.51)];
    [cursor pressForDuration:.08 thenDragToCoordinate:[self.game coordinateWithNormalizedOffset:CGVectorMake(.41,.43)]];
    [self tap:@"Zoom +"];
    [self capture:@"Waypoint after drag"];
    [self tap:@"Find me"];
    [self tap:@"Place a flag"];
    [self tap:@"Blue shell"];
    [self capture:@"Flag choice"];
    [self tap:@"Save and follow"];
    [self tap:@"Map"];
    [self tap:@"Waypoints"];
    [self tap:@"My flags"];
    [self tap:@"Blue shell"];
    [self tap:@"Remove flag"];
    [self capture:@"Keep a flag"];
    [self tap:@"Keep it"];
    [self tap:@"Remove flag"];
    [self tap:@"Remove"];
    [self button:@"Pick a spot"];
    [self tap:@"Cursor"];
    [self tap:@"Map"];
    [self tap:@"Journal"];
    [self tap:@"Close"];
    [self tap:@"Pause"];
    [self tap:@"Save and return to title"];
    [self button:@"Slot 1, Duo"];
    [self capture:@"Saved traveler"];
}
@end
