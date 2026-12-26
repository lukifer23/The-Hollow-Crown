"""Compare the optimized FIELD draw with complete GLES2 submission on the same host."""
from pathlib import Path
import sys

from PIL import ImageChops
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from fresh import fresh
from tour import capture

fresh("build/crown", "build/fullview")

# With "2 4", only the second quarter of the routes, so that several can run at once.
part, parts = map(int, sys.argv[1:3]) if len(sys.argv) > 2 else (0, 1)
turn = 0

def compare(route, names):
    global turn
    turn += 1
    if turn % parts != part % parts:
        return
    route_args = dict(route=f"build/{route}.txt", index=f"build/{route}-points.txt")
    visible = capture(names, **route_args)
    reference = capture(names, binary="build/fullview", **route_args)
    for name, image in visible.items():
        difference = ImageChops.difference(image, reference[name])
        assert not difference.getbbox(), (name, difference.getbbox())
    print(f"PASS {route} matches full geometry in {len(visible)} frames")

compare("longroad", ())
compare("crossing", "fastCross hartJump spur readyToDrop falling lowDive backFromDive".split())
compare("ridge", "ledge lookDown overTower overBridge overRoofs southward landfall".split())
compare("wedding", "mallow southBend wingMap treeArrive sixSprigs livingBeech tellJory".split())
compare("pasture", ("fieldFork barnLane firstEwe twoBells allAtGannet turnout breakfast "
                   "barleyBarn theClover hillView foldFlags roseWool brushedAtDawn turnoutReload").split())
compare("bellcut", ("secondSheet saltSpool twinMasts winch edgeLook heights singing moonGate keyGold "
                    "upstream silentBed lampWall threePanes wickwood northTurn southHawk laneSouth "
                    "tealTowers gateRoad runner amberTrail lintel homeSails homeBell").split())
compare("hedges", "takeRail aboveRail roseRail reachRail clearRail woodGate bootsRail".split())
compare("flags","followRed lastStreet redArrival findBell lastTurn welcomeBell".split())
compare("kettle", "kettleBank shellEyes borrowers hotClay clay fired newTenant newShell potSupper lighter".split())
compare("tern", "warmFeet brassTag firstSpark highNote runHome plume lampMaker littleCloud saltSteps theLeap noHands teaCoast".split())
compare("saltwake", ("firstToll firstBrine lanternRoad fishKite hall saltPans windows farPrism "
                     "turnGlass twoTides twoMugs causeway westernRim wingsBelow").split())
compare("sail", ("firstMolt littleVoice kid goldDrum dropWind duck holdFast looseLine gather clamber "
                 "rescue aboveKid touchDown thePerch herdSong again nestUp liftOff honey gilded citadel "
                 "perchView highShelf highWhistle goldenRampart clouds rideAlong skyRoad returnPerch").split())
compare("refusal", "keepDoor imprint emptyHall imperial oneHand northArch fortyTwo boots chipped smithSays visitor answeringDoor doorway guestPrint".split())
compare("orbits", ("firstSky pocketChart wingsClosed starCistern chartLines firstWell postRoom herRider "
                    "topOfTheRun mouthOfFire firstBreeze secondBreeze fiveFromAbove lastGuard skyPrint").split())
compare("vesper","liftInCourt wingsInCourt".split())
compare("watch", ("westFoot laurelWay goatStone laurelHerd firstWatch highRuin yellowStone northSight gateGlass "
                  "lastMist theWayIn gateView noBolt solarHall theMess roadOut meal fiveCups eastWall "
                  "storehouse lowGate cartWay thinAir drop southernWatch goldShed antlers stoneRoads highBirches").split())
compare("signs", "firstFork underPost pastFork farmWalk farmFork southHome".split())
compare("barley", "redFlag theCart stopPawl redBrake crook redSwitch inTheHem lastBrake sailsAhead brightBarley".split())
compare("knock", ("mistWood commonTree fourDoors mending glassBank reedBank chimeCut openHorn "
                  "treeFromCut highExchange silkDoor twoSignals").split())
compare("tideletter", "keel menders eastRim rainBook floodSteps elevenSteps mendingBook lastBowl barley".split())
compare("owlhold", "oneLamp dumpling owlFace longHall darkWindow fourPotatoes bothEyes".split())
compare("march", ("eastDoors marchFirst boatsLow boatStair nineteenCups quietYokes elevenRed upTheStreet "
                  "greatBell oakRunners lampOne cupGlow").split())
