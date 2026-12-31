"""Compare the optimized FIELD draw with complete GLES2 submission on the same host."""
from pathlib import Path
import sys

from PIL import Image, ImageChops
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from fresh import fresh
from tour import capture, markers

views = {}


def compare(route, names):
    if route in views or len(names) != len(set(names)) or not route.isidentifier():
        raise ValueError(f"Repeated or invalid view request for {route}")
    views[route] = names


compare("adventure", ("title cloak mantle arrival lane orrin talla equipment hound brassHit downTheHill "
                      "indoorsAgain windup vaulting nest home guardian").split())
compare("homestead", "pumpPlan launchBoat badDepth shipHint".split())
compare("spar", "guard lesson parried counter wheel".split())
compare("portrait", "twoEmptyHands beforeTheForge oakHandle firstBalance braced onGlass inThePool stayInReach firstBowHit bowPlease".split())
compare("market", "whereItGrows wildComb onTheHive anotherBottle".split())
compare("treasures", ("waitingPost inkAtDawn royalList niceForOthers foundPan learnJam giantPan "
                      "foundBlade oldBlade foundBow oldBow foundStaff oldStaff panTip oldMaul "
                      "panBag panBook panMeal jamRoad").split())
compare("foundry", "beforeCasting stillInTheBox missingWard overTheHedge atTheNursery askJoss looseTheString pansToPolish oneEarlyBlock theMaulNow takeTheWeight myTurn replySpent guardRemembered".split())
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
compare("ride", ("chippedHoof", "twoCuts", "hoovesInInk", "hoovesJournal"))
compare("tideletter", "littleBoats basketBoat keel menders eastRim rainBook floodSteps elevenSteps mendingBook lastBowl barley".split())
compare("owlhold", "oneLamp dumpling owlFace longHall darkWindow fourPotatoes bothEyes".split())
compare("march", ("eastDoors marchFirst boatsLow boatStair nineteenCups quietYokes elevenRed upTheStreet "
                  "greatBell oakRunners lampOne cupGlow").split())
compare("footprints", ("smallOwl prints toastMoth curtsey birdLens slipway holt otterLens quayFloat fishLens "
                       "stepFloat redStepFish").split())
compare("bounties", ["thankYou"])
compare("wolfpack", ["wolfThanks"])
compare("softprints", "ivisOrder hareFeet findLamb tinyHooves washstand".split())
compare("twosounds", "patrolSlip secondSwing oneSound listenAgain twoSounds kettleHiss".split())
compare("loosescrew", "looseScrew rookCall lap02_looseAgain lap02_foundScrew leftKnee".split())
compare("shortstraw", "shortStraw yardCall lap02_eyesAndFeet myFeet".split())
compare("wardens", "socks lampThere dryDock foundKevin kevinHome eastWolves kevinThanks dotThanks wolvesGone".split())
compare("keeper", ("choirFirst firstRaft riverWarden smallCup softBop breathing spareCoat thursdayAgain smallProudBell").split())
compare("lowcrypt", ("lowDoor safeLamp sentinelSwing sevenPairs wispSpark lastHall anchorSwing stoodDown "
                     "tideClasp alwaysHere tideBook sideDoor cryptMap").split())
compare("dryshoes", "ourDrawer sevenPairs redShoes sixPairs nellsDoor".split())
compare("briar", ("rainTub frozenTub skatingBoat sevenRings sevenStones onTheIce redSign lampPost frogStone rakeSwing "
                  "thornCharge slowPuff oldHedge bigArms fromTheLeft sitsDown inRoses").split())
compare("thorncourt", ("wildCamp thistle rattleRun twoPuffs longRake courtThreshold thornCourt firstCord kingRuns kingWaiting beforeWord kingFlowers afterWord roseArch").split())
compare("roadhouse", ("forSale hettie dustyRoom biscuit bram firstGuest fullHouse cellarLine lidThrow goesQuiet hettiesTag partedCurtains copperLid ourInn "
                      "frostNotes briarNotes woodNotes innMemory innNotes potNotes justTheKeys packedRepairs "
                      "whichJob workOutside sixPerDay lateGarden").split())
