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
    // On a tablet the runner can keep portrait coordinates even when
    // the game's landscape scene has rotated. Align real swipe events.
    XCUIDevice.sharedDevice.orientation = UIDeviceOrientationLandscapeLeft;
    self.game = [[XCUIApplication alloc] init];
    BOOL visitor=self.invocation.selector==@selector(testHopHill) ||
                 self.invocation.selector==@selector(testRightWing) ||
                 self.invocation.selector==@selector(testRime) ||
                 self.invocation.selector==@selector(testSkyCourier) ||
                 self.invocation.selector==@selector(testNightPost) ||
                 self.invocation.selector==@selector(testBellMaul) ||
                 self.invocation.selector==@selector(testTouchVillage) ||
                 self.invocation.selector==@selector(testRiverChest) ||
                 self.invocation.selector==@selector(testCorrieDoor) ||
                 self.invocation.selector==@selector(testLostLunch) ||
                 self.invocation.selector==@selector(testFieldReturn) ||
                 self.invocation.selector==@selector(testPoolReturn) ||
                 self.invocation.selector==@selector(testCorrieReturn) ||
                 self.invocation.selector==@selector(testHarpReturn) ||
                 self.invocation.selector==@selector(testPumpBucket) ||
                 self.invocation.selector==@selector(testWishes) ||
                 self.invocation.selector==@selector(testFrozenPicnic) ||
                 self.invocation.selector==@selector(testHarpSeat) ||
                 self.invocation.selector==@selector(testShutters) ||
                 self.invocation.selector==@selector(testStageRules) ||
                 self.invocation.selector==@selector(testLastSeat) ||
                 self.invocation.selector==@selector(testBaskets) ||
                 self.invocation.selector==@selector(testFeather) ||
                 self.invocation.selector==@selector(testHumbug) ||
                 self.invocation.selector==@selector(testStew) ||
                 self.invocation.selector==@selector(testCrumb) ||
                 self.invocation.selector==@selector(testShadow) ||
                 self.invocation.selector==@selector(testUpstairs) ||
                 self.invocation.selector==@selector(testButton) ||
                 self.invocation.selector==@selector(testCuckoo) ||
                 self.invocation.selector==@selector(testSugarDoor) ||
                 self.invocation.selector==@selector(testClockDoor) ||
                 self.invocation.selector==@selector(testClockExit) ||
                 self.invocation.selector==@selector(testBellBoardByTouch) ||
                 self.invocation.selector==@selector(testPerrinsHorn) ||
                 self.invocation.selector==@selector(testCradleHall) ||
                 self.invocation.selector==@selector(testCallForTick) ||
                 self.invocation.selector==@selector(testWindmillLunch) ||
                 self.invocation.selector==@selector(testWashingLine) ||
                 self.invocation.selector==@selector(testAnotherSlip) ||
                 self.invocation.selector==@selector(testOwlholdFloor) ||
                 self.invocation.selector==@selector(testTallasBench) ||
                 self.invocation.selector==@selector(testTurnTheCrown) ||
                 self.invocation.selector==@selector(testGrowing) ||
                 self.invocation.selector==@selector(testApplePip) ||
                 self.invocation.selector==@selector(testLightInIce) ||
                 self.invocation.selector==@selector(testRightGarden) ||
                 self.invocation.selector==@selector(testBorrowedPots) ||
                 self.invocation.selector==@selector(testComingBack) ||
                 self.invocation.selector==@selector(testAllWeapons) ||
                 self.invocation.selector==@selector(testSailback) ||
                 self.invocation.selector==@selector(testRowan) ||
                 self.invocation.selector==@selector(testRightRein) ||
                 self.invocation.selector==@selector(testQuietPans) ||
                 self.invocation.selector==@selector(testCrystals) ||
                 self.invocation.selector==@selector(testLowSong) ||
                 self.invocation.selector==@selector(testMirrorLake) ||
                 self.invocation.selector==@selector(testTucksMirrors) ||
                 self.invocation.selector==@selector(testRiverCompass) ||
                 self.invocation.selector==@selector(testGlassDrum) ||
                 self.invocation.selector==@selector(testCopperPot);
    self.game.launchArguments = visitor
        ? @[@"--df-ui-test"] : @[@"--df-ui-test", @"--df-scout"];
    self.game.launchEnvironment = @{@"DF_AUDIO_SILENT":@"1", @"DF_PROFILE":@"1",
                                    @"DF_UI_CASE":NSStringFromSelector(self.invocation.selector),
                                    @"DF_METAL_LINK":NSProcessInfo.processInfo.environment[@"DF_METAL_LINK"] ?: @"0"};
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
// Read a single frame. A banner can expire while XCTest is asking
// for each individual element's frame via separate accessibility calls.
- (void)checkMessages:(NSString *)expected {
    NSError *error=nil;
    id<XCUIElementSnapshot> root=[self.game snapshotWithError:&error];
    XCTAssertNil(error);
    if (!root) return;
    NSMutableArray *stack=[NSMutableArray arrayWithObject:root];
    NSMutableArray<id<XCUIElementSnapshot>> *alerts=[NSMutableArray array],*buttons=[NSMutableArray array];
    BOOL found=NO;
    while (stack.count) {
        id<XCUIElementSnapshot> node=stack.lastObject;
        [stack removeLastObject];
        [stack addObjectsFromArray:node.children];
        if ([node.identifier hasPrefix:@"crown.Alert."]) {
            [alerts addObject:node];
            if ([node.label containsString:expected]) found=YES;
        } else if ([node.identifier hasPrefix:@"crown."] &&
                   (node.elementType==XCUIElementTypeButton || node.elementType==XCUIElementTypeStaticText))
            [buttons addObject:node];
    }
    XCTAssertTrue(found,@"Expected a live message containing %@",expected);
    for (id<XCUIElementSnapshot> alert in alerts) {
        XCTAssertTrue(CGRectContainsRect(root.frame,alert.frame));
        for (id<XCUIElementSnapshot> item in buttons)
            XCTAssertFalse(CGRectIntersectsRect(alert.frame,item.frame),@"%@ covered by %@",alert.label,item.label);
        [buttons addObject:alert];
    }
}
- (void)checkPlayControls {
    [self checkPlayControlsWithObjective:YES];
}
- (void)checkPlayControlsWithObjective:(BOOL)tracked {
    XCUIElement *status = self.game.staticTexts[@"crown.Vitals"];
    XCUIElement *goal = self.game.staticTexts[@"crown.Objective"];
    XCTAssertTrue([status waitForExistenceWithTimeout:5]);
    XCTAssertTrue([status.label containsString:@"Health"]);
    if (tracked) {
        XCTAssertTrue([goal waitForExistenceWithTimeout:5]);
        XCTAssertTrue(goal.label.length > 0);
    }
    CGRect bars=status.frame, guide=goal.exists ? goal.frame : CGRectNull;
    for (XCUIElement *button in self.game.buttons.allElementsBoundByIndex) {
        if (![button.identifier hasPrefix:@"crown."]) continue;
        CGRect frame = button.frame;
        XCTAssertFalse(CGRectIntersectsRect(frame,bars),@"%@ obscures status",button.label);
        XCTAssertFalse(CGRectIntersectsRect(frame,guide),@"%@ obscures the objective",button.label);
    }
}
- (void)checkGearReach:(BOOL)rightStick {
    CGRect gear=[self button:@"Hide"].frame;
    CGRect attack=[self button:@"Attack"].frame;
    CGFloat middle=CGRectGetMidX(self.game.frame);
    XCTAssertEqual(CGRectGetMidX(gear)<middle,rightStick);
    CGFloat reach=hypot(CGRectGetMidX(gear)-CGRectGetMidX(attack),CGRectGetMidY(gear)-CGRectGetMidY(attack));
    XCTAssertLessThan(reach,3.5*[self button:@"Guard"].frame.size.width);
    for (NSString *name in @[@"Sword",@"Bow",@"Staff",@"Maul"]) {
        XCUIElement *button=self.game.buttons[[@"crown." stringByAppendingString:name]];
        if (!button.exists && [name isEqual:@"Maul"]) continue;
        CGRect target=button.frame;
        XCTAssertEqual(CGRectGetMidX(target)<middle,rightStick,@"%@ crosses the stick",name);
        XCTAssertLessThanOrEqual(hypot(CGRectGetMidX(target)-CGRectGetMidX(gear),
                                       CGRectGetMidY(target)-CGRectGetMidY(gear)),2*(gear.size.width+7)+1);
    }
}
- (void)verifyPanelWithChoices:(NSUInteger)expected {
    CGRect screen = self.game.frame;
    NSUInteger count = 0;
    for (XCUIElement *item in self.game.buttons.allElementsBoundByIndex) {
        if (![item.identifier hasPrefix:@"crown."]) continue;
        CGRect bounds = item.frame;
        XCTAssertGreaterThanOrEqual(bounds.size.height,43.9,@"%@ too short",item.label);
        XCTAssertGreaterThanOrEqual(bounds.size.width,43.9,@"%@ too narrow",item.label);
        XCTAssertTrue(CGRectContainsRect(screen,bounds),@"%@ at %@ outside %@",item.label,
                      NSStringFromCGRect(bounds),NSStringFromCGRect(screen));
        ++count;
    }
    if (expected) XCTAssertEqual(count,expected);
    else XCTAssertGreaterThan(count,2u);
}
- (void)verifyPanel {
    [self verifyPanelWithChoices:0];
}
- (void)testRiverCompass {
    [self tap:@"Continue"];
    [self tap:@"The river compass"];
    XCTAssertTrue([self button:@"Gannet Farm"].selected);
    [self verifyPanelWithChoices:4];
    [self tap:@"Osier School"];
    [self tap:@"Review"];
    [self button:@"Confirm"];
    [self capture:@"School water warning"];
    [self tap:@"Gannet Farm"];
    XCTAssertTrue([self button:@"Gannet Farm"].selected);
    [self button:@"Review"];
    [self tap:@"Review"];
    [self tap:@"Go back"];
    [self tap:@"Osier School"];
    [self tap:@"Review"];
    [self tap:@"Confirm"];
    [self button:@"Pause"];
    [self capture:@"Opened the school landing"];
    [self.game terminate];
    [self.game launch];
    [self tap:@"Continue"];
    [self tap:@"The river compass"];
    [self button:@"OK"];
    XCUIElement *reading=self.game.staticTexts[@"crown.Reading"];
    XCTAssertTrue([reading.label containsString:@"old school landing"]);
    XCTAssertFalse(self.game.buttons[@"crown.Review"].exists);
    [self capture:@"School landing after reload"];
    [self tap:@"OK"];
    [self button:@"Pause"];
}
- (void)testGlassDrum {
    [self tap:@"Continue"];
    [self tap:@"Turn the glass drum"];
    [self tap:@"Test"];
    [self tap:@"Hint"];
    [self verifyPanelWithChoices:8];
    [self capture:@"Glass drum hint"];
    XCUIElement *elbow=[self button:@"Turn pipe in row 1, column 2"];
    XCUIElement *corner=[self button:@"Turn pipe in row 2, column 2"];
    XCTAssertEqualObjects(elbow.value,@"Turn this pipe");
    [elbow tap];
    [elbow tap];
    for (int i=0;i<3;++i) [corner tap];
    [self button:@"Listen"];
    [self capture:@"Glass connected"];
    [self tap:@"Listen"];
    [self button:@"OK"];
    XCUIElement *reading=self.game.staticTexts[@"crown.Reading"];
    XCTAssertTrue([reading.label containsString:@"Three falling notes"]);
    [self capture:@"The drum's call"];
    [self tap:@"OK"];
    [self button:@"Pause"];
}
- (void)testCopperPot {
    [self tap:@"Continue"];
    [self tap:@"Cook something"];
    [self button:@"Add"];
    [self verifyPanel];
    [self tap:@"Honeycomb, 2 packed, 0 in pantry"];
    [self tap:@"Add"];
    [self tap:@"Starbloom, 3 packed, 1 in pantry"];
    [self tap:@"Use pantry"];
    [self tap:@"Take out"];
    [self tap:@"Add"];
    [self tap:@"Add"];
    [self capture:@"Honey and starblooms"];
    [self tap:@"Stir"];
    [self tap:@"Send it to Marn   +16"];
    [self tap:@"Cookbook"];
    [self tap:@"Recipe 1, Star jam, selected"];
    [self capture:@"Second pot"];
    [self tap:@"Pack"];
    [self button:@"Pack + pantry"];
    [self tap:@"Pack + pantry"];
    [self button:@"Stir"];
    [self capture:@"Pantry topped up the pot"];
    [self tap:@"Stir"];
    [self tap:@"Eat it, until sunrise"];
    [self button:@"Cookbook"];
    [self capture:@"After the second meal"];
}
- (void)expectWeapon:(NSString *)weapon {
    XCUIElement *vitals=self.game.staticTexts[@"crown.Vitals"];
    [self expectationForPredicate:[NSPredicate predicateWithFormat:@"label CONTAINS %@",weapon]
              evaluatedWithObject:vitals handler:nil];
    [self waitForExpectationsWithTimeout:4 handler:nil];
    [self button:@"Gear"];
    XCTAssertFalse(self.game.buttons[@"crown.Hide"].exists);
}
- (void)testBellMaul {
    [self tap:@"Continue"];
    [self expectWeapon:@"Bell maul"];
    [self verifySite:@"A rock that says COLD"];
    [self tap:@"Gear"];
    // This traveler has no tracked objective. Check every control
    // against the status bars and the nearby rock in both states.
    [self checkPlayControlsWithObjective:NO];
    [self checkGearReach:NO];
    [self verifySite:@"A rock that says COLD"];
    XCUIElement *maul=[self button:@"Maul"];
    XCTAssertTrue(maul.selected);
    CGRect here=maul.frame;
    [self capture:@"Four earned weapons"];
    [self tap:@"Bow"];
    [self expectWeapon:@"Ash bow"];
    // The opposite slot takes one gesture. A lift in free space
    // should leave the current weapon alone and the choices open.
    XCUICoordinate *gear=[[self button:@"Gear"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    XCUICoordinate *cancel=[gear coordinateWithOffset:CGVectorMake(-4,120)];
    [gear pressForDuration:.19 thenDragToCoordinate:cancel withVelocity:310 thenHoldForDuration:.13];
    XCTAssertTrue([self button:@"Bow"].selected);
    [self assertPlace:@"Maul" at:here];
    [self tap:@"Hide"];
    XCUIElement *toggle=[self button:@"Gear"];
    gear=[toggle coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    CGRect from=toggle.frame;
    XCUICoordinate *end=[gear coordinateWithOffset:CGVectorMake(CGRectGetMidX(here)-CGRectGetMidX(from),
                                                                CGRectGetMidY(here)-CGRectGetMidY(from))];
    [gear pressForDuration:.18 thenDragToCoordinate:end withVelocity:310 thenHoldForDuration:.13];
    [self expectWeapon:@"Bell maul"];
    [self capture:@"Maul at the river"];
    // Raise the earned maul through its first timing cue.
    [[self button:@"Attack"] pressForDuration:.36];
    [self tap:@"A rock that says COLD"];
    [self button:@"OK"];
    XCUIElement *reading=self.game.staticTexts[@"crown.Reading"];
    XCTAssertTrue([reading.label containsString:@"spoon"],@"%@",reading.label);
    [self capture:@"Inside the rock"];
}
- (void)testApplePip {
    [self tap:@"Continue"];
    [self button:@"A windfall"];
    XCUICoordinate *guard=[[self button:@"Guard"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    XCUICoordinate *glow=[[self button:@"Jump"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    XCUICoordinate *grow=[[self button:@"Dodge"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    [self capture:@"A windfall"];
    [guard pressForDuration:.48 thenDragToCoordinate:glow withVelocity:320 thenHoldForDuration:.12];
    // The field beacon appears at contact, 13 ticks into the cast.
    // Observe that cue before inspecting its placement and aiming Grow.
    NSPredicate *cue=[NSPredicate predicateWithFormat:
        @"identifier BEGINSWITH 'crown.Alert.' AND label CONTAINS 'Guard to Grow'"];
    XCTAssertTrue([[self.game.staticTexts matchingPredicate:cue].firstMatch waitForExistenceWithTimeout:2]);
    [self checkMessages:@"Guard to Grow"];
    [guard pressForDuration:.48 thenDragToCoordinate:grow withVelocity:320 thenHoldForDuration:.12];
    [self checkMessages:@"An apple tree"];
    [self capture:@"A new tree"];
    [self tap:@"An apple tree"];
    XCTAssertTrue([self.game.staticTexts[@"crown.Reading"].label containsString:@"half a beetle"]);
}
- (void)testLightInIce {
    [self tap:@"Continue"];
    XCUICoordinate *guard=[[self button:@"Guard"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    XCUICoordinate *glow=[[self button:@"Jump"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    XCUICoordinate *freeze=[[self button:@"Use"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    [guard pressForDuration:.5 thenDragToCoordinate:freeze withVelocity:300 thenHoldForDuration:.15];
    [self checkMessages:@"Iron cool"];
    [guard pressForDuration:.5 thenDragToCoordinate:glow withVelocity:300 thenHoldForDuration:.15];
    [self checkMessages:@"Light in the ice"];
    [self capture:@"Sun in the ice"];
    [self tap:@"Use"];
    XCTAssertTrue([self.game.staticTexts[@"crown.Reading"].label containsString:@"one sky glass"]);
}
- (void)testGrowing {
    [self growRoots:NO];
}
- (void)testRightGarden {
    [self growRoots:YES];
}
- (void)growRoots:(BOOL)right {
    [self tap:@"Continue"];
    if (right) {
        [self openLayout];
        [self tap:@"Reset"];
        [self tap:@"Switch sides"];
        [self tap:@"Done"];
        [self tap:@"Back"];
        [self tap:@"Resume"];
    }
    [self tap:@"Guide"];
    [self button:@"What next?"];
    [self tap:@"Back"];
    XCUICoordinate *guard=[[self button:@"Guard"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    XCUICoordinate *grow=[[self button:@"Dodge"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    XCUICoordinate *away=[guard coordinateWithOffset:CGVectorMake(right ? 75 : -75,-12)];
    XCUIElement *vitals=self.game.staticTexts[@"crown.Vitals"];
    XCTAssertTrue([vitals.label containsString:@"mana 100."]);
    [guard pressForDuration:.55 thenDragToCoordinate:away withVelocity:240 thenHoldForDuration:.25];
    XCTAssertTrue([vitals.label containsString:@"mana 100."]);
    [self capture:right ? @"Right garden before" : @"Before the garden"];
    [guard pressForDuration:.55 thenDragToCoordinate:grow withVelocity:240 thenHoldForDuration:.25];
    [self checkMessages:@"Shelter"];
    [self capture:right ? @"Right garden" : @"Shelter"];
    [self button:@"Dodge"];
}
- (void)testGuardSkills {
    [self tap:@"Continue"];
    [self button:@"Room"];
    XCUICoordinate *start=[self.game coordinateWithNormalizedOffset:CGVectorMake(.34,.45)];
    XCUICoordinate *back=[self.game coordinateWithNormalizedOffset:CGVectorMake(.34,.78)];
    [start pressForDuration:.08 thenDragToCoordinate:back withVelocity:XCUIGestureVelocitySlow
           thenHoldForDuration:1.8];
    [self tap:@"Back to Brindlewick"];
    [self tap:@"Gear"];
    [self tap:@"Staff"];
    [self expectWeapon:@"Spark staff"];
    [self weaponButton:@"Cast"];
    [self capture:@"Staff controls"];
    XCUICoordinate *guard=[[self button:@"Guard"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    XCUICoordinate *attack=[[self button:@"Attack"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    XCUICoordinate *clear=[guard coordinateWithOffset:CGVectorMake(-74,-16)];
    [guard pressForDuration:.5 thenDragToCoordinate:clear withVelocity:355 thenHoldForDuration:.26];
    [self capture:@"Canceled guard skill"];
    [guard pressForDuration:.56 thenDragToCoordinate:attack withVelocity:265 thenHoldForDuration:.7];
    [self capture:@"Guard Starweave"];
    [self button:@"Guard"];
    [self capture:@"Magic recovery"];
}
- (void)testTucksMirrors {
    [self tap:@"Continue"];
    [self tap:@"Tuck's mirrors"];
    [self tap:@"Try the lesson"];
    [self button:@"Turn pan 1"];
    [self verifyPanelWithChoices:6];
    [self tap:@"Turn pan 2"];
    [self tap:@"Reset"];
    [self tap:@"Hint"];
    XCTAssertTrue([[[self button:@"Turn pan 1"] value] hasPrefix:@"Turn this mirror"]);
    [self capture:@"Mirror hint"];
    [self tap:@"Turn pan 1"];
    [self tap:@"Hint"];
    [self capture:@"Bend the light"];
    [self tap:@"Turn pan 3"];
    [self tap:@"Choose technique"];
    [self tap:@"Flash"];
    XCTAssertTrue([self button:@"Flash"].selected);
    XCTAssertEqualObjects([self button:@"Beacon"].value,@"Current");
    [self capture:@"Choose flash"];
    [self tap:@"Learn"];
    [self tap:@"Done"];
    [self tap:@"Pause"];
    [self tap:@"Save and return to title"];
    [self tap:@"Continue"];
    [self tap:@"Tuck's mirrors"];
    [self button:@"Practice"];
    [self tap:@"Technique"];
    XCTAssertEqualObjects([self button:@"Flash"].value,@"Current");
    XCTAssertTrue([self button:@"Flash"].selected);
    [self capture:@"Flash after reload"];
}
// All three travelers come from the same uninterrupted Underdeep
// recording. Begin in the world and finish through the game dialogue.
- (void)testQuietPans {
    [self tap:@"Continue"];
    [self tap:@"The pan shelf"];
    [self button:@"Lift pan 1"];
    [self verifyPanelWithChoices:5];
    [self capture:@"Breakfast on the hob"];
    [self tap:@"Hob"];
    [self button:@"Put back"];
    [self verifyPanelWithChoices:7];
    [self tap:@"Hob"];
    [self button:@"Lift pan 1"];
    [self tap:@"Hob"];
    [self tap:@"Drainer"];
    [self tap:@"Hob"];
    [self tap:@"Drainer"];
    XCTAssertEqualObjects([self button:@"Drainer"].value,@"Pan 2 is too big for pan 1");
    [self capture:@"Caught before the clang"];
    [self tap:@"Put back"];
    [self button:@"Lift pan 2"];
    [self tap:@"Start again"];
    [self tap:@"Hint"];
    NSArray *hooks=@[@"Hob",@"Drainer",@"Shelf"];
    NSArray *boards=@[@"010212",@"0102101202",@"210212102012010212"];
    for (NSUInteger i=0;i<boards.count;i++) {
        NSString *moves=boards[i];
        if (i) {
            [self button:@"Hint"];
            if (i==1) XCUIDevice.sharedDevice.orientation=UIDeviceOrientationLandscapeRight;
            [self capture:i==1 ? @"The dinner pans" : @"Birthday pans"];
        }
        for (NSUInteger j=0;j<moves.length;j++)
            [self tap:hooks[[moves characterAtIndex:j]-'0']];
    }
    [self button:@"OK"];
    XCTAssertTrue([self.game.staticTexts[@"crown.Reading"].label containsString:@"last pan"]);
    [self tap:@"OK"];
}
- (void)testCrystals {
    [self tap:@"Continue"];
    [self tap:@"The edge of the lake"];
    [self button:@"Nudge it"];
    [self verifyPanelWithChoices:8];
    [self capture:@"Still water"];
    XCUIElement *one=[self button:@"Crystal 1"], *two=[self button:@"Crystal 2"];
    NSString *start=[one.value copy];
    [one pressForDuration:.20 thenDragToElement:two];
    XCTAssertEqualObjects(one.value,start);
    [two tap];
    XCTAssertTrue([one.value hasPrefix:@"Awake"]);
    [self tap:@"Start again"];
    XCTAssertEqualObjects(one.value,start);
    NSArray *boards=@[@"24",@"234",@"1234"];
    for (NSUInteger i=0;i<boards.count;i++) {
        [self button:@"Hint"];
        if (i) [self verifyPanelWithChoices:i==1 ? 9 : 11];
        if (i==2) {
            [self tap:@"Hint"];
            XCTAssertTrue([[self button:@"Crystal 1"].value containsString:@"Hint"]);
            [self capture:@"A star on the lake"];
        }
        NSString *moves=boards[i];
        for (NSUInteger j=0;j<moves.length;j++) {
            [self tap:[NSString stringWithFormat:@"Crystal %C",[moves characterAtIndex:j]]];
            if (i==1 && !j) [self capture:@"Five on the water"];
        }
    }
    [self button:@"OK"];
    [self capture:@"Awake at last"];
    [self tap:@"OK"];
}
- (void)testLowSong {
    [self tap:@"Continue"];
    [self tap:@"Sit by the sleeper"];
    XCTAssertTrue([[self button:@"Hum"].value containsString:@"once per breath"]);
    [self verifyPanelWithChoices:2];
    NSPredicate *out=[NSPredicate predicateWithFormat:@"label CONTAINS 'Hold Hum'"];
    XCUIElement *cue=[self.game.staticTexts matchingPredicate:out].firstMatch;
    XCTAssertTrue([cue waitForExistenceWithTimeout:7]);
    [self capture:@"Hold Hum"];
    [self tap:@"Stop for now"];
    [self tap:@"Sit by the sleeper"];
    [[self button:@"Hum"] pressForDuration:21.5];
    [self button:@"OK"];
    XCTAssertTrue([self.game.staticTexts[@"crown.Reading"].label containsString:@"gold eye"]);
    [self tap:@"OK"];
}
- (void)testMirrorLake {
    [self tap:@"Continue"];
    [self tap:@"Yara's skates"];
    [self button:@"Hint"];
    [self verifyPanelWithChoices:7];
    [self capture:@"At the pier"];
    [self tap:@"Hint"];
    [self button:@"Hide"];
    [self capture:@"First glide"];
    // The puzzle has real stops. Mix taps with strokes from both sides
    // and wait for the next direction to become available after each glide.
    NSArray *path=@[@"Up",@"Down",@"Left",@"Up",@"Right",@"Down",@"Right",@"Up",@"Left",@"Up"];
    for (NSUInteger i=0;i<path.count;++i) {
        NSString *direction=path[i];
        [self button:direction];
        if (i==3 || i==6) {
            [self tap:direction];
        } else {
            CGFloat dx=[direction isEqual:@"Right"]?1:[direction isEqual:@"Left"]?-1:0;
            CGFloat dy=[direction isEqual:@"Down"]?1:[direction isEqual:@"Up"]?-1:0;
            CGFloat x=i%2?.68:.32;
            XCUICoordinate *from=[self.game coordinateWithNormalizedOffset:CGVectorMake(x,.48)];
            XCUICoordinate *to=[self.game coordinateWithNormalizedOffset:CGVectorMake(x+.15*dx,.48+.2*dy)];
            [from pressForDuration:.07 thenDragToCoordinate:to withVelocity:460 thenHoldForDuration:.12];
        }
    }
    [self button:@"Pause"];
    [self capture:@"Three suns"];
    [self tap:@"Pause"];
    [self tap:@"Save and return to title"];
    [self tap:@"Continue"];
    [self button:@"Yara's skates"];
    XCUIElement *goal=self.game.staticTexts[@"crown.Objective"];
    XCTAssertTrue([goal.label localizedCaseInsensitiveContainsString:@"wind dragon"],@"After reload %@",goal.label);
    [self capture:@"Collected suns after reload"];
}
- (XCUIElement *)weaponButton:(NSString *)verb {
    XCUIElement *attack=[self button:@"Attack"];
    if ([attack.label isEqualToString:verb]) {
        XCTAssertFalse(self.game.buttons[[@"crown." stringByAppendingString:verb]].exists);
        return attack;
    }
    return [self button:verb];
}
- (void)testAllWeapons {
    [self tap:@"Continue"];
    [self tap:@"Book"];
    [self tap:@"Pack"];
    [self button:@"Equip Bodkin"];
    [self button:@"Equip Sunsteel"];
    [self verifyPanel];
    [self capture:@"All three swords"];
    // From Longwatch the first weapon in rotation would be Sunsteel.
    [self tap:@"Equip Bodkin"];
    [self button:@"Bodkin"];
    [self capture:@"Dame Pipkin's sword"];
    [self tap:@"Equip Sunsteel"];
    [self button:@"Sunsteel"];
    [self tap:@"Hopscotch"];
    [self tap:@"Equip Ash bow"];
    [self tap:@"Equip Hopscotch"];
    [self tap:@"Come-Back"];
    [self tap:@"Equip Spark staff"];
    [self tap:@"Equip Come-Back"];
    if (!self.game.buttons[@"crown.Number Nine"].exists)
        [[self button:@"Come-Back"] swipeUp];
    [self tap:@"Number Nine"];
    [self capture:@"Number Nine"];
    [self tap:@"Equip Bell maul"];
    [self tap:@"Equip Number Nine"];
    if (!self.game.buttons[@"crown.Sunsteel"].exists)
        [[self button:@"Come-Back"] swipeDown];
    [self tap:@"Sunsteel"];
    [self tap:@"Equip Longwatch"];
    [self tap:@"Equip Bodkin"];
    [self tap:@"Close"];
    [self expectWeapon:@"Bodkin"];
    [self.game terminate];
    [self.game launch];
    [self tap:@"Continue"];
    [self expectWeapon:@"Bodkin"];
    [self tap:@"Book"];
    [self tap:@"Pack"];
    [self button:@"Equip Sunsteel"];
    [self button:@"Equip Longwatch"];
}
- (void)testWindmillLunch {
    [self tap:@"Continue"];
    [self tap:@"Bell board   /   Leads + work"];
    [self tap:@"Work"];
    [self tap:@"Which basket?"];
    [self tap:@"Choose cargo"];
    [self verifyPanelWithChoices:5];
    XCUIElement *text=self.game.staticTexts[@"crown.Reading"];
    XCTAssertTrue([text.label containsString:@"nothing that needs a spoon"]);
    [self tap:@"Onion soup"];
    XCTAssertTrue([self button:@"Onion soup"].isSelected);
    [self tap:@"Not yet"];
    [self tap:@"Choose cargo"];
    [self tap:@"Cold custard"];
    [self tap:@"Cheese rolls"];
    XCTAssertTrue([self button:@"Cheese rolls"].isSelected);
    [self capture:@"Lunch at the mill"];
    [self tap:@"Take this one"];
    [self button:@"Give back"];
    [self tap:@"Back"];
    [self button:@"Gear"];
}

- (void)testWashingLine {
    [self tap:@"Continue"];
    [self tap:@"Bell board   /   Leads + work"];
    [self tap:@"Work"];
    [self tap:@"Which basket?"];
    [self tap:@"Collect pay"];
    XCUIElement *text=self.game.staticTexts[@"crown.Reading"];
    [self button:@"Read next slip"];
    XCTAssertTrue([text.label containsString:@"Marn paid 16 coins"]);
    [self tap:@"Read next slip"];
    [self tap:@"Who had the washing?"];
    [self tap:@"Answer"];
    [self verifyPanelWithChoices:5];
    XCTAssertTrue([text.label containsString:@"No footprints. Not one."]);
    XCTAssertTrue([text.label containsString:@"One sock, right at the top of a tree."]);
    XCTAssertTrue([text.label containsString:@"piled up on one side of the wall."]);
    [self tap:@"The wind"];
    [self capture:@"The washing line"];
    [self tap:@"Not yet"];
    [self tap:@"Answer"];
    [self tap:@"A fox"];
    [self tap:@"The geese"];
    XCTAssertTrue([self button:@"The geese"].isSelected);
    [self tap:@"That's my answer"];
    [self button:@"Read next slip"];
    XCTAssertTrue([text.label containsString:@"Fen paid 8 coins"]);
    XCTAssertTrue([text.label containsString:@"Half pay this time"]);
    XCTAssertTrue([text.label containsString:@"They were asleep"]);
    [self capture:@"Fen and the geese"];
    [self tap:@"Read next slip"];
    [self button:@"Back"];
}

- (void)testAnotherSlip {
    [self tap:@"Continue"];
    [self tap:@"Wardens' board   /   Work"];
    [self tap:@"Noises in the ferns"];
    [self verifyPanel];
    for (int i=0;i<11;i++) [self tap:@"Another slip"];
    XCTAssertTrue([self button:@"The captain's round"].isSelected);
    [self capture:@"The last slip"];
    [self tap:@"Accept + follow"];
    [self button:@"Give back"];
}

- (void)testOwlholdFloor {
    [self tap:@"Continue"];
    [self tap:@"The second hammer"];
    [self verifyPanel];
    [self tap:@"Look"];
    [self tap:@"Take the walk"];
    XCUIElement *brake=[self button:@"Brake"];
    [self verifyPanelWithChoices:2];
    [self capture:@"The brake"];
    // UIKit may arrive anywhere on the .041 rad/tick oscillation.
    // Span a full cycle, including a start just after the low point.
    XCUICoordinate *down=[brake coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    XCUICoordinate *drift=[brake coordinateWithNormalizedOffset:CGVectorMake(.8,.5)];
    [down pressForDuration:.05 thenDragToCoordinate:drift withVelocity:400 thenHoldForDuration:2.8];
    [self button:@"Turn"];
    [self capture:@"Ready to turn"];
    [self tap:@"Pause"];
    [self tap:@"Leave"];
    [self tap:@"Loose hammer"];
    XCTAssertTrue([self button:@"Loose hammer"].selected);
    [self tap:@"Look"];
    [self capture:@"Through contact"];
    [self tap:@"Begin"];
    [self button:@"Shoot"];
    [self verifyPanelWithChoices:6];
    [self capture:@"Under the hammer"];
    [self tap:@"Pause"];
    [self verifyPanelWithChoices:2];
    [self tap:@"Leave"];
    [self button:@"Inspection walk"];
}

- (void)testTallasBench {
    [self tap:@"Continue"];
    [self tap:@"Talla  /  Smith"];
    [self tap:@"Talla's bench"];
    [self verifyPanel];
    [self tap:@"Fit the bow"];
    XCTAssertTrue([self button:@"Fit the bow"].selected);
    [self capture:@"At the forge"];
    [self tap:@"Open"];
    [self tap:@"Next"];
    XCTAssertEqualObjects([self button:@"Next"].value,@"Willow");
    [self verifyPanel];
    [self capture:@"A quicker bow"];
    [self tap:@"Try"];
    [self verifyPanel];
    XCUIElement *report=self.game.staticTexts[@"crown.Reading"];
    XCTAssertTrue([report waitForExistenceWithTimeout:5]);
    XCTAssertTrue([report.label containsString:@"Willow trial"],@"%@",report.label);
    XCUIElement *shoot=[self button:@"Shoot"];
    XCUICoordinate *here=[shoot coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    XCUICoordinate *away=[here coordinateWithOffset:CGVectorMake(0,-85)];
    [here pressForDuration:.76 thenDragToCoordinate:away withVelocity:440 thenHoldForDuration:.08];
    XCTAssertTrue([report.label containsString:@"Hold Shoot"],@"%@",report.label);
    [self capture:@"Lowered at the range"];
    [shoot pressForDuration:.76];
    [self capture:@"A willow shot"];
    [self tap:@"Back without paying"];
    [self tap:@"Review"];
    [self tap:@"Cancel"];
    [self tap:@"Back"];
    [self tap:@"Spare roll"];
    [self tap:@"Open"];
    [self tap:@"Review"];
    [self tap:@"Confirm"];
    [self verifyPanel];
    [self tap:@"Previous"];
    XCTAssertEqualObjects([self button:@"Next"].value,@"Forget the spare");
    [self capture:@"Keep the list"];
    [self tap:@"Review"];
    [self tap:@"Cancel"];
    [self tap:@"Resume game"];
    [self button:@"Gear"];
}

- (void)testTurnTheCrown {
    [self tap:@"Continue"];
    [self tap:@"Pause"];
    [self tap:@"Story"];
    [self verifyPanel];
    [self tap:@"Next memory"];
    [self capture:@"Story with Resume"];
    [self tap:@"Resume"];
    [self tap:@"Book"];
    [self tap:@"Skills"];
    [self tap:@"Keepsakes"];
    [self verifyPanel];
    XCUIElement *model=[self button:@"Turn model"];
    XCUIElement *text=self.game.staticTexts[@"crown.Reading"];
    XCTAssertTrue([text waitForExistenceWithTimeout:5]);
    XCTAssertTrue([text.label containsString:@"boat carved"],@"%@",text.label);
    [self capture:@"Before the crossing"];
    XCUICoordinate *left=[model coordinateWithNormalizedOffset:CGVectorMake(.076,.54)];
    XCUICoordinate *right=[model coordinateWithNormalizedOffset:CGVectorMake(.88,.54)];
    [left pressForDuration:.08 thenDragToCoordinate:right withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:.08];
    XCTAssertTrue([text.label containsString:@"Landing V"],@"%@",text.label);
    [self capture:@"The mark by drag"];
    [self tap:@"Rime's snowflake"];
    [self tap:@"The hollow crown"];
    XCTAssertTrue([text.label containsString:@"boat carved"]);
    [self tap:@"Turn model"];
    [self expectationForPredicate:[NSPredicate predicateWithFormat:@"label CONTAINS 'Landing V'"]
             evaluatedWithObject:text handler:nil];
    [self waitForExpectationsWithTimeout:4 handler:nil];
    [self capture:@"The mark by tap"];
    [self tap:@"Back"];
    [self tap:@"Close"];
    [self button:@"Gear"];
}

- (void)testBorrowedPots {
    [self tap:@"Continue"];
    [self tap:@"A boat in the salt"];
    [self tap:@"Trade pots"];
    [self tap:@"Old Bell"];
    [self verifyPanel];
    [self tap:@"Offer to Old Bell"];
    [self verifyPanelWithChoices:2];
    [self capture:@"An empty pot"];
    [self tap:@"Leave"];
    [self tap:@"A boat in the salt"];
    [self tap:@"Trade pots"];
    XCTAssertTrue([[self button:@"Old Bell"].value containsString:@"Fits 4"]);
    [self tap:@"Button"];
    [self tap:@"Offer to Button"];
    [self tap:@"Take the empty pot"];
    [self tap:@"Pin"];
    [self tap:@"Offer to Pin"];
    [self verifyPanelWithChoices:2];
    [self capture:@"The little cup"];
    [self tap:@"Take the empty pot"];
    [self tap:@"Light the lamp"];
    [self verifyPanelWithChoices:2];
    [self capture:@"Supper aboard"];
    [self tap:@"Back"];
    [self button:@"Gear"];
}

- (void)testComingBack {
    [self tap:@"Continue"];
    [self button:@"What was I doing?"];
    [self capture:@"Returning to Owlhold"];
    [self tap:@"What was I doing?"];
    [self verifyPanel];
    [self capture:@"The journey so far"];
    [self tap:@"Help"];
    [self tap:@"Step"];
    [self tap:@"Notes"];
    [self tap:@"Resume"];
    [self button:@"Gear"];
    XCTAssertFalse(self.game.buttons[@"crown.What was I doing?"].exists);
    [self tap:@"Book"];
    [self tap:@"Pack"];
    [self button:@"Longwatch"];
    [self verifyPanel];
    [self capture:@"Carrying Longwatch"];
    [self tap:@"Equip Sunsteel"];
    [self button:@"Sunsteel"];
    [self tap:@"Ash bow"];
    [self tap:@"Equip"];
    [self tap:@"Sunsteel"];
    [self tap:@"Equip Longwatch"];
    [self button:@"Longwatch"];
    [self tap:@"Close"];
    [self expectWeapon:@"Longwatch"];
}
- (void)testCallForTick {
    [self tap:@"Continue"];
    [self button:@"Call for Tick"];
    [self capture:@"At the rail"];
    [self tap:@"Call for Tick"];
    [self button:@"Call Guard"];
    [self capture:@"Calling Tick"];
    // Use the live controls without a one-second existence wait before
    // each move. The Captain keeps attacking while the test is looking.
    for (NSString *move in @[@"Guard",@"Spark",@"Arrow",@"Cut"]) {
        XCUIElement *call=self.game.buttons[[@"crown.Call " stringByAppendingString:move]];
        NSDate *limit=[NSDate dateWithTimeIntervalSinceNow:1.5];
        while ([call.value isEqual:@"Wait for Tick"] && limit.timeIntervalSinceNow>0)
            [NSThread sleepForTimeInterval:.04];
        [call tap];
    }
    XCTAssertFalse(self.game.buttons[@"crown.Draw"].exists);
    XCTAssertFalse(self.game.buttons[@"crown.Gear"].exists);
    [self capture:@"Tick takes a turn"];
    [self button:@"Gear"];
    [self button:@"Draw"];
    XCTAssertFalse(self.game.buttons[@"crown.Call Guard"].exists);
}
- (void)testPerrinsHorn {
    [self tap:@"Continue"];
    [self button:@"High pedal"];
    XCUIElement *middle=[self button:@"Scene.574"];
    XCTAssertTrue([middle.label containsString:@"Middle pedal"]);
    [self capture:@"Perrin's instrument"];
    [[middle coordinateWithNormalizedOffset:CGVectorMake(.5,.5)] tap];
    [self checkMessages:@"PARP"];
    [self tap:@"High pedal"];
    [self checkMessages:@"One"];
    [self tap:@"High pedal"];
    [self checkMessages:@"Two"];
    [self capture:@"Perrin's pedals"];
    [self tap:@"Middle pedal"];
    [self checkMessages:@"PARP"];
}
- (void)testBellBoardByTouch {
    [self tap:@"Continue"];
    XCUIElement *board=[self button:@"Scene.168"];
    XCTAssertTrue([board.label containsString:@"Bell board"]);
    [self capture:@"Papers on the bell tower"];
    [[board coordinateWithNormalizedOffset:CGVectorMake(.5,.5)] tap];
    [self button:@"Follow + map"];
    [self verifyPanel];
    XCUIElement *reading=self.game.staticTexts[@"crown.Reading"];
    XCTAssertTrue([reading.label containsString:@"The Road That Vanished"]);
    [self tap:@"The Forgotten Waterworks"];
    XCTAssertTrue([reading.label containsString:@"The Forgotten Waterworks"]);
    NSString *lead=reading.label;
    XCUICoordinate *top=[self.game coordinateWithNormalizedOffset:CGVectorMake(.33,.23)];
    XCUICoordinate *list=[self.game coordinateWithNormalizedOffset:CGVectorMake(.33,.63)];
    [list pressForDuration:.08 thenDragToCoordinate:top];
    [self button:@"Follow + map"];
    XCTAssertNotEqualObjects(lead,reading.label);
    [self capture:@"Bell board by touch"];
    [self tap:@"Follow + map"];
    [self button:@"Return to play"];
    XCUIElement *route=self.game.staticTexts[@"crown.Chart"];
    XCTAssertTrue([route waitForExistenceWithTimeout:5]);
    XCTAssertTrue([route.label containsString:@"route"],@"%@",route.label);
    [self capture:@"Following a notice"];
    [self tap:@"Return to play"];
    [self button:@"Map"];
}
- (void)testTouchVillage {
    [self tap:@"Continue"];
    XCUIElement *orrin=[self button:@"Scene.1"];
    XCTAssertTrue([orrin.label containsString:@"Orrin"]);
    [self capture:@"Orrin in Hearthvale"];
    XCUICoordinate *body=[orrin coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    [body pressForDuration:.62];
    [self button:@"Map"];
    XCUICoordinate *end=[body coordinateWithOffset:CGVectorMake(0,24)];
    [body pressForDuration:.07 thenDragToCoordinate:end withVelocity:220 thenHoldForDuration:.04];
    [self button:@"Map"];
    // A real screen coordinate goes through the same finger recognizer as
    // any other gesture. Don't activate the separate interaction prompt.
    orrin=[self button:@"Scene.1"];
    [[orrin coordinateWithNormalizedOffset:CGVectorMake(.5,.5)] tap];
    [self button:@"Questions"];
    [self button:@"Stories"];
    [self capture:@"Orrin by touch"];
    XCTAssertFalse(self.game.buttons[@"crown.Scene.1"].exists);
    [self tap:@"OK"];
    [self button:@"Map"];
}
// Reload the traveler at the recorded approach. Touch the visible object
// at its projected point, away from the separate action prompt.
- (void)openSite:(NSString *)name destination:(NSString *)next picture:(NSString *)picture {
    [self tap:@"Continue"];
    XCUIElement *prompt=[self button:name];
    NSPredicate *match=[NSPredicate predicateWithFormat:@"identifier BEGINSWITH 'crown.Scene.' AND label CONTAINS %@",name];
    XCUIElement *scene=[self.game.buttons matchingPredicate:match].firstMatch;
    XCTAssertTrue([scene waitForExistenceWithTimeout:5],@"%@",self.game.debugDescription);
    XCTAssertGreaterThanOrEqual(CGRectGetWidth(scene.frame),43.9);
    XCTAssertGreaterThanOrEqual(CGRectGetHeight(scene.frame),43.9);
    XCTAssertFalse(CGRectContainsPoint(prompt.frame,CGPointMake(CGRectGetMidX(scene.frame),CGRectGetMidY(scene.frame))));
    [self capture:picture];
    [[scene coordinateWithNormalizedOffset:CGVectorMake(.5,.5)] pressForDuration:.57];
    XCTAssertTrue(scene.exists && prompt.exists);
    [[scene coordinateWithNormalizedOffset:CGVectorMake(.5,.5)] tap];
    // Gear may already be present on the approach. Wait for the old
    // action to disappear before inspecting the new area.
    if ([next isEqualToString:@"Gear"]) {
        NSPredicate *gone=[NSPredicate predicateWithFormat:@"exists == NO"];
        [self expectationForPredicate:gone evaluatedWithObject:prompt handler:nil];
        [self waitForExpectationsWithTimeout:5 handler:nil];
    }
    [self button:next];
    XCTAssertFalse(scene.exists || prompt.exists);
    [self capture:[picture stringByAppendingString:@" beyond"]];
}
- (void)testShutters {
    [self tap:@"Continue"];
    [self tap:@"Manage the shutters"];
    [self button:@"Test flow"];
    [self capture:@"The prompt box"];
    [self tap:@"Test flow"];
    [self capture:@"Where the water stops"];
    [self tap:@"Turn wheel 4"];
    [self tap:@"Reset"];
    XCTAssertFalse(self.game.buttons[@"crown.Reset"].exists);
    [self tap:@"Hint"];
    XCTAssertTrue([self button:@"Turn wheel 1"].selected);
    [self tap:@"Turn highlighted wheel"];
    [self tap:@"Turn wheel 2"];
    [self tap:@"Turn wheel 4"];
    [self capture:@"First shutter flowing"];
    [self tap:@"Test flow"];
    [self tap:@"Step down"];
    // Wheels two and four run backwards on the last drawing. Work
    // from the inlet just as a player following the hints would.
    for (NSString *turns in @[@"11133555", @"122233355"]) {
        [self tap:@"Manage the shutters"];
        for (NSUInteger i=0;i<turns.length;++i) {
            NSString *number=[turns substringWithRange:NSMakeRange(i,1)];
            [self tap:[@"Turn wheel " stringByAppendingString:number]];
        }
        [self capture:turns.length==8 ? @"The first counterweight" : @"The two counterweights"];
        [self tap:@"Test flow"];
        [self button:@"Step down"];
        [self capture:turns.length==8 ? @"Second catch" : @"The stair opens"];
        [self tap:@"Step down"];
    }
    [self button:@"Map"];
}
- (void)testLastSeat {
    [self tap:@"Continue"];
    [self tap:@"The last seat"];
    [self capture:@"Names washed away"];
    [self tap:@"Put my name"];
    XCTAssertTrue([self button:@"Put my name"].selected);
    [self tap:@"Leave it empty"];
    XCTAssertTrue([self button:@"Leave it empty"].selected);
    [self tap:@"Put my name"];
    [self tap:@"Choose"];
    [self button:@"Stand up"];
    [self capture:@"Last to leave"];
    [self tap:@"Stand up"];
    [self button:@"Map"];
}
- (void)testStageRules {
    [self tap:@"Continue"];
    [self tap:@"Rattlefin   /   Danger"];
    [self tap:@"How to fight"];
    [self button:@"Story"];
    [self tap:@"Fight"];
    XCTAssertTrue([self button:@"Fight"].selected);
    [self capture:@"The red rail"];
    [self tap:@"Shutter board"];
    [self tap:@"Choose"];
    [self button:@"Map"];
}
- (void)testCorrieDoor {
    [self tap:@"Continue"];
    NSString *name=@"Shut the door";
    XCUIElement *prompt=[self button:name];
    NSPredicate *match=[NSPredicate predicateWithFormat:@"identifier BEGINSWITH 'crown.Scene.' AND label CONTAINS %@",name];
    XCUIElement *scene=[self.game.buttons matchingPredicate:match].firstMatch;
    XCTAssertTrue([scene waitForExistenceWithTimeout:4],@"%@",self.game.debugDescription);
    XCTAssertGreaterThanOrEqual(CGRectGetWidth(scene.frame),43.9);
    XCTAssertGreaterThanOrEqual(CGRectGetHeight(scene.frame),43.9);
    XCTAssertFalse(CGRectIntersectsRect(prompt.frame,scene.frame));
    // Query the current frame while the door is in reach. Sequential
    // readiness timeouts let three attacks pass before the tap.
    for (NSString *name in @[@"Shoot",@"Draw",@"Cast"])
        XCTAssertTrue(self.game.buttons[[@"crown." stringByAppendingString:name]].exists);
    [self capture:@"Corrie open"];
    [[scene coordinateWithNormalizedOffset:CGVectorMake(.5,.5)] tap];
    XCTAssertFalse(scene.exists || prompt.exists,@"%@",self.game.debugDescription);
    [self capture:@"Corrie shut"];
    XCTAssertTrue([prompt waitForExistenceWithTimeout:5]);
    XCTAssertTrue([scene waitForExistenceWithTimeout:3],@"%@",self.game.debugDescription);
    [self capture:@"Corrie reopened"];
}
- (void)visitFind:(NSString *)name picture:(NSString *)picture {
    [self openSite:name destination:@"OK" picture:picture];
    [self tap:@"OK"];
    [self button:name];
    [self capture:[picture stringByAppendingString:@" empty"]];
    NSPredicate *match=[NSPredicate predicateWithFormat:@"identifier BEGINSWITH 'crown.Scene.' AND label CONTAINS %@",name];
    XCUIElement *again=[self.game.buttons matchingPredicate:match].firstMatch;
    XCTAssertTrue([again waitForExistenceWithTimeout:4]);
    [[again coordinateWithNormalizedOffset:CGVectorMake(.5,.5)] tap];
    [self button:@"OK"];
    [self capture:[picture stringByAppendingString:@" again"]];
    [self tap:@"OK"];
    [self button:name];
}
- (void)testLostLunch {
    [self visitFind:@"Look under the hedge" picture:@"Lost lunch"];
}
- (void)testFieldReturn {
    [self openSite:@"Out to Windmere" destination:@"Gear" picture:@"Windmere wicket"];
}
- (void)testPoolReturn {
    [self openSite:@"Out to Bellwater" destination:@"Gear" picture:@"Bellwater wheel"];
}
- (void)testCorrieReturn {
    [self openSite:@"Out to the White Spine" destination:@"Gear" picture:@"White Spine gate"];
}
- (void)testHarpReturn {
    [self openSite:@"Out to Blackroot" destination:@"Gear" picture:@"Blackroot gate"];
}
- (void)testPumpBucket {
    NSString *name=@"The Spout and its bucket";
    [self openSite:name destination:@"OK" picture:@"Pump bucket"];
    [self tap:@"OK"];
    [self button:name];
    [self capture:@"Pump home"];
    [self tap:name];
    [self button:@"OK"];
    [self tap:@"OK"];
    [self button:name];
}
- (void)testWishes {
    [self visitFind:@"Look in the pool" picture:@"Pool wishes"];
    CGRect attack=[self button:@"Attack"].frame,guard=[self button:@"Guard"].frame;
    CGRect use=[self button:@"Use"].frame;
    for (NSString *s in @[@"Shoot",@"Draw",@"Cast"])
        XCTAssertFalse(self.game.buttons[[@"crown." stringByAppendingString:s]].exists);
    [self tap:@"Gear"];
    [self checkGearReach:NO];
    [self assertPlace:@"Attack" at:attack];
    [self assertPlace:@"Guard" at:guard];
    [self assertPlace:@"Use" at:use];
    [self button:@"Shoot"];
    [self button:@"Cast"];
    CGRect draw=[self button:@"Draw"].frame;
    [self capture:@"Quiet pool gear"];
    [self tap:@"Bow"];
    [self expectWeapon:@"Ash bow"];
    [self assertPlace:@"Draw" at:draw];
    [self assertPlace:@"Attack" at:attack];
    XCTAssertEqualObjects([self button:@"Attack"].label,@"Shoot");
    [self assertPlace:@"Guard" at:guard];
    [self capture:@"Quiet pool bow"];
    [[self button:@"Draw"] pressForDuration:.76];
    [self tap:@"Gear"];
    [self tap:@"Staff"];
    [self expectWeapon:@"Spark staff"];
    [self assertPlace:@"Attack" at:attack];
    XCTAssertEqualObjects([self button:@"Attack"].label,@"Cast");
    XCTAssertFalse(self.game.buttons[@"crown.Draw"].exists);
    [self assertPlace:@"Guard" at:guard];
    [[self button:@"Guard"] pressForDuration:.45];
    [self tap:@"Gear"];
    [self button:@"Shoot"];
    [self button:@"Cast"];
    [self assertPlace:@"Draw" at:draw];
    [self tap:@"Sword"];
    [self expectWeapon:@"Sunsteel"];
    [self assertPlace:@"Attack" at:attack];
    [self assertPlace:@"Use" at:use];
    XCTAssertFalse(self.game.buttons[@"crown.Draw"].exists);
    [self button:@"Look in the pool"];
}
- (void)testFrozenPicnic {
    [self visitFind:@"Open the picnic basket" picture:@"Frozen picnic"];
}
- (void)testHarpSeat {
    [self visitFind:@"Look in the stool" picture:@"Harp seat"];
}
- (void)testRiverChest {
    [self openSite:@"Open river chest" destination:@"OK" picture:@"River chest"];
    [self tap:@"OK"];
    [self button:@"Map"];
    XCTAssertFalse(self.game.buttons[@"crown.Open river chest"].exists);
    XCTAssertFalse(self.game.buttons[@"crown.Scene.13"].exists);
    [self capture:@"After the letter"];
}
- (void)collectKitten:(NSString *)name at:(NSString *)place {
    [self openSite:place destination:@"OK" picture:name];
    [self tap:@"OK"];
    [self checkPlayControls];
    XCTAssertFalse(self.game.buttons[[@"crown." stringByAppendingString:place]].exists);
    NSPredicate *match=[NSPredicate predicateWithFormat:@"identifier BEGINSWITH 'crown.Scene.' AND label CONTAINS %@",place];
    XCTAssertEqual([self.game.buttons matchingPredicate:match].count,0U);
    [self capture:[name stringByAppendingString:@" away"]];
}
- (void)testBaskets {
    [self openSite:@"Look in the baskets" destination:@"OK" picture:@"The six guests"];
    [self tap:@"OK"];
    [self button:@"Look in the baskets"];
    [self capture:@"Humbug visits the cottage"];
}
- (void)testFeather {
    [self tap:@"Continue"];
    [self button:@"Wave the feather"];
    NSPredicate *match=[NSPredicate predicateWithFormat:@"identifier BEGINSWITH 'crown.Scene.' AND label CONTAINS 'Wave the feather'"];
    XCUIElement *toy=[self.game.buttons matchingPredicate:match].firstMatch;
    XCTAssertTrue([toy waitForExistenceWithTimeout:4]);
    XCTAssertGreaterThanOrEqual(CGRectGetWidth(toy.frame),43.9);
    XCTAssertGreaterThanOrEqual(CGRectGetHeight(toy.frame),43.9);
    NSPredicate *words=[NSPredicate predicateWithFormat:@"identifier BEGINSWITH 'crown.Alert.' AND (label CONTAINS 'awake' OR label CONTAINS 'Pounce')"];
    XCUIElement *alert=[self.game.staticTexts matchingPredicate:words].firstMatch;
    [self capture:@"The feather"];
    [[toy coordinateWithNormalizedOffset:CGVectorMake(.5,.5)] pressForDuration:.58];
    XCTAssertFalse(alert.exists);
    [[toy coordinateWithNormalizedOffset:CGVectorMake(.5,.5)] tap];
    XCTAssertTrue([alert waitForExistenceWithTimeout:4]);
    [self capture:@"Everybody is awake"];
    [self tap:@"Wave the feather"];
    [self checkPlayControls];
    [self capture:@"A second wave"];
}
- (void)testHumbug {
    [self collectKitten:@"Humbug" at:@"That jar is purring"];
}
- (void)testStew {
    [self openSite:@"Taste the stew" destination:@"OK" picture:@"Talla's stew"];
    [self tap:@"OK"];
    [self button:@"Taste the stew"];
    [self checkPlayControls];
}
- (void)testCrumb {
    [self collectKitten:@"Crumb" at:@"Something in the bread bin"];
}
- (void)testShadow {
    [self collectKitten:@"Shadow" at:@"A shadow with whiskers"];
}
- (void)testUpstairs {
    [self collectKitten:@"Upstairs" at:@"On top of the wardrobe"];
}
- (void)testButton {
    [self collectKitten:@"Button" at:@"A hat box, breathing"];
}
- (void)testCuckoo {
    [self collectKitten:@"Cuckoo" at:@"A small meow, on the hour"];
}
- (void)testSugarDoor {
    [self openSite:@"Into the Sugar Mouse" destination:@"Out to Brindlewick" picture:@"Sugar Mouse"];
}
- (void)testClockDoor {
    [self openSite:@"Into the clock house" destination:@"Out to Brindlewick" picture:@"Clock House"];
    CGRect hand=[self button:@"Use"].frame;
    // The press outlasts the walk through the door. The same finger
    // cannot use the opposite prompt and send the traveler back inside.
    [[self button:@"Use"] pressForDuration:1.2];
    [self button:@"Into the clock house"];
    [self assertPlace:@"Use" at:hand];
    XCTAssertFalse(self.game.buttons[@"crown.Out to Brindlewick"].exists);
    [self capture:@"Holding through the threshold"];
    [self tap:@"Use"];
    [self button:@"Out to Brindlewick"];
    [self assertPlace:@"Use" at:hand];
}
- (void)testClockExit {
    [self openSite:@"Out to Brindlewick" destination:@"Into the clock house" picture:@"Clock House exit"];
}
- (void)testCradleHall {
    [self tap:@"Continue"];
    [self button:@"Sun stone"];
    [self checkPlayControls];
    [self capture:@"Cradle Hall"];
    XCUIElement *sun=[self button:@"Scene.22"];
    XCTAssertTrue([sun.label containsString:@"Sun stone"]);
    [[sun coordinateWithNormalizedOffset:CGVectorMake(.5,.5)] tap];
    [self checkMessages:@"The keeper wakes"];
    [self capture:@"Waking the keeper"];
    [[self weaponButton:@"Cast"] pressForDuration:3.1];
    [self capture:@"Brass keeper"];
    [[self weaponButton:@"Shoot"] pressForDuration:4.6];
    [self capture:@"Vault after volley"];
    XCUIElement *goal=self.game.staticTexts[@"crown.Objective"];
    XCTAssertTrue([goal.label localizedCaseInsensitiveContainsString:@"nest"],@"After combat %@",goal.label);
    [self tap:@"Pause"];
    [self tap:@"Save and return to title"];
    [self tap:@"Continue"];
    [self button:@"Map"];
    XCTAssertTrue([goal.label localizedCaseInsensitiveContainsString:@"nest"],@"Reloaded %@",goal.label);
    [self capture:@"Hall after reload"];
}
- (void)testRowan {
    [self rideRowan:NO];
}
- (void)testRightRein {
    [self rideRowan:YES];
}
- (void)rideRowan:(BOOL)right {
    [self tap:@"Continue"];
    if (right) {
        [self openLayout];
        [self tap:@"Reset"];
        [self tap:@"Switch sides"];
        [self tap:@"Done"];
        [self tap:@"Back"];
        [self tap:@"Resume"];
    }
    [self button:@"Gear"];
    [self capture:right ? @"West orchard edge" : @"Orchard edge"];
    [self tap:@"Gear"];
    XCUIElement *call=[self button:@"Rowan"];
    [self capture:right ? @"Right stick whistle" : @"Rowan in Gear"];
    // Sliding off the stag does not sound the whistle, even when the
    // last point is over the world or another action.
    CGRect box=call.frame,screen=self.game.frame;
    XCUICoordinate *stag=[self.game coordinateWithNormalizedOffset:CGVectorMake(
        (CGRectGetMidX(box)-screen.origin.x)/screen.size.width,(CGRectGetMidY(box)-screen.origin.y)/screen.size.height)];
    [stag pressForDuration:.1 thenDragToCoordinate:[stag coordinateWithOffset:CGVectorMake(right ? 106 : -106,40)]
        withVelocity:480 thenHoldForDuration:.48];
    [call tap];
    XCUIElement *down=[self button:@"Dismount"];
    [self button:@"Gallop"];
    [self capture:right ? @"Right stick mounted" : @"Rowan mounted"];
    for (NSString *hidden in @[@"Run",@"Dodge",@"Guard",@"Attack",@"Shoot",@"Cast",@"Draw",@"Rowan",@"Hide"])
        XCTAssertFalse(self.game.buttons[[@"crown." stringByAppendingString:hidden]].exists);
    [self holdCourse:0 forward:1.63 duration:.54];
    [self tap:@"Jump"];
    XCUICoordinate *exit=[down coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    [exit pressForDuration:.08 thenDragToCoordinate:[exit coordinateWithOffset:CGVectorMake(right ? 97 : -97,-30)]
        withVelocity:480 thenHoldForDuration:.53];
    [self tap:@"Dismount"];
    [self button:@"Dodge"];
    [self capture:right ? @"Right stick dismounted" : @"Rowan dismounted"];
    // Call a second time from the closed palette in a single slide.
    XCUICoordinate *gear=[[self button:@"Gear"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    [gear pressForDuration:.09 thenDragToCoordinate:stag withVelocity:566 thenHoldForDuration:.14];
    [self button:@"Dismount"];
    XCUICoordinate *run=[[self button:@"Gallop"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    [run pressForDuration:.09 thenDragToCoordinate:[run coordinateWithOffset:CGVectorMake(0,-96)]
         withVelocity:453 thenHoldForDuration:.56];
    [self tap:@"Dismount"];
    [self button:@"Guard"];
}
- (void)testHopHill {
    [self flyFromHill:NO];
}
- (void)testRightWing {
    [self flyFromHill:YES];
}
- (void)steerDragon:(BOOL)right rise:(NSString *)name {
    XCUIElement *up=[self button:name], *down=[self button:@"Dive"];
    XCTAssertEqual(CGRectGetMidX(up.frame)<CGRectGetMidX(self.game.frame),right);
    // One continuous steering contact reaches cruise, then boosts into a
    // bank. A long pull aft must still brake. Neither changes the destination.
    XCUICoordinate *start=[self.game coordinateWithNormalizedOffset:CGVectorMake(right ? .68 : .32,.64)];
    [start pressForDuration:.10 thenDragToCoordinate:[start coordinateWithOffset:CGVectorMake(right ? -29 : 29,-99)]
           withVelocity:182 thenHoldForDuration:.61];
    [self capture:right ? @"Port bank" : @"Starboard bank"];
    [start pressForDuration:.1 thenDragToCoordinate:[start coordinateWithOffset:CGVectorMake(0,87)]
           withVelocity:319 thenHoldForDuration:.68];
    // Cross the seam slowly, with one finger. The new direction must
    // outlast the handoff, even if UIKit coalesces intermediate points.
    XCUICoordinate *from=[up coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    XCUICoordinate *to=[down coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    [from pressForDuration:.53 thenDragToCoordinate:to withVelocity:122 thenHoldForDuration:.51];
    // A slide past Dive onto another button must release altitude and
    // must not perform that action.
    [to pressForDuration:.18 thenDragToCoordinate:[to coordinateWithOffset:CGVectorMake(0,57)]
        withVelocity:210 thenHoldForDuration:.33];
    XCUICoordinate *look=[self.game coordinateWithNormalizedOffset:CGVectorMake(right ? .38 : .62,.50)];
    [look pressForDuration:.08 thenDragToCoordinate:[look coordinateWithOffset:CGVectorMake(right ? -86 : 86,8)]
          withVelocity:185 thenHoldForDuration:.12];
}
- (void)flyFromHill:(BOOL)right {
    [self tap:@"Continue"];
    if (right) {
        [self openLayout];
        [self tap:@"Reset"];
        [self tap:@"Switch sides"];
        [self tap:@"Done"];
        [self tap:@"Back"];
        [self tap:@"Resume"];
    }
    [self tap:@"Ring for a ride"];
    [self verifyPanel];
    [self tap:right ? @"Cinder" : @"Rusty"];
    [self capture:right ? @"Choosing Cinder" : @"Choosing Rusty"];
    [self tap:right ? @"Fly with Cinder" : @"Fly with Rusty"];
    [self button:@"Boost"];
    [self capture:right ? @"Cinder on the right grip" : @"Rusty over Hop Hill"];
    [self steerDragon:right rise:@"Rise"];
    [self tap:@"Next destination"];
    [self tap:@"Guide"];
    [self tap:@"Flap"];
    [self tap:@"Loop"];
    [self capture:@"Round the weather course"];
    // A faster dragon can already have rescued the hedgehogs by the
    // time XCTest finds Land. Wait for the earned label on both mounts.
    NSPredicate *rain=[NSPredicate predicateWithFormat:@"identifier == %@ AND label CONTAINS %@",
                        @"crown.Reading",@"Rain collected."];
    XCUIElement *reward=[self.game.staticTexts matchingPredicate:rain].firstMatch;
    XCTAssertTrue([reward waitForExistenceWithTimeout:18],@"The picnic blanket still needs help");
    [self capture:@"Two hedgehogs and a blanket"];
    [self tap:@"Land"];
    [self button:@"Pause"];
}
// Fly with the same finger path as the player. Line up or a pinned
// address brings Rime to a hover within reach, even if we hold forward
// past arrival. Take every action through its named touch target.
- (void)flyToBell:(NSString *)action seconds:(NSTimeInterval)seconds {
    XCUICoordinate *start=[self.game coordinateWithNormalizedOffset:CGVectorMake(.32,.64)];
    [start pressForDuration:.09 thenDragToCoordinate:[start coordinateWithOffset:CGVectorMake(0,-110)]
           withVelocity:270 thenHoldForDuration:seconds];
    [self button:action];
    [self capture:action];
}
- (void)testSkyCourier {
    [self tap:@"Continue"];
    [self tap:@"Sanctuary of the Wind"];
    [self button:@"Fly with Rime"];
    [self verifyPanelWithChoices:2];
    XCUIElement *story=self.game.staticTexts[@"crown.Reading"];
    XCTAssertTrue([story.label containsString:@"Hold Home"]);
    XCTAssertFalse([story.label containsString:@"Hold Down"]);
    [self capture:@"Invitation from Rime"];
    [self tap:@"Fly with Rime"];
    [self button:@"Swift"];
    XCTAssertFalse(self.game.buttons[@"crown.Check"].exists);
    [self tap:@"Line up"];
    NSArray<NSString *> *bells=@[@"The Twin Mills",@"The Gilded Nest",@"Frost Orchard"];
    NSArray<NSString *> *answers=@[@"Warm.",@"We made it to the sea!",@"I hid one in every pear"];
    for (NSUInteger i=0;i<bells.count;i++) {
        if (i) {
            [self tap:@"Letters"];
            [self tap:@"Pin address"];
        }
        NSString *deliver=[@"Deliver   /   " stringByAppendingString:bells[i]];
        [self flyToBell:deliver seconds:i==0 ? 5.1 : i==1 ? 6.4 : 8.6];
        [self tap:deliver];
        if (!i) {
            [self tap:@"Next letter"];
            [self tap:@"Offer"];
            XCUIElement *note=self.game.staticTexts[@"crown.Reading"];
            XCTAssertTrue([note.label containsString:@"The bell stays quiet."]);
            [self capture:@"Wrong seal"];
            [self tap:@"Previous letter"];
        }
        [self tap:@"Offer"];
        [self button:@"Fold the reply"];
        [self verifyPanelWithChoices:1];
        XCTAssertTrue([story.label containsString:answers[i]]);
        [self capture:[@"Reply from " stringByAppendingString:bells[i]]];
        [self tap:@"Fold the reply"];
        NSString *listen=[@"Listen   /   " stringByAppendingString:bells[i]];
        [self tap:listen];
        [self button:@"Fold the reply"];
        XCTAssertTrue([story.label containsString:answers[i]]);
        [self tap:@"Fold the reply"];
        NSString *score=[NSString stringWithFormat:@"%lu of 3 deliveries",(unsigned long)i+1];
        XCTAssertTrue([self.game.staticTexts[@"crown.Reading"].label containsString:score]);
    }
    [self tap:@"Line up"];
    [self flyToBell:@"Light the fire   /   The First Hearth" seconds:6.5];
    [self tap:@"Light the fire   /   The First Hearth"];
    [self button:@"Fly on"];
    [self verifyPanelWithChoices:1];
    XCTAssertTrue([story.label containsString:@"We put the sun to bed"]);
    XCTAssertTrue([story.label containsString:@"First fire collected"]);
    [self capture:@"The first fire"];
    // Drag the uncovered world, then end another pan on the actual
    // decision. Both contacts must leave the reply open and stationary.
    CGRect paper=story.frame;
    XCUIElement *on=[self button:@"Fly on"];
    CGRect button=on.frame;
    CGFloat skyY=CGRectGetMidY(paper)>CGRectGetMidY(self.game.frame) ? .28 : .52;
    XCUICoordinate *sky=[self.game coordinateWithNormalizedOffset:CGVectorMake(.27,skyY)];
    XCUICoordinate *across=[self.game coordinateWithNormalizedOffset:CGVectorMake(.68,skyY)];
    [sky pressForDuration:.08 thenDragToCoordinate:across withVelocity:284 thenHoldForDuration:.16];
    XCTAssertTrue(CGRectEqualToRect(paper,story.frame));
    XCTAssertTrue(CGRectEqualToRect(button,on.frame));
    [self capture:@"Looking around the hearth"];
    [across pressForDuration:.08 thenDragToCoordinate:[on coordinateWithNormalizedOffset:CGVectorMake(.5,.5)]
            withVelocity:360 thenHoldForDuration:.12];
    XCTAssertTrue([story.label containsString:@"First fire collected"]);
    XCTAssertTrue(CGRectEqualToRect(paper,story.frame));
    XCTAssertTrue(CGRectEqualToRect(button,on.frame));
    [self tap:@"Fly on"];
    [self button:@"Listen   /   The First Hearth"];
    [self capture:@"The First Hearth alight"];
    [self tap:@"Line up"];
    [self flyToBell:@"Land   /   South Gate" seconds:9.4];
    [self tap:@"Land   /   South Gate"];
    [self button:@"Keep flying"];
    [self verifyPanelWithChoices:2];
    XCTAssertTrue([story.label containsString:@"Your letters will be safe."]);
    [self capture:@"South Gate choice"];
    XCUIElement *land=[self button:@"Return to the pass"];
    CGRect landing=land.frame,question=story.frame;
    CGFloat windY=CGRectGetMidY(question)>CGRectGetMidY(self.game.frame) ? .27 : .52;
    XCUICoordinate *wind=[self.game coordinateWithNormalizedOffset:CGVectorMake(.32,windY)];
    [wind pressForDuration:.08 thenDragToCoordinate:[land coordinateWithNormalizedOffset:CGVectorMake(.5,.5)]
         withVelocity:318 thenHoldForDuration:.15];
    XCTAssertTrue([story.label containsString:@"Your letters will be safe."]);
    XCTAssertTrue(CGRectEqualToRect(landing,land.frame));
    XCTAssertTrue(CGRectEqualToRect(question,story.frame));
    [self verifyPanelWithChoices:2];
    [self capture:@"Under the arch"];
    [self tap:@"Keep flying"];
    [self tap:@"Land   /   South Gate"];
    [self tap:@"Return to the pass"];
    [self button:@"Pause"];
    [self capture:@"The courier returns"];
}
- (void)testRime {
    [self tap:@"Continue"];
    [self tap:@"Sanctuary of the Wind"];
    [self tap:@"Fly with Rime"];
    [self button:@"Swift"];
    [self capture:@"Rime at the sanctuary"];
    [self tap:@"Pause"];
    [self tap:@"Field notes"];
    [self button:@"Back to pause"];
    [self verifyPanelWithChoices:1];
    [self capture:@"Rime flight notes"];
    [self tap:@"Back to pause"];
    [self tap:@"Resume"];
    [self tap:@"Letters"];
    [self button:@"Pin address"];
    [self verifyPanelWithChoices:5];
    [self tap:@"Next letter"];
    [self button:@"Read address"];
    XCUIElement *letter=self.game.staticTexts[@"crown.Reading"];
    XCTAssertTrue([letter.label containsString:@"A tiny scale"]);
    XCTAssertFalse([letter.label containsString:@"The Gilded Nest"]);
    [self tap:@"Read address"];
    [self button:@"Hide address"];
    XCTAssertTrue([letter.label containsString:@"The Gilded Nest"]);
    [self capture:@"Linn's letter"];
    [self tap:@"Previous letter"];
    [self button:@"Read address"];
    XCTAssertTrue([letter.label containsString:@"A pinch of flour"]);
    [self tap:@"Close"];
    [self button:@"Swift"];
    [self steerDragon:NO rise:@"Climb"];
    [self tap:@"Next perch"];
    [self tap:@"Line up"];
    [self capture:@"Rime on course"];
    [[self button:@"Home"] pressForDuration:1.28];
    [self button:@"Pause"];
}
- (void)testSailback {
    [self tap:@"Continue"];
    [self tap:@"Listen to the shepherd"];
    [self button:@"Fly to the Watch"];
    [self verifyPanelWithChoices:2];
    XCUIElement *story=self.game.staticTexts[@"crown.Reading"];
    XCTAssertTrue([story.label containsString:@"+40 XP"],@"%@",story.label);
    [self capture:@"First whistle"];
    [self tap:@"Stay"];
    [self tap:@"Call for a flight up"];
    [self button:@"Stay"];
    XCTAssertFalse([story.label containsString:@"XP"],@"%@",story.label);
    [self tap:@"Fly to the Watch"];
    [self button:@"Land"];
    [self verifyPanelWithChoices:2];
    XCUICoordinate *from=[self.game coordinateWithNormalizedOffset:CGVectorMake(.63,.45)];
    XCUICoordinate *to=[self.game coordinateWithNormalizedOffset:CGVectorMake(.85,.38)];
    [from pressForDuration:.06 thenDragToCoordinate:to withVelocity:450 thenHoldForDuration:.13];
    [self capture:@"Looking across the valley"];
    [self tap:@"Center"];
    [self tap:@"Land"];
    [self button:@"Pause"];
    [self capture:@"At the Watch"];
    // The shepherd sets us down just beyond reach, facing down the trail.
    XCUICoordinate *start=[self.game coordinateWithNormalizedOffset:CGVectorMake(.33,.62)];
    XCUICoordinate *back=[self.game coordinateWithNormalizedOffset:CGVectorMake(.33,.83)];
    [start pressForDuration:.08 thenDragToCoordinate:back withVelocity:600 thenHoldForDuration:.24];
    [self tap:@"Call for a flight down"];
    [self button:@"Stay"];
    XCTAssertFalse([story.label containsString:@"XP"],@"%@",story.label);
    [self tap:@"Fly down"];
    [self tap:@"Land"];
    [self button:@"Pause"];
    [self capture:@"Back at Laurel Stair"];
}
- (void)testNightPost {
    [self tap:@"Continue"];
    [self tap:@"Take the night run"];
    [self button:@"Next dragon"];
    [self verifyPanel];
    [self tap:@"Next dragon"];
    [self tap:@"Previous dragon"];
    [self tap:@"Guard duty off"];
    [self tap:@"Guard duty on"];
    [self tap:@"Relay"];
    [self button:@"Fly"];
    [self capture:@"Dragon mail"];
    [self tap:@"Set out"];
    [self tap:@"Help"];
    [self tap:@"Carry on"];
    [self button:@"Turn lamp 1, Level"];
    [self verifyPanel];
    [self tap:@"Turn lamp 1, Level"];
    [self tap:@"Turn up"];
    [self button:@"Turn lamp 1, Low"];
    [self tap:@"Select lamp 2, Level"];
    [self capture:@"Linked lamps"];
    [self tap:@"Turn lamp 2, Level"];
    [self button:@"Low"];
    [self capture:@"Three lights"];
    [self tap:@"Low"];
    [self tap:@"High"];
    [self tap:@"Level"];
    [self tap:@"Turn over"];
    [self tap:@"Read again"];
    [self tap:@"Turn over"];
    [self tap:@"Next stop"];
    [self tap:@"Replies"];
    [self tap:@"Turn over"];
    [self capture:@"First delivery"];
    [self tap:@"Back"];
    [self tap:@"Leave"];
    [self button:@"Take the night run"];
    [self.game terminate];
    [self.game launch];
    [self tap:@"Continue"];
    [self tap:@"Take the night run"];
    [self tap:@"Replies"];
    [self button:@"Next reply"];
    [self tap:@"Back"];
    [self tap:@"Leave"];
}
- (void)testCombatGuideAndSupplies {
    [self tap:@"Continue"];
    [self tap:@"Book"];
    [self tap:@"Pack"];
    [self tap:@"Ash bow"];
    [self tap:@"Moves"];
    [self verifyPanel];
    XCUIElement *caption = self.game.staticTexts[@"crown.Reading"];
    XCTAssertTrue([caption waitForExistenceWithTimeout:4]);
    XCTAssertTrue([caption.label hasPrefix:@"Draw, move"]);
    [self tap:@"Slow motion"];
    [self tap:@"Pause"];
    [self button:@"Play"];
    [self tap:@"Normal speed"];
    [self tap:@"Next"];
    XCTAssertTrue([caption.label hasPrefix:@"Kindle, move"]);
    [self tap:@"Previous"];
    [self tap:@"Replay"];
    XCUIElement *timeline = [self.game descendantsMatchingType:XCUIElementTypeAny][@"crown.Move timeline"].firstMatch;
    XCTAssertTrue([timeline waitForExistenceWithTimeout:6]);
    XCTAssertGreaterThanOrEqual(timeline.frame.size.height,43.9);
    [[timeline coordinateWithNormalizedOffset:CGVectorMake(.11,.6)]
        pressForDuration:.08 thenDragToCoordinate:[timeline coordinateWithNormalizedOffset:CGVectorMake(.29,.6)]];
    [self button:@"Play"];
    NSInteger stop = [timeline.value intValue];
    XCTAssertGreaterThan(stop,15);
    XCTAssertLessThan(stop,40);
    [self capture:@"Draw timing"];
    [[self.game coordinateWithNormalizedOffset:CGVectorMake(.55,.43)]
        pressForDuration:.08 thenDragToCoordinate:[self.game coordinateWithNormalizedOffset:CGVectorMake(.34,.45)]];
    XCTAssertEqual([timeline.value intValue],stop);
    [self capture:@"Draw angle"];
    [self tap:@"Play"];
    [self tap:@"Back"];
    [self tap:@"Supplies"];
    [self verifyPanel];
    [self tap:@"Honey cordial"];
    [self capture:@"Supplies"];
    [self tap:@"Set quick item"];
    XCTAssertTrue([caption.label containsString:@"Gear"]);
    [self tap:@"Sun tea"];
    [self tap:@"Set quick item"];
    XCUIElement *trout = [self button:@"Trout supper"];
    [[trout coordinateWithNormalizedOffset:CGVectorMake(.52,.74)]
        pressForDuration:.075 thenDragToCoordinate:[trout coordinateWithNormalizedOffset:CGVectorMake(.52,-2.1)]];
    [self tap:@"Sky glass"];
    XCTAssertTrue([caption.label hasPrefix:@"Sky glass."]);
    [self capture:@"Supply storage"];
    [self tap:@"Pack"];
    [self tap:@"Money"];
    [self verifyPanel];
    [self tap:@"An inn for sale"];
    [self capture:@"Buying the inn"];
    [self tap:@"Repairs"];
    [self verifyPanel];
    [self tap:@"The stable"];
    XCTAssertTrue([caption.label containsString:@"Mend the stable"]);
    [self capture:@"Repair estimate"];
    [self tap:@"Back"];
    [self tap:@"Back"];
    [self button:@"Moves"];
    // Preserve the one-page returns above and exercise the separate
    // exit to the field with a paused lesson and a repair quote open.
    for (NSString *section in @[@"Moves", @"Supplies", @"Money"]) {
        if (![section isEqualToString:@"Moves"]) {
            [self tap:@"Book"];
            [self tap:@"Pack"];
        }
        [self tap:section];
        if ([section isEqualToString:@"Moves"]) {
            [self tap:@"Pause"];
            [self button:@"Play"];
        } else if ([section isEqualToString:@"Money"]) {
            [self tap:@"An inn for sale"];
            [self tap:@"Repairs"];
            [self tap:@"The stable"];
        }
        [self tap:@"Resume game"];
        [self button:@"Room"];
    }
}
- (void)testScoutJournalAndNotices {
    [self button:@"Slot 3, Scout"];
    [self capture:@"Scout title"];
    [self tap:@"Continue"];
    [self button:@"Room"];
    [self checkPlayControls];
    [self capture:@"Hillside cottage"];
    [self tap:@"Book"];
    [self verifyPanel];
    [self capture:@"Book"];
    [self tap:@"Read a hint"];
    [self tap:@"Hide hint"];
    [self tap:@"Pack"];
    [self verifyPanel];
    [self tap:@"Ash bow"];
    [self capture:@"Ash bow"];
    [self tap:@"Equip"];
    [self tap:@"Skills"];
    [self verifyPanel];
    [self tap:@"Magic"];
    [self capture:@"Skills"];
    [self tap:@"Outfits"];
    [self verifyPanel];
    [self tap:@"Feather Guard"];
    [self capture:@"Outfit preview"];
    XCUICoordinate *rack = [self.game coordinateWithNormalizedOffset:CGVectorMake(.65,.53)];
    [rack pressForDuration:.08 thenDragToCoordinate:
          [self.game coordinateWithNormalizedOffset:CGVectorMake(.65,.18)]];
    [self capture:@"Outfits after drag"];
    XCUIElement *lid = self.game.buttons[@"crown.Pretty things"];
    for (int i=0; i<9 && !lid.exists; ++i) {
        [rack pressForDuration:.08 thenDragToCoordinate:
              [self.game coordinateWithNormalizedOffset:CGVectorMake(.65,.13)]];
    }
    [self tap:@"Pretty things"];
    [self tap:@"Open"];
    [self verifyPanel];
    [self tap:@"Red bow"];
    [self tap:@"Daisy crown"];
    [self capture:@"Daisy crown"];
    [self tap:@"Full view"];
    [self tap:@"Turn"];
    [self tap:@"Where to buy"];
    [self capture:@"Daisy turn"];
    [self tap:@"Back"];
    [self tap:@"Friends"];
    [self tap:@"Cinder"];
    [self verifyPanel];
    [self capture:@"Companions"];
    XCUIElement *cinder=[self button:@"Cinder"];
    XCUICoordinate *pet=[cinder coordinateWithNormalizedOffset:CGVectorMake(.5,3.1)];
    XCUICoordinate *side=[pet coordinateWithOffset:CGVectorMake(cinder.frame.size.width*1.2,0)];
    [pet pressForDuration:.15 thenDragToCoordinate:side];
    [self verifyPanel];
    [self capture:@"Turn Cinder"];
    [self tap:@"Nickname"];
    [self verifyPanel];
    [self tap:@"F"];
    [self tap:@"E"];
    [self tap:@"N"];
    [self tap:@"Keep"];
    [self button:@"Fen"];
    [self tap:@"Notes"];
    [self verifyPanel];
    [self capture:@"Companion notes"];
    [self tap:@"Back"];
    [self tap:@"Quilt"];
    [self verifyPanel];
    [self capture:@"Quilt"];
    [self tap:@"Read stories"];
    [self verifyPanel];
    [self tap:@"Vico"];
    [self tap:@"First morning"];
    XCUIElement *story = self.game.staticTexts[@"crown.Reading"];
    XCTAssertTrue([story.label hasPrefix:@"Vico. First morning."]);
    [self capture:@"Quilt stories"];
    [self tap:@"Previous voice"];
    [self tap:@"Long night"];
    XCTAssertTrue([story.label hasPrefix:@"Pip. Long night."]);
    [self tap:@"Back"];
    [self tap:@"Close"];
    [self tap:@"Pause"];
    [self verifyPanel];
    [self capture:@"Pause menu"];
    [self tap:@"Settings"];
    [self button:@"Master volume"];
    [self verifyPanel];
    [self capture:@"Game settings"];
    for (int i=0; i<3 && !self.game.buttons[@"crown.Running"].exists; ++i) {
        XCUICoordinate *bottom = [self.game coordinateWithNormalizedOffset:CGVectorMake(.33,.83)];
        [bottom pressForDuration:.08 thenDragToCoordinate:
            [self.game coordinateWithNormalizedOffset:CGVectorMake(.33,.22)]];
    }
    [self button:@"Running"];
    [self capture:@"Scrolled settings"];
    [self tap:@"Save and back"];
    [self tap:@"Quests"];
    XCUIElement *notices = [self.game.buttons matchingPredicate:
                            [NSPredicate predicateWithFormat:@"label BEGINSWITH %@",@"Notices"]].firstMatch;
    XCTAssertTrue([notices waitForExistenceWithTimeout:4]);
    [self verifyPanel];
    [self capture:@"Quest filters"];
    [notices tap];
    XCUIElement *reading = self.game.staticTexts[@"crown.Reading"];
    XCTAssertTrue([reading waitForExistenceWithTimeout:4]);
    XCTAssertGreaterThan(reading.label.length,25u);
    [self verifyPanel];
    [self tap:@"Work"];
    [self verifyPanel];
    [self tap:@"Hinges for Gannet Farm"];
    XCTAssertTrue([reading.label hasPrefix:@"Hinges for Gannet Farm"]);
    [self tap:@"A pot of blue"];
    XCTAssertTrue([reading.label hasPrefix:@"A pot of blue"]);
    [self button:@"Accept + follow"];
    [self capture:@"Work"];
    [self tap:@"Accept + follow"];
    [self button:@"Give back"];
    [self capture:@"Accepted job"];
    [self tap:@"Give back"];
    [self tap:@"Keep job"];
    [self button:@"Give back"];
    XCTAssertFalse(self.game.buttons[@"crown.Yes, give it back"].exists);
    [self tap:@"Give back"];
    [self tap:@"Yes, give it back"];
    [self button:@"Accept + follow"];
    [self tap:@"Notices"];
    [self button:@"Follow + map"];
    NSString *prior = reading.label;
    XCUICoordinate *start = [self.game coordinateWithNormalizedOffset:CGVectorMake(.33,.63)];
    [start pressForDuration:.08 thenDragToCoordinate:[self.game coordinateWithNormalizedOffset:CGVectorMake(.33,.22)]];
    XCTAssertNotEqualObjects(prior,reading.label);
    [self button:@"Follow + map"];
    if ([reading.label hasPrefix:@"Members wanted"]) {
        XCTAssertTrue([reading.label containsString:@"- B"]);
    }
    [self capture:@"Notices after drag"];
}
- (void)verifySite:(NSString *)name {
    XCUIElement *choice = [self button:name];
    CGRect frame = choice.frame;
    XCTAssertGreaterThanOrEqual(frame.size.height,43.9);
    for (XCUIElement *other in self.game.buttons.allElementsBoundByIndex) {
        if (![other.identifier hasPrefix:@"crown."] || [other.identifier isEqualToString:choice.identifier])
            continue;
        XCTAssertFalse(CGRectIntersectsRect(frame,other.frame),@"%@ overlaps %@",name,other.label);
    }
}
- (void)openLayout {
    [self tap:@"Pause"];
    [self tap:@"Touch controls"];
    [self tap:@"Arrange controls"];
    [self button:@"Adjust Stick"];
}
- (void)assertPlace:(NSString *)name at:(CGRect)box {
    CGRect now=[self button:name].frame;
    XCTAssertEqualWithAccuracy(CGRectGetMidX(now),CGRectGetMidX(box),1.2,@"%@ horizontal",name);
    XCTAssertEqualWithAccuracy(CGRectGetMidY(now),CGRectGetMidY(box),1.2,@"%@ vertical",name);
    XCTAssertEqualWithAccuracy(now.size.width,box.size.width,1.2,@"%@ width",name);
}
- (void)dragControl:(NSString *)name to:(XCUICoordinate *)point {
    XCUICoordinate *x=[[self button:name] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    [x pressForDuration:.12 thenDragToCoordinate:point withVelocity:346 thenHoldForDuration:.12];
}
- (void)testThumbLayout {
    [self tap:@"Continue"];
    [self tap:@"Pause"];
    [self tap:@"Touch controls"];
    // An interrupted run may have left this test device quiet.
    if (![self.game.buttons[@"crown.Haptics off"] waitForExistenceWithTimeout:.35])
        [self tap:@"Haptics on"];
    [self button:@"Haptics off"];
    [self capture:@"Touch feedback off"];
    [self tap:@"Arrange controls"];
    [self button:@"Adjust Stick"];
    [self tap:@"Reset"];
    [self capture:@"Arrange controls"];
    CGRect jump=[self button:@"Adjust Jump"].frame, roll=[self button:@"Adjust Dodge"].frame;
    CGRect center=[self button:@"Adjust Attack"].frame;
    XCUICoordinate *toJump=[[self button:@"Adjust Jump"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    [self dragControl:@"Adjust Dodge" to:toJump];
    [self assertPlace:@"Adjust Jump" at:roll];
    [self assertPlace:@"Adjust Dodge" at:jump];
    [self tap:@"Undo"];
    [self assertPlace:@"Adjust Jump" at:jump];
    [self dragControl:@"Adjust Dodge" to:toJump];
    // Invalid drops over the top bar must return to the last good position.
    [self dragControl:@"Adjust Jump" to:[self.game coordinateWithNormalizedOffset:CGVectorMake(.5,.07)]];
    [self assertPlace:@"Adjust Jump" at:roll];
    [self dragControl:@"Adjust Stick" to:[self.game coordinateWithNormalizedOffset:CGVectorMake(.445,.56)]];
    CGRect stick=[self button:@"Adjust Stick"].frame;
    XCTAssertEqualWithAccuracy(CGRectGetMidX(stick),self.game.frame.size.width*.445,4);
    [self tap:@"Adjust Attack"];
    [self tap:@"Smaller"];
    CGRect sized=[self button:@"Adjust Attack"].frame;
    XCTAssertEqualWithAccuracy(sized.size.width,center.size.width-4,1);
    [self tap:@"Visibility"];
    XCTAssertEqualObjects([self button:@"Visibility"].value,@"80%");
    [self tap:@"Button names"];
    XCTAssertEqualObjects([self button:@"Button names"].value,@"Hidden");
    [self capture:@"Adjusted controls"];
    [self tap:@"Done"];
    [self tap:@"Back"];
    [self tap:@"Resume"];
    [self assertPlace:@"Room" at:sized];
    [self assertPlace:@"Jump" at:roll];
    [self assertPlace:@"Dodge" at:jump];
    [self.game terminate];
    [self.game launch];
    [self tap:@"Continue"];
    [self assertPlace:@"Jump" at:roll];
    [self tap:@"Pause"];
    [self tap:@"Touch controls"];
    [self tap:@"Haptics off"];
    [self button:@"Haptics on"];
    [self tap:@"Arrange controls"];
    [self button:@"Adjust Stick"];
    [self assertPlace:@"Adjust Stick" at:stick];
    XCTAssertEqualObjects([self button:@"Visibility"].value,@"80%");
    XCTAssertEqualObjects([self button:@"Button names"].value,@"Hidden");
    [self tap:@"Reset"];
    XCTAssertEqualObjects([self button:@"Button names"].value,@"Shown");
    [self tap:@"Cancel"];
    [self tap:@"Arrange controls"];
    [self assertPlace:@"Adjust Jump" at:roll];
    XCTAssertEqualObjects([self button:@"Button names"].value,@"Hidden");
    [self tap:@"Reset"];
    [self tap:@"Done"];
    [self tap:@"Back"];
    [self tap:@"Resume"];
    [self assertPlace:@"Jump" at:jump];
    [self assertPlace:@"Room" at:center];
}
- (void)rollFromDraw:(BOOL)right {
    XCUICoordinate *draw=[[self button:@"Draw"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    XCUIElement *dodge=[self button:@"Dodge"];
    XCUICoordinate *end=[dodge coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    [draw pressForDuration:.91 thenDragToCoordinate:end withVelocity:420 thenHoldForDuration:.49];
    [self capture:right ? @"Right stick bow roll" : @"Bow roll"];
    NSPredicate *done=[NSPredicate predicateWithFormat:@"value != 'Active'"];
    [self expectationForPredicate:done evaluatedWithObject:dodge handler:nil];
    [self waitForExpectationsWithTimeout:4 handler:nil];
}

- (void)testSwitchedSides {
    [self tap:@"Continue"];
    [self openLayout];
    [self tap:@"Reset"];
    CGRect first=[self button:@"Adjust Stick"].frame;
    [self tap:@"Switch sides"];
    CGRect stick=[self button:@"Adjust Stick"].frame, attack=[self button:@"Adjust Attack"].frame;
    CGFloat center=CGRectGetMidX(self.game.frame);
    XCTAssertTrue(CGRectGetMidX(first)<center && CGRectGetMidX(stick)>center);
    XCTAssertLessThan(CGRectGetMidX(attack),center);
    [self verifyPanel];
    [self capture:@"Right stick arrangement"];
    [self tap:@"Undo"];
    [self assertPlace:@"Adjust Stick" at:first];
    [self tap:@"Button names"];
    [self tap:@"Switch sides"];
    [self tap:@"Done"];
    [self tap:@"Back"];
    [self tap:@"Resume"];
    [self assertPlace:@"Room" at:attack];
    [self.game terminate];
    [self.game launch];
    [self tap:@"Continue"];
    [self assertPlace:@"Room" at:attack];
    [self checkPlayControls];
    [self capture:@"Right stick at home"];
    XCUICoordinate *start=[self.game coordinateWithNormalizedOffset:CGVectorMake(.66,.45)];
    XCUICoordinate *back=[self.game coordinateWithNormalizedOffset:CGVectorMake(.66,.78)];
    [start pressForDuration:.08 thenDragToCoordinate:back withVelocity:XCUIGestureVelocitySlow
           thenHoldForDuration:1.8];
    [self verifySite:@"Back to Brindlewick"];
    [self tap:@"Back to Brindlewick"];
    [self assertPlace:@"Attack" at:attack];
    [self tap:@"Gear"];
    [self checkPlayControls];
    [self verifySite:@"Hillside cottage"];
    XCTAssertGreaterThan(CGRectGetMidX([self button:@"Sword"].frame),CGRectGetMidX([self button:@"Bow"].frame));
    [self checkGearReach:YES];
    [self capture:@"Right stick equipment"];
    CGRect sword=[self button:@"Sword"].frame;
    [self tap:@"Staff"];
    [self expectWeapon:@"Spark staff"];
    XCUIElement *menu=[self button:@"Gear"];
    CGRect origin=menu.frame;
    XCUICoordinate *switcher=[menu coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    XCUICoordinate *blade=[switcher coordinateWithOffset:
        CGVectorMake(CGRectGetMidX(sword)-CGRectGetMidX(origin),CGRectGetMidY(sword)-CGRectGetMidY(origin))];
    [switcher pressForDuration:.04 thenDragToCoordinate:blade withVelocity:660 thenHoldForDuration:0];
    [self expectWeapon:@"Sunsteel"];
    [self rollFromDraw:YES];
    XCUICoordinate *bow=[[self button:@"Draw"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    [bow pressForDuration:.42 thenDragToCoordinate:[bow coordinateWithOffset:CGVectorMake(133,-28)]
         withVelocity:233 thenHoldForDuration:1.55];
    [self capture:@"Right stick bow"];
    XCUICoordinate *look=[self.game coordinateWithNormalizedOffset:CGVectorMake(.36,.52)];
    [look pressForDuration:.10 thenDragToCoordinate:[look coordinateWithOffset:CGVectorMake(95,0)]
          withVelocity:344 thenHoldForDuration:.22];
    [self verifySteering:YES];
    [self openLayout];
    [self assertPlace:@"Adjust Stick" at:stick];
    [self tap:@"Reset"];
    [self tap:@"Done"];
    [self tap:@"Back"];
    [self tap:@"Resume"];
    XCTAssertGreaterThan(CGRectGetMidX([self button:@"Attack"].frame),center);
}
- (void)testTravelOrientation {
    [self tap:@"Continue"];
    [self button:@"Room"];
    [self checkPlayControls];
    [self capture:@"Cottage left"];
    XCUIDevice.sharedDevice.orientation=UIDeviceOrientationLandscapeRight;
    [self button:@"Room"];
    [self checkPlayControls];
    [self capture:@"Cottage right"];
    [self tap:@"Gear"];
    [self button:@"Staff"];
    [self checkPlayControls];
    [self capture:@"Gear right"];
    [self tap:@"Hide"];
    [self tap:@"Pause"];
    [self tap:@"Resume"];
    [self button:@"Room"];
}

- (XCUIElement *)movementStick {
    XCUIElement *stick=[self.game descendantsMatchingType:XCUIElementTypeAny][@"crown.Movement"].firstMatch;
    XCTAssertTrue([stick waitForExistenceWithTimeout:5]);
    return stick;
}
- (void)testTravelShortcuts {
    [self tap:@"Continue"];
    for (int right=0;right<2;right++) {
        [self openLayout];
        [self tap:@"Reset"];
        if (right) [self tap:@"Switch sides"];
        [self tap:@"Done"];
        [self tap:@"Back"];
        [self tap:@"Resume"];
        XCUIElement *stick=[self movementStick];
        XCTAssertEqual(CGRectGetMidX(stick.frame)>CGRectGetMidX(self.game.frame),right);
        CGRect guide=[self button:@"Guide"].frame, map=[self button:@"Map"].frame;
        CGRect book=[self button:@"Book"].frame;
        if (fabs(self.game.frame.size.width-678)<1 && fabs(self.game.frame.size.height-466)<1) {
            XCTAssertEqualWithAccuracy(CGRectGetMidX(guide),CGRectGetMidX(map),1);
            XCTAssertEqualWithAccuracy(CGRectGetMidX(map),CGRectGetMidX(book),1);
            XCTAssertGreaterThan(CGRectGetMinY(map)-CGRectGetMaxY(guide),5);
            XCTAssertGreaterThan(CGRectGetMinY(book)-CGRectGetMaxY(map),5);
            XCTAssertGreaterThan(CGRectGetMinY(stick.frame)-CGRectGetMaxY(book),27);
        }
        [self capture:right ? @"Cottage shortcuts right" : @"Cottage shortcuts left"];
        for (NSString *name in @[@"Guide",@"Map",@"Book"]) {
            XCUICoordinate *from=[[self button:name] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
            XCUICoordinate *to=[stick coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
            [from pressForDuration:.20 thenDragToCoordinate:to withVelocity:425 thenHoldForDuration:.12];
            [self button:@"Room"];
        }
        [self tap:@"Guide"];
        [self button:@"What next?"];
        [self tap:@"Back"];
        [self tap:@"Map"];
        [self tap:@"Journal"];
        [self tap:@"Close"];
        [self tap:@"Book"];
        [self button:@"Pack"];
        [self tap:@"Close"];
        [self button:@"Room"];
    }
    // Scout cases share one preference domain.
    [self openLayout];
    [self tap:@"Reset"];
    [self tap:@"Done"];
}
- (void)verifySteering:(BOOL)right {
    XCUIElement *stick=[self movementStick];
    CGFloat middle=CGRectGetMidX(self.game.frame);
    XCTAssertEqual(CGRectGetMidX(stick.frame)>middle,right);
    for (NSString *item in @[@"Run",@"Guard",@"Attack",@"Jump",@"Dodge"]) {
        CGRect frame=[self button:item].frame;
        XCTAssertEqual(CGRectGetMidX(frame)<middle,right,@"%@ shares the steering side",item);
        XCTAssertGreaterThanOrEqual(CGRectGetWidth(frame),43.9);
    }
    // Exercise both speeds on the actual resting stick, with no other
    // contact. The trace checks the resulting gait and release.
    CGFloat radius=stick.frame.size.width*.5;
    XCUICoordinate *base=[stick coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    [base pressForDuration:.08 thenDragToCoordinate:[base coordinateWithOffset:CGVectorMake(0,-radius)]
         withVelocity:356 thenHoldForDuration:.55];
    [base pressForDuration:.12 thenDragToCoordinate:[base coordinateWithOffset:CGVectorMake(0,-1.74*radius)]
         withVelocity:520 thenHoldForDuration:.80];
    [self capture:right ? @"Right stick travel" : @"Stick travel"];
}
- (void)holdCourse:(CGFloat)side forward:(CGFloat)forward duration:(NSTimeInterval)duration {
    XCUIElement *stick=[self movementStick];
    CGFloat radius=stick.frame.size.width*.5;
    XCUICoordinate *start=[stick coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    XCUICoordinate *end=[start coordinateWithOffset:CGVectorMake(radius*side,-radius*forward)];
    [start pressForDuration:.06 thenDragToCoordinate:end withVelocity:485 thenHoldForDuration:duration];
}
- (void)lookInPlace:(CGFloat)x down:(CGFloat)y {
    XCUIElement *stick=[self movementStick];
    CGFloat r=stick.frame.size.width*.5;
    XCUICoordinate *start=[stick coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    [start pressForDuration:.62 thenDragToCoordinate:[start coordinateWithOffset:CGVectorMake(r*x,r*y)]
           withVelocity:365 thenHoldForDuration:.47];
}
- (void)testOneThumbCamera {
    [self tap:@"Continue"];
    [self tap:@"Pause"];
    [self tap:@"Touch controls"];
    if (![self.game.buttons[@"crown.Free camera"] waitForExistenceWithTimeout:.4])
        [self tap:@"Camera follows"];
    [self button:@"Free camera"];
    [self tap:@"Back"];
    [self tap:@"Resume"];
    [self holdCourse:1 forward:0 duration:1.2];
    [self capture:@"Free camera sidestep"];
    [self lookInPlace:0 down:-.68];
    [self capture:@"One thumb looking up"];
    [self lookInPlace:0 down:.68];
    [self lookInPlace:.72 down:0];
    [self capture:@"One thumb surveying cottage"];
    [self tap:@"Pause"];
    [self tap:@"Resume"];
    [self.game terminate];
    [self.game launch];
    [self tap:@"Continue"];
    [self tap:@"Pause"];
    [self tap:@"Touch controls"];
    [self tap:@"Free camera"];
    [self button:@"Camera follows"];
    [self verifyPanel];
    [self capture:@"Camera follows"];
    [self tap:@"Back"];
    [self tap:@"Resume"];
    [self holdCourse:0 forward:-1 duration:1.8];
    [self verifySite:@"Back to Brindlewick"];
    [self tap:@"Back to Brindlewick"];
    [self button:@"Attack"];
    [self holdCourse:1 forward:0 duration:1.65];
    [self capture:@"One thumb right"];
    [self holdCourse:-1 forward:0 duration:1.65];
    [self capture:@"One thumb left"];
    [self holdCourse:.72 forward:.72 duration:1.6];
    [self holdCourse:0 forward:1.51 duration:1.2];
    [self capture:@"Sprinting after the turn"];
    [self button:@"Attack"];
    [self tap:@"Pause"];
    [self tap:@"Resume"];
}
- (void)walkOutAndBack:(BOOL)icons {
    [self button:@"Room"];
    [self holdCourse:0 forward:-1 duration:1.8];
    [self tap:@"Back to Brindlewick"];
    [self verifySite:@"Hillside cottage"];
    CGRect hand=[self button:@"Use"].frame;
    CGRect attack=[self button:@"Attack"].frame;
    [self capture:icons ? @"Hand at the door" : @"At the door"];
    [self holdCourse:0 forward:1 duration:.84];
    [self capture:icons ? @"Hand past the door" : @"Past the door"];
    [self assertPlace:@"Action" at:hand];
    XCTAssertEqualObjects([self button:@"Action"].label,@"Action");
    XCTAssertFalse(self.game.buttons[@"crown.Use"].exists);
    XCTAssertFalse(self.game.buttons[@"crown.Hillside cottage"].exists);
    [self assertPlace:@"Attack" at:attack];
    [self holdCourse:0 forward:-1 duration:.90];
    [self capture:icons ? @"Hand back in reach" : @"Back in reach"];
    [self assertPlace:@"Use" at:hand];
    XCTAssertEqualObjects([self button:@"Use"].label,@"Use");
    XCTAssertFalse(self.game.buttons[@"crown.Action"].exists);
    [self assertPlace:@"Attack" at:attack];
    [self verifySite:@"Hillside cottage"];
    [self tap:@"Use"];
    [self button:@"Room"];
}

- (void)testActionInReach {
    [self tap:@"Continue"];
    [self walkOutAndBack:NO];
}

- (void)testHandInReach {
    [self tap:@"Continue"];
    [self openLayout];
    [self tap:@"Reset"];
    [self tap:@"Switch sides"];
    [self tap:@"Button names"];
    XCTAssertEqualObjects([self button:@"Button names"].value,@"Hidden");
    [self tap:@"Done"];
    [self tap:@"Back"];
    [self tap:@"Resume"];
    XCTAssertGreaterThan(CGRectGetMidX([self movementStick].frame),CGRectGetMidX(self.game.frame));
    [self walkOutAndBack:YES];
    [self openLayout];
    [self tap:@"Reset"];
    [self tap:@"Done"];
    [self tap:@"Back"];
    [self tap:@"Resume"];
}

- (void)testWeaponsOutsideCottage {
    [self button:@"Slot 3, Scout"];
    [self tap:@"Continue"];
    [self button:@"Room"];
    XCUICoordinate *start = [self.game coordinateWithNormalizedOffset:CGVectorMake(.34,.45)];
    XCUICoordinate *back = [self.game coordinateWithNormalizedOffset:CGVectorMake(.34,.78)];
    [start pressForDuration:.08 thenDragToCoordinate:back withVelocity:XCUIGestureVelocitySlow
           thenHoldForDuration:1.8];
    [self verifySite:@"Back to Brindlewick"];
    [self capture:@"Cottage exit"];
    [self tap:@"Back to Brindlewick"];
    [self button:@"Attack"];
    [self weaponButton:@"Shoot"];
    [self button:@"Draw"];
    [self weaponButton:@"Cast"];
    [self checkPlayControls];
    [self tap:@"Gear"];
    [self button:@"Staff"];
    [self checkPlayControls];
    [self verifySite:@"Hillside cottage"];
    [self checkGearReach:NO];
    [self capture:@"Field equipment"];
    [self button:@"Shoot"];
    [self button:@"Cast"];
    CGRect primary=[self button:@"Attack"].frame;
    CGRect use=[self button:@"Use"].frame;
    CGFloat distance=hypot(CGRectGetMidX(use)-CGRectGetMidX(primary),CGRectGetMidY(use)-CGRectGetMidY(primary));
    XCTAssertLessThan(distance,1.75*use.size.width);
    XCTAssertGreaterThan(CGRectGetWidth(primary),1.45*use.size.width);
    // Every slot is stable and only the earned weapons should appear.
    XCUIElement *vitals = self.game.staticTexts[@"crown.Vitals"];
    NSArray<NSString *> *weapons = @[@"Sunsteel",@"Ash bow",@"Spark staff"];
    NSArray<NSString *> *slots = @[@"Sword",@"Bow",@"Staff"];
    CGRect blade=[self button:@"Sword"].frame, bowFrame=[self button:@"Bow"].frame;
    CGRect staff=[self button:@"Staff"].frame;
    for (int i = 0; i < 3; ++i) {
        [self assertPlace:@"Sword" at:blade];
        [self assertPlace:@"Bow" at:bowFrame];
        [self assertPlace:@"Staff" at:staff];
        XCTAssertFalse(self.game.buttons[@"crown.Maul"].exists);
        [self tap:slots[i]];
        [self expectWeapon:weapons[i]];
        [self assertPlace:@"Attack" at:primary];
        [self button:@"Draw"];
        if ([vitals.label containsString:@"Ash bow"]) {
            XCTAssertEqualObjects([self button:@"Attack"].label,@"Shoot");
            [self weaponButton:@"Shoot"];
            [self capture:@"Bow controls"];
        } else if ([vitals.label containsString:@"Spark staff"]) {
            [self weaponButton:@"Cast"];
            [self capture:@"Staff controls"];
        } else {
            [self button:@"Shoot"];
            [self button:@"Cast"];
            [self capture:@"Blade controls"];
        }
        [self tap:@"Gear"];
    }
    [self tap:@"Staff"];
    [self expectWeapon:@"Spark staff"];
    [[self button:@"Guard"] pressForDuration:.61];
    [self tap:@"Attack"];
    [[self weaponButton:@"Shoot"] pressForDuration:.84];
    [self capture:@"After shooting"];
    [[self weaponButton:@"Cast"] pressForDuration:.67];
    [self capture:@"After casting"];
    // Move directly off the Run button. The first finger stays in the
    // button's command even when the drag crosses an unrelated control.
    XCUICoordinate *run=[[self button:@"Run"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    [run pressForDuration:.09 thenDragToCoordinate:[run coordinateWithOffset:CGVectorMake(0,-96)]
          withVelocity:510 thenHoldForDuration:.70];
    XCUICoordinate *guard=[[self button:@"Guard"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    [guard pressForDuration:.11 thenDragToCoordinate:[guard coordinateWithOffset:CGVectorMake(88,-24)]
           withVelocity:490 thenHoldForDuration:.70];
    [self capture:@"After guarding"];
    [self rollFromDraw:NO];
    XCUICoordinate *bow=[[self button:@"Draw"] coordinateWithNormalizedOffset:CGVectorMake(.5,.5)];
    [bow pressForDuration:.42 thenDragToCoordinate:[bow coordinateWithOffset:CGVectorMake(-133,-28)]
         withVelocity:233 thenHoldForDuration:1.55];
    [self capture:@"Aimed release"];
    [self verifySteering:NO];
    [self tap:@"Dodge"];
    [self button:@"Pause"];
    [self checkPlayControls];
}
- (void)switchAwayAndBack {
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
    XCTAssertTrue([self.game waitForState:XCUIApplicationStateRunningForeground timeout:8]);
}
- (void)testAudioTransitions {
    [self tap:@"Continue"];
    [self button:@"Room"];
    // Transition with the game running and with its pause panel open.
    for (int i=0;i<6;++i) {
        [self switchAwayAndBack];
        [self tap:i%2 ? @"Resume" : @"Pause"];
        [self button:i%2 ? @"Room" : @"Resume"];
    }
    [self tap:@"Pause"];
    [self tap:@"Resume"];
    [self button:@"Room"];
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
    [self checkPlayControls];
    [self capture:@"Camera and gear"];
    [self tap:@"Hide"];
    [self switchAwayAndBack];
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
    [self verifyPanel];
    [self tap:@"Erase"];
    [self verifyPanelWithChoices:2];
    [self tap:@"Hold to erase"];
    [[self button:@"Hold to erase"] pressForDuration:.35];
    [self button:@"Keep this traveler"];
    [self capture:@"Hold confirmation"];
    [[self button:@"Hold to erase"] pressForDuration:2.45];
    [self button:@"Slot 2, Restore"];
    [self tap:@"Restore"];
    [self verifyPanelWithChoices:3];
    [self capture:@"Recovery"];
    [self tap:@"Bring them back"];
    [self button:@"Slot 2, Rio"];
    [self button:@"Slot 3, Scout"];
}
// Optional sustained run inside the same real journey. Exercise the
// landscape from opposite headings, spend time on each view and keep
// checking that the controls and foreground scene still respond.
- (void)exerciseVillageFor:(NSTimeInterval)seconds {
    NSProcessInfo *process = NSProcessInfo.processInfo;
    NSTimeInterval until = process.systemUptime + seconds;
    XCUICoordinate *near = [self.game coordinateWithNormalizedOffset:CGVectorMake(.61,.48)];
    XCUICoordinate *far = [self.game coordinateWithNormalizedOffset:CGVectorMake(.80,.49)];
    int cycle = 0;
    while (process.systemUptime < until) {
        @autoreleasepool {
            XCUICoordinate *from = cycle%2 ? far : near;
            XCUICoordinate *to = cycle%2 ? near : far;
            [from pressForDuration:.08 thenDragToCoordinate:to
                      withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:4];
            XCTAssertEqual(self.game.state, XCUIApplicationStateRunningForeground);
            if (cycle%4 == 0) [self tap:@"Jump"];
            if (cycle%12 == 0) [self capture:[NSString stringWithFormat:@"Village view %d",cycle]];
            ++cycle;
        }
    }
    [self button:@"Pause"];
    [self capture:@"End of village session"];
}
- (void)askByTheBell {
    [self tap:@"Continue"];
    [self button:@"Map"];
    // The starting lane runs straight north from the village entrance.
    XCUICoordinate *start=[self.game coordinateWithNormalizedOffset:CGVectorMake(.33,.58)];
    // Stay at a normal walk on the floating stick, including on tablets.
    CGFloat travel=.525*[self movementStick].frame.size.width;
    XCUICoordinate *road=[start coordinateWithOffset:CGVectorMake(0,-travel)];
    [start pressForDuration:.06 thenDragToCoordinate:road withVelocity:650 thenHoldForDuration:5.42];
    [self checkMessages:@"Exploration"];
    [self capture:@"Approach to the bell"];
    [self tap:@"Orrin  /  Bellkeeper"];
    [self verifyPanel];
    XCUIElement *reading=self.game.staticTexts[@"crown.Reading"];
    XCTAssertTrue([reading waitForExistenceWithTimeout:5]);
    XCTAssertTrue([reading.label containsString:@"Orrin"]);
    XCTAssertTrue([reading.label containsString:@"clapper"]);
    [self capture:@"Orrin at the bell"];
    [self tap:@"Questions"];
    [self verifyPanel];
    [self capture:@"Orrin questions"];
    NSPredicate *question=[NSPredicate predicateWithFormat:@"identifier BEGINSWITH 'crown.' AND label ENDSWITH '?'"];
    XCUIElement *first=[self.game.buttons matchingPredicate:question].firstMatch;
    XCTAssertTrue([first waitForExistenceWithTimeout:4]);
    [first tap];
    [self button:@"Questions"];
    [self capture:@"Orrin answers"];
    [self tap:@"Stories"];
    [self verifyPanel];
    [self tap:@"What do you miss about the dark?"];
    [self button:@"Ask again"];
    [self capture:@"A memory of dark"];
    [self tap:@"Ask again"];
    [self tap:@"What did you see at sunrise?"];
    [self tap:@"Stitch this"];
    XCTAssertTrue([reading.label containsString:@"Stitched"]);
    [self capture:@"First morning"];
    [self tap:@"Leave"];
    [self button:@"Map"];
}
- (void)testFreshJourneyAndMap {
    [self verifyPanel];
    [self tap:@"Slot 1, New journey"];
    [self verifyPanel];
    [self tap:@"Style"];
    [self tap:@"Zoom"];
    [self capture:@"Face and clothing"];
    XCUICoordinate *face = [self.game coordinateWithNormalizedOffset:CGVectorMake(.32,.47)];
    XCUICoordinate *edge = [self.game coordinateWithNormalizedOffset:CGVectorMake(.22,.47)];
    [face pressForDuration:.05 thenDragToCoordinate:edge];
    [self capture:@"Turn by touch"];
    [edge pressForDuration:.05 thenDragToCoordinate:face];
    [self tap:@"Turn"];
    [self tap:@"Turn"];
    [self tap:@"Full view"];
    [self tap:@"Previous Style"];
    [self tap:@"Details"];
    [self verifyPanel];
    [self tap:@"Cloak sign"];
    [self capture:@"Cloak sign"];
    [self tap:@"Previous Cloak sign"];
    [self tap:@"Style"];
    [self tap:@"Name"];
    [self verifyPanel];
    [self capture:@"Traveler name"];
    [self tap:@"D"];
    [self tap:@"U"];
    [self tap:@"O"];
    [self tap:@"Keep"];
    [self capture:@"New traveler"];
    [self tap:@"Begin"];
    [self button:@"Map"];
    [self checkMessages:@"Brindlewick"];
    [self checkPlayControls];
    [self capture:@"Brindlewick"];
    NSTimeInterval session = [NSProcessInfo.processInfo.environment[@"DF_SESSION_SECONDS"] doubleValue];
    if (session > 0) [self exerciseVillageFor:session];
    [self tap:@"Map"];
    [self verifyPanel];
    [self capture:@"Village"];
    [self tap:@"World"];
    [self verifyPanel];
    XCUIElement *place = self.game.staticTexts[@"crown.Reading"];
    XCTAssertTrue([place waitForExistenceWithTimeout:5]);
    XCTAssertTrue([place.label hasPrefix:@"Hearthvale"]);
    [self capture:@"The world"];
    [self tap:@"Places"];
    [self verifyPanelWithChoices:4];
    [self capture:@"World places"];
    [self tap:@"Windmere"];
    XCTAssertTrue([place.label hasPrefix:@"Windmere"]);
    [self button:@"Pin area"];
    [self tap:@"Previous place"];
    XCTAssertTrue([place.label hasPrefix:@"Hearthvale"]);
    [self tap:@"Closer"];
    [self verifyPanel];
    [self capture:@"Closer"];
    [self tap:@"Stops"];
    [self verifyPanel];
    [self capture:@"Local stops"];
    [self tap:@"Overview"];
    [self tap:@"World"];
    [self tap:@"Next place"];
    XCTAssertTrue([place.label hasPrefix:@"Windmere"]);
    [self tap:@"Back"];
    [self tap:@"People"];
    [self verifyPanel];
    XCUIElement *focus = self.game.staticTexts[@"crown.Reading"];
    XCTAssertTrue([focus waitForExistenceWithTimeout:5]);
    NSString *person = focus.label;
    [[self.game coordinateWithNormalizedOffset:CGVectorMake(.48,.68)]
        pressForDuration:.09 thenDragToCoordinate:
        [self.game coordinateWithNormalizedOffset:CGVectorMake(.48,.24)]];
    XCTAssertNotEqualObjects(person,focus.label);
    [self capture:@"People"];
    [self tap:@"Map"];
    [self tap:@"Places"];
    [self verifyPanel];
    [self tap:@"Road signs"];
    [self tap:@"Look closer"];
    [self verifyPanel];
    [self tap:@"Nearest"];
    [self button:@"Follow + map"];
    [self capture:@"Places"];
    [self tap:@"Back"];
    [self tap:@"Regions"];
    [self verifyPanel];
    [self tap:@"Next sheet"];
    [self capture:@"Next sheet"];
    [self tap:@"Previous sheet"];
    [self capture:@"Regions"];
    [self tap:@"Waypoints"];
    [self verifyPanel];
    XCUIElement *chart = self.game.staticTexts[@"crown.Chart"];
    XCTAssertTrue([chart waitForExistenceWithTimeout:5]);
    NSString *initialScale = chart.label;
    [self capture:@"Waypoints"];
    [self tap:@"Trace route"];
    XCUIElement *track = [self.game descendantsMatchingType:XCUIElementTypeAny][@"crown.Route progress"].firstMatch;
    XCTAssertTrue([track waitForExistenceWithTimeout:6]);
    XCTAssertEqualObjects(track.value,@"0%");
    XCTAssertGreaterThanOrEqual(track.frame.size.height,43.9);
    [self verifyPanel];
    [[track coordinateWithNormalizedOffset:CGVectorMake(.1,.5)]
        pressForDuration:.08 thenDragToCoordinate:[track coordinateWithNormalizedOffset:CGVectorMake(.64,.5)]];
    XCTAssertGreaterThan([track.value intValue],40);
    XCTAssertLessThan([track.value intValue],90);
    [self capture:@"Route inspection"];
    [self tap:@"Previous"];
    [self tap:@"End"];
    XCTAssertEqualObjects(track.value,@"100%");
    [self tap:@"Start"];
    XCTAssertEqualObjects(track.value,@"0%");
    [self tap:@"Next"];
    [self tap:@"Back to map"];
    [self button:@"Find me"];
    XCTAssertEqualObjects(chart.label,initialScale);
    XCUIElement *detail = self.game.staticTexts[@"crown.Reading"];
    NSString *start = detail.label;
    XCUICoordinate *cursor = [chart coordinateWithNormalizedOffset:CGVectorMake(.43,.51)];
    [cursor pressForDuration:.08 thenDragToCoordinate:[chart coordinateWithNormalizedOffset:CGVectorMake(.82,.39)]];
    XCTAssertNotEqualObjects(start,detail.label);
    [chart pinchWithScale:1.55 velocity:1.5];
    XCTAssertNotEqualObjects(initialScale,chart.label);
    [self tap:@"Zoom -"];
    [self tap:@"Zoom +"];
    [self capture:@"Waypoint after drag"];
    [self tap:@"Find me"];
    [self tap:@"Zoom +"];
    [self tap:@"Zoom +"];
    [self capture:@"Brindlewick close"];
    [self tap:@"Place a flag"];
    [self tap:@"Blue shell"];
    [self verifyPanel];
    [self capture:@"Flag choice"];
    [self tap:@"Save and follow"];
    [self tap:@"Map"];
    [self tap:@"Waypoints"];
    [self tap:@"My flags"];
    [self tap:@"Blue shell"];
    [self tap:@"Remove flag"];
    [self verifyPanel];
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
    if (!session) [self askByTheBell];
}
@end
