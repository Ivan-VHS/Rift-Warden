# Cross-repository integration map

Rift Warden is the canonical game project. Supporting repositories keep reusable engine capabilities, language policy, host services and specialist production work.

| Repository | Ownership in this game | Current evidence |
| --- | --- | --- |
| DAK | Native desktop host, device input, window/surface and packaging | Initial combat and input source originated under `src/projects/rift-warden`; DAK draft PR [#1308](https://github.com/Ivan-VHS/DAK/pull/1308). |
| HopeYouRise | Reusable deterministic runtime, input API, animation/events, 3D math and raster primitives | `docs/HOPEYOUSERISE_CONSUMER_INTEGRATION.md`; pinned dependency in `CMakeLists.txt`. |
| Reaper | Attack/profile validation and command-admission policy | `integrations/reaper/`; canonical policy/tests also remain in Reaper `applications/rift_warden/`. |
| VentuSample | Original music/audio production, DSP, offline print and bounded game-audio PCM runtime | `docs/AUDIO_PRODUCTION_PLAN_V1.md`; no audio implementation or rendered RIFT WARDEN assets are claimed yet. |
| DIND | Cinematic shot, camera/motion editorial and timeline pipeline | `docs/CINEMATIC_SHOT_PLAN_V1.md`; DIND remains outside audio DSP ownership. |
| Pytyliki | Performance and hardware measurement evidence | `docs/PORTFOLIO_WORKSTREAM_INTEGRATION_V1.md`; no game benchmark results claimed. |
| OPlague | Input-device compatibility and HID evidence | Read-only compatibility and snapshot evidence; no device certification claimed. |
| Kaskad | Fixed-point and timing analysis | Exact rational Q16.16 validation reference; rounding/overflow must be chosen by the owning runtime. |
| Potreby | Bounded combat-pattern comparison only | Separate 60 Hz tactical fighting game; no roster/content merge. |
| Kungen | Pose and movement-authoring reference | Body pose and silhouette reference only; no root movement. |
| Noi | Look-development review | Lookdev/color library as a review reference; no bulk asset import. |
| Builder-UPT | Reproducible build/release orchestration | Build graph, manifest and artifact receipt patterns; no packaged release claimed. |
| SAM | Portfolio evidence, review and delivery traceability | Decision receipts and host-state reconciliation; no merge/release completion inferred. |

## Authority rules

1. Only Rift Warden's C17 game core changes health, damage, boss phase, hit confirmation and authoritative combat timers.
2. HopeYouRise provides reusable primitives and never receives Rift Warden-specific boss rules.
3. Reaper validates data and action admission but does not resolve combat or apply damage.
4. DAK owns the physical desktop host and device lifecycle.
5. VentuSample owns audio content, DSP, mixing, playback runtime and offline print.
6. DIND owns cinematic shot/timeline coordination, not audio rendering.
7. Pytyliki reports measurements; OPlague reports device evidence; Kaskad supplies numeric review; none is a gameplay authority.
8. Potreby remains a distinct game. Its characters, assets and tactical system are not copied.
9. Animation, camera, audio and VFX consume confirmed semantic events; they never mutate authoritative game state.
