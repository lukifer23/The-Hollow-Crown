# A little more room

[Release evidence](../VALIDATION.md) · [Outstanding walks](../KNOWN_ISSUES.md#open-travel-reports)

These are unretouched Linux offscreen game frames at the Tekko’s factory setting. The game renders a 480 × 360 world and presents at 640 × 480. Open a picture to see the full panel. The first four pairs use the same controller moment and camera. The last pair deliberately changes the approach.

| Place | Before | After |
|---|---|---|
| Six coals | ![Overlapping roofs](../shots/quiet/homes-before.png) | ![Three separate roofs and windows](../shots/quiet/homes-after.png) |
| Hall of the Last Watch | ![Brass edges touching](../shots/quiet/hall-before.png) | ![Dark seam visible at the center](../shots/quiet/hall-after.png) |
| Drover’s notch | ![A narrow stroke seen edge-on](../shots/quiet/gannet-before.png) | ![Wider letters on the long sign](../shots/quiet/gannet-after.png) |
| The boat at Trestle | ![Narrow red blades](../shots/quiet/oars-before.png) | ![The brass stamps have a wider red rim](../shots/quiet/oars-after.png) |
| Ivi’s easel | ![Traveler in front of a dragon](../shots/quiet/easel-before.png) | ![Six dragons visible together](../shots/quiet/easel-after.png) |

The town roof overhung the miniature houses. Cutting the eaves to scale and separating the window trim takes the [flash check](../../tests/twice.c) from 110 affected interior pixels to zero on warmbrick frame 9,961. The brass joint goes from 85 to zero and the lettering from 53 to 10 on Odyssey frames 71,161 and 105,481. These are targeted camera perturbations on the same input. Single pictures alone cannot demonstrate motion stability.

At the boat launch, a name on each oar should still look different from one name on the prow. The wider tips leave 2,153 red pixels around the stamps, up from 1,734 in the same crop of Odyssey frame 338,802. The [two boat checks](../../tests/graphics.py) still require more than 1,750 on one boat and fewer than 100 on the other.

The group portrait uses the revised walk and framing in everybody. Check whether a player can pick out each dragon at arm’s length. Physical readability and an unaided player’s reaction are separate questions.
