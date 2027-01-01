#!/usr/bin/env python3
"""Validate Rift Warden's authored thematic content using only the Python stdlib."""
from __future__ import annotations
import json
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "data"

def load_json(name: str) -> dict[str, Any]:
    with (DATA / name).open("r", encoding="utf-8") as handle:
        value = json.load(handle)
    if not isinstance(value, dict) or not isinstance(value.get("schema"), str):
        raise ValueError(f"{name}: root must be an object with a schema")
    return value

def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)

def main() -> int:
    try:
        names = [
            "arena.v1.json", "combat-profile.v1.json", "boss-attacks.v1.json",
            "thematic-tags.v1.json", "world-bible.v1.json", "level-flow.v1.json",
            "presentation-profile.v1.json", "audio-cue-sheet.v1.json",
        ]
        docs = {name: load_json(name) for name in names}
        require(docs["arena.v1.json"]["schema"] == "rift-warden.arena.v1", "arena schema mismatch")
        require(docs["combat-profile.v1.json"]["schema"] == "rift-warden.combat-profile.v1", "combat schema mismatch")
        require(docs["boss-attacks.v1.json"]["schema"] == "rift-warden.boss-attacks.v1", "attack schema mismatch")
        require(docs["thematic-tags.v1.json"]["schema"] == "rift-warden.thematic-tags.v1", "tag schema mismatch")
        require(docs["world-bible.v1.json"]["schema"] == "rift-warden.world-bible.v1", "world schema mismatch")
        require(docs["level-flow.v1.json"]["schema"] == "rift-warden.level-flow.v1", "level schema mismatch")
        require(docs["presentation-profile.v1.json"]["schema"] == "rift-warden.presentation-profile.v1", "presentation schema mismatch")
        require(docs["audio-cue-sheet.v1.json"]["schema"] == "rift-warden.audio-cue-sheet.v1", "audio schema mismatch")

        combat = docs["combat-profile.v1.json"]
        require(combat["tick_rate_hz"] == 120, "fixed simulation rate must remain 120 Hz")
        require(combat["root_lock"]["allow_root_translation"] is False, "duel root lock must remain enabled")
        require(len(docs["boss-attacks.v1.json"]["phases"]) == 3, "combat profile must expose exactly three phases")

        groups = docs["thematic-tags.v1.json"]["groups"]
        group_ids = [group["id"] for group in groups]
        require(len(group_ids) == len(set(group_ids)), "duplicate thematic tag group id")
        require(len(groups) >= 10, "thematic tag coverage is incomplete")
        for group in groups:
            require(group["terms"], f"empty thematic tag group: {group['id']}")
            require(len(group["terms"]) == len(set(group["terms"])), f"duplicate term: {group['id']}")

        chapters = docs["world-bible.v1.json"]["chapters"]
        chapter_ids = [chapter["id"] for chapter in chapters]
        require(len(chapter_ids) == len(set(chapter_ids)), "duplicate chapter id")
        require(len(chapters) >= 5, "world arc requires at least five chapters")

        stages = docs["level-flow.v1.json"]["stages"]
        stage_ids = [stage["id"] for stage in stages]
        require(len(stage_ids) == len(set(stage_ids)), "duplicate level stage id")
        require(stage_ids[-1] == "court_arena", "fixed duel must remain the final stage")
        require(all(stage["combat_root_translation"] is False for stage in stages),
                "presentation stages must not imply combat root translation")

        phases = docs["presentation-profile.v1.json"]["phase_moods"]
        require([phase["phase"] for phase in phases] == ["examination", "fracture", "last_warden"],
                "presentation phases must match combat phase order")
        require(all(0 <= phase["rift_emission_permille"] <= 1000 for phase in phases),
                "rift emission must be in 0..1000")
        audio = docs["audio-cue-sheet.v1.json"]
        require("no suno" in audio["production_method"].lower(), "audio brief must exclude Suno")
        require(audio["production_owner"] == "VentuSample", "audio ownership mismatch")

        cue_ids = {cue["id"] for cue in audio["cues"]}
        required_cues = set(docs["presentation-profile.v1.json"]["vfx"]["semantic_cues"])
        require(required_cues.issubset(cue_ids), f"missing audio cue mappings: {sorted(required_cues - cue_ids)}")

        print("RIFT WARDEN content validation: OK")
        print(f"  thematic groups: {len(groups)}")
        print(f"  chapters: {len(chapters)}")
        print(f"  cinematic stages: {len(stages)}")
        print(f"  audio cues: {len(cue_ids)}")
        return 0
    except (OSError, KeyError, TypeError, ValueError, json.JSONDecodeError) as exc:
        print(f"RIFT WARDEN content validation: FAILED: {exc}", file=sys.stderr)
        return 1

if __name__ == "__main__":
    raise SystemExit(main())
