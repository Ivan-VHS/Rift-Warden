# RIFT WARDEN — native game UI

Status: first integrated C17 UI layer. The UI is part of `rift_warden_core`; it is not a separate browser application.

## Visual direction

The interface uses the Court of Unfinished Stories as its visual language: soot-black panels, weathered stone surfaces, restrained antique gold, faded parchment text, and small crimson/blue accents. Large condensed headings establish the boss-fight identity; controls remain quiet until focused. HUD information is deliberately limited to the Warden's health/phase, player health, telegraph guidance, and the short counter opportunity.

## Screens and navigation

- **Title:** Begin the Duel, Choose Your Path, Settings, Quit.
- **Mode select:** The Last Duel (complete three-phase encounter) and Training Grounds (same authoritative duel with training hints), plus Oath / Standard / Cruel timing presets.
- **Settings:** Gameplay, Audio, Video, Controls, Accessibility.
- **Gameplay HUD:** Boss health and phase, player health, telegraph/counter guidance, training indicator, pause hint.
- **Pause:** Resume, Settings, Restart Duel, Return to Title.
- **Results:** Fight Again, Return to Title, with victory/defeat copy.

Navigation commands are platform-neutral. The host maps keyboard, mouse, controller, or touch gestures to `RwUiInputEvent`. Control rebinding uses `RW_UI_INPUT_BIND_CODE`; the host supplies a platform-native code or the portable defaults declared in `ui.h`.

## Settings surface

| Category | Controls |
| --- | --- |
| Gameplay | Difficulty, combat hints, damage numbers, screen shake, camera Y inversion, camera sensitivity |
| Audio | Master, music, effects, interface volume |
| Video | 1080p / 1440p / 4K / native resolution, windowed / borderless / fullscreen, low–ultra quality, VSync, 30–240 / unlimited FPS cap |
| Controls | Strike, Parry, Rift Shift, four stance directions, Counter; all are rebindable, plus Hold/Toggle Parry style |
| Accessibility | Subtitles, text scale, high contrast, three color-vision filters, reduced motion |

`rw_ui_settings_to_json` and `rw_ui_settings_from_json` serialize the versioned `rift-warden.ui-settings.v1` profile, including the selected difficulty and all eight bindings. File I/O belongs to the host; the core stays free of platform and filesystem dependencies.

## Rendering contract

`rw_ui_build_draw_list` emits a bounded `RwUiDrawList` of normalized 0–1 viewport coordinates. Commands are ordered back-to-front and carry shape, bounds, RGBA color, font size, alignment, layer, and optional UTF-8 text. The host translates these commands into its actual GPU/CPU renderer. Rectangles, frames, lines, text, bars, and circles are the complete primitive vocabulary needed by this first UI pass. A draw-list overflow is reported by `overflowed` rather than writing past the fixed array.

The gameplay screen emits only HUD commands, never an opaque background: the 3D arena remains visible underneath. Menu, settings, pause, and results screens render their own backdrop. UI text scale, high-contrast text and health-bar color-vision variants are applied while building the command list; game-facing settings such as camera sensitivity, parry style, volume, display mode and frame cap are exposed for the host to apply.

## Host integration sequence

1. Create `RwUiState` and call `rw_ui_init` during application startup.
2. Route normalized UI navigation into `rw_ui_handle_input` while a menu/overlay owns focus.
3. Poll `rw_ui_take_action` after input. Start actions provide the selected mode; `rw_ui_apply_difficulty` modifies only the combat timing windows on a fresh `RwConfig` before `rw_init`.
4. During gameplay, call `rw_ui_enter_gameplay`, route Escape/Pause to `rw_ui_open_pause`, and call `rw_ui_set_result` after the authoritative core emits a victory/defeat event.
5. Each render frame, call `rw_ui_build_draw_list` with the current `RwState`, viewport size, and a host-owned draw list; translate commands to the render surface.
6. Persist settings when `settings_dirty` is set, using the JSON functions, then clear the dirty flag in the host after a successful save.

## Authority boundaries

The UI never changes health, boss phase, attack state, root anchors, hit confirmation, or damage. Difficulty changes only the existing parry/shift/counter timing fields. Training mode intentionally reuses the same deterministic combat authority; it changes the selected session action and displays training guidance, not combat truth. Display mode, resolution, quality, FPS cap, audio volumes, and input bindings are settings data for the platform host to apply. The present repository still does not include a complete windowed 3D application host; this layer is the game's native menu/HUD implementation and its explicit renderer/input integration contract.

## Tests

`rift-warden-ui` verifies screen navigation, mode selection, difficulty profiles, settings edits/rebinding, JSON persistence, pause/resume, results flow, and HUD command generation. The existing deterministic combat tests remain independent.
