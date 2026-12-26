[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](hearth.md) · [Next](post.md)

> Historical record through 1.33. Consult the [current guidance](../../ARCHITECTURE.md) before acting on it.

<!-- retained text begins -->
## Walking with somebody

[together.c](../../../src/game/together.c) has the walks, the tricks and the circus, and [render/together.c](../../../src/render/together.c) draws them. Whoever's with you is `WALK_MATE`, a site that moves: `liveSite` puts it wherever `g->together` says they are, and `nearest` only picks it when you're facing them and there's nothing else to press.

They follow the footprints you leave, so they never have to find a way round anything. If you stop, they stop, even if you turn round. If you're suddenly somewhere else, so are they. `goodForTwo` says which places they'll come to: anywhere outdoors that isn't in the sky. Riding hides them, and they're there when you get down.

A trick is three presses in `petTricks`, with the line for nearly and the line for done. What's saved is in `p->together`: out walking, six places, nine tricks and the circus.

## Osier and the rowing boat

[lakeplan.c](../../../src/game/lakeplan.c) knows what's dry and what isn't. `decks` is every board you can stand on, `osierSolid` keeps people on them, and `boatClear` keeps the boat off them. [homecoming.c](../../../src/game/homecoming.c) has the wishes, the houses and the boat's movement, and [render/homecoming.c](../../../src/render/homecoming.c) draws all of it. The land is drawn once and kept. The lake, the boats and the people are drawn each time.

While you're `rowing`, `rowStep` takes the place of `travel` and `osierCamera` takes the place of the usual one. The boat's position isn't saved. `safeProfile` puts you on the jetty, so a console that's switched off in the middle of the lake opens on dry boards. `tieUp` finds the nearest dry place to step out.

The three houses are visiting rooms like the ones in More Open Doors, from `FIRST_LAKE` on. What's saved is in `p->lake`: seven wishes, three houses and their roofs, the boat's color and name, the basket, and whether everybody's home.

## The fair and the bench

[fairplan.c](../../../src/game/fairplan.c) knows where the pegs and the tin snowmen are, and which lanterns are up. [snowfair.c](../../../src/game/snowfair.c) has the three games, the bench and the supper, and [render/snowfair.c](../../../src/render/snowfair.c) draws them. Every game asks `fairplan.c` where things are, and so does the picture, so what you aim at is what you hit.

What's saved is in `p->made`: twelve things made, six lanterns won and hung, five dishes, the grips you've got on, and whether there's been a supper. `p->fairBest` has the best score at each game. A lantern from a game is only allowed with a score that wins it.

Handmade hats and coats aren't bought, so `ownsFinery` and `canWear` ask `handMade` about them. `BY_HAND` marks the three coats, and a price of nothing marks the hats. Asking about one you haven't got calls `wayToTheFair`.

## The teapot

[teaplan.c](../../../src/game/teaplan.c) has the rock, the rings and where the sheep stand. [teapot.c](../../../src/game/teapot.c) has the chapter, the flight and the herding, and [render/teapot.c](../../../src/render/teapot.c) draws all of it.

**A flight has already landed.** Taking the spoon moves the traveler to the other end first, and the flight is a page on top of that. Whatever happens to the power on the way across, the save is standing somewhere sensible.

The sheep aren't saved, only whether they're in. `sheepAim` tells a sheep which way the gap is, round the fence if it has to be, and a sheep that's been walked into a corner nips back past you. Everything else they do is walking away from you.

`p->teapot` has thirteen steps and the best flight. Two things grew to make room for the islands: `p->moreBells` carries on from `p->bells`, and `p->heardTunes` has a third word. `bellRung` is the only way to ask about a bell.

## The sea

[seaplan.c](../../../src/game/seaplan.c) has both places and what's solid in them. [sea.c](../../../src/game/sea.c) has the chapter, the gutters, the bouncing and the Plug, and [render/sea.c](../../../src/render/sea.c) draws all of it.

