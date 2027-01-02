# Cross-repository integrations

Rift Warden is the sole owner of game-domain rules. The portfolio is used through bounded interfaces so no second engine, simulation, mixer or progression authority is introduced.

| Repository | Contribution and status | Boundary |
| --- | --- | --- |
| Rift-Warden | Active owner: combat, campaign, session loop, seven rooms, hub, content manifests, renderer adapter and tests | Sole game-domain authority |
| HopeYouRise | Active: pinned CMake dependency, input adapter and procedural 3D raster renderer | Generic engine/render/input only; no game-specific boss rules |
| Reaper | Active: root project file, content contract, guardian-pattern validation and assertion workflow | Validates policy/content; never applies damage |
| DIND | Handoff prepared: cinematic sequence and camera/shot manifests | Video/animation production only; no second game renderer |
| Noi | Handoff prepared: look-development review list for all 15 concept IDs | Visual review and playback only; no game state |
| VentuSample | Handoff prepared: authored music/SFX cue manifest and PCM export requirements | Sole audio-authoring/mix owner; no Suno assets or duplicate mixer |
| DAK | Deferred by design: standalone desktop host/package/session integration after game acceptance | User-space app only; no game code in the kernel |
| Builder-UPT | Handoff prepared: pinned engine revision, CMake options, tests and release build steps | Reproducible build/package evidence |
| SAM | Delivery path: pull request, checks and merge evidence | Review/merge control only |
| Pytyliki | Handoff prepared: scene-render, simulation and memory benchmark plan | Measurement only; no performance claims before runs |
| OPlague | Future host review: Windows device/driver compatibility for keyboard and gamepad targets | No game runtime dependency or certification claim |
| Kaskad | Consulted, not imported: its research corpus is not required for the bounded integer permille combat arithmetic | No redundant numeric engine |
| Potreby | Consulted, not imported: its turn-planned tactical combat model is a different game loop | No copied combat state or rules |
| Kungen | Movement reference for grounded stance, guard and weapon silhouettes | Reference only; no copied assets or animation clips |

## Authority and non-duplication

1. Only Rift Warden C17 code changes health, damage, boss phase, hit confirmation, campaign unlocks and rewards.
2. HopeYouRise provides generic runtime/rendering/input primitives. The world renderer consumes fixed roots and body-pose channels but cannot move combat roots.
3. Reaper validates .rpr project/content contracts; it never resolves hits or applies damage.
4. DIND owns cinematic sequence production; HopeYouRise remains the in-game renderer.
5. VentuSample owns music/SFX authoring and final mix. Suno remains disabled for this project.
6. Noi reviews look development and reference playback; it does not become a second content database.
7. DAK receives the game as a standalone user-space application only after the full game has passed its acceptance gates.
8. Build, review and benchmark tools report evidence; they do not change gameplay authority.

## Evidence boundary

HopeYouRise and Reaper are active source integrations. DIND, Noi, VentuSample, Builder-UPT and Pytyliki currently have handoff manifests and documented acceptance inputs, not completed final exports or measured performance evidence. OPlague, Kaskad, Potreby and Kungen are bounded future/reference roles rather than copied code dependencies.
