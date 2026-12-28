"""Add hands-off controller time inside dialogue and book pages for a recording."""
from pathlib import Path
import sys

# Additional seconds at test markers. No frame edits or changes to live play.
RESTS = {"keeper": {
    "theFare": 5, "breathStar": 4, "lowDoors": 3, "firstRaft": 3, "smallCup": 6, "notVery": 6,
    "paddedOars": 3, "bothWon": 4, "fiveBells": 6, "threeWindows": 4, "waterLight": 6,
    "keptHerCompany": 5, "oldEcho": 6, "breathing": 6, "carryACorner": 6, "sheSaidHello": 6,
    "bothAreKind": 8, "sheGoesHome": 7, "spareCoat": 5, "sleeperCut": 6, "keeperCut": 6
}, "lowcrypt": {
    "theWarning": 7, "sevenPairs": 6, "eastHoard": 5, "tideClasp": 6,
    "tideBook": 7, "notTreasure": 5, "sideDoor": 4, "littleDoor": 6, "thursdays": 6
}, "march": {
    "cupHandle": 5, "rowBoard": 5, "tooHigh": 4, "ropeStar": 3,
    "rowLast": 2, "rowStair": 5, "pollard": 6, "blinkSlate": 7, "notThatOne": 3,
    "slateStar": 3, "understood": 2, "comeAndHaveSome": 5, "nineteenCups": 5, "quietYokes": 5,
    "marketBoard": 4, "fourDecks": 5, "sedge": 6, "oneLightOn": 6, "elevenRed": 6,
    "streetBoard": 4, "fiveBoats": 5, "touchBell": 6,
    "oakRunners": 6, "osierMadeMe": 6, "yardHigh": 6, "tuckedIn": 5, "thirdCup": 6, "bellCut": 5,
    "dotsRounds": 5, "goodMoth": 6
}, "owlhold": {
    "ninePlus": 5, "countEars": 5, "blueSock": 5, "bootsOff": 5, "nearRoad": 4,
    "nearGold": 2, "wolfYawns": 5, "growl": 3, "fordGold": 2, "longGold": 3,
    "allTheWay": 4, "barrelWide": 5, "noHandle": 3, "tiredVoice": 6, "inSocks": 6,
    "sayGoodnight": 4, "blueAnswer": 6, "knittedOwl": 6, "secondOwl": 5,
    "potatoSoup": 4, "lampCut": 5
}, "knock": {
    "threeWords": 4, "coldNails": 5, "glassHint": 3, "glassLine": 2, "coldRoof": 4,
    "reedHint": 3, "reedLine": 2, "smallWindow": 4, "ourKnock": 3, "falseReceipt": 5,
    "twoCircuits": 3, "unbroken": 2, "firstCall": 3, "answered": 5, "copperWire": 5,
    "secondKnock": 4, "branchMap": 3, "returnCut": 5
}, "tideletter": {
    "littleBoats": 5, "basketBoat": 4, "secondBoat": 4, "twoHands": 4,
    "reedHint": 3, "smallWindow": 3, "noRain": 4, "drumMissing": 4, "oldFare": 4,
    "glassHint": 2, "coldRoof": 4, "threeLow": 4, "twoCircuits": 3, "blueCup": 4,
    "underfoot": 4, "cutters": 5, "pillow": 5, "leafCoin": 5, "upsideDown": 4,
    "roundSquare": 3, "hotMeal": 3, "jossListens": 4, "roundTripMap": 3
}, "homestead": {
    "hiddenSteps": 3, "twoCheeks": 3, "bothLocks": 3, "otterStory": 3,
    "nell": 5, "stuck": 3, "oar": 3, "needKey": 3, "rollCall": 5,
    "chooseSchool": 3, "chooseBeds": 3, "waterWarning": 3,
    "sevenSails": 4, "grandmother": 6, "paperSun": 3, "paperMoth": 3,
    "paperSwan": 3, "sendOff": 2, "boatString": 5, "orrin": 4,
    "talla": 4, "tracks": 3, "echo": 3, "reward": 4, "homeTreat": 2, "playAgain": 3
}, "social": {
    "chart": 4, "diary": 5, "una": 4, "atTheKettle": 3, "personal": 3,
    "firstLead": 6, "tableJournal": 4, "tableHelp": 3, "otherSide": 6,
    "byTheAnvil": 2, "newBowl": 6, "invitation": 6, "takeASeat": 3,
    "opening": 5, "apology": 6, "forgiven": 5, "twoMarks": 4,
    "theGift": 5, "yourTurn": 5, "tea": 5, "anotherDay": 4
}, "line": {
    "counter": 2, "twoStones": 3, "balanced": 2, "setBrake": 3, "cradlePage": 6,
    "pipeKey": 3, "noReply": 2, "wickKey": 3, "address": 2, "answered": 4, "inside": 4
}, "bellcut": {
    "weight": 3, "brake": 4, "pipeWords": 4, "teeth": 3, "bronze": 4, "pane": 4
}, "pasture": {
    "barnBrush": 7, "oneHome": 5, "roseWool": 7, "wakeAtSix": 6
}, "wedding": {
    "honeyReed": 5, "mapTube": 6, "oldVows": 6, "ringBook": 5,
    "sunhartMap": 4, "twelveNames": 6
}, "lark": {
    "earlyClass": 6, "schoolPlan": 4, "copiedChalk": 5, "sevenClogs": 6,
    "keelPrint": 6, "threeRings": 4, "followLight": 3, "firstBend": 2,
    "connected": 2, "eightNames": 4, "blueParcel": 3
}, "visitors": {
    "apprentice": 5, "twoStories": 2, "pipsNight": 5,
    "marketVoice": 5, "oneQuestion": 2, "vicosNight": 5, "millPatch": 3,
    "millVoice": 5, "atOrla": 2, "orlasNight": 5, "farPatch": 4,
    "glazier": 5, "blueTwine": 5, "clearGlass": 5, "oarsman": 3,
    "ferryman": 6, "allAboard": 6, "silverRiver": 5, "sunCatcher": 5,
    "twoChoices": 4, "wheelRim": 3, "schoolNight": 3, "westRanks": 4, "thanks": 6, "pocket": 5,
    "westernCoat": 3, "westThread": 3, "westAlbum": 4
}, "saltwake": {
    "thumbprint": 5, "rungs": 5, "west": 4, "sunDried": 5, "addresses": 5,
    "theOldLamp": 5, "mended": 5, "twoBells": 5, "theSeat": 5,
    "wholeCoast": 4, "theCut": 2, "theNorth": 3, "dayPin": 4
}, "tern": {
    "brassTag": 6, "followBird": 5, "lampMaker": 6, "noSpoiler": 2,
    "rainbow": 6, "runnerPatch": 3, "saltRunner": 5, "fullSack": 4,
    "kitBoots": 4, "visitLoft": 4, "loftWait": 4, "littleCloud": 4,
    "saltSteps": 5, "theLeap": 5, "noHands": 5, "shelfPaint": 2,
    "extraPoint": 3, "teaTime": 3, "coastPrint": 5
}, "decorator": {
    "personal": 2, "firstLead": 4, "otherSide": 4, "newBowl": 5, "invitation": 4,
    "opening": 4, "apology": 5, "forgiven": 4, "twoMarks": 2, "theGift": 4,
    "yourTurn": 4, "tea": 4, "orrin": 4, "talla": 4, "tracks": 4, "reward": 4,
    "firstChest": 2, "duckArrived": 3, "stillWrapped": 2, "mothLocked": 3,
    "pipPlan": 6, "atRest": 3, "lowRoost": 4, "mothCheck": 2, "mothLeft": 2,
    "willReplace": 2, "chairTale": 6, "turnPage": 6,
    "nailStart": 5, "nailMiddle": 5, "nailHoliday": 6, "nextYear": 6, "pieEnd": 6,
    "mothNews": 6, "grandad": 6, "longEnding": 6
}, "kettle": {
    "byTheBells": 4, "cupboard": 5, "houseWithLegs": 5, "saltHint": 4,
    "goldSeam": 3, "borrowers": 5, "emptyShelves": 4, "wrongFoot": 2,
    "clay": 2, "wetGlaze": 2, "fired": 4, "newTenant": 3, "tooBig": 3,
    "goldenCoat": 3, "littleCup": 3, "potSupper": 3, "crumbs": 4,
    "lanternPot": 4, "watchman": 4
}, "sail": {
    "firstMolt": 3, "kid": 4, "goldDrum": 3, "herdSong": 5, "again": 4,
    "highWhistle": 4, "twoPerches": 4, "perchMap": 3
}, "refusal": {
    "imprint": 6, "imperial": 5, "underPress": 5, "oneHand": 6,
    "fortyTwo": 5, "boots": 6, "whichDie": 5, "smithSays": 6,
    "right": 5, "refusal": 5, "chairPlan": 3, "doorway": 5, "guestPrint": 5
}, "orbits": {
    "beneathTheSun": 5, "orbitBook": 5, "orbitHint": 4, "skyPlan": 3,
    "pocketChart": 6, "chartLines": 5, "firstColumn": 2,
    "crossedGlass": 3, "lightHint": 4, "starPlan": 2, "shutSatchel": 5,
    "herRider": 5, "hiddenLadder": 5, "windPlan": 2, "windward": 2,
    "unturned": 5, "jammed": 2, "astronomer": 4,
    "lastGuard": 6, "skyPrint": 6, "satchelPrint": 6
}, "watch": {
    "watchMap": 3, "splitRoad": 2, "citadelFlag": 3, "goatStone": 5,
    "gateGlass": 6, "noBolt": 5, "fiveCups": 6, "eastWall": 5, "eastPaper": 3,
    "cartWay": 5, "goldShed": 5, "stoneRoads": 5, "farBank": 5, "latch": 6,
    "brake": 5, "unaPie": 5, "bessGrind": 5, "coldCup": 5, "shadowGlass": 5
}, "whistle": {
    "lensWarning": 7, "windHowls": 6, "fourBends": 5, "airThrough": 6,
    "waterForEleven": 4, "springPath": 4
}, "portrait": {
    "littlestFrame": 2, "newCoat": 4, "twoEmptyHands": 4, "oakHandle": 3, "bowPlease": 4,
    "keepBoth": 3, "staffPlease": 3, "bowInHand": 3, "keepPracticing": 4, "readEye": 4,
    "aFirstHand": 3, "oneMorning": 3, "closerPlease": 2, "aProfile": 2, "noChanging": 3
}, "hurdle": {
    "watchRules": 8, "aLongView": 4, "ridgePath": 4
}, "pennant": {
    "oneBowlShort": 5, "extraBowl": 9, "sixSpokes": 5, "looseThread": 5,
    "knifeHint": 4, "aPaperBoat": 5, "wornOrNot": 5, "whichJourney": 5, "quiltLesson": 8,
    "aDryCrossing": 4, "aCutSnare": 3, "firstStamp": 5, "threeWheels": 4,
    "forWhoeverDrove": 6
}, "scull": {
    "extraBowl": 8, "sixSpokes": 5, "quiltLesson": 8, "firstStamp": 4, "forWhoeverDrove": 6,
    "soupSpilt": 6, "oarRest": 5, "fromTheCoat": 4, "keepACup": 4, "twoWaysBack": 7,
    "secondCourse": 5, "sixStars": 5, "findTheForge": 4, "tallaLesson": 4,
    "steelAndWool": 6, "woolOnWheels": 6
}, "beeline": {
    "firstString": 5, "copiedString": 6, "underTheKnot": 5, "bothStrings": 5,
    "oldAddress": 5, "readTheCuts": 4, "newAddresses": 3, "underTheInk": 6,
    "newFittings": 5, "hungUp": 4, "supperForSix": 6, "firstOrder": 5,
    "readThePrice": 5, "paidInFull": 6, "returnTrip": 5, "buyOneParcel": 4,
    "sentHome": 4, "bothReceipts": 5, "moneyAndGoods": 5, "awayFromThePress": 5
}, "hinges": {
    "firstString": 6, "copiedString": 6, "oldAddress": 5, "newAddresses": 4,
    "underTheInk": 4, "supperForSix": 6, "firstOrder": 5, "readThePrice": 4,
    "paidInFull": 6, "keptAside": 5, "awayFromThePress": 5
}, "cloudcup": {
    "fullCup": 5
}, "plimsoll": {
    "littleNotice": 4, "theSurvey": 5, "tinyChart": 6, "lowSide": 4,
    "readyToGo": 4, "twoOnShore": 5, "littleHelp": 5, "cupAndRug": 3,
    "theLongRug": 6, "fivePlates": 5
}, "duckling": {
    "borrowWood": 5, "extraLid": 5, "thirteen": 5, "pipsPlan": 6, "heavySide": 4,
    "tooHot": 3, "ivisRemedy": 6, "feltCap": 3, "levelLid": 6, "twoTaps": 4,
    "lateBowl": 5, "otherSock": 6
}, "pail": {
    "meetJemima": 6, "coopersRail": 7, "rivetWon": 5, "fitAndFollow": 4, "firstToMarket": 4,
    "bucketArrival": 5, "bucketPay": 6, "smithsHooks": 6, "threePails": 5
}, "barley": {
    "brakeNote": 5, "theCart": 6, "inTheHem": 6, "middlePage": 4, "brightBarley": 6,
    "wakeMe": 5, "brassShoe": 4, "shopDoor": 4, "cartDone": 4, "gannetReturn": 4, "freeFare": 4
}, "signs": {
    "southFork": 4, "westSign": 3, "directions": 4, "emptyBook": 2, "milkRoad": 2,
    "farmChart": 4, "farmZoom": 2, "withoutNotes": 2, "lookAgain": 3, "passedStone": 3, "passedFarm": 3,
    "millNotes": 5, "recordedFarm": 4, "myNotes": 3, "fortSign": 5, "fortPath": 4,
    "twoRoads": 4, "wayHome": 3
}, "notices": {
    "firstNotes": 5, "boatFirst": 4, "easternLead": 5, "leadMap": 4, "goalZoom": 3,
    "copiedNote": 4, "leadLocal": 2, "leadRegional": 3, "firstDirections": 3,
    "trackedLead": 3, "easternCry": 5, "confirmedCry": 4, "confirmedHall": 5,
    "afterCopy": 3
}, "lamps": {
    "noPatterns": 4, "drawFirst": 5, "crabPattern": 4, "hornPattern": 4,
    "owlPattern": 4, "findTorBird": 4, "oneReady": 5, "firstHanging": 5,
    "gooseKept": 4, "torStory": 4
}, "naturalist": {
    "gannet": 4, "meridian": 4, "blueRail": 4, "gooseBook": 6, "ibexBook": 6,
    "owlBook": 6, "pearTree": 6, "crumbs": 5, "paperGoose": 5, "paperOwl": 5,
    "supper": 5, "watchman": 5
}}


