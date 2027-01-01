# Cross-repository integrations

Rift Warden is the canonical game project. Supporting repositories contribute only reusable capabilities with an explicit owner, interface and evidence.

| Repository | Rift Warden contribution | Integration rule |
| --- | --- | --- |
| Rift-Warden | Campaign, combat, seven rooms, hub, art manifests and gameplay tests | Sole game-domain authority |
| HopeYouRise | Deterministic runtime, input, 3D math/raster and presentation primitives | Reusable engine; no game-specific boss rules |
| Reaper | .rpr project composition, room/concept manifest validation and combat policy | Validates content/admission; never applies damage |
| DIND | Storyboard, shot list and cinematic handoff data | Planning/picture pipeline only; no second renderer/audio engine |
| Noi | Offline look-development review and image/video references | Review only; no game-state ownership |
| VentuSample | Authored music/SFX and PCM cue production when enabled | No Suno assets; no duplicate mixer/device authority |
| DAK | Future native desktop host, user-space lifecycle and package contract | Integrate only after game acceptance; never put game code in kernel |
| Builder-UPT | Reproducible build and release orchestration | Package evidence only |
| SAM | PR evidence, review, merge and delivery traceability | Delivery control only |
| Pytyliki | Host performance measurement and test harness references | No performance claims without measured runs |
| OPlague | Optional HID/device compatibility evidence | No device certification claimed |
| Kaskad | Deterministic numeric and timing review reference | No second simulation authority |
| Potreby | Combat-pattern comparison only | Separate game; no content or ownership merge |
| Kungen | Martial movement reference | Reference only; fixed-root combat stays authoritative |

## Authority and non-duplication

1. Only Rift Warden C17 code changes health, damage, boss phase, hit confirmation, campaign unlocks and rewards.
2. HopeYouRise provides generic runtime/rendering/input primitives. It does not receive Rift Warden-specific boss rules.
3. Reaper validates .rpr contracts and campaign data; it never resolves hits or applies damage.
4. Presentation/camera/animation/VFX/audio consume confirmed semantic events and cannot alter combat state.
5. DAK receives the game as a standalone user-space application only after the full game has passed its own acceptance gates.
6. VentuSample is the sole planned audio-authoring/mixing owner. Suno remains disabled for this project.

Repositories without a directly useful game boundary are not copied into Rift Warden. Portfolio breadth means traceable, purpose-fit use—not importing unrelated code.