compare("merchant", "ironTyres secondTeam ourStall".split())
compare("potluck", "copperRange moneyPage saveForSweets saveOneBloom cookbook oneBloomShort oneFromHome".split())
compare("gonefishing", "fathom wheelPerch fishTank fishBook".split())
compare("riverjobs", "goodEvening foundSpoon spoonFollows spoonHome spoonThanks riverThanks".split())
compare("emberfall", ("warmDoor emberfall forgeLit standingBridge skySeam levelBridge breathingWall tooth workLine clinkerRoll hufferPuff "
                      "colossus bigSitDown outByTheLamp backToSit").split())
compare("underdeep", ("knittedLid hushwater darkLake firstGlow blueLake thePillow newGap unlitLine dimlingHop wakerAwake snufferPuff "
                      "bigDim smallDim wholeRim lastGlimmer stillLit oneSpark darkAtLast").split())
compare("glasscoast", ("glassCoast patientGull tideTurning lowTide caveMouth tideCaves doorRaft starDoor observatory turnedMirror sixChairs "
                       "lookLine bottlerSkid glimmer tallMirror calmMirror learnStill learnBrave learnKind returnCoin wiseRock").split())
compare("kingsrest", ("kingsRestQuay quayCat posy warmPipe cityClock palaceDoor palaceHall palaceClerk readForty theVoice sunLoft bigRing sunComesIn curtainDown "
                      "emptyThrone stripeOfSun armoryLine tinGuard mothlight emptyArmor standingStill offDuty").split())
compare("meeting", ("doorByTheCurtain roundRoom winterLine snowling flurry badWinter snowdrops rimeOnTheQuay sedgeInTown yaraInTown marramInTown nodInTown "
                    "ondraInTown muddledTable hollowKing itsWarm sunStore daylightInTheSquare untiedRope chairsOutside "
                    "finaleDawn finaleMeanwhile homeBookmark homeHours homeMeanwhile").split())
compare("byhand", ("backAcross letterOnRope ondraInTown nodAnswers quillAnswers yaraAnswers itsWarm leftBehind quillsCount "
                   "costRestored finaleChair quillWrites heardInHushwater lateNightcoat heardInEmberfall lateApron "
                   "orrinAfterDawn firstNooks giftsAtHome").split())
compare("anotherdawn", "whatComesAlong setOff littleLight rememberThis windmereLight".split())
compare("midwinter", "meetQuoits meetBodge aimHere mindYourThumb newCoatNewFriend".split())
compare("eightdoors", ("fromTheBakery theFourthWindow fromTheBindery tailByTheRoad helloWick theHiddenCity "
                       "whiteWindmill sockMill crumbBakery luteMaker raincoatRow bookbinder threeBuckets knockHouse "
                       "findBarley findTumble millDoor afterTheMouse flourLift sockDoor sixSocks").split())
compare("muddyshow", "thinkingItOver backToSell whichButton theFlap theJudge aNewJudge lastOfSix".split())
compare("opendoors", "sugarMouse lostProperty torsRoom tallasKitchen clockHouse sleepyPaw allSix whistleBack lostAndFound stillLooking askCobb cobbsChair".split())
compare("roomtogrow", "newPaint windowBoxes".split())
compare("newcomers", "juniper goose gooseCaught lullaby redFlag".split())
compare("muddyknees", "burdock atHome tuft beansOnTheVine twoSunbeans sellOrCompost soldTogether compost lockedSeeds missingCompost".split())
compare("saltdoors", "tangleDoor tangle crabInAKnot bibAndBob secondBowl rightShell dryRoom cushionUp dryCat findBrim backForLunch bowlDoor chowder".split())
compare("neighbors", ("crownPigeons pigeonBow sandSeals sealWave mouseQueue warmBrick mittenFox foxCrouch foxLeap foxLands foxPounce buttonSquirrels buttonFound "
                      "trufflePigs lastPiglet countingSnouts caughtUp sixFrames broomBadger sweptStep leapfrog overTheTop fullFrames").split())
