# Controls and UI contract

## Combat inputs

The authoritative actions are Strike, Parry, Slip, Pivot, Rift Shift and Counter. The host adapter maps physical keyboard/gamepad events to those semantic actions. Default bindings are proposed below and must remain fully remappable:

| Action | Keyboard/mouse proposal | Gamepad proposal |
| --- | --- | --- |
| Strike | Left Mouse / J | X |
| Parry | Right Mouse / K | LB |
| Slip | Q | B |
| Pivot | E | Y |
| Rift Shift | Left Shift | RB |
| Counter | F | A |
| Interact / confirm | Enter | A |
| Pause | Escape | Menu |
| Room map | Tab | View |

Physical bindings are not combat rules; they only submit semantic input to the fixed-duel queue. The fixed 120 Hz simulation remains authoritative.

## Hub interaction

The map table selects unlocked chambers. Blacksmith and Merchant purchases are explicit confirmation steps with a visible cost and before/after preview. The Hearth rest action shows the coin cost before committing. Archive entries are short, optional and do not block progression.

## Combat HUD

The player health bar, boss health bar, phase label, potion count and seal count stay in stable screen zones. Telegraphs must have both shape/animation and text/icon cues; color is supplementary. Precision tells should not be hidden behind damage flashes, camera shake, particles or subtitles.

## Accessibility

Provide remappable keyboard/gamepad controls, UI scale, high-contrast telegraphs, non-color icon differences, subtitles, separate music/SFX/ambience sliders, reduced camera shake, and hold/toggle options. Keep pause, retry and return-home paths reachable without precise timing.

## Implementation boundary

The screen inventory and control defaults are defined in data/ui_flow.v1.json. The game-session API and HopeYouRise renderer exist, but a polished navigable host UI and binding/remapping screen are not yet implemented.

