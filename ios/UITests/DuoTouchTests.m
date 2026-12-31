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
    [self tap:@"Notices"];
    [self button:@"Follow + map"];
    XCUICoordinate *start = [self.game coordinateWithNormalizedOffset:CGVectorMake(.46,.43)];
    [start pressForDuration:.08 thenDragToCoordinate:[self.game coordinateWithNormalizedOffset:CGVectorMake(.46,.19)]];
    [self button:@"Follow + map"];
    [self capture:@"Notices after drag"];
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
    [self tap:@"Map"];
    [self tap:@"Journal"];
    [self tap:@"Close"];
    [self tap:@"Pause"];
    [self tap:@"Save and return to title"];
    [self button:@"Slot 1, Duo"];
    [self capture:@"Saved traveler"];
}
@end