compare("onehotsupper", "gullySign goldLineSnow lookout comeIn maAtTheTub theHeap heapGone backwardLookout".split())
compare("snaffles", "snafflerSwing slingerWhirl grumbleRush grumbleAsleep sockBox wetSheet maSaysSorry".split())
compare("treedoors", "bakeryDoor upsideBakery echoOffice ropeDoor twillsRopes".split())
compare("fardoors", ("toastDoor toastWorks purl bubbleHouse bubbles quietDoor midnightKitchen newtNursery oneEye moonBooks paintDoor portrait "
                     "toyMender cocoaDoor chocolateTap chimneyHats whisperLibrary dabsStudio").split())
compare("whatsnext", ("card1 card2 card4 card6 card8 card11 chairWheel chairBarrel chairDrift newsSoFar "
                      "seatOrchard seatMill seatHarbor seatPear card3 chairBoat").split())
compare("readyornot", "gapInTheStars rimesLamp starlessIsle teaCozy nought lastStar atchoo upHigh gotYou allFour fourNewStars".split())
compare("flyingteapot", "notAHouse floatingTea bigTeaLeaf offComesTheCozy itsATeapot insideTheTeapot halfwayRock mizzle rumble sevenInTheFold fiveLegs notHereEither numberFive".split())
compare("fellup", "whereTo dripEnd dabble tiddle threeGutters waterspout mrsSpout bilge highTide boing somebodyHasHiccups muchBetter numberSix".split())
compare("playtime", "fiveMoreMinutes dawdle missThimble late onlyThree weAreALine grub mrPockets wheeee longHallway comeInAtOnce justItsVoice numberSeven".split())
compare("topsy", "holdOnToYourHat topsy goodbye shoesForYourHead helloAtLast theOtherWayUp sevenLanterns numberEightLeans numberEightWinks grandBallroom uncleLoft mayIHaveThisOne numberEight".split())
compare("um", "justSayUm um whatsername notTheSame twoTheSame aQuarterOfIt allOfIt biggerInside youreHot youCameForMe underTheRug flops numberNine differentThursday hatAfterAll".split())
compare("dayout", "pipKnowsYou onAnOuting cloudFallenDown waterInAHole hungProperly bigStoneHoot havingASit hotDinners allGotNames goesInAndOut cameForSupper everybodyHeard".split())
compare("flyinglessons", "overTheStile auntieBillow offTheTopStep aLovelyTurnip someGlasses mindTheCurtains howBigIsCinder tallerThanTheDoor bigOnTheBell".split())
compare("wings", "itSaysStuck practicingOnTheHill mindTheLeaves onTopOfAllTheCloud nobodyToldTheGeese twoHedgehogsAndAPicnic rightOverTheTop notLooking somebodyLittleCrying fourLabels mindTheDrawers veryPoliteAboutIt onlyABitOfRain halfARainbow allTheSameHeight wouldYouLikeASandwich snowInWhateverMonthItIs itWasACupboard".split())
compare("peak", "sixDays theStormPost overTheRound fiveSqualls holdSteady tilesGoingRound hail darkestJustBefore dudgeon itsClosing fromTheFlash howManyBeats rightOverhead itLetsGo neverTouchedUs threeHundredYearsBelow whatWasLeft".split())
compare("sixkinds", "sixBlankPages somebodysAtTheFerry countsTheLetters withoutLooking itsOctober theNicestThing veryLongTowel aGardenOfFrost twiceTheSize everybodyKeepStill nobodyKeptStill seeAlsoEverybody rustyHome steamOnTheLeft steamOnTheRight fizzHome sleetHome".split())
compare("warmrock", "myBestHandwriting mindThePaving warmAsToast tailPlease threeAahs ting whatWouldItLike againAgain onlyForAMinute afterUp everybodyCopies aVerySmallClass readItAgain allInARow itsUs".split())
compare("postroads", "whoAreTheLampsFor thereIsAKettle theFastOnes waxAndStamp notMuchOfIt aCrinkle asFarAsTheLight aBiggerBasket theyAllFit somebodyLitTheirs".split())
compare("hereicome", "somethingLoud everybodyCame theDarkBit justEyes shhh doYouKnowWhatElse sayItWithUs hereICome everythingThereIs joinThemUp whatsItCalled theOnesThatAreUs".split())
compare("crosswinds", "bothFeetOffTheGround theTailOfTheKite bestSoFar threadTheNeedle acrossTheWind ourFirstTime aRedBow catchTheString holdOnTight theQuietWay redSails insideTheCloud theKiteKeeper readingMusic theWayHome oneMoreNote laundryChute letGo sunOnAString".split())
compare("smallcircus", "trickTin highPaw bigHoop theHoop afterTheShow bookBow hungByToes waggle bookLoaf aLongBlink highFive offerPaw tummy aVeryLoudDog yardStory".split())
compare("roost", "markedInChalk holdThePost blueSlates firstMorning aHighDoor sixBeds parcelPost roomToLand addressedToHim theLittleBell noDeliveries aLightOutside anotherKey theSchoolBell flyingWithNan sixLittleLights homeWithNan keysInTheMorning upByTheLoom nearTheStars roundTheCorner firstWater alreadyWatered notJustYet oneMorePie oneForDilly frontRow wheelsForTor twoDoorKeys twoHats threeOutWalking longTin bothHatsBack homeForPie riverPie".split())

