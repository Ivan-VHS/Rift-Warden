#!/usr/bin/env python3
"""Validate RIFT WARDEN's deliberately simple OBJ/MTL and visual profile assets."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OBJ_FILES = (
    Path("assets/models/warden_lowpoly.obj"),
    Path("assets/models/champion_lowpoly.obj"),
    Path("assets/arenas/court_of_verdict_lowpoly.obj"),
)
JSON_FILES = (
    Path("data/arena-visuals.v1.json"),
    Path("data/boss-visuals.v1.json"),
    Path("data/scene-presentation.v1.json"),
    Path("data/boss-attacks.v1.json"),
)
MTL_FILES = (
    Path("assets/arenas/arena_lowpoly.mtl"),
    Path("assets/models/warden_lowpoly.mtl"),
    Path("assets/models/champion_lowpoly.mtl"),
)
INDEX_RE = re.compile(r"^-?\d+(?:/[^/]*)?$")


def fail(message: str) -> None:
    print(f"asset validation failed: {message}", file=sys.stderr)
    raise SystemExit(1)


def validate_obj(relative: Path) -> None:
    path = ROOT / relative
    if not path.is_file():
        fail(f"missing OBJ: {relative}")

    vertices = 0
    faces = 0
    groups: set[str] = set()
    used_materials: set[str] = set()
    material_libraries: list[str] = []

    for line_no, raw in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        parts = line.split()
        kind = parts[0]
        if kind == "v":
            if len(parts) != 4:
                fail(f"{relative}:{line_no}: vertex must contain x y z")
            try:
                tuple(float(value) for value in parts[1:])
            except ValueError:
                fail(f"{relative}:{line_no}: non-numeric vertex")
            vertices += 1
        elif kind == "f":
            if len(parts) < 4:
                fail(f"{relative}:{line_no}: face needs at least three vertices")
            for token in parts[1:]:
                if not INDEX_RE.match(token):
                    fail(f"{relative}:{line_no}: malformed face index {token!r}")
                index = int(token.split("/", 1)[0])
                if index == 0 or index > vertices or index < -vertices:
                    fail(f"{relative}:{line_no}: face index {index} outside vertex table")
            faces += 1
        elif kind in ("g", "o") and len(parts) > 1:
            groups.add(parts[1])
        elif kind == "usemtl" and len(parts) > 1:
            used_materials.add(parts[1])
        elif kind == "mtllib":
            material_libraries.extend(parts[1:])

    if vertices < 8 or faces < 6 or not groups:
        fail(f"{relative}: model is unexpectedly empty")
    if not material_libraries:
        fail(f"{relative}: no mtllib declaration")

    declared: set[str] = set()
    for library in material_libraries:
        mtl_path = path.parent / library
        if not mtl_path.is_file():
            fail(f"{relative}: missing material library {mtl_path.relative_to(ROOT)}")
        for raw in mtl_path.read_text(encoding="utf-8").splitlines():
            parts = raw.strip().split()
            if len(parts) >= 2 and parts[0] == "newmtl":
                declared.add(parts[1])
    missing = sorted(used_materials - declared)
    if missing:
        fail(f"{relative}: undeclared materials: {', '.join(missing)}")
    if "crimson" in used_materials or "crimson" in declared:
        fail(f"{relative}: legacy crimson material is not part of the current visual identity")
    print(f"OK {relative}: {vertices} vertices, {faces} faces, {len(groups)} groups")


def validate_json(relative: Path) -> dict:
    path = ROOT / relative
    if not path.is_file():
        fail(f"missing JSON: {relative}")
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except json.JSONDecodeError as error:
        fail(f"{relative}:{error.lineno}: {error.msg}")
    if not isinstance(data, dict) or not str(data.get("schema", "")).startswith("rift-warden."):
        fail(f"{relative}: missing RIFT WARDEN schema identifier")
    print(f"OK {relative}: {data['schema']}")
    return data


def validate_palette() -> None:
    for relative in MTL_FILES:
        path = ROOT / relative
        if not path.is_file():
            fail(f"missing material library: {relative}")
        materials: dict[str, tuple[float, float, float]] = {}
        current = ""
        for raw in path.read_text(encoding="utf-8").splitlines():
            parts = raw.strip().split()
            if len(parts) == 2 and parts[0] == "newmtl":
                current = parts[1]
            elif len(parts) == 4 and parts[0] == "Kd" and current:
                try:
                    materials[current] = tuple(float(value) for value in parts[1:])  # type: ignore[assignment]
                except ValueError:
                    fail(f"{relative}: non-numeric Kd for {current}")
        gold = materials.get("gold")
        ivory = materials.get("ivory")
        if gold is None or gold[0] < 0.90 or gold[1] < 0.65 or gold[2] > 0.20:
            fail(f"{relative}: gold must remain a readable signal-yellow material")
        if ivory is None or min(ivory) < 0.80:
            fail(f"{relative}: ivory must remain an ash-white material")
        dark = materials.get("stone_dark")
        if dark is not None and max(dark) > 0.15:
            fail(f"{relative}: stone_dark is too bright for the black/white/yellow identity")

def validate_visual_identity(arena: dict, boss: dict, attacks: dict) -> None:
    discipline = arena.get("palette_discipline", {})
    if discipline.get("signal") != "gold" or "ivory" not in discipline.get("secondary", []):
        fail("arena palette must define signal-yellow gold and secondary ash-white ivory")
    for variant in arena.get("variants", []):
        palette = variant.get("palette", {})
        if palette.get("gold") != "#FFC928" or "ivory" not in palette or "crimson" in palette:
            fail(f"arena variant {variant.get('id')!r} breaks the black/white/yellow palette contract")
    boss_palette = boss.get("palette", {})
    if boss_palette.get("signal") != "#FFC928":
        fail("boss visual profile must use #FFC928 as the signal-yellow accent")
    fracture = next((phase for phase in attacks.get("phases", []) if phase.get("id") == "fracture"), {})
    hollow_bell = next((attack for attack in fracture.get("attacks", []) if attack.get("id") == "hollow_bell"), {})
    note = hollow_bell.get("presentation_note", "").lower()
    if "maul" not in note or "ground ring" not in note:
        fail("Hollow Bell must read as a maul strike with a ground-level ring")

def main() -> int:
    for relative in OBJ_FILES:
        validate_obj(relative)
    arena = validate_json(JSON_FILES[0])
    boss = validate_json(JSON_FILES[1])
    scene = validate_json(JSON_FILES[2])
    attacks = validate_json(JSON_FILES[3])
    validate_palette()
    validate_visual_identity(arena, boss, attacks)

    for key in ("source_model", "material_library"):
        if not (ROOT / arena.get(key, "")).is_file():
            fail(f"arena profile points to missing {key}: {arena.get(key)!r}")
    for key in ("model", "material_library"):
        if not (ROOT / boss.get(key, "")).is_file():
            fail(f"boss profile points to missing {key}: {boss.get(key)!r}")

    arena_data = scene.get("arena", {})
    for key in ("model", "material_library", "visual_profile"):
        if not (ROOT / arena_data.get(key, "")).is_file():
            fail(f"scene profile points to missing arena {key}: {arena_data.get(key)!r}")
    for key in ("boss_visual_profile",):
        if not (ROOT / scene.get(key, "")).is_file():
            fail(f"scene profile points to missing {key}: {scene.get(key)!r}")
    arena_model_path = ROOT / arena_data["model"]
    obj_group_names = set()
    for raw in arena_model_path.read_text(encoding="utf-8").splitlines():
        parts = raw.strip().split()
        if len(parts) >= 2 and parts[0] in ("g", "o"):
            obj_group_names.add(parts[1])
    for variant in arena.get("variants", []):
        visibility = variant.get("group_visibility", {})
        for group_name in visibility.get("overrides", {}):
            if group_name not in obj_group_names:
                fail(f"arena variant {variant.get('id')!r} references missing OBJ group {group_name!r}")

    actors = scene.get("actors", [])
    if len(actors) < 2:
        fail("scene profile must contain the champion and the boss")
    for actor in actors:
        for key in ("model", "material_library"):
            if not (ROOT / actor.get(key, "")).is_file():
                fail(f"scene actor {actor.get('id')!r} points to missing {key}: {actor.get(key)!r}")
    cameras = scene.get("cameras", [])
    if len(cameras) < 2:
        fail("scene profile must include establishing and duel cameras")
    for camera in cameras:
        fov = camera.get("vertical_fov_degrees", 0)
        near = camera.get("near_plane", 0)
        far = camera.get("far_plane", 0)
        if not (10 < fov < 120 and 0 < near < far):
            fail(f"invalid camera projection in scene profile: {camera.get('id')!r}")

    print("RIFT WARDEN visual assets: OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
