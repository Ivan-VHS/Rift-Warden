# Cross-repository integration map

Rift Warden is the canonical game project. Supporting repositories keep only reusable engine capabilities, language policy, host services and specialist production work.

| Repository | Ownership in this game | Current evidence |
| --- | --- | --- |
| DAK | Native desktop host, device input, window/surface, packaging | Initial game source was developed under `src/projects/rift-warden` on `feat/rift-warden-workstream`; this repository now holds the game core. |
| HopeYouRise | Reusable simulation/runtime, input API, 3D clip/depth, GGX lighting, ACES tone mapping and bounded 3×3 PCF shadow filtering | Pinned FetchContent revision `7b9895a53cb137dc07fdfb035903c4068cdf4d238b908a38d7bbe720cd0bb722` (proposed in [PR #57](https://github.com/Ivan-VHS/HopeYouRise/pull/57)); `src/engine/hyr/include/hyr/hyr_render_plus.h`; `docs/source/HOPE_YOU_RISE_GRAPHICS_V2.md`. |
| Reaper | Attack/profile validation, render-profile and material/mesh validation, ordered pass graph and host-backend admission | `integrations/reaper/`; `Ivan-VHS/Reaper/backend/game_render_pipeline.rpr` plus its conformance fixture ([PR #1540](https://github.com/Ivan-VHS/Reaper/pull/1540)). Reaper does not render pixels or resolve combat. |
| VentuSample | Original music/audio production, DSP, offline print and bounded game-audio PCM runtime | No audio implementation or exported audio assets are included in this initial import. Audio work remains within VentuSample and will be integrated through versioned cue/PCM contracts. |
| DIND | Cinematic shot, camera/motion editorial and final picture pipeline | The game renderer exposes a stable read-only frame boundary; cinematic sequencing/final-picture work remains a downstream handoff. No duplicate audio engine is introduced. |
| Pytyliki | Performance and hardware measurement evidence | Performance gate workstream; no hardware results claimed. |
| OPlague | Input-device compatibility and HID evidence | Compatibility workstream; no device certification claimed. |
| Kaskad | Deterministic timing/numeric analysis | Mathematical review workstream; no additional simulation authority. |
| Potreby | Bounded combat-pattern comparison only | Remains a separate game; no content or game ownership merge. |
| Kungen | Martial movement and training-reference material | Reference only; Rift Warden has no free locomotion. |
| Noi | Look-development review and post-production look reference | Material palette and fog/contrast direction inform the game look; Noi shader sources are not compiled into the game renderer or represented as runtime effects. |
| Builder-UPT | Reproducible build and release orchestration | Release gate workstream; no packaged release claimed. |
| SAM | Cross-repository evidence, review and delivery traceability | Portfolio delivery workstream. |

## Authority rules

1. Only Rift Warden's C17 game core changes health, damage, boss phase, hit confirmation and authoritative combat timers.
2. HopeYouRise APIs provide reusable primitives and never receive Rift Warden-specific boss rules.
3. Reaper validates data and action admission but does not resolve combat or apply damage.
4. DAK owns the physical desktop host and device integration.
5. Audio generation, mixing, playback engine and output-device ownership remain within VentuSample.
6. Presentation, audio and cinematic cues consume semantic combat events; they never mutate authoritative game state.
