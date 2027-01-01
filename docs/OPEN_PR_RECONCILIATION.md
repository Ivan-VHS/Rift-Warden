# Open Rift Warden workstream PR reconciliation

The following pre-existing open PRs were reviewed and their compatible implementation work has been consolidated on `feat/rift-warden-foundation`. The original PRs remain separate open review records and have not been merged into `main`.

| PR | Original focus | Consolidated contribution | Reconciliation |
|---|---|---|---|
| [#1](https://github.com/Ivan-VHS/Rift-Warden/pull/1) | World/cinematic presentation, pure presentation resolver, cue and thematic data | `src/presentation.c`, header/tests, world/level/presentation/thematic/audio profiles and content validator | Arena title is canonicalized to **Court of Unfinished Stories**. The five setting beats are cinematic reveals only; no roaming gameplay is introduced. |
| [#2](https://github.com/Ivan-VHS/Rift-Warden/pull/2) | Low-poly OBJ/MTL assets, mesh parser and HopeYouRise raster adapter | Warden/challenger/arena source meshes, material libraries, parser/renderer sources, tests and asset validator | Arena source path/title is canonicalized. Invalid zero-based polygon indices in both character OBJ files were corrected before import. |
| [#4](https://github.com/Ivan-VHS/Rift-Warden/pull/4) | Procedural low-poly arena and boss geometry | Procedural triangle-soup generator and tests | Reused as a greybox/authoring fallback. The two original style constants are renamed Examination/Fracture to keep one Warden identity. Its duplicate presentation-profile variant was not copied. |

## Branch and merge status

- Consolidation branch: `feat/rift-warden-foundation`.
- The consolidation branch is a review candidate; it does not change `main`.
- PRs #1, #2 and #4 remain open until the consolidated PR has passed CI and maintainers decide how to retire the source PRs.
- DAK upstream integration remains tracked separately in [DAK PR #1308](https://github.com/Ivan-VHS/DAK/pull/1308).

## Validation caution

All imported source and test targets are configured in CMake/CTest. A configured test is not a passed test. The branch must produce green workflow evidence before any implementation is marked verified. The DAK host still does not have a demonstrated live playable scene.
