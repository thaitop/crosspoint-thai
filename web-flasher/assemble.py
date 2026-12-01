#!/usr/bin/env python3
"""Turn downloaded release firmware into the files the web flasher serves.

Usage: assemble.py <site_dir> <tag> <date> [notes_file]

The site directory holds devices.json plus, per build, <build>-firmware.bin and
(for split devices) <build>-firmware.factory.bin. For split builds this writes
<build>-boot.bin (bootloader + partition table, up to nvs) and <build>-app.bin (from
the end of nvs: otadata + app), so an install keeps the device secret. It then
writes one ESP Web Tools manifest per device and deletes the factory images.
"""

import json
import re
import sys
from pathlib import Path

from check_site import APP_PART_OFFSET, expected_parts, find_nvs, load_devices


def split_factory(site: Path, build: str) -> list[str]:
    path = site / f"{build}-firmware.factory.bin"
    if not path.is_file():
        return [f"missing {path.name}"]
    image = path.read_bytes()
    nvs = find_nvs(image)
    if nvs is None:
        return [f"{path.name}: no nvs partition found"]
    offset, size = nvs
    if offset + size != APP_PART_OFFSET:
        return [f"{path.name}: nvs ends at {offset + size:#x}, manifests expect {APP_PART_OFFSET:#x}"]
    (site / f"{build}-boot.bin").write_bytes(image[:offset])
    (site / f"{build}-app.bin").write_bytes(image[offset + size :])
    return []


def display_version(tag: str) -> str:
    """th-<N> releases show as th<N>, as on the device; other tags as they are."""
    match = re.fullmatch(r"th-(\d+)", tag)
    return f"th{match.group(1)}" if match else tag


NOTES_HEADING = "มีอะไรใหม่:"
BULLET = re.compile(r"( *)[-*] +(.*)")


def parse_notes(body: str) -> list[dict]:
    """Bullets under the "มีอะไรใหม่:" line of the release notes.

    Top-level bullets become items; indented bullets become their sub-items.
    The list ends at the first non-blank line that is not a bullet.
    """
    lines = body.replace("\r\n", "\n").split("\n")
    try:
        start = [line.strip() for line in lines].index(NOTES_HEADING) + 1
    except ValueError:
        return []
    notes: list[dict] = []
    for line in lines[start:]:
        if not line.strip():
            continue
        match = BULLET.fullmatch(line.rstrip())
        if not match:
            break
        indent, text = match.groups()
        if indent and notes:
            notes[-1]["items"].append(text)
        else:
            notes.append({"text": text, "items": []})
    return notes


def manifest(device: dict, tag: str, date: str, notes: list[dict], size: int) -> dict:
    return {
        "name": f"CrossPoint ภาษาไทย – {device['name']}",
        "version": display_version(tag),
        "date": date,
        "size": size,
        "notes": notes,
        "new_install_prompt_erase": False,
        "new_install_improv_wait_time": 0,
        "builds": [{"chipFamily": device["chip"], "parts": expected_parts(device)}],
    }


def assemble(site: Path, tag: str, date: str, notes_body: str = "") -> list[str]:
    problems = []
    notes = parse_notes(notes_body)
    if notes_body.strip() and not notes:
        # A warning, not a failure: a release without the section still deploys.
        print(f'::warning::release notes have no "{NOTES_HEADING}" line followed by "- " bullets')
    split_builds = set()
    for device in load_devices(site):
        if device["layout"] == "split" and device["build"] not in split_builds:
            split_builds.add(device["build"])
            problems += split_factory(site, device["build"])
        parts = [site / part["path"] for part in expected_parts(device)]
        size = sum(path.stat().st_size for path in parts if path.is_file())
        text = json.dumps(manifest(device, tag, date, notes, size), ensure_ascii=False, indent=2) + "\n"
        (site / f"{device['id']}.json").write_text(text, encoding="utf-8")
    for factory in site.glob("*-firmware.factory.bin"):
        factory.unlink()
    return problems


def main() -> int:
    if len(sys.argv) not in (4, 5):
        print(__doc__.strip(), file=sys.stderr)
        return 2
    notes_body = Path(sys.argv[4]).read_text(encoding="utf-8") if len(sys.argv) == 5 else ""
    problems = assemble(Path(sys.argv[1]), sys.argv[2], sys.argv[3], notes_body)
    for problem in problems:
        print(f"FAIL: {problem}", file=sys.stderr)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
