#!/usr/bin/env python3
"""Build src/catalog_data.inl from gta-v-data.

vehicles.json and weapons.json supply official English names.
ObjectList.ini only has model ids; those stay unnamed so the game
code can turn the model id into English.
"""

import json
import math
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "gta-v-data"
OUT = ROOT / "src" / "catalog_data.inl"
SPOTS = ROOT / "src" / "catalog_spots.inl"
WORLD = ROOT / "src" / "catalog_world.inl"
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


LOCATION_KIND = {
    "worldAirMasts.json": "Air Mast",
    "worldAntennas.json": "Antenna",
    "worldAtms.json": "ATM",
    "worldBinsDumpsters.json": "Trash Bin",
    "worldBusStopSigns.json": "Bus Stop",
    "worldBusStops.json": "Bus Stop",
    "worldCctvs.json": "CCTV",
    "worldContainerCabins.json": "Container",
    "worldDartDiscs.json": "Dartboard",
    "worldElectricityBoxes.json": "Electrical Box",
    "worldExtraPhones.json": "Phone",
    "worldExtraVendingMachines.json": "Vending Machine",
    "worldFireHydrantDriser.json": "Fire Hydrant",
    "worldFoodStands.json": "Food Stand",
    "worldFruitStands.json": "Fruit Stand",
    "worldGasPumps.json": "Gas Pump",
    "worldHarvestFields.json": "Crop",
    "worldJukeboxes.json": "Jukebox",
    "worldLetterBoxes.json": "Letter Box",
    "worldMobileMasts.json": "Mobile Mast",
    "worldNewsPaperDispensers.json": "Newspaper Box",
    "worldOilJacks.json": "Oil Jack",
    "worldParknmeters.json": "Parking Meter",
    "worldPostBoxes.json": "Mailbox",
    "worldPublicPhones.json": "Phone Booth",
    "worldRadioTowers.json": "Radio Tower",
    "worldRecycleBins.json": "Recycle Bin",
    "worldSatDishes.json": "Satellite Dish",
    "worldSeats.json": "Seat",
    "worldStreetLights.json": "Street Light",
    "worldTelescopes.json": "Telescope",
    "worldTrafficLights.json": "Traffic Light",
    "worldVendingMachines.json": "Vending Machine",
    "worldWreckedBikes.json": "Wrecked Bike",
    "worldWreckedCars.json": "Wrecked Car",
}

KNOWN_INTERIORS = {
    "v_shop_247": "24/7",
    "v_gun": "Ammu-Nation",
    "v_gun2": "Ammu-Nation",
    "v_clotheslo": "Discount Store",
    "v_clothesmid": "Suburban",
    "v_clotheshi": "Ponsonbys",
    "v_barbers": "Barber",
    "v_tattoo": "Tattoo Shop",
    "v_tattoo2": "Tattoo Shop",
    "v_chopshop": "Chop Shop",
    "v_michael_garage": "Michael Garage",
    "v_garagel": "Garage",
    "v_garagem": "Garage",
    "v_garagem_sp": "Garage",
    "v_garages": "Garage",
    "vb_33_garage": "Garage",
    "hei_dlc_garage_high_new": "Garage",
    "vw_dlc_casino_garage": "Casino Garage",
    "tr_tuner_mod_garage": "Tuner Garage",
    "sf_dlc_garage_sec": "Agency Garage",
    "m23_2_dlc_int_garage": "Garage",
    "m24_2_int_hacker_garage": "Garage",
    "m25_2_int_mansion_garage": "Mansion Garage",
    "h4_dlc_island_store_1": "Cayo Store",
    "h4_dlc_island_store_2": "Cayo Store",
    "h4_dlc_island_store_3": "Cayo Store",
    "v_sweat": "Garment Factory",
    "v_sweatempty": "Garment Factory",
    "v_bahama": "Bahama Mamas",
    "v_jewel2": "Vangelico",
    "v_faceoffice": "Lifeinvader",
    "v_stadium": "Maze Bank Arena",
    "v_carmod": "Los Santos Customs",
    "v_carmod3": "Los Santos Customs",
    "v_epsilonism": "Epsilon",
    "v_recycle": "Recycling Center",
    "v_fib01": "FIB",
    "v_policehub": "Police Station",
    "v_cia": "IAA",
}