compare("footprints", ("smallOwl prints toastMoth curtsey birdLens slipway holt otterLens quayFloat fishLens "
                       "stepFloat").split())
compare("wardens", "socks lampThere dryDock foundKevin kevinHome eastWolves".split())
compare("keeper", ("choirFirst firstRaft riverWarden smallCup softBop breathing smallProudBell").split())
compare("lowcrypt", ("lowDoor safeLamp sentinelSwing wispSpark lastHall anchorSwing stoodDown").split())
compare("briar", ("rainTub frozenTub sevenRings sevenStones onTheIce redSign lampPost frogStone rakeSwing "
                  "thornCharge slowPuff oldHedge bigArms sitsDown inRoses").split())
compare("thorncourt", ("wildCamp thistle rattleRun twoPuffs longRake thornCourt firstCord kingRuns roseArch").split())
compare("roadhouse", ("forSale hettie dustyRoom biscuit bram firstGuest fullHouse cellarLine lidThrow goesQuiet copperLid ourInn").split())
compare("riverjobs", "goodEvening foundSpoon spoonFollows spoonHome".split())
compare("emberfall", ("warmDoor emberfall forgeLit standingBridge skySeam levelBridge breathingWall tooth workLine clinkerRoll hufferPuff "
                      "colossus bigSitDown").split())
compare("underdeep", ("knittedLid hushwater darkLake firstGlow blueLake thePillow newGap unlitLine dimlingHop wakerAwake snufferPuff "
                      "bigDim smallDim").split())
compare("glasscoast", ("glassCoast patientGull tideTurning lowTide caveMouth tideCaves doorRaft starDoor observatory turnedMirror sixChairs "
                       "lookLine bottlerSkid glimmer tallMirror calmMirror").split())
compare("kingsrest", ("kingsRestQuay quayCat posy warmPipe cityClock palaceDoor palaceHall palaceClerk theVoice sunLoft bigRing sunComesIn curtainDown "
                      "emptyThrone stripeOfSun armoryLine tinGuard mothlight emptyArmor standingStill offDuty").split())
compare("meeting", ("doorByTheCurtain roundRoom winterLine snowling flurry badWinter snowdrops rimeOnTheQuay sedgeInTown yaraInTown marramInTown nodInTown "
                    "ondraInTown muddledTable hollowKing itsWarm sunStore daylightInTheSquare untiedRope chairsOutside").split())
compare("anotherdawn", "littleLight rememberThis windmereLight".split())
compare("opendoors", "sugarMouse lostProperty torsRoom tallasKitchen clockHouse sleepyPaw allSix whistleBack".split())
compare("roomtogrow", "newPaint windowBoxes".split())
compare("newcomers", "juniper goose gooseCaught lullaby redFlag".split())
compare("muddyknees", "burdock atHome tuft".split())
compare("saltdoors", "tangleDoor tangle secondBowl rightShell dryRoom dryCat".split())
compare("neighbors", ("crownPigeons pigeonBow sandSeals sealWave mouseQueue warmBrick mittenFox foxPounce buttonSquirrels buttonFound "
                      "trufflePigs lastPiglet sixFrames broomBadger sweptStep leapfrog overTheTop fullFrames").split())
compare("onehotsupper", "gullySign goldLineSnow lookout comeIn maAtTheTub theHeap heapGone backwardLookout".split())
compare("snaffles", "snafflerSwing slingerWhirl grumbleRush grumbleAsleep sockBox wetSheet maSaysSorry".split())
compare("treedoors", "bakeryDoor upsideBakery echoOffice ropeDoor twillsRopes".split())
compare("fardoors", ("toastDoor toastWorks purl bubbleHouse bubbles quietDoor midnightKitchen newtNursery oneEye moonBooks paintDoor portrait "
                     "toyMender cocoaDoor chocolateTap").split())
