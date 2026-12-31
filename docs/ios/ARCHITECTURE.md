# iOS architecture

## Evidence from the upstream engine

* Simulation (`src/game`), save serializer (`src/platform/save.c`), replay and
  audio scene/mixer (`src/audio/scene.c`, `mixer.c`) are plain C11 and do not
  depend on SDL or GL.
* SDL2 is confined to `main.c` (loop/window), `input.c` (keyboard/controller),
  `audio.c` (audio queue), `gl.h`/`sceneclock.h` (timer) and `gpu.c` (loading
  GL entry points). The SDL desktop/Tekko builds remain unchanged.
* GL calls are confined to six render files: `gpu.c`, `scenery.c`, `stream.c`,
  `chambers.c`, `stills.c`, `cutaway.c`. The remaining render files emit
  vertices and UI commands.
* `Cmd` (`x`, `z`, `turn`, `tilt`, `held`, `hit` bitmask) is the canonical
  gameplay input. Controller mapping, trigger hysteresis, tap latching,
  navigation repeat, blocked-until-release and wait-for-center behavior are
  implemented in `src/platform/input.c`.
* Saves: format 29, 8,192-byte banks, three traveler profiles plus settings,
  two banks per slot. Records are variable-length tagged little-endian 32-bit
  words with magic/generation/CRC, written via pending file, `fsync`, atomic
  rename and directory `fsync`, with `flock` storage lock.
* Embedded art uses GNU assembler `.incbin` in `src/render/assets.S`; other
  generated pieces are normal C headers/includes.

## Decisions

### Native Apple platform, no SDL on iOS

The iOS app compiles the canonical engine without `main.c`, `input.c`,
`audio.c` and provides native implementations of their contracts. This avoids
SDL's iOS lifecycle/controller/audio impedance and gives UIKit, GameController
and AVAudioSession direct control. No gameplay source is copied.

### Rendering

Introduce the smallest backend seam needed to run the existing immediate-mode
and retained geometry with the original shaders, without rewriting scenes.
First light may use native OpenGL ES on iOS after SDK availability is verified;
the durable target is a Metal backend. The GL calls are few and fixed, so a
backend can keep `gpu.c` and scene producers intact. Visual equivalence is the
acceptance criterion before quality changes.

### Resources

Generated `.bin` art blobs are bundled as read-only resources and mapped at
startup through a generated manifest (name, size, SHA-256). GNU `.incbin`
assembly is not used on Apple targets. Generators remain canonical under
`tools/`; an iOS driver locks and invokes them with a project-local virtualenv
and pinned Liberation fonts.

### Input and touch-native UI

Touch and GameController both feed `Cmd`; no keyboard-event emulation and no
second gameplay implementation. The touch layer owns each pointer separately,
supports chords and holds, and clears consumed/stale touches on context/lifecycle
changes.

Menus expose semantic hit regions recorded by the render helper for the current
frame. A page adapter turns a tap into the page's existing selection/action;
existing handlers, limits, currency and confirmation rules remain authoritative.

### Storage and lifecycle

Application Support is resolved through Foundation and passed to the existing
`storage(path)`/save code. Durability semantics, bank rotation and corruption
handling stay in `save.c`; Darwin-specific flush and protection behavior sits
in the platform wrapper and is measured. The app pauses simulation and audio on
inactivation, clears transient timing/input, preserves state and never depends
on termination callbacks.

## Target layout

```text
ios/
  project.yml            XcodeGen definition, checked in with generated project
  Config/                xcconfig; bundle id/team overridable, nothing personal committed
  App/                   app delegate, host view controller, lifecycle
  Platform/              storage, audio, controller, touch model, clock
  Rendering/             render host, backends, asset loader, layout transform
  UI/                    touch overlay, hit regions, page adapters
  Resources/             icons/assets (original-derived; temporary placeholders marked)
  Tests/                 host/unit/coverage tests and fixtures
  UITests/               launched-app flows
  ThirdParty/            fetched, ignored dependencies and licenses
tools/ios/               bootstrap, build, test, run, capture, resources
docs/ios/                this documentation set
```

Shared changes to `src/` stay small and platform-conditioned where practical.