compare("nightpost", "sixReplies theOtherWay nightInstructions overTheFerry togetherOnTheStep snaplock underTheWing theBrassGuard oneTicket underTheHandle theHoods signalInTheDark aSmallHand throughTheStairs aFalseDive inTheirHands downToTheWater inTheMorning lastLine everyWindow byReturn aCopyForJoss theOtherSide".split())
compare("casebook", "backInBrindlewick blueAwning washingInk wetFootprints sugarMold oneOnAStick aWetPocket practiceLine chalkStep highGuard falseTap secondStroke inkStaysDry chairsForThree noAccusations missingTooth roomForTor travellingRiver lookingOver bothBridges".split())
compare("midnight", ("westOfTheSquare aBlueDoor rentBook westMorning westInk littleSeal westSix oneShadow bothShadows windingKey "
                     "coatLoops balloonClaim lastShift fiveOunces westJournal wrongNumber twoStars buttonsOnThread numberNine westPorter "
                     "fiveMinutes inscription isel linen aSpareCup teaWithPosy milkForOne warmPaws oneWarmCat clockRuns aboveTheDoor").split())

compare("yard", ("onTheWestSide dotNeedsAHand followTheOwl theLittleYard halfALamp practiceFloor benchByWindow reedPreview bellPreview tryItFirst "
                 "stopTheDrill firstCarving theRail chooseACrossing littleLesson antlersUp hornsDown stopTheStag practiceBlade "
                 "oneDone oneStamp splitLesson bigEars firstCut catchTheHare quickTouch twoDone twoStamps bothLesson twoGuards "
                 "twoCharges lastWatch overToDot takeMyPlace backToBack lastDone theBigBell takeTheWeight bothRopes howToCross "
                 "moonBoards sunBoards lookingBack namesInWood outToBrock keepTheLight carryTheFlame steadyHands oneMoreStep dotWasHere cleanBoots theFarShield aFalseCut callOfGuard wickStillLit handsAroundIt").split())

compare("pockets", ("findMyTail threeLooseStrands notYetWool lookingForPockets findersTogether sashaKnows aLooseEnd "
                    "whatItCosts firstCross middleThread lastKnot bitsOfStuffing aSquarePrint beyondTheCastle "
                    "aLittleSquareShoe earsPricked twoTapsBack restOfMe hideAndSeek tickingAgain needFlowers guardingTheBloom glassFromTheAir").split())

