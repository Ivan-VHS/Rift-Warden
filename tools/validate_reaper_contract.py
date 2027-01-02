#!/usr/bin/env python3
"""Structural validator for the Rift Warden Reaper source integration.

This is deliberately not presented as a Reaper parser or VM. It checks source
linkage and project invariants until a supported standalone Reaper CLI is
available to run the canonical .rpr assertion programs in CI.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REAPER_TOOLCHAIN = ROOT / "toolchain" / "reaper"

PROJECT_FILES = (
    "RiftWarden.rpr",
    "integrations/reaper/campaign_content.rpr",
    "integrations/reaper/campaign_content_tests.rpr",
    "integrations/reaper/project_tests.rpr",
    "integrations/reaper/fixed_duel_policy.rpr",
    "integrations/reaper/fixed_duel_policy_tests.rpr",
)


def fail(message: str) -> None:
    raise SystemExit(f"Reaper source contract: FAIL: {message}")


def check_delimiters(path: Path, source: str) -> None:
    pairs = {")": "(", "]": "[", "}": "{"}
    stack: list[tuple[str, int]] = []
    in_string = False
    escaped = False
    in_comment = False
    for line_number, line in enumerate(source.splitlines(), 1):
        in_comment = False
        for column, char in enumerate(line, 1):
            if in_comment:
                break
            if in_string:
                if escaped:
                    escaped = False
                elif char == "\\":
                    escaped = True
                elif char == '"':
                    in_string = False
                continue
            if char == "#":
                in_comment = True
                break
            if char == '"':
                in_string = True
            elif char in "([{":
                stack.append((char, line_number))
            elif char in ")]}":
                if not stack or stack[-1][0] != pairs[char]:
                    fail(f"{path.relative_to(ROOT)}:{line_number}:{column}: unmatched {char}")
                stack.pop()
    if in_string:
        fail(f"{path.relative_to(ROOT)}: unterminated string")
    if stack:
        char, line_number = stack[-1]
        fail(f"{path.relative_to(ROOT)}:{line_number}: unclosed {char}")


def check_imports(path: Path, source: str) -> None:
    for imported in re.findall(r'import\s+"([^"]+)"\s+as\s+[A-Za-z_][A-Za-z0-9_]*', source):
        target = (path.parent / imported).resolve()
        if not target.is_file():
            fail(f"{path.relative_to(ROOT)} imports missing file {imported}")


def read_source(relative: str) -> str:
    path = ROOT / relative
    if not path.is_file():
        fail(f"missing required source {relative}")
    source = path.read_text(encoding="utf-8")
    if not source.strip():
        fail(f"empty source {relative}")
    check_delimiters(path, source)
    check_imports(path, source)
    return source


def count_pattern(source: str, pattern: str) -> int:
    return len(re.findall(pattern, source, flags=re.MULTILINE))


def main() -> int:
    sources = {name: read_source(name) for name in PROJECT_FILES}
    project = sources["RiftWarden.rpr"]
    campaign = sources["integrations/reaper/campaign_content.rpr"]
    content_tests = sources["integrations/reaper/campaign_content_tests.rpr"]
    project_tests = sources["integrations/reaper/project_tests.rpr"]

    required_project = (
        'RW_PROJECT_SCHEMA := "rift-warden.project/v1"',
        'RW_PROJECT_ENGINE := "HopeYouRise"',
        'RW_PROJECT_SOURCE := "Reaper"',
        "RW_PROJECT_ROOM_COUNT := 7",
        "RW_PROJECT_CONCEPT_COUNT := 15",
    )
    for item in required_project:
        if item not in project:
            fail(f"project entry point is missing {item}")

    if "RW_CAMPAIGN_ROOM_COUNT := 7" not in campaign:
        fail("campaign room count is not seven")
    if "RW_ART_CONCEPT_COUNT := 15" not in campaign:
        fail("concept count is not fifteen")
    room_rows = count_pattern(campaign, r'^\s*\["(?:bellfoundry|ash_orchard|drowned_gallery|tollkeepers_causeway|knotted_vows_chapel|crownless_court|last_gate)"')
    concept_rows = count_pattern(campaign, r'^\s*\["rw-concept-\d{2}"')
    if room_rows != 7:
        fail(f"expected 7 room rows, found {room_rows}")
    if concept_rows != 15:
        fail(f"expected 15 concept rows, found {concept_rows}")
    if count_pattern(content_tests, r'\bassert\s*\(') < 8:
        fail("campaign content assertion source is incomplete")
    if count_pattern(project_tests, r'\bassert\s*\(') < 4:
        fail("project composition assertion source is incomplete")

    cli_source = REAPER_TOOLCHAIN / "reaper" / "cli.rpr"
    if not cli_source.is_file():
        fail("Reaper source checkout is missing reaper/cli.rpr")
    cli_text = cli_source.read_text(encoding="utf-8")
    if "--check" not in cli_text or "engine" not in cli_text:
        fail("Reaper source CLI contract does not expose check and engine options")

    print("Reaper source contract: OK (7 rooms, 15 concepts, imports and assertions linked)")
    print("Execution note: .rpr parsing/VM execution is not claimed by this static check.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