PLACE_NOISE = {
    "dlc", "int", "milo", "shell", "prop", "map", "placement", "collision",
    "proxy", "interior", "base", "update", "high", "low", "mid", "new", "old",
    "room", "v", "hei", "vw", "xs", "ba", "sf", "tr", "xm",
}

PLACE_WORDS = sorted((
    "terminal", "subway", "station", "airport", "clothes", "garage", "club",
    "shop", "store", "bank", "depot", "cash", "rock", "hospital", "police",
    "office", "house", "hall", "bar", "gym", "dock", "pier", "lab", "park",
    "tattoo", "barber", "motel", "hotel", "cinema", "church", "museum",
    "factory", "warehouse", "hangar", "hanger", "bunker", "casino", "arcade",
    "agency", "mansion", "trailer", "yacht", "jewel", "studio", "gallery",
    "theatre", "theater", "morgue", "prison", "lobby", "kitchen", "bedroom",
    "bathroom", "pool", "cafe", "diner", "restaurant", "liquor", "showroom",
    "basement", "penthouse", "apartment", "apart", "nightclub", "clubhouse",
    "facility", "salvage", "foundry", "refinery", "coroner", "heist", "island",
    "gun", "ammu", "binco", "suburban", "simeon", "tuner", "hacker", "cayo",
    "wharf", "marina", "meth", "counterfeit", "meet", "arena", "airstrip",
    "vault", "lounge", "shaft", "comedy", "silo", "abattoir", "hairdresser",
    "gasstation", "carpark", "farmhouse", "firedept", "gas", "car", "farm",
    "ranch", "mine", "metro", "sheriff", "department", "dept", "fire",
    "loading", "utility", "ship", "delperro", "portola", "seoul", "burton",
    "franklins", "trevors", "lesters", "michael", "small", "main", "back",
), key=len, reverse=True)

PLACE_KINDS = {
    "shop", "store", "garage", "club", "bank", "station", "office", "hospital",
    "warehouse", "hangar", "bunker", "casino", "arcade", "bar", "motel", "hotel",
    "cinema", "lab", "mansion", "apartment", "subway", "depot", "clubhouse",
    "facility", "salvage", "foundry", "coroner", "sheriff", "tattoo", "barber",
    "yacht", "arena", "studio", "vault", "airstrip", "terminal", "liquor",
    "house", "farmhouse", "ranch", "mine", "metro", "dock", "pier", "factory",
    "museum", "church", "gym", "showroom", "basement", "penthouse", "nightclub",
    "agency", "heist", "lounge", "hairdresser", "silo", "abattoir", "comedy",
    "department", "car park", "gas station", "fire department",
}

TOKEN_EN = {
    "lsia": "LSIA",
    "lsiaterm": "LSIA Terminal",
    "atm": "ATM",
    "fib": "FIB",
    "iaa": "IAA",
    "ammu": "Ammu-Nation",
    "hanger": "Hangar",
    "apart": "Apartment",
    "gasstation": "Gas Station",
    "carpark": "Car Park",
    "farmhouse": "Farmhouse",
    "firedept": "Fire Department",
    "delperro": "Del Perro",
    "franklins": "Franklin",
    "trevors": "Trevor",
    "lesters": "Lester",
    "hairdresser": "Hairdresser",
    "airstrip": "Airstrip",
}

CLASS_EN = {
    "OFF_ROAD": "Off-road",
    "OPEN_WHEEL": "Open Wheel",
    "SPORT_CLASSIC": "Sports Classic",
    "SUV": "SUV",
}

GROUP_EN = {
    "GROUP_DIGISCANNER": "Scanner",
    "GROUP_FIREEXTINGUISHER": "Fire Extinguisher",
    "GROUP_HACKINGDEVICE": "Hacking Device",
    "GROUP_HEAVY": "Heavy",
    "GROUP_MELEE": "Melee",
    "GROUP_METALDETECTOR": "Metal Detector",
    "GROUP_MG": "Machine Gun",
    "GROUP_NIGHTVISION": "Night Vision",
    "GROUP_PARACHUTE": "Parachute",
    "GROUP_PETROLCAN": "Jerry Can",
    "GROUP_PISTOL": "Pistol",
    "GROUP_RIFLE": "Rifle",
    "GROUP_SHOTGUN": "Shotgun",
    "GROUP_SMG": "SMG",
    "GROUP_SNIPER": "Sniper",
    "GROUP_STUNGUN": "Stun Gun",
    "GROUP_THROWN": "Thrown",
    "GROUP_TRANQILIZER": "Tranquilizer",
    "GROUP_UNARMED": "",
}