compare("whatsnext", ("card1 card2 card4 card6 card8 card11 chairWheel chairBarrel chairDrift newsSoFar").split())
compare("readyornot", "gapInTheStars rimesLamp starlessIsle teaCozy nought lastStar atchoo upHigh gotYou allFour fourNewStars".split())
compare("flyingteapot", "notAHouse floatingTea bigTeaLeaf offComesTheCozy itsATeapot insideTheTeapot halfwayRock mizzle rumble sevenInTheFold fiveLegs notHereEither numberFive".split())
compare("fellup", "whereTo dripEnd dabble tiddle threeGutters waterspout mrsSpout bilge highTide boing somebodyHasHiccups muchBetter numberSix".split())
compare("playtime", "fiveMoreMinutes dawdle missThimble late onlyThree weAreALine grub mrPockets wheeee longHallway comeInAtOnce justItsVoice numberSeven".split())
compare("topsy", "holdOnToYourHat topsy goodbye shoesForYourHead helloAtLast theOtherWayUp sevenLanterns numberEightWinks grandBallroom uncleLoft mayIHaveThisOne numberEight".split())
compare("um", "justSayUm um whatsername notTheSame twoTheSame aQuarterOfIt allOfIt biggerInside youreHot youCameForMe underTheRug flops numberNine".split())
compare("dayout", "pipKnowsYou onAnOuting cloudFallenDown waterInAHole hungProperly bigStoneHoot havingASit hotDinners allGotNames goesInAndOut cameForSupper everybodyHeard".split())
compare("flyinglessons", "overTheStile auntieBillow offTheTopStep aLovelyTurnip someGlasses mindTheCurtains howBigIsCinder tallerThanTheDoor bigOnTheBell".split())
compare("wings", "itSaysStuck practicingOnTheHill mindTheLeaves onTopOfAllTheCloud nobodyToldTheGeese twoHedgehogsAndAPicnic rightOverTheTop notLooking somebodyLittleCrying fourLabels mindTheDrawers veryPoliteAboutIt onlyABitOfRain halfARainbow allTheSameHeight wouldYouLikeASandwich snowInWhateverMonthItIs itWasACupboard".split())
compare("peak", "sixDays theStormPost overTheRound fiveSqualls holdSteady tilesGoingRound hail darkestJustBefore dudgeon itsClosing fromTheFlash howManyBeats rightOverhead itLetsGo neverTouchedUs threeHundredYearsBelow whatWasLeft".split())
compare("sixkinds", "sixBlankPages somebodysAtTheFerry countsTheLetters withoutLooking itsOctober theNicestThing veryLongTowel aGardenOfFrost twiceTheSize everybodyKeepStill nobodyKeptStill seeAlsoEverybody".split())
compare("warmrock", "myBestHandwriting mindThePaving warmAsToast tailPlease threeAahs ting whatWouldItLike againAgain onlyForAMinute everybodyCopies aVerySmallClass readItAgain allInARow itsUs".split())
compare("postroads", "whoAreTheLampsFor thereIsAKettle theFastOnes waxAndStamp notMuchOfIt aCrinkle asFarAsTheLight aBiggerBasket theyAllFit somebodyLitTheirs".split())
compare("hereicome", "somethingLoud everybodyCame theDarkBit justEyes shhh doYouKnowWhatElse sayItWithUs hereICome everythingThereIs joinThemUp whatsItCalled theOnesThatAreUs".split())
compare("crosswinds", "bothFeetOffTheGround theTailOfTheKite bestSoFar threadTheNeedle acrossTheWind ourFirstTime aRedBow catchTheString holdOnTight theQuietWay redSails insideTheCloud theKiteKeeper readingMusic theWayHome oneMoreNote laundryChute letGo sunOnAString".split())
compare("roost", "markedInChalk holdThePost blueSlates firstMorning aHighDoor sixBeds parcelPost roomToLand addressedToHim theLittleBell noDeliveries aLightOutside anotherKey theSchoolBell flyingWithNan sixLittleLights homeWithNan keysInTheMorning".split())

compare("nightpost", "sixReplies theOtherWay nightInstructions overTheFerry togetherOnTheStep snaplock underTheWing theBrassGuard oneTicket underTheHandle theHoods signalInTheDark aSmallHand throughTheStairs aFalseDive inTheirHands downToTheWater inTheMorning lastLine everyWindow byReturn aCopyForJoss theOtherSide".split())
compare("casebook", "backInBrindlewick blueAwning washingInk wetFootprints sugarMold oneOnAStick aWetPocket practiceLine chalkStep highGuard falseTap secondStroke inkStaysDry chairsForThree noAccusations missingTooth roomForTor travellingRiver lookingOver bothBridges".split())
