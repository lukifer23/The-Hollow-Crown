# Native iOS architecture

## Ownership

`Dawnforge` builds the game, render and audio C sources, the original save
implementation, and the Apple platform layer into a static library. The app owns
the Metal library, UIKit views, scene lifecycle and app sandbox. No SDL, OpenGL
driver, emulator, second campaign implementation or network service runs in
the app. The XcodeGen specification is `ios/project.yml`.

## Frame path

1. `DFViewController` configures a landscape `CAMetalLayer`. Layout uses
   drawable pixels for the scene and UIKit points for input and safe areas.
   Display-link target timestamps feed the time accumulator.
2. `DFTouchView` tracks fingers by identity. `DFInput` combines stick state
   and edge-triggered presses into the existing `Cmd` structure. `DFNavigation`
   binds a tap to the row, tab or action emitted with the panel. It changes
   focus and delegates gameplay actions to the ordinary game handlers.
3. `DFGameHost` advances fixed 60 Hz steps. A stall is capped at six steps.
   Focus changes drop stale motion and require release of held input. Save
   requests use the canonical completion path. The application pauses the
   display link and audio and clears the accumulator on resume.
4. The scene uses the full landscape aspect with matching field of view and
   culling. A separate transform fits the original interface inside the safe
   area. Renderer panels provide their own controls. UIKit supplies concurrent
   movement, camera and action touches over the Metal layer.
5. `DFMetalGL.mm` accepts the scene builder's fixed drawing vocabulary. It
   binds explicit Metal pipelines from `Dawnforge.metal`, with opaque and
   blended variants. Vertex and index buffers for cached geometry stay on
   Metal. Range updates use ordered blits. A three-slot stream owns reusable
   upload pages and waits for the owning submission before reuse. Textures
   and drawables are real Metal resources. Capture is an explicit readback.
6. The game mixer writes signed mono 16-bit output at 22,050 Hz to AudioQueue.
   Three buffers of 384 samples provide playback. The callback and game audio
   updates share a serial queue. Interruptions, background transitions and
   media service resets have separate recovery paths.

## Data boundary

Resources are built on macOS and mapped read-only by `DFArt.c`. The loader
requires each named resource exactly once, checks its size against the
manifest, and rejects missing or empty files. The manifest also records
SHA-256 values for build comparisons. Saved games remain in Application
Support with the existing three slots, two banks, verification, sync and
migration paths. Test journey generation is a separate macOS tool. Only a
simulator build recognizes the disposable UI-test directory switch.

## Design constraints

Keep console builds on their existing code path. Share game data, interaction
rules and save handling. Isolate renderer, timing, touch and audio platform
choices on the Apple side. Persistent IDs and save contents are independent
of the renderer's display settings. Validate changes against [parity](PARITY.md)
and record measured regressions alongside improvements.

## Image quality

The interface draws at drawable resolution. Scene quality controls the world
budget independently. High allows up to 4.2 million pixels, including the full
Duo simulator surface. The UI uses a 2048² single-channel sheet rasterized
from the original fonts and symbols with unchanged layout metrics. The sampler
has mip levels to filter smaller glyphs.

Outdoor lighting uses the camera, sun, clock and weather from the game. A local
orthographic light view reuses submitted opaque geometry for filtered shadows.
Weighted leaves and blades bend identically in the color and shadow passes.
The composite reconstructs world positions from scene depth, applies lighting,
contact shading, wet highlights and edge filtering, and writes to the drawable.
First-person objects and the HUD draw afterward. Offscreen tests use the same
pipeline with a readable surface. Apple-specific geometry and cache capacity
are isolated by platform conditions in the scene builders.
