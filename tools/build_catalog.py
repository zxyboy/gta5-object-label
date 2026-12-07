#!/usr/bin/env python3
"""Build src/catalog_data.inl from gta-v-data.

vehicles.json and weapons.json supply official English names.
ObjectList.ini only has model ids; those stay unnamed so the game
code can turn the model id into English.
"""

import json
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "gta-v-data"
OUT = ROOT / "src" / "catalog_data.inl"
SPOTS = ROOT / "src" / "catalog_spots.inl"
CELL = 64.0


def c_string(text: str) -> str:
    escaped = text.replace("\\", "\\\\").replace('"', '\\"')
    return f'"{escaped}"'


def english_of(node) -> str:
    if not isinstance(node, dict):
        return ""
    text = node.get("English") or ""
    text = str(text).strip()
    if not text or text.upper() == "NULL":
        return ""
    return text


PED_PREFIXES = tuple(sorted((
    "mp_m_freemode_", "mp_f_freemode_", "a_c_",
    "s_m_y_", "s_f_y_", "s_m_m_", "s_f_m_",
    "a_m_y_", "a_f_y_", "a_m_m_", "a_f_m_", "a_m_o_", "a_f_o_",
    "g_m_y_", "g_m_m_", "g_f_y_", "g_f_m_",
    "u_m_y_", "u_m_m_", "u_f_y_", "u_f_m_",
    "csb_", "cs_", "ig_", "hc_", "mp_m_", "mp_f_",
), key=len, reverse=True))


def ped_english(spawn: str, official: str) -> str:
    if official:
        return official
    if spawn.startswith("mp_m_freemode"):
        return "Online Male"
    if spawn.startswith("mp_f_freemode"):
        return "Online Female"
    body = spawn
    for prefix in PED_PREFIXES:
        if body.startswith(prefix):
            body = body[len(prefix):]
            break
    words = []
    for token in body.split("_"):
        while token and token[-1].isdigit():
            token = token[:-1]
        if len(token) <= 2:
            continue
        words.append(token[:1].upper() + token[1:])
    if words:
        return " ".join(words)
    return spawn.replace("_", " ").title()


def main() -> None:
    named = {}

    vehicles = json.loads((DATA / "vehicles.json").read_text(encoding="utf-8"))
    for vehicle in vehicles:
        spawn = str(vehicle.get("Name") or "").strip().lower()
        if not spawn:
            continue
        named[spawn] = english_of(vehicle.get("DisplayName"))

    weapons = json.loads((DATA / "weapons.json").read_text(encoding="utf-8"))
    for weapon in weapons:
        title = english_of(weapon.get("TranslatedLabel"))
        model = str(weapon.get("ModelName") or "").strip().lower()
        if model and title and model not in named:
            named[model] = title
        ammo = str(weapon.get("AmmoModelName") or "").strip().lower()
        if ammo and title and ammo not in named:
            named[ammo] = title

    peds = json.loads((DATA / "peds.json").read_text(encoding="utf-8"))
    for ped in peds:
        spawn = str(ped.get("Name") or "").strip().lower()
        if not spawn or spawn in named:
            continue
        official = english_of(ped.get("TranslatedDirectorName"))
        named[spawn] = ped_english(spawn, official)

    pickups = json.loads((DATA / "pickupTypes.json").read_text(encoding="utf-8"))
    leftover_pickups = []
    for pickup in pickups:
        model = str(pickup.get("Model") or "").strip().lower()
        if not model or model in named or model == "null":
            continue
        if "_mag" in model:
            named[model] = "Magazine"
        elif "rocket" in model:
            named[model] = "Rocket"
        elif "mine" in model:
            named[model] = "Mine"
        else:
            leftover_pickups.append(model)

    objects = []
    seen = set()
    for line in (DATA / "ObjectList.ini").read_text(encoding="utf-8").splitlines():
        spawn = line.split("#", 1)[0].strip().lower()
        if not spawn or spawn in seen or spawn in named:
            continue
        seen.add(spawn)
        objects.append(spawn)
    for model in leftover_pickups:
        if model in seen or model in named:
            continue
        seen.add(model)
        objects.append(model)

    raw_spots = []
    spot_names = []
    spot_index = {}
    for path in sorted((DATA / "objectslocations").glob("*.json")):
        for item in json.loads(path.read_text(encoding="utf-8")):
            spawn = str(item.get("Name") or "").strip().lower()
            pos = item.get("Position") or {}
            if not spawn or not isinstance(pos, dict):
                continue
            try:
                point = (float(pos["X"]), float(pos["Y"]), float(pos["Z"]))
            except (KeyError, TypeError, ValueError):
                continue
            if spawn not in spot_index:
                spot_index[spawn] = len(spot_names)
                spot_names.append(spawn)
                if spawn not in seen and spawn not in named:
                    seen.add(spawn)
                    objects.append(spawn)
            raw_spots.append((point[0], point[1], point[2], spot_index[spawn]))

    cells = {}
    for point in raw_spots:
        key = (math.floor(point[0] / CELL) + 512) << 16 | ((math.floor(point[1] / CELL) + 512) & 0xFFFF)
        cells.setdefault(key, []).append(point)
    ordered = []
    cell_rows = []
    for key in sorted(cells):
        begin = len(ordered)
        ordered.extend(cells[key])
        cell_rows.append((key, begin, len(cells[key])))

    lines = [
        "// Generated by tools/build_catalog.py from gta-v-data. Do not edit by hand.",
        "static const std::pair<const char*, const char*> kDataNamed[] = {",
    ]
    for spawn in sorted(named):
        lines.append(f"    {{{c_string(spawn)}, {c_string(named[spawn])}}},")
    lines.append("};")
    lines.append("")
    lines.append("static const char* kDataObjects[] = {")
    for spawn in objects:
        lines.append(f"    {c_string(spawn)},")
    lines.append("};")
    lines.append("")
    OUT.write_text("\n".join(lines), encoding="utf-8")

    spot_lines = [
        "// Generated by tools/build_catalog.py from gta-v-data/objectslocations. Do not edit by hand.",
        "struct Spot {",
        "    float x;",
        "    float y;",
        "    float z;",
        "    unsigned short name;",
        "};",
        "struct SpotCell {",
        "    int key;",
        "    int begin;",
        "    int count;",
        "};",
        "static const char* kSpotNames[] = {",
    ]
    for spawn in spot_names:
        spot_lines.append(f"    {c_string(spawn)},")
    spot_lines.append("};")
    spot_lines.append("static const Spot kSpots[] = {")
    for x, y, z, name_i in ordered:
        spot_lines.append(f"    {{{x:.5f}f, {y:.5f}f, {z:.5f}f, {name_i}}},")
    spot_lines.append("};")
    spot_lines.append("static const SpotCell kSpotCells[] = {")
    for key, begin, count in cell_rows:
        spot_lines.append(f"    {{{key}, {begin}, {count}}},")
    spot_lines.append("};")
    spot_lines.append("")
    SPOTS.write_text("\n".join(spot_lines), encoding="utf-8")
    print(f"named {len(named)} objects {len(objects)} spots {len(ordered)} -> {OUT}")


if __name__ == "__main__":
    main()