# The long unarmed descent continues the same two journeys without a cut.
RESTS["vesper"] = {
    **RESTS["refusal"], **RESTS["orbits"],
    "heronPage": 5, "mirrorPlan": 3, "heronNotes": 6, "lastFortyThree": 6,
    "roadHorn": 5, "roadWing": 5, "fromVesper": 6, "goldMantle": 4, "wingStitch": 3
}


RESTS["nightprint"] = {
    **RESTS["vesper"], "newShutter": 4, "nightPlan": 3, "littleBoots": 6, "borrowGlass": 6,
    "glassKettle": 4, "missedMarks": 4, "twoBoots": 3, "kettleCaption": 5, "looseWings": 4,
    "aLetterForMe": 3, "threeStamps": 5, "lostFish": 3, "brassRings": 3, "silverFish": 3,
    "cartSupper": 5, "pocketLantern": 6, "lastWage": 4, "kiteStrap": 6, "wingFare": 5
}

RESTS["amber"] = {
    "amberLead": 4, "hobb": 5, "brokenWheel": 5, "chalkBeetle": 5,
    "heelPrint": 5, "overWater": 6, "fairPlan": 4, "sixLegs": 6,
    "ropeMaker": 6, "lampBeetle": 5, "partners": 5,
}

RESTS["merchant"] = {
    **RESTS["amber"],
    "emptyBooks": 4, "firstRun": 5, "fishOrder": 6, "ropesInstead": 5,
    "awning": 4, "travelBook": 4, "windmillCrew": 4, "journeyman": 5,
    "lastWatchTrade": 5, "onTheRoad": 4, "ourShare": 3, "ropeShop": 5,
    "threeSuppliers": 4, "millRunner": 5,
}


