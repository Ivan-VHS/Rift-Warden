#!/usr/bin/env python3
"""Validate the Rift Warden low-poly OBJ/MTL blockout without external packages."""
from __future__ import annotations

import argparse
from pathlib import Path
import sys


def validate(obj_path: Path, mtl_path: Path) -> list[str]:
    errors: list[str] = []
    if not obj_path.is_file():
        return [f"OBJ not found: {obj_path}"]
    if not mtl_path.is_file():
        return [f"MTL not found: {mtl_path}"]

    vertex_count = 0
    face_count = 0
    object_names: set[str] = set()
    used_materials: set[str] = set()
    declared_materials: set[str] = set()
    mtllib_seen = False

    for line_number, raw in enumerate(obj_path.read_text(encoding="utf-8").splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        parts = line.split()
        if parts[0] == "mtllib" and len(parts) >= 2:
            mtllib_seen = parts[1] == mtl_path.name
        elif parts[0] == "v":
            if len(parts) < 4:
                errors.append(f"OBJ line {line_number}: vertex needs x y z")
            else:
                vertex_count += 1
        elif parts[0] == "o":
            if len(parts) >= 2:
                object_names.add(parts[1])
        elif parts[0] == "usemtl" and len(parts) >= 2:
            used_materials.add(parts[1])
        elif parts[0] == "f":
            if len(parts) < 4:
                errors.append(f"OBJ line {line_number}: face needs at least 3 vertices")
                continue
            face_count += 1
            for token in parts[1:]:
                raw_index = token.split("/", 1)[0]
                try:
                    index = int(raw_index)
                except ValueError:
                    errors.append(f"OBJ line {line_number}: invalid face index {raw_index!r}")
                    continue
                if index == 0 or abs(index) > vertex_count:
                    errors.append(f"OBJ line {line_number}: face index {index} is outside current vertex range")

    for raw in mtl_path.read_text(encoding="utf-8").splitlines():
        parts = raw.strip().split()
        if len(parts) >= 2 and parts[0] == "newmtl":
            declared_materials.add(parts[1])

    if not mtllib_seen:
        errors.append(f"OBJ must reference {mtl_path.name}")
    if vertex_count < 500:
        errors.append(f"Expected at least 500 vertices; found {vertex_count}")
    if face_count < 500:
        errors.append(f"Expected at least 500 faces; found {face_count}")
    if len(object_names) < 100:
        errors.append(f"Expected 100+ named modular objects; found {len(object_names)}")
    missing = sorted(used_materials - declared_materials)
    if missing:
        errors.append("Materials used but not declared in MTL: " + ", ".join(missing))
    required_objects = {
        "arena_floor_16_sided", "throne_dais_lower", "player_torso", "warden_torso",
        "warden_execution_sword_blade", "rift_ring_stone_01", "arch_north_lintel"
    }
    absent = sorted(required_objects - object_names)
    if absent:
        errors.append("Required blockout objects missing: " + ", ".join(absent))

    if not errors:
        print(f"Scene asset OK: {vertex_count} vertices, {face_count} faces, "
              f"{len(object_names)} objects, {len(used_materials)} materials")
    return errors


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("obj", type=Path)
    parser.add_argument("mtl", type=Path)
    args = parser.parse_args()
    errors = validate(args.obj, args.mtl)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
