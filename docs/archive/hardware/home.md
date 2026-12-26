[Current page](../../TEKKO.md) · [Contents](README.md) · [Previous](staging.md)

> Historical record through 1.33. Consult the [current guidance](../../TEKKO.md) before acting on it.

<!-- retained text begins -->
## Home menu

![The Hollow Crown](../../shots/crown-card.png)

On any of the three configured units, go **Down three times from Barrelwing → A**. Doom is still available under **X → Left → Native**. The new button uses the existing library's supervised handoff after SDL teardown. Its entire command is `/home/player/hollow-crown-preview/crown --data /home/player/.local/hollow-crown-preview`. The stock menu, the other games and their manifests stay intact. The application package does not contain or require a menu.

The optional `bash packaging/launcher/build.sh` after `./build.sh tekko` uses an authorized copy of the owner's existing home3 output. Set `HOME3` if it is outside the default sibling location. Requires the pinned inputs listed in adapt.py, /usr/include/SDL2, host SDL2 and zlib development files, Pillow and the same fonts as the game. It writes **only** to ignored build/menu. Do not publish or package its generated files. It checks the untouched ARM executable byte for byte before accepting the build, then checks the new binary's imports and the host menu's pixels, inputs, launch request and fallback behavior. A link-only interface names the existing system libz.so.1. It never ships.

### Installation record

* The third unit went from 0.63 to 0.68 after a separate storage repair. The staged road-sign run and installed lamp run used disposable profiles. Verified both manifests, the previous save copy, live game directories for all three titles and the launcher. Retain both `.pre-068` directories and the off-device recovery copy.

* The third unit matched the original selector and running home hashes. It received the complete 0.63 package in three checked parts. Verified the combined archive and staged manifest, ran the bell story, promoted the application, then verified the chimes quest. The original menu and selector were backed up and compared before activation. A second verification started the new home and found all four Doom entries in the library. No step created a character in the player's slots. Keep the rollback pair under `.local/hollow-crown-menu`.

* The second unit matched the selector and original home hashes below. The clean 0.30 installation had no earlier Hollow Crown data. Its launcher backup and fallback paths match the first unit. The installed game passed a 200-frame run through appctl, then the menu passed verification before and after activation. After a normal supervisor return the running home hash matched the overlay. The standalone game manifest, Lumenwild manifest and Barrelwing executable hashes were checked again. A child can begin in an empty slot.
* On the first unit the preview update retained the earlier .previous directory and placed the former 0.1 application in `/home/player/hollow-crown-preview.pre-028`. A separate copy of the original profile directory is at `/home/player/.local/hollow-crown-preview.pre-028`. Retain it before upgrading to format 16. Never give an old program access to an upgraded profile.
* With the launcher idle, compare the model, console paths and existing launcher and menu hashes to the build inputs. Stage under fresh names. Check every file. Run the staged binary with `--verify` via appctl and examine its output. Wait for the launcher. Keep a verified copy of the old selector and menu, including their embedded art, **before** activating anything.
* This deployment placed the new `home` in `/home/player/.local/hollow-crown-menu` alongside `launcher.before`, `home.before` and `launcher.after`. Only the three-game branch of `/home/player/.local/launcher.sh` changes. After `sh -n` and checksums, stage its replacement on the same volume and rename into place while idle. Sync, read back and verify it. Run the installed menu's `--verify` through appctl, let the supervisor restart the launcher and compare the new process executable hash. Never kill a game or reboot to refresh a menu.
* If the game is removed, the separate menu is damaged or the previous launcher executable changes, the selector runs the original menu. If a future update changes these files, re-evaluate the new launcher rather than restoring an obsolete selector.

### Revert only the menu

On this unit the following checks and restores the known previous selector. Verify the device again. Run from an authorized serial shell only with the launcher idle, no transfers and no active player. Leave both game folders and all profiles in place. The menu refreshes after the next normal exit or a supervised verification run.

```sh
(
set -e
cd /home/player/.local
test ! -e launcher.crown-restore
echo 'a60b08c3b4f4a90545fa7b7413aa6a3e3d0e49c98b1e368f65de8b96c3b0c87e  hollow-crown-menu/launcher.before' | sha256sum -c -
echo 'e5286a45e1490322b0cf66768fc330637198d6fe5a19a14629a7b125ef3f526b  launcher.sh' | sha256sum -c -
echo '9b472563e1457cb835997d893fa3ab9433df208a5485e17a2174f8dee65fe864  ../lumenwild-v2/home' | sha256sum -c -
cp hollow-crown-menu/launcher.before launcher.crown-restore
sh -n launcher.crown-restore
echo 'a60b08c3b4f4a90545fa7b7413aa6a3e3d0e49c98b1e368f65de8b96c3b0c87e  launcher.crown-restore' | sha256sum -c -
state=$(appctl status)
echo "$state" | grep '^appd: running'
echo "$state" | grep '^launcher cgroup: populated'
if echo "$state" | grep '^application cgroup: populated'; then exit 3; fi
mv -f launcher.crown-restore launcher.sh
sync
echo 'a60b08c3b4f4a90545fa7b7413aa6a3e3d0e49c98b1e368f65de8b96c3b0c87e  launcher.sh' | sha256sum -c -
)
```

## Kept since 1.28

The game that was there before, and the saves that go with it, are kept beside each new one.

* The third went from 1.10 to **1.28** on 25 December 2026, with 1.10 at `.pre-128`. Installed and started, and nothing played on it.
* **1.29:** the original (with 1.28 at `.pre-129`), the third (with 1.28 at `.pre-129`).
* **1.30:** the original (with 1.29 at `.pre-130`), the third (with 1.29 at `.pre-130`).
* **1.31:** the original (with 1.30 at `.pre-131`), the third (with 1.30 at `.pre-131`).
* **1.32:** the original (with 1.31 at `.pre-132`), the third (with 1.31 at `.pre-132`).
<!-- retained text ends -->

[Current page](../../TEKKO.md) · [Contents](README.md) · [Previous](staging.md)