compare("thirdcup", ("aMissingCup teaStools underTheCup pencilledHeights missedTheHorn aSecondSlice atTheFlyingFish "
                     "anEmptyTin marksOnTheDoor theLoftDoor weighBook twoNumbers belowTheChimneys inThePipe twoOrThree "
                     "tryTheScales theBlueHatch aVoiceBelow theWeighHouse anEmptySocket aLooseRope theRoundHandle "
                     "aSecondRope theSquareHandle howToLift twoAndThree oneAndOne yellowApron upToTheLight aSecondTick "
                     "cutItDown waitForMum backToBackAgain turnRound oneVeryTallMark bothNames aPlaceForTheDoor "
                     "threePlaces anInvitation atSix asTallAsSix theLastNotch tallestOfAll noErrands aFishInTheRoof "
                     "aBowForKit noScales theSecondBoat mumsDayOff apronFull oneMoreChair").split())

compare("footlights", ("aHelmetByTheLake theGlassHood aClearChannel theLowerTown theOldShop wickerAndWire "
                       "singsWhenYouPluck underAndThrough lastLoopOfWire aRoofSeat aCornerOfPaper pastTheChimney "
                       "pullOnTheLine towardTheStair theDryLip ourSeats aRoomFullOfAir everySeat exceptTheRiver "
                       "aBoardInTheWings aNoteInPencil aLowNote redAndBlue howToBrace holdTheNote drawnIn "
                       "whileSheBreathes oneLatch aWayUp brassLine strikeTheMark turnAside aFanOfReeds bothEnds "
                       "theChainFalls houseLightsUp facingTheDoor keepOneEmpty theLastToArrive aFullHouse "
                       "theShowStarts whenTheWaterCame theCurtainCall rueCountsTwice anotherShow").split())

compare("millrace", ("theGreenArch glassInTheMorning cressCounts theFirstBed jossAgain theSkater aBoatInTheTub watchTheWater hitThePiles aYardOfIce jossBoat redValve frostOnCopper sunInTheIce "
                     "polishedPans printsInFlour tucksClue theLastPip aBrownPip lightOnASeed appleSapling "
                     "leafLikeAHand thePriceOfGlass aMasterInPearl wakesForLettuce shineFromTheSide whenTheShellTurns "
                     "firstCurrent catchTheReturn aLongerTurn beforeTheSpring looseLettuce feedTheShoot cuttingsTake twoThousandHoles theBankAtDusk littleLunch").split())


compare("hammer", ("twoHammers aGentlerPull twentySteps pairOfShoes longAndSlow glassOnTheString "
                   "twoWaysToPack threadAndFirefly takeTheOldOne brassRail looseHammer lightUnderThePin "
                   "firefly acrossTheBoards onTheRim theColdArm threeBellsLeft aDayForDot tallaAfter outByTheBell dotsDayOff").split())


compare("thursday", ("aTicketOnATowel fishOverTheNets theFirstCord noViewAtAll sockOnTheWind "
                     "stampFromSaltwake atTheInn theTeaCord putTheKettleOn steadyAsAGoose "
                     "aTablecloth slipperyUnderfoot theBootCord oneSlipperyStep bootsAtSix "
                     "youGoFirst theBestSeat theAudience tellTheButtons").split())


compare("longtable", ("lastBoatOut aPlaceAtDinner theLongTable theReturnRope withAKitchen everyTown "
                      "noClovesWithFish shipSupper firstWatch missedTheChannel acrossTheTide northBySoup "
                      "pinInTheAir aStoneAndTwoBells halfwayUp withTheStone weightBelow aCommonBrick whereNorthLives "
                      "roundTheSpit homeWater aSeatAtSea learningTheDark nightHelm fourPlacesSet "
                      "afterTheWashingUp").split())