DAMAGE_EN = {
    "BARBED_WIRE": "Barbed Wire",
    "BULLET": "Bullet",
    "ELECTRIC": "Electric",
    "EXPLOSIVE": "Explosive",
    "FIRE": "Fire",
    "FIRE_EXTINGUISHER": "Fire Extinguisher",
    "MELEE": "Melee",
    "NONE": "",
    "SMOKE": "Smoke",
    "TRANQUILIZER": "Tranquilizer",
    "UNKNOWN": "",
    "WATER_CANNON": "Water",
    "FALL": "",
}

EXTRA_TYPE = {
    "AMPHIBIOUS_AUTOMOBILE": "Amphibious",
    "AMPHIBIOUS_QUADBIKE": "Amphibious",
    "BLIMP": "Blimp",
    "QUADBIKE": "Quad",
    "SUBMARINE": "Submarine",
    "SUBMARINECAR": "Submarine",
    "TRAILER": "Trailer",
    "TRAIN": "Train",
}

PED_FACT = {
    "animal": "Animal",
    "cop": "Cop",
    "swat": "SWAT",
    "army": "Army",
    "medic": "Paramedic",
    "fireman": "Firefighter",
    "firefighter": "Firefighter",
    "dealer": "Dealer",
    "criminal": "Criminal",
    "bum": "Homeless",
    "hooker": "Prostitute",
    "prostitute": "Prostitute",
}


def joaat(text: str) -> int:
    value = 0
    for char in text.lower():
        value = (value + ord(char)) & 0xFFFFFFFF
        value = (value + ((value << 10) & 0xFFFFFFFF)) & 0xFFFFFFFF
        value ^= value >> 6
    value = (value + ((value << 3) & 0xFFFFFFFF)) & 0xFFFFFFFF
    value ^= value >> 11
    value = (value + ((value << 15) & 0xFFFFFFFF)) & 0xFFFFFFFF
    return value


GENERIC_KIND = {"Seat", "Crop", "Phone"}


def use_kind(spawn: str, kind: str, in_list: bool) -> bool:
    if not kind or kind in GENERIC_KIND:
        return False
    if "carwreck" in spawn or "rub_bike" in spawn:
        return kind.startswith("Wrecked")
    tokens = []
    for token in spawn.split("_"):
        while token and token[-1].isdigit():
            token = token[:-1]
        if token:
            tokens.append(token)
    if any(len(token) >= 6 and token.isalpha() for token in tokens):
        return False
    if in_list:
        return False
    return True


def split_token(token: str) -> list[str]:
    if token in TOKEN_EN:
        return TOKEN_EN[token].split(" ")
    parts = []
    index = 0
    while index < len(token):
        match = ""
        for word in PLACE_WORDS:
            if token.startswith(word, index) and len(word) > len(match):
                match = word
        if len(match) < 3:
            return []
        parts.append(TOKEN_EN.get(match, match[:1].upper() + match[1:]))
        index += len(match)
    return parts


def interior_title(name: str) -> str:
    key = name.strip().lower()
    if key in KNOWN_INTERIORS:
        return KNOWN_INTERIORS[key]
    words = []
    for token in re.split(r"[^a-z0-9]+", key):
        if not token or token in PLACE_NOISE or token.isdigit():
            continue
        if re.fullmatch(r"[a-z]{0,4}\d+[a-z]?", token):
            continue
        parts = split_token(token)
        if parts:
            words.extend(parts)
    cleaned = []
    for word in words:
        if cleaned and cleaned[-1] == word:
            continue
        cleaned.append(word)
    lowered = [word.lower() for word in cleaned]
    phrase = " ".join(lowered)
    if not any((kind in lowered) if " " not in kind else (kind in phrase) for kind in PLACE_KINDS):
        return ""
    title = " ".join(cleaned[:6])
    if len(title) > 42 and " " in title:
        title = title[:42].rsplit(" ", 1)[0]
    return title.strip()