**A spoon can go to more than one place,** so `wayTo` isn't enough to say where it leads. `potToward(site, goal)` says which stop gets you closer. Anything that follows a route in its head has to ask it, and `stepsAgree` in [discover.c](../../../tests/discover.c) checks that every step of this chapter ends up where it should.

`p->wave` has thirteen steps. Which way the gutters have been left isn't saved, only that they've been right.

**Maps of rooms shrink to fit** in `underMap`, whatever scale somebody picked or forgot to pick.

## The playground

[dawdleplan.c](../../../src/game/dawdleplan.c) has both places and what's solid in them. [dawdle.c](../../../src/game/dawdle.c) has the chapter, the line, the seesaw and the Headwind, and [render/dawdle.c](../../../src/render/dawdle.c) draws all of it.

**Small clouds move.** `smallCloudAt` says where one is standing now, and `siteNow` asks it, so talking, the compass and the map all agree. A half-finished line isn't saved.

**The Headwind keeps its own time.** Every five and a half seconds or so it takes a breath and shouts, whether it can see you or not. `behindDesk` is the only thing that decides whether you're sheltered, and the green patches on the floor come from the same desks.

`p->playtime` has eleven steps.

**`throwsBlots` in [encounters.c](../../../src/game/encounters.c)** lists everybody who throws three things at once. The lines on the floor and the words on the screen read the same list, so they can't disagree.

## Upside down

[topsyplan.c](../../../src/game/topsyplan.c) has both places and what's solid in them. [topsy.c](../../../src/game/topsy.c) has the chapter, supper, the lanterns and the Chandelier, and [render/topsy.c](../../../src/render/topsy.c) draws all of it.

**Everything is built the ordinary way up, then turned over.** `turnOver` gives the whole town half a turn, so one list of houses does for both places. `byTheKnees` flips one person where they're hanging, and puts every triangle's corners back in the right order.

**The needle knows more than the save does.** Which course you're on and which lanterns you've looked at aren't saved. `topsyNow` works out the next one, and `questStep` asks it.

**The candles come back.** `candlelight` lights them again when the dark runs out. Putting one out is worth something once a visit.

`p->topsy` has twelve steps.

## Taking the color out

[umplan.c](../../../src/game/umplan.c) has both places, what's solid in them and what's on each card. [um.c](../../../src/game/um.c) has the chapter, the cards, the boxes and the Dust Bunny, and [render/um.c](../../../src/render/um.c) draws all of it.

**Um is built in color, and then washed.** `wash` turns whatever's just been drawn into pencil. Each quarter is drawn once and kept in graphics memory, gray or colored. For a second and a half after you find a pair, `ripple` draws it again every frame, with the color spreading out from the middle. Faces are printed separately, so they're washed separately.

**The needle remembers cards you've seen, and only those.** `nextCard` sends you to a match if you've already looked at it, and to a new card if you haven't. From any two cards, following it finds all four pairs in 13 more or fewer.

**Under the rug.** `underTheRug` moves the Dust Bunny from rug to rug. The other two lumps are only drawn.

`p->um` has fifteen steps.

## Hiding, and nine stars

[skyplan.c](../../../src/game/skyplan.c) has the Dark Bit and who can see what. [skyful.c](../../../src/game/skyful.c) has the chapter, the counting, the page with the stars on and the Shush. [render/skyful.c](../../../src/render/skyful.c) draws them.

**Where the seekers are depends only on the time left.** `seekerAt` works it out from `hiding`, so there's nothing to save and nothing to drift. `seekerSees` needs three things: close enough, looking your way, and no rock on the line between you. The test hides by looking a few seconds ahead, and it's never found.

**Your constellation is two words.** Nine places on a ten by six grid, six bits each, and four bits for the name. `validSkyful` wants nine different places. The order matters, because that's how they're joined.

**The sky** is drawn with rectangles, as it always was. Once everybody's out there are 2,600 of them round the isles and 1,100 at home, and only the ones in view are sent.

`p->skyful` has fifteen steps, and `p->us` has the stars.

<!-- retained text ends -->

[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](hearth.md) · [Next](post.md)
