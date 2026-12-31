# Tekko One field notes

[Release checks](VALIDATION.md) · [Measurements](PERFORMANCE.md) · [Earlier device records](archive/hardware/README.md) · [Rollback inventories](archive/handoffs/01-133.md)

## Keeping your place

Choose **Save and return to title** in Pause, wait for the title, then exit. On a configured handheld **Start + Select** returns to the launcher. Use its power icon and confirm shutdown. A tap on Power can leave the system running.

If a save fails, keep the unit charged and try **Save now**. Free space alone cannot prove the card is writable. If the warning persists, leave the session intact. Avoid power cycling, deleting a bank or forcing a read-only card writable. Preserve every readable bank and the storage image privately before any repair. [Prior battery and FAT incident](archive/hardware/early.md#if-the-battery-runs-out)

## What each unit ran

The labels refer to the owner’s three units. A common board model or a reused serial port cannot distinguish them. Match the local per-device inventory, installed manifest and rollback chain. These records do not indicate a live connection.

| Unit | Installed and last confirmed start | Latest released build tested in isolation and benchmarked | Backup status | Still open |
|---|---|---|---|---|
| Original | [2.0](archive/releases/2.0.md#installed-on-the-original-and-second), 1,628 ms, startup only | [1.125, Odyssey](archive/releases/2.0.md#tried-on-the-handhelds). [1.125, Lamp, Adventure and Midwinter](archive/releases/1.125.md#handhelds). [1.124, Lamp, Adventure and Midwinter](archive/releases/1.124.md#handhelds). [1.119, Lamp, Adventure and Midwinter](archive/releases/1.119.md#handhelds). [1.109](archive/releases/1.109.md#handhelds). [1.107](archive/releases/1.107.md#handhelds). [Earlier isolated runs](archive/releases/1.101.md#original-tekko). | Private backup verified. [1.124](archive/releases/1.124.md#installed-on-the-original) with matching banks at `.pre-1125`, [1.119](archive/releases/1.119.md#installed-on-the-original) with matching banks at `.pre-1124`, [1.109](archive/releases/1.109.md#installed-on-the-original) with matching banks at `.pre-1119`, [1.107](archive/releases/1.107.md#installed-on-the-original) with matching banks at `.pre-1109`, [1.106](archive/releases/1.106.md#installed-on-the-original) at `.pre-1107`, [1.101](archive/releases/1.101.md#installed-on-the-original) at `.pre-1106`. [Earlier pairs](archive/releases/1.101.md#installed-on-the-original). | Re-identify before use. |
| Second | [2.0](archive/releases/2.0.md#installed-on-the-original-and-second), 1,596 ms, startup only | [1.125, Lamp, Adventure and Midwinter](archive/releases/1.125.md#handhelds). [1.124, Lamp, Adventure and Midwinter](archive/releases/1.124.md#handhelds). [1.119, Lamp, Adventure and Midwinter](archive/releases/1.119.md#handhelds). [1.109](archive/releases/1.109.md#handhelds). [1.107](archive/releases/1.107.md#handhelds). [Earlier isolated runs](archive/releases/1.105.md#handhelds). | Private backup verified. [1.124](archive/releases/1.124.md#installed-on-the-second) with matching banks at `.pre-1125`, [1.119](archive/releases/1.119.md#installed-on-the-second) with matching banks at `.pre-1124`, [1.109](archive/releases/1.109.md#installed-on-the-second) with matching banks at `.pre-1119`, [1.107](archive/releases/1.107.md#installed-on-the-second) with matching banks at `.pre-1109`, [1.106](archive/releases/1.106.md#installed-on-the-second) at `.pre-1107`, [1.105](archive/releases/1.105.md#installed-on-the-second) at `.pre-1106`. [Earlier pairs](archive/releases/1.105.md#installed-on-the-second). | Re-identify before use. |
| Third | [2.0](archive/releases/2.0.md#installed-on-the-third), 1,607 ms, startup only | [2.0, Lamp and Adventure](archive/releases/2.0.md#installed-on-the-third). [1.101, lamp](archive/releases/1.101.md#third-tekko). [Earlier isolated runs](archive/releases/1.101.md#earlier-third-tekko-tests). | Private backup verified. [1.101](archive/releases/1.101.md#installed-on-the-third) with matching banks at `.pre-20`, [1.89](archive/releases/1.89.md#installed-on-the-third) with matching banks at `.pre-1101`. [Earlier pairs](archive/releases/1.101.md#installed-on-the-third). | Recheck fast arrivals by waybell. The page check passed. |

[Both 1.46 installations](archive/releases/1.46.md#installed-on-the-original-and-second) left their prior recovery pairs intact. Before this update, the second last launched [1.28](archive/validation/31-128.md#physical-128) in 3,385 ms, keeping 1.27 at `.pre-128`. It ran [1.31 sixkinds](archive/validation/32-131.md#physical-131) in isolation and was absent at installation.

Earlier original recordings include [1.45 fair and music box](archive/releases/1.45.md#original-handheld), isolated. [1.44b travel and endurance](archive/releases/1.44b.md#original-handheld), isolated. [1.44a workshop and travel](archive/releases/1.44a.md#original-handheld), nine isolated segments with reload. [1.44 magic and arrival recordings](archive/releases/1.44.md#original-handheld), isolated. [1.43b clock and arrival recordings](archive/releases/1.43b.md#original-handheld), isolated automatic playback. [1.42 end of footlights](archive/releases/1.42.md#installed-on-the-original-and-third) and [1.41 end of thirdcup](archive/releases/1.41.md#installed-on-the-original-and-third), including reload. Earlier [1.33 peak](archive/validation/32-131.md#physical-133) and [1.34 candidate](archive/releases/1.34.md#matched-full-peak-runs).

The [original’s 1.45 installation](archive/releases/1.45.md#installed-on-the-original) preserved 1.44 with its saves at `.pre-145` and a verified private backup. The [original’s 1.44 installation](archive/releases/1.44.md#installed-on-the-original) preserved 1.42 with matching saves at `.pre-144` and a fresh private backup. On the original and third, the 1.42 installation verified off-device copies and preserved [1.41 with matching saves](archive/releases/1.42.md#installed-on-the-original-and-third) at `.pre-142`. Both retain [1.32](archive/releases/1.41.md#installed-on-the-original-and-third) at `.pre-141`. The [earlier 1.32 installations](archive/validation/32-131.md#physical-132) still have 1.31 at `.pre-132`. Rollback requires the matching pair. Keep any later progress separately.

No exhaustive physical run of every journey or new unaided human playtest is recorded for any unit. The complete 1.34 command suite ran on the host. Each physical result above covers one specific route or startup. Keep [player observations](PLAYTESTING.md) separate. Preserve [prior launcher backups](archive/hardware/home.md#home-menu), [all earlier pairs](archive/handoffs/01-133.md) and [changes since 1.28](archive/hardware/home.md#kept-since-128).

## Earlier isolated runs on the third handheld

* [1.41 full thirdcup and odyssey ending on A, thirdcup ending on B, bookcase and thirdcup on D](archive/releases/1.41.md#third-handheld).
* [1.40 fox runs on A, fair and workshop on B](archive/releases/1.40.md#third-handheld).
* [1.39 final yard and bridge endings](archive/releases/1.39.md#third-handheld), plus full yard and bridge ending on the first build.
* [1.38 final 2,027 frames of midnight and 2,154 of odyssey on both builds, plus two diagnostics](archive/releases/1.38.md#third-handheld).
* [1.37 full casebook, the last 1,545 frames of odyssey and two matched comparisons](archive/releases/1.37.md#third-handheld), all temporary.
* [1.36 full nightpost and the last 3,424 frames of odyssey](archive/releases/1.36.md#third-handheld), both temporary.
* [1.35 roost from the chalk](archive/releases/1.35.md#third-handheld), two candidate comparisons and a page experiment.
* [1.34a crosswinds return](archive/releases/1.34a.md#third-handheld), also full crosswinds and two odyssey segments on earlier candidates.
* [1.34 peak](archive/releases/1.34.md#matched-full-peak-runs), [late replay](archive/releases/1.34.md#repeating-a-late-check) and [diagnostic odyssey](archive/releases/1.34.md#a-sustained-journey-on-the-third-tekko).

## Build for the board

Use Zig 0.14.1, GNU Make, readelf, SDL 2.32.10 headers and the matching ARM SDL2 library. Set ZIG, SDL_HEADERS, TEKKO_SDK and ARM_ROOT in ignored .env.local. Run ./build.sh tekko, ./build.sh emulate and ./build.sh package from the root. The standalone archive is build/First-Light.tar.gz. The [build reference](BUILD.md) and [ABI notes](archive/hardware/staging.md#build) cover dependencies. Never ship the SDK, the link stub or real saves.

## Shorter repeat checks

For an isolated iteration, [export a proven segment](BUILD.md#repeat-a-late-test-without-replaying-the-whole-game-on-the-handheld) from a real return to title. Match the ARM binary, trace, command count and all seed banks. Use a new temporary directory, supply only the generated banks and keep --card-test. Record where playback began. A segment cannot establish the complete journey. For an update, [reuse only verified files](../tools/update.py) from the matching prior test folder. Require an empty new destination and verify both manifests after assembly. The standalone archive remains the reference.

## Launcher and updates

On configured units move **Down three times from Barrelwing**, then press **A**. The game path is /home/player/hollow-crown-preview. Its real data directory is /home/player/.local/hollow-crown-preview. Leave the home menu and other games untouched.

1. Check the host’s USB identities, serial port ownership, terminals and any transfer. Use one authorized [goodluckOS USB console](https://github.com/CodeZombie/goodluckOS#usb-tty). Linux permission to open the port is separate from the handheld sign-in. Keep both out of logs. No simultaneous MTP or second broker. Confirm the specific device against private records. Stop at any ambiguity or sign of play.
2. Check board and architecture, appctl status, battery, memory, both free-space readings and the actual /home/player mount flags. Require appd running, launcher populated, application empty, writable card and writable player data parent. Compare the installed manifest and hashes of the existing launcher and rollback copies. Repeat the idle check before each transfer, launch and switch.
3. Verify the release hash, manifest, executable and archive member list. Reject unexpected paths, links and duplicate names. Use a fresh directory on the player partition. Verify the transferred bytes before unpacking with tar --no-same-owner --no-same-permissions -xzf. Run sha256sum -c SHA256SUMS and compare the manifest itself to the host. A [verified small transfer](archive/hardware/staging.md#smaller-test-transfers) may reuse an exact known base. Its assembly directory must also be empty.
4. Flag long planned waits to anyone watching before playback. The [night watch in March](archive/releases/1.68.md#third-tekko) stands still for over two minutes. Check the recording and bench progress through the same operator before treating a quiet scene as a stall. Supervise the staged executable by absolute path through appctl launch-application. Use --bench with a new CSV, --card-test, --tekko, --width 480, the certified --trace, half its even line count for --frames and the matching --verify-ROUTE. Use --verify-story for adventure and --verify-inscribe for visor. The installed launch.sh points to the installation even when called from another folder. Never give a replay --data or a player profile. Wait for the launcher to return and verify progress, rewards, reread, frame count and log. Keep measurements and test files separate from saves.
5. Before an install, make and verify a private off-device copy of the complete player data directory, including settings, both banks, any .erased markers alongside .save files, and recovery files. Compare every name and hash before and after switching. Keep erased slots erased. Check free space for the new copy and a full rollback. Keep the previous application and a matching copy of its save directory at a new unused .pre-RELEASE suffix. Do not overwrite an existing pair. Preserve all older pairs and launcher backups. Recheck hashes and supervisor, switch on the same filesystem, sync and verify again. On a failed switch restore the matched copy. Preserve later player data separately before any rollback.
6. Once installed, verify startup at the title without automating the traveler. Record startup and check profiles against the backup. Keep the installed version distinct from isolated tests. Clean up only positively identified disposable files after retrieving and checking results. Verify idle, sync and release the console cleanly before disconnection.

[Details of the supervised launcher](archive/hardware/home.md) · [Historical replay instructions](archive/hardware/staging.md) · [Known issues](KNOWN_ISSUES.md)

## Earlier section links

Old bookmarks land beside the file that holds that section. [Full index](archive/hardware/README.md)

* <a name="ga36-mb-preview"></a><a name="if-the-battery-runs-out"></a><a name="preview-boundary"></a>[Hardware history, battery recovery and test journeys](archive/hardware/early.md)
* <a name="build"></a><a name="smaller-test-transfers"></a><a name="standalone-installation"></a>[Build, transfer and standalone procedure](archive/hardware/staging.md)
* <a name="home-menu"></a><a name="installation-record"></a><a name="revert-only-the-menu"></a><a name="kept-since-128"></a>[Home menu and rollback history](archive/hardware/home.md)