compare("tallrain", ("theBlankInTheMiddle eastward lastFerry twoPencils paperFerry aLengthOfLine "
                     "mothBoard mothAnswers fanBoard fanAnswers ibisBoard ibisAnswers rubberFromAFig "
                     "ferryBook myRiver underSixBells heRingsForBoats answeringStrike ferryCatch "
                     "twoShadows ferryAtLast twoForTheMap firstOranges tomorrowsRun orangePeel allInOnePiece").split())


compare("sundrift", ("aLooseTooth aBrassTooth sundrift twoGloves taviNotes clockOfThree "
                     "twoTeeth shadeOfThree clockOfFive theStarAtTen shadeOfFive underGlass "
                     "onePourAhead twoInFive sixPulls toothAndWheel theMinuteBetween aFreeMinute "
                     "inTheMarket aPairOfCups offInTheSun passTheSugar theCatchLens").split())


compare("trestle", ("aPaperBoat bluePennant trestle highTrestle aDoorMissing theTwoSlips whatMoved "
                "aBunBox ringStayed anEmptyRing aRedThread bowOnTheMove aDryRoll oneLongName "
                "oneLessDoor aWindTail onePlankLeft throwAhead allThreeLines").split())


compare("farstep", ("aNoteInside afterRail fortyPines youSneezed redSignal singingNest "
                    "forkedStave oneStepAhead theThreeToes twoOrders heelAndFork fourStraps "
                    "aRootPack aRootRune aLowWhistle markingTime doNotStandHere atTheBuckle "
                    "theHook theOpenHand forTheNextOne aSecondNote oneAndTwo aFootMeets "
                    "littleStride fortyCuts byTheTent tinyHouses").split())


compare("buttonline", ("oneEnd personalLetter wrongButton clipOnLamp shoreChoice lightsOut "
                    "fourPulls twoLoops soupStillHot firstBell someoneElse passenger atTheTrees "
                    "woodButton atTheRain rattleButton atTheGarden glassButton atTheSteps bagButton "
                    "fiveCalls aDayOff firstStop enoughButtons fullTin").split())

compare("pearleaf", ("greenLintel pearLeaf yardGate placeCard gardenPlan pearBells walkingFruit "
                    "littleFerry firstStroke nextLoaf breadAboard ferryPost onTheSail clockStove coldPot "
                    "lidRising threeCooks stillHot theLastPlace ourWatch homeBySupper roundTheTable "
                    "companyForOne afterThePlates onAnotherNight marnsNews").split())

compare("livingday", ("vicosRound",))
compare("pail", ())
compare("duckling", ("workbench", "duckClose"))
compare("whistle", ())
compare("detour", ("reedListens", "longEars", "onePaw", "stillForLen", "underTheWick"))
compare("hurdle", ())
compare("pennant", ())
compare("scull", ("atHerSide",))
compare("beeline", ("crateByRoad", "otherCrate", "glassForThePress", "atThePress", "emptyBench",
                    "straightHome", "lastFitting", "paidPress", "workingBench"))
compare("hinges", ("crateByRoad", "otherCrate", "atThePress", "straightHome", "lastFitting"))
compare("shutters", ("coldSupper", "byTheThumb", "scarletArch", "goldThread", "threeNotches",
                     "byTheWall", "woodenRack", "highLight", "threeChairs", "hotOne"))
compare("gatewatch", ("brassRing", "splitPlate", "twiceRound", "firstSafe", "westLight", "lampBetween"))
compare("lamp", ("onMyWayToAndarna", "whoIsReed", "longEars", "sameBank", "named", "oneForLen", "reedNotes", "backAtBurrow"))
compare("lampglass", ("byMarn", "hettiesTurn", "twoAddresses", "boxSeat", "glowHome", "holdingLight", "aThirdClick"))
compare("nightride", ("workShield", "oldHouse", "lateBench", "changedMind"))
compare("turnglass", ("postBySupper", "westApproach", "thePointer", "gooseLine", "lastBellPrint", "coveredWay",
                      "postOnTheMove", "aLetterAhead"))
