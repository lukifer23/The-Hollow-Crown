# iOS visual evidence gallery

Actual game output only. Host captures are not phone captures.

| File | Platform | Build | Game | Size after scaling | Scene / limitations |
|---|---|---|---|---|---|
| `host-macos-title.jpg` | macOS arm64, Metal GL-subset backend, offscreen host runner | iOS 0.1.0 (pre-release) | 1.106 | 960 × 720 | Original title, generated title background. Host-only evidence, no on-screen window. |
| `host-macos-hearthvale.jpg` | macOS arm64, Metal GL-subset backend, offscreen host runner | iOS 0.1.0 (pre-release) | 1.106 | 960 × 720 | Hearthvale village at the opening position with real traveler/HUD. Host-only evidence. |
| `device-iphone-duo-title.jpg` | Physical iPhone Duo (iPhone19,4), iOS 27.3.1, Apple A20 Pro GPU | Debug signed dev build `com.lukifer23.thehollowcrown.dev` | 1.106 | 1200 × 825 | Original title actually presented on the phone's display. Initial 4:3 presentation with side letterbox; no touch input wired yet. |

Raw first-generation captures stay in ignored `build/ios-captures/`. Full-resolution
device screenshot: 2034 × 1398 pixels (landscape). No personal player data is shown.
