# What the Bees Ordered

[Gallery](../GALLERY.md) · [Find both boxes](../guide/orders.md) · [How we checked](../archive/releases/1.69.md)

## A bell with no handle

[Walk up to the hive](../shots/orders/hives.mp4) · 13 seconds with game sound

Orrin can wait a minute. The bees have sent someone to inspect their parcel.

| Windmere, on the way to Brindlewick | Bellwater, coming the other way |
|---|---|
| ![A gold bee crate in front of the mill. The traveler is still following Orrin.](../shots/orders/beeline-crateByRoad.png) | ![A blue crate in front of the inn with a pair of hinges on top.](../shots/orders/hinges-crateByRoad.png) |

![A bee walks around a bell and gives up. The two labels stay side by side.](../shots/orders/beeline-firstString.png)

![The copy goes in the journal. You can follow the other box or keep your old directions.](../shots/orders/beeline-copiedString.png)

## Three brass wheels

Talla’s bench is the one with the handle. You can try a stamp, read a clue and try again.

| By the forge | A clue for the first line |
|---|---|
| ![The press stands in the street west of the smith.](../shots/orders/beeline-emptyBench.png) | ![A wrong address. A question about the apple trees appears below it.](../shots/orders/beeline-readTheCuts.png) |

<details>
<summary>See what came back and how a sale works</summary>

## Everybody tries the shutters

![A bee tries both ways through. The receipt says to visit Hettie next.](../shots/orders/beeline-hungUp.png)

[Send glass and buy tea](../shots/orders/trade.mp4) · 34 seconds with game sound

| One load to send | Check the price before signing |
|---|---|
| ![Talla offers ten coins for one piece of sky glass.](../shots/orders/beeline-firstOrder.png) | ![The written offer shows how the pack and purse will change.](../shots/orders/beeline-readThePrice.png) |

![The press has a bright new sight and a case for the orders.](../shots/orders/beeline-workingBench.png)

The first traveler spends eight of the ten coins on tea. Another owns a share and has helped the timber cart. That gets the same parcel home for six.

| Just starting out | Coming back after a long journey |
|---|---|
| ![Two coins left after buying Sun tea.](../shots/orders/beeline-sentHome.png) | ![The book shows both savings, one coin each.](../shots/orders/odyssey-returningPartner.png) |

## A supper can wait

On the other trip, Hettie buys a trout. Seven coins won’t cover the meal. The traveler keeps all seven and checks the same parcel from the road.

| At the crate | From Money |
|---|---|
| ![The supper stays in the book when the traveler can’t afford it.](../shots/orders/hinges-keptAside.png) | ![The same price with an option to pin the press.](../shots/orders/hinges-awayFromThePress.png) |

</details>

## Two views on earlier roads

<details>
<summary>See the answer to the eighth lantern and a repair in Emberfall</summary>

The lantern sways. Its light used to swap sides as it passed upright. The second pair shows what happened to the camera on a walk to the hot stone. The washing still hangs between the houses, now up by the roofs.

| Before | After |
|---|---|
| ![The right side of the eighth lantern goes dark.](../shots/orders/lampBefore.png) | ![The gold paper stays bright under the star’s smile.](../shots/orders/topsy-numberEightWinks.png) |
| ![The near edge of a towel cuts across the traveler’s head.](../shots/orders/washBefore.png) | ![The whole traveler and the door of Emberfall are in view.](../shots/orders/washAfter.png) |

[Matched inputs](../archive/releases/1.69.md#two-older-views) on Topsy and Treasures. The left-hand views come from the failed development build.

</details>

## Two presses at the forge

Pip’s duck and Talla’s address book are within a few steps of each other. Turn toward the one you want and check the words beside **A**.

| The awning cut across the duck | The same approach with room for the camera |
|---|---|
| ![A striped canopy hides the red press despite the correct action prompt.](../shots/orders/duckBefore.png) | ![The duck and the front of the stand are visible above the prompt.](../shots/orders/duckSame.png) |

[The revised walk](../../tests/settingwalk.c) stops as soon as the prompt appears. Turn to face the new press, then come closer to the duck.

| First stop | Closer in |
|---|---|
| ![Both stands, with Pip’s duck on the right.](../shots/orders/duckling-workbench.png) | ![The handle is visible over the traveler’s shoulder.](../shots/orders/duckling-duckClose.png) |

[Beeline, Hinges](../../tests/parcelwalk.c) and [Odyssey](../../tests/odyssey.c) on the desktop offscreen renderer at 640 × 480. The clips leave the pages open for reading. These are controller recordings. [Handheld checks](../TEKKO.md#what-each-unit-ran) are separate.
