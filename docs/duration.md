# How long is a journey?

[Playtest cards](PLAYTESTING.md) · [A traveler’s clock](guide/controls.md#time-in-avarra) · [How it works](architecture/progression.md#the-clock)

There are no unaided play durations here yet. A person can put down the book, spend the evening fishing or take a wrong turning. All three are missing from the timings below.

## What counts as finishing

* The current campaign ends when the [bell at home](../src/game/table.c) rings after the decision about daylight. The table needs the news from Quill and the guests’ evidence. Sharing the dawn and returning the hours are alternatives. The [shorter recording](../tests/adventure.c) goes by Owlhold, the March, Emberfall, Blackroot, the coast and the capital. It includes some detours. It makes the first choice. You can keep playing.
* [Odyssey](../tests/odyssey.c) uses one traveler, a different answer and many more visits to earlier places. It finishes all 89 story pages in 1.70. The bell divides that single recording into two parts. It also appears in Meeting and several other recordings. Count it once.
* The book leaves room for other goals. Count finding the waybells, catching every fish, the bestiary, recipes and home collections separately. Ask what a player considers a finished home or a successful business. Finishing the stories leaves many of these open.
* A second way through a trial, case, dive or dragon flight can share almost the whole opening with the first. Time the new part from a known branch. Keep repeat fishing, farming, flights, performances, optional combat practice and house arranging open-ended. [Another Dawn](../src/game/again.c) starts a separate road.

## Scripted examples through 1.70

Run `./build.sh trace` and `python3 tools/journey_time.py`. Each pair of controller steps advances 1/30 simulated second. The first home bell marker separates the columns.

| Recording | Frames to the bell | Further frames | Whole recording in simulation seconds |
|---|---:|---:|---:|
| Meeting | 57,775 | 116 | 1,929.70 |
| Odyssey | 201,821 | 181,926 | 12,791.57 |

[Plimsoll](../tests/buttonwalk.c) finds all four passengers from the noticeboard. The recording lasts 1,798 frames (59.93 simulated seconds), including leaving midstream and the start of a replay. [Cloudcup](../tests/neighbors.c) spends much longer out on the road with Sasha and Stellum before a wet crossing, 10,221 frames (340.70 seconds) in all. The [film](gallery/button.md) gives you extra time to read.

[Beeline and Hinges](../tests/parcelwalk.c) cover the same delivery from opposite ends. The orchard, a sale and a purchase take 5,700 frames (190.00 simulated seconds). The inn, a fishing trip and an unpaid return take 5,101 frames (170.03 seconds). Odyssey also makes a delivery. The [film](gallery/orders.md) leaves extra reading time.

[Pennant and Scull](../tests/driverwalk.c) share the approach through Owlhold and the complete quiet walk. The first takes 5,451 frames (181.70 simulated seconds). The second adds 2,486 frames for a spill, change of boats, guard duty and a trip to see Talla. They count as one story.

[Portrait](../tests/sitwalk.c) runs for 1,015 frames (33.83 simulated seconds). The [film](gallery/portrait.md) holds the pages open for reading. The walk includes one opponent from Hurdle. Odyssey now spends 34 extra frames looking through the pages and trying a spare. These are fast button presses, well short of the time to read five pages.

[Whistle and Hurdle](../tests/flockwalk.c) both visit the Tooth Gate from a new game. The repair takes 1,043 recorded frames (34.77 simulated seconds). The armed route includes a retreat and takes 1,586 (52.87 seconds). These are alternatives. Odyssey also fights the watch. The [clips](gallery/tooth.md) leave time to read.

[Pail](../tests/cratewalk.c) takes 1,846 frames (61.53 simulated seconds) from a fresh start through the optional hoop fight and a delivery. [Duckling](../tests/settingwalk.c) starts afresh, builds a wheel instead and stays to help Pip (1,525 frames, 50.83 seconds). Odyssey also unloads the buckets and sets the table. Counting all three would triple the delivery. Waiting for supper advances the town clock. The [film](gallery/setting.md) adds pauses to read.

For example, Millrace shares the road to Joss with other journeys, then spars with Whorl. Odyssey goes to the table instead. Adding the two totals would count the common stretch twice and include two ways to open the same catches.

Hammer reaches Talla’s letter at frame 48,356 of 50,627. Most of that route is a shared opening. Odyssey goes under the floor while Hammer takes the loose arm. The two repairs pay only once.

These are two examples of what already knowing the route buys you. They include scripted waits, repeated checks and very fast page turns. They measure neither a shortest path nor the time to read a page. The [device recordings](PERFORMANCE.md) time presentation, which can run faster or slower than simulation. Summing tests would count shared roads repeatedly.

The [fair](guide/thursday.md) has two town orders, three gold edges and a repeatable cottage show. Thursday uses 21,928 presented frames including the approach. The 321,885-frame Odyssey in 1.45 already includes another order and a home performance. Count shared opening and travel once and report repeats separately.

[Long Table](guide/longtable.md) takes 10,130 presented frames including the lamps. Odyssey already knows the lamps and boards with old friends. It takes the other compass arrangement. The 329,371 frames in that 1.46 recording include both the fair and this voyage. Neither route times a reader thinking about the case.

[Tallrain](guide/tallrain.md) takes 14,386 recorded frames from an empty slot through the voyage, the keeper and the return. That includes the first crossing. Odyssey in 1.47 takes 333,398 frames and chooses the ropes after trying the floor. The two totals overlap. Neither measures how long someone spends thinking about a strip or learning a catch.

[Sundrift](guide/sundrift.md) takes 16,152 recorded presentations from an empty slot, including the first voyage and the peaceful ferry crossing. The 336,788-frame connected Odyssey includes its own voyage, river and second garden. The two gardens are alternatives. Counting both routes would repeat most of the outbound trip. A first attempt at the dials, reading the notes, practicing a six-move pour and time at tea have no observed player duration yet.

[Trestle](guide/trestle.md) uses 20,052 presentations from an empty slot, including the earlier crossings. Odyssey in 1.49 runs 340,197 frames. The isolated replay for Netty’s letter takes the final 3,417 frames, including eight before the notice. One route uses the bunting, the other pays Venn. The namings are alternatives. Waiting at the bell is a choice and the line game can be repeated freely. The recordings cannot tell us how long an unaided deduction takes.

[Farstep](guide/farstep.md) takes 23,340 presentations from an empty slot, including Trestle and the outbound voyage. Odyssey in 1.50 has 343,336 frames through the fourth land. The 3,148-frame cut starts just before the notice. Both scripts try both crossings. Only one is needed. Choosing the other trail requires another traveler or starting over. Neither the reading time nor the number of voluntary attempts at a quiet or clean crossing has been measured with a player.

[Threads Together](guide/threads.md) takes 27,770 recorded frames from an empty slot. The last 4,431 begin by the loft. Odyssey spends 4,466 on its corresponding stretch. Both go on to collect the four buttons and try a sleeve again. One crossing is enough for the story. Only one of the four destinations can be Nettle’s first. Allow for an actual reader’s choice of hints, detours and extra turns.

[Home by Supper](guide/supper.md) runs 33,677 frames from a fresh traveler in pearleaf. The final 5,909 start at an earlier save near the end of Threads Together. Odyssey’s other ending takes 5,371 frames from its own return point. These segments include the trip back to Brindlewick. Both travelers need only one invitation. Their last customs exclude each other. The clock, faster stew runs and the remembered supper are optional.

[Ashbank](guide/ashbank.md) and the [Grey Mile](guide/greymile.md) share warmbrick. Its 6,960 frames include the 3,740 from the bakery trip. In Odyssey the two extensions take 2,683 and 3,129 more frames than the preceding versions. Replaying from a slightly earlier pair of banks takes 2,685 and 3,139. Do not count either lead-in twice. The watch, fire, letters and lift choices can take a different order in play.

[The Debt of Bells](guide/abbey.md) adds 2,382 frames to warmbrick (9,342 total) and 2,026 to Odyssey (360,992 total). Both hear the same case. One climbs the choir, the other opens the rose. The gallery holds some pages for reading and adds no journey time.

[The First Furnace](guide/furnace.md) extends warmbrick by 2,497 frames to 11,839 and Odyssey by 2,805 to 363,797. Both try all the repairs. One balances the gauges and takes the night shift, the other catches the hammer and chooses afternoons. The four hundred frames in the film are already in Odyssey.

[The Audience](guide/audience.md) adds 1,727 frames to warmbrick (13,566 total, letter returned sealed) and 2,254 to Odyssey (366,051 total, Abbey evidence). The latter’s isolated run starts nine frames before the old ending. The film’s 297 frames are a subset too. The traveler may test the relay before or after answering. Neither script measures a reader’s pace.

[The House of Winter](guide/winter.md) takes warmbrick to 15,959 frames and Odyssey to 368,817. The first coordinates the crews and takes the brick cart. The second faces the armor and puts two stewards on watch. The visits to the same court, stair and table overlap. Count one breakfast per ending.

[Practice](guide/practice.md) takes warmbrick to 18,809 frames and Odyssey to 371,553. The extra 2,850 and 2,736 simulated frames include two different pairs of trials and different errands. Both return to Malka and the jig. A player can finish with any lower and any upper mark, take as long as they like on the sled or try again for a star. These are scripted examples. No human duration has been measured here.

In 1.62 the same home bell falls at the same frame. Odyssey ends at 371,568. A changed recording adds 15 frames after the bell. The short trip to Reed and the longer detour overlap, too. Neither is extra time to add to a campaign.

## What to record next

With permission, mark a broad starting point, which road the player chose, the point they stopped and approximate elapsed time excluding breaks. Separate reading, menus, exploration and retries when obvious. Compare an ordinary first ending, an ending with side stories, a personal collection goal and a voluntary return visit separately. Record the number of observations, assistance and range before quoting any estimate. Leave private notes off the public repository.
