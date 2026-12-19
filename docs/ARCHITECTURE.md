# Dawnforge in First Light

## Ownership

The SDL thread polls one active controller plus keyboard and mouse, advances simulation at 60 Hz with a six-step catch-up cap, draws and presents. Real play uses elapsed time. Test replays consume two commands per frame so a frame index identifies a scene. The audio callback mixes six synthesized music voices and six effects from fixed tables. Changes to shared parameters are under the SDL audio lock. No decoding or I/O in the callback.

The game layer knows no SDL or GL. Cmd separates held and edge-triggered actions. Game contains transient state, Save holds the persistent subset and Settings belongs to the installation. The UI state machine consumes its own inputs. Story locations live in the Site table. Independent flags handle reordered quest visits. Combat and steering use visibility queries and movement uses the same small set of world collision shapes as the camera. Dynamic objects are fixed slots. This single-player state still needs explicit actor ownership, command sequencing and separate shared and personal journals before network work.

## Drawing

The host creates a Liberation type sheet, title lettering and wraparound painted skyline with tools/art.py. assets.S embeds the bytes. Terrain and model authoring are C geometry functions. At startup a seeded valley is built into one static VBO with 64 outdoor cell ranges, three interiors and a separate landmark range. It stays resident. Current rendering rejects distant or off-axis cells and skips tree spans crossing the camera. Characters, wildlife, particles and other changing shapes share a bounded client buffer. The ES2 vertex shader applies directional palette shading via precolored geometry, day tint and depth fog. The renderer requires a complete RGBA texture and depth16 target. Native type goes on after upscale. No fallback to a desktop GL path.

## Data and recovery

Desktop uses SDL_GetPrefPath for Dawnforge/HollowCrown, or an explicit --data directory. Tekko paths are in TEKKO.md. Never point a test at live progress. The game exclusively locks the directory inode. Each of three profiles owns a pair of dawn-SLOT-BANK.save files. The fourth pair stores settings. v1 words are little endian, DAWN magic, version, slot, revision, ordered schema fields, then CRC32. Positions and heading use binary32 bits. Weapons use IDs 11, 22, 33 and zero for unarmed. Flags and location IDs are permanent. Update the version and introduce an explicit legacy reader before changing field order or meaning.

Read validates lengths, version, slot, ranges, inventory, current location, prerequisites and checksum. Highest valid revision wins. Failed reads or unknown versions block writes. A single corrupt bank with a good peer is archived as .badN before reuse. Two damaged banks lock the slot. Preserve the entire directory before recovery. The writer flushes a .pending file, replaces the older bank, then syncs the directory. Incomplete pending data is never a committed revision. This reduces exposure on VFAT, with no guarantee against media failure or arbitrary power loss. Enemy damage, cooldowns and animation pose are transient. Defeated enemies stay defeated. No automatic upload.