def garage_title(name: str) -> str:
    if name == "MP_GAR_SIMEON":
        return "Simeon Garage"
    if " - " in name:
        return name.strip()
    if name.split("_", 1)[0].lower() == "lockup":
        return "Lockup"
    return name.replace("_", " ").strip()


def consider_place(places: list, x: float, y: float, z: float, title: str, priority: int) -> None:
    title = title.strip()
    if not title:
        return
    for existing in places:
        dx = existing["x"] - x
        dy = existing["y"] - y
        dz = existing["z"] - z
        named_garage = (" - " in existing["title"]) or (" - " in title)
        garage_word = (
            "Garage" in title or "Garage" in existing["title"]
            or "Lockup" in title or "Lockup" in existing["title"]
        )
        limit = 400.0 if named_garage and garage_word else 9.0
        if dx * dx + dy * dy + dz * dz <= limit:
            if priority > existing["priority"]:
                existing["x"] = x
                existing["y"] = y
                existing["z"] = z
                existing["title"] = title
                existing["priority"] = priority
            return
    places.append({"x": x, "y": y, "z": z, "title": title, "priority": priority})


def pack_cells(raw: list) -> tuple[list, list]:
    cells = {}
    for point in raw:
        key = (math.floor(point[0] / CELL) + 512) << 16 | ((math.floor(point[1] / CELL) + 512) & 0xFFFF)
        cells.setdefault(key, []).append(point)
    ordered = []
    rows = []
    for key in sorted(cells):
        begin = len(ordered)
        ordered.extend(cells[key])
        rows.append((key, begin, len(cells[key])))
    return ordered, rows


def point_of(node) -> tuple[float, float, float] | None:
    if not isinstance(node, dict):
        return None
    try:
        return (float(node["X"]), float(node["Y"]), float(node["Z"]))
    except (KeyError, TypeError, ValueError):
        return None


def class_label(code: str) -> str:
    if code in CLASS_EN:
        return CLASS_EN[code]
    return code.replace("_", " ").title()


def vehicle_fact(vehicle, classes: set, types: set) -> str:
    parts = []
    maker = english_of(vehicle.get("ManufacturerDisplayName"))
    if maker:
        parts.append(maker)
    code = str(vehicle.get("Class") or "")
    if code in classes:
        label = class_label(code)
        if label and label not in parts:
            parts.append(label)
    extra = EXTRA_TYPE.get(str(vehicle.get("Type") or ""), "")
    if str(vehicle.get("Type") or "") in types and extra:
        if all(extra.lower() not in part.lower() for part in parts):
            parts.append(extra)
    return " / ".join(parts)


def ped_fact(pedtype: str) -> str:
    key = pedtype.strip().lower()
    if not key or key.startswith("civ") or key.startswith("player"):
        return ""
    if key in PED_FACT:
        return PED_FACT[key]
    if key.startswith("gang"):
        return "Gang"
    words = []
    for token in key.replace("-", "_").split("_"):
        if len(token) <= 1:
            continue
        words.append(token.upper() if token in {"swat", "fib", "iaa"} else token.capitalize())
    return " ".join(words)


def weapon_fact(weapon, categories: set, damages: set) -> tuple[str, str]:
    model = str(weapon.get("ModelName") or "").strip().lower()
    if not model or model == "null":
        return "", ""
    title = english_of(weapon.get("TranslatedLabel"))
    category = str(weapon.get("Category") or "")
    damage = str(weapon.get("DamageType") or "")
    cat_label = GROUP_EN.get(category, "") if category in categories else ""
    dmg_label = DAMAGE_EN.get(damage, "") if damage in damages else ""
    parts = []
    if cat_label and cat_label.lower() != title.lower():
        parts.append(cat_label)
    if dmg_label and dmg_label.lower() not in {title.lower(), cat_label.lower()}:
        parts.append(dmg_label)
    return model, " / ".join(parts)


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