compare("turnbell", ("brassRing", "twiceRound", "firstSafe", "postByWater", "eastApproach", "theClapper", "heldByLight", "hareSpring", "oneChance",
                     "changingPlaces", "windowDelivery", "glassOnWheels", "turningSpokes"))
compare("knocker", ("webbedFoot", "lostMail", "blueCloth", "redApproach", "redArrival", "kettleBox",
                    "blueApproach", "blueArrival", "lastWindow", "backWithBoth", "roomForTwo",
                    "importantQuestions", "toTheTop", "placeKept", "postAtDawn", "underOneGoose",
                    "menuInvite", "acceptance", "tomorrowAgain", "withHelp", "goodCups", "twoMenus"))
compare("cushion", ("webbedFoot", "lostMail", "lastWindow", "kettleBox", "roomForTwo", "toTheTop", "postAtDawn",
                   "menuInvite", "acceptance", "twoKnees", "wrongAddress", "deliverHint", "afterDawn"))
compare("innkeys", ("openHouse", "lastWindow", "blueArrival", "rightCushion", "goodCups", "roomForTwo"))
compare("dinah", ("aThirdClick", "openHouse", "dinahsSeat"))
compare("cloudcup", ("atTheBank", "answerBack", "bankWide", "bankClose", "riverDrop",
                     "weatherTurn", "wetFlag", "fullCup", "rainBoat"))
compare("plimsoll", ("byTheFlag tinyChart lowSide readyToGo halfway twoOnShore littleHelp cupAndRug "
                      "secondCrossing theLongRug fivePlates picnic").split())
compare("wayside", ("halfARick", "roofAndBench", "noMortar", "seatForTwo"))
compare("goodhands", ("sockInATree", "nearlySpilled", "aSmallBell", "thereSheIs", "levelRail"))
compare("captainsround", ("secondDen", "upAPost"))
compare("onelamp", ("fromThisSide", "standingThere", "twoHandles"))
compare("oldfriend", ("firstFeather", "tickOnHerStool", "saucepanLid", "giltFeather"))
compare("eveningin", ("theSnug", "somebodysRound", "feetUp"))
compare("warmbrick", ("ridgeBeyond whiteGutters breadStory townPipes beforeTheBell smokeTurns lastChimney "
                    "palaceLit aWarmBrick redSide ovenCold frozenFlue theKeeper theCut waxSeal "
                    "brassCollar galleryPipes threeTwos wicksAlight fourWarm denWhistle anEarComesUp "
                    "uphillPost threeCorks waxPractice borrowedCoals hotDrain breadRisen larkOnTheDoor "
                    "twoLoaves firstCrust ringBender holdsLonger warmAgain "
                    "redThread inTheBirches postStory greyMap theRunner twoKnots oneKnot keepOneCoal "
                    "fringeOfAsh ashOnTheFlap emptyShelter twoByTheKettle curledTails breathingWood "
                    "makersEar oneBigLung armAndGauge oneOnTheRight threeOnTheLeft theQuietReed "
                    "elevenPricks afterTheCount runnersRibbon byThePrice "
                    "kilnYard floorPlan warmLead thumbMark elevenCharges fourNotes whatCounts fallingUp upThePipe "
                    "weighed atTheBench calledOut settledPage oneOpenPie twoLids knottedRope anObjection redOrgan "
                    "prismWing splitTheWater onHisBoots tenTons sharedWeight "
                    "ironStair stiffSocks firstFurnace aLittleStove furnacePlan chiefEngineer everyTap "
                    "oneGone twoGone threeCold twoWarm firstJaw secondJaw twoFreshJaws sunkStore thePorter "
                    "overThePool floatHook byThePost brassPea crocusRun wasteHeat longWhiteRoot halfTheBed "
                    "spareHeat warmFlowers workRota eastWheel threeRepairs oneShift firstShift "
                    "shiftAfterShift pegsOfIron atTheWash outOfTheOven "
                    "intoTheHouse insideWinter theFloorAbove engineersVault flueWithFour "
                    "courtInBalance redOrBlue passTheRail crewBench singingLinen overTheCourt "
                    "keyUnderWool afterTheKey backToBread ordinaryMorning streetWatch brickCart warmSock lastBrick "
                    "dayOff paperRunner aboveTheAsh receiptDue pitchOfTheBell twelveSocks "
                    "aLittleSled aRoadInMyPocket lastDrift twoStars bellLip silverEye cheaperLine foundersCrack carryANote").split())