RESTS["listener"] = {
    "mudCups":5, "listenLead":4, "rootRhythm":6, "ferrule":6, "oneWinter":7,
    "ovenPage":5, "whitePage":5, "antlerNote":6, "groveChart":4, "breadCrust":6,
    "leafFront":4, "leafBack":4, "springBoots":6,
}


RESTS["nectar"] = {
    "twoEyes": 4, "fourOars": 4, "rootWhisper": 4, "threeNotes": 5, "gardenIndex": 3,
}


RESTS["leaves"] = {
    "blank": 4, "harebook": 5, "lambbook": 4, "fawnbook": 5, "kitebook": 5,
    "quietstep": 4, "trailsTab": 4, "branch": 5, "liveFawn": 4,
    "unseen": 3, "patrol": 5, "watchFeet": 5,
}


def reading_times(path):
    rests = RESTS[path.stem]
    points = path.with_name(path.stem + "-points.txt")
    waits = {}
    seen = set()
    for line in points.read_text().splitlines():
        name, frame, x, z, area, page = line.split()
        if name not in rests:
            continue
        n = 2 * (int(frame) + 1)
        if page in ("0", "1", "2") or n in waits or name in seen:
            raise ValueError(f"Expected a single menu or dialogue at {name}")
        waits[n] = 60 * rests[name]
        seen.add(name)
    if seen != set(rests):
        raise ValueError(f"Missing {set(rests)-seen}")
    return waits


def readalong(path, out):
    waits = reading_times(path)
    with path.open() as commands, out.open("x") as film:
        for tick, line in enumerate(commands, 1):
            film.write(line)
            if tick in waits:
                film.write("0 0 0 0 0 0\n" * waits.pop(tick))
        if waits:
            raise ValueError("Marker outside the game trace")


if __name__ == "__main__":
    if sys.argv[1:] == ["--check"]:
        for name in RESTS:
            reading_times(Path("build") / (name + ".txt"))
        print("PASS reading markers for", len(RESTS), "recordings")
    elif Path(sys.argv[1]).stem in RESTS:
        readalong(Path(sys.argv[1]), Path(sys.argv[2]))