def write_world(vehicles, weapons, peds) -> tuple[int, int, int, int]:
    classes = set(json.loads((DATA / "vehiclesClasses.json").read_text(encoding="utf-8")))
    types = set(json.loads((DATA / "vehiclesTypes.json").read_text(encoding="utf-8")))
    categories = {item for item in json.loads((DATA / "weaponCategories.json").read_text(encoding="utf-8")) if item}
    damages = set(json.loads((DATA / "weaponDamageTypes.json").read_text(encoding="utf-8")))

    facts = {}
    for vehicle in vehicles:
        spawn = str(vehicle.get("Name") or "").strip().lower()
        text = vehicle_fact(vehicle, classes, types)
        if spawn and text and spawn not in facts:
            facts[spawn] = text
    for ped in peds:
        spawn = str(ped.get("Name") or "").strip().lower()
        text = ped_fact(str(ped.get("Pedtype") or ""))
        if spawn and text and spawn not in facts:
            facts[spawn] = text
    for weapon in weapons:
        model, text = weapon_fact(weapon, categories, damages)
        if model and text and model not in facts:
            facts[model] = text

    fact_text = []
    fact_index = {}
    fact_rows = []
    for spawn in sorted(facts):
        text = facts[spawn]
        if text not in fact_index:
            fact_index[text] = len(fact_text)
            fact_text.append(text)
        fact_rows.append((joaat(spawn), fact_index[text], spawn))
    fact_rows.sort(key=lambda row: row[0])
    kept = []
    seen_hash = set()
    for row in fact_rows:
        if row[0] in seen_hash:
            print("fact hash collision", row[2])
            continue
        seen_hash.add(row[0])
        kept.append(row)

    places = []
    for garage in json.loads((DATA / "garages.json").read_text(encoding="utf-8")):
        point = point_of(garage.get("Position"))
        if not point:
            continue
        title = garage_title(str(garage.get("Name") or ""))
        priority = 3 if " - " in title or title == "Simeon Garage" else 2
        consider_place(places, point[0], point[1], point[2], title, priority)
    for interior in json.loads((DATA / "mloInteriors.json").read_text(encoding="utf-8")):
        title = interior_title(str(interior.get("Name") or ""))
        priority = 2 if str(interior.get("Name") or "").strip().lower() in KNOWN_INTERIORS else 1
        for location in interior.get("Locations") or []:
            point = point_of(location.get("Position"))
            if not point:
                continue
            consider_place(places, point[0], point[1], point[2], title, priority)

    place_names = []
    place_index = {}
    raw_places = []
    for place in places:
        title = place["title"]
        if title not in place_index:
            place_index[title] = len(place_names)
            place_names.append(title)
        raw_places.append((place["x"], place["y"], place["z"], place_index[title]))
    ordered_places, place_rows = pack_cells(raw_places)

    zone_names = []
    zone_index = {}
    zones = []
    for zone in json.loads((DATA / "zones.json").read_text(encoding="utf-8")):
        title = str(zone.get("DisplayName") or zone.get("Name") or "").strip()
        if not title:
            continue
        if title not in zone_index:
            zone_index[title] = len(zone_names)
            zone_names.append(title)
        for box in zone.get("Bounds") or []:
            low = point_of(box.get("Minimum"))
            high = point_of(box.get("Maximum"))
            if not low or not high:
                continue
            x0, x1 = sorted((low[0], high[0]))
            y0, y1 = sorted((low[1], high[1]))
            z0, z1 = sorted((low[2], high[2]))
            if x1 - x0 < 0.01 or y1 - y0 < 0.01 or z1 - z0 < 0.01:
                continue
            zones.append((x0, y0, z0, x1, y1, z1, zone_index[title]))

    official_stations = set()
    for station in json.loads((DATA / "radioStations.json").read_text(encoding="utf-8")):
        english = english_of(station.get("TranslatedLabel"))
        if english:
            official_stations.add(english)
    radio_names = []
    radio_index = {}
    raw_radios = []
    for emitter in json.loads((DATA / "staticEmitters.json").read_text(encoding="utf-8")):
        point = point_of(emitter.get("Position"))
        station = str(emitter.get("RadioStation") or "").strip()
        if not point or not station:
            continue
        if station not in official_stations:
            if station.upper().startswith("RADIO_") or station.lower().startswith("hash_"):
                continue
            if " " not in station:
                continue
        if station not in radio_index:
            radio_index[station] = len(radio_names)
            radio_names.append(station)
        raw_radios.append((point[0], point[1], point[2], radio_index[station]))
    ordered_radios, radio_rows = pack_cells(raw_radios)

    lines = [
        "// Generated by tools/build_catalog.py from gta-v-data. Do not edit by hand.",
        "struct ZoneBox {",
        "    float x0;",
        "    float y0;",
        "    float z0;",
        "    float x1;",
        "    float y1;",
        "    float z1;",
        "    unsigned short name;",
        "};",
        "struct FactEntry {",
        "    unsigned int hash;",
        "    unsigned short text;",
        "};",
        "static const char* kPlaceNames[] = {",
    ]
    for title in place_names:
        lines.append(f"    {c_string(title)},")
    lines.append("};")
    lines.append("static const Spot kPlaces[] = {")
    for x, y, z, name_i in ordered_places:
        lines.append(f"    {{{x:.5f}f, {y:.5f}f, {z:.5f}f, {name_i}}},")
    lines.append("};")
    lines.append("static const SpotCell kPlaceCells[] = {")
    for key, begin, count in place_rows:
        lines.append(f"    {{{key}, {begin}, {count}}},")
    lines.append("};")
    lines.append("static const char* kZoneNames[] = {")
    for title in zone_names:
        lines.append(f"    {c_string(title)},")
    lines.append("};")
    lines.append("static const ZoneBox kZones[] = {")
    for x0, y0, z0, x1, y1, z1, name_i in zones:
        lines.append(
            f"    {{{x0:.5f}f, {y0:.5f}f, {z0:.5f}f, {x1:.5f}f, {y1:.5f}f, {z1:.5f}f, {name_i}}},"
        )
    lines.append("};")
    lines.append("static const char* kFactTexts[] = {")
    for text in fact_text:
        lines.append(f"    {c_string(text)},")
    lines.append("};")
    lines.append("static const FactEntry kFacts[] = {")
    for hashed, text_i, _spawn in kept:
        lines.append(f"    {{{hashed}u, {text_i}}},")
    lines.append("};")
    lines.append("static const char* kRadioNames[] = {")
    for title in radio_names:
        lines.append(f"    {c_string(title)},")
    lines.append("};")
    lines.append("static const Spot kRadios[] = {")
    for x, y, z, name_i in ordered_radios:
        lines.append(f"    {{{x:.5f}f, {y:.5f}f, {z:.5f}f, {name_i}}},")
    lines.append("};")
    lines.append("static const SpotCell kRadioCells[] = {")
    for key, begin, count in radio_rows:
        lines.append(f"    {{{key}, {begin}, {count}}},")
    lines.append("};")
    lines.append("")
    WORLD.write_text("\n".join(lines), encoding="utf-8")
    return len(ordered_places), len(zones), len(kept), len(ordered_radios)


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

    object_ids = set()
    for line in (DATA / "ObjectList.ini").read_text(encoding="utf-8").splitlines():
        spawn = line.split("#", 1)[0].strip().lower()
        if spawn:
            object_ids.add(spawn)
    spot_kind = {}
    for path in sorted((DATA / "objectslocations").glob("*.json")):
        kind = LOCATION_KIND.get(path.name, "")
        if not kind:
            continue
        for item in json.loads(path.read_text(encoding="utf-8")):
            spawn = str(item.get("Name") or "").strip().lower()
            if not spawn or not use_kind(spawn, kind, spawn in object_ids):
                continue
            previous = spot_kind.get(spawn, "")
            if len(kind) > len(previous):
                spot_kind[spawn] = kind
    for spawn, kind in spot_kind.items():
        if spawn not in named:
            named[spawn] = kind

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

    ordered, cell_rows = pack_cells(raw_spots)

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
    places, zones, fact_count, radios = write_world(vehicles, weapons, peds)
    print(
        f"named {len(named)} objects {len(objects)} spots {len(ordered)} "
        f"places {places} zones {zones} facts {fact_count} radios {radios} -> {OUT}"
    )


if __name__ == "__main__":
    main()