def paths(name):
    index = "points" if name == "adventure" else name + "-points"
    return f"build/{name}.txt", f"build/{index}.txt"


def check(route, names, folder=None):
    path, index = paths(route)
    args = dict(route=path, index=index)
    if folder is None:
        visible = capture(names, **args)
    else:
        points = markers(args["index"])
        visible = {}
        for name in names or points:
            with Image.open(folder / f"{route}-{points[name]}-{name}.bmp") as image:
                visible[name] = image.convert("RGB")
    compare_full(route, names, visible)


def compare_full(route, names, visible):
    path, index = paths(route)
    args = dict(route=path, index=index)
    reference = capture(names, binary="build/fullview", **args)
    if not visible or visible.keys() != reference.keys():
        raise ValueError(f"Missing frame in {route}")
    for name, image in visible.items():
        difference = ImageChops.difference(image, reference[name])
        assert not difference.getbbox(), (name, difference.getbbox())
    print(f"PASS {route} matches full geometry in {len(visible)} frames")


def review_views(keys):
    # A recorded marker need not be rendered. This preflight offers the
    # subset guaranteed by the full-geometry comparison. Other galleries
    # can inspect additional frames of their own.
    if len(keys) != len(set(keys)):
        raise ValueError("Repeated review view")
    chosen, result = {}, {}
    for key in keys:
        route, _, mark = key.partition("/")
        if route not in views or not mark:
            raise ValueError(f"Unknown comparison {key}")
        if route not in chosen:
            points = markers(paths(route)[1])
            chosen[route] = {name: points[name] for name in (views[route] or points)}
        if mark not in chosen[route]:
            raise ValueError(f"Outside the geometry comparison: {key}")
        result[key] = chosen[route][mark]
    return result


def plan(folder, roster):
    # The main replay draws the optimized views. Only fullview still
    # needs its own run. Keep the files for one journey at a time.
    if views.keys() - set(roster):
        raise ValueError(f"Missing replay for {views.keys() - set(roster)}")
    for route, names in views.items():
        points = markers(paths(route)[1])
        if not (0 < len(names or points) <= 512):
            raise ValueError(f"Snapshot limit for {route}")
        with (folder / f"{route}.views").open("x") as output:
            for name in names or points:
                frame = points[name]
                print("--snap", frame, folder / f"{route}-{frame}-{name}.bmp", sep="\n", file=output)


if __name__ == "__main__":
    if sys.argv[1:2] == ["--review"]:
        if not sys.argv[2:]:
            raise SystemExit("Usage: visibility.py --review route/marker ...")
        for key, frame in review_views(sys.argv[2:]).items():
            print(key, frame)
        sys.exit(0)
    fresh("build/crown", "build/fullview")
    if sys.argv[1:2] == ["--plan"]:
        plan(Path(sys.argv[2]), sys.argv[3:])
    elif sys.argv[1:2] == ["--captured"]:
        route = sys.argv[3]
        check(route, views[route], Path(sys.argv[2]))
    else:
        # With "2 4", the same second quarter as in earlier releases.
        part, parts = map(int, sys.argv[1:3]) if len(sys.argv) > 2 else (0, 1)
        for turn, (route, names) in enumerate(views.items(), 1):
            if turn % parts == part % parts:
                check(route, names)
