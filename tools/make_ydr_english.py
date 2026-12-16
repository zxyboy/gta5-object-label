import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "gta5-1.0.3725.0" / "1.0.3725.0.sorted.txt"
MODELS = ROOT / "ObjectLabel.models.txt"
LEVELS = ROOT / "ObjectLabel.levels.txt"
OUT_NAME = ROOT / "gta5-1.0.3725.0" / "1.0.3725.0.english.txt"
OUT_HASH = ROOT / "gta5-1.0.3725.0" / "1.0.3725.0.joaat.txt"

DROP = {
    "lod", "slod", "hd", "ns", "bl", "bb", "uw", "gm", "em", "emm", "proxy", "dummy",
    "mesh", "deta", "proc", "additions", "col", "fx", "dlc", "anim", "int", "ext",
    "mp", "cs", "ld", "ss", "frg", "id", "thvy", "hvstd", "smod", "combo",
    "child", "parent", "shadow", "shad", "refl", "alpha", "occl",
}

# Map-file fragments that are not readable English on their own.
GLOSS = {
    "build": "Building", "bldg": "Building", "grnd": "Ground", "ground": "Ground",
    "land": "Terrain", "dec": "Decal", "decal": "Decal", "decals": "Decals",
    "ovly": "Overlay", "overlay": "Overlay", "emis": "Light", "emissive": "Light",
    "glue": "Seam", "armco": "Guardrail", "fur": "Grass", "fwysign": "Freeway Sign",
    "fwy": "Freeway", "rdprops": "Roadside Objects", "props": "Objects",
    "ladd": "Ladder", "ladder": "Ladder", "aerial": "Aerial", "sweed": "Seaweed",
    "coast": "Coast", "aprds": "Apron", "hanr": "Hangar", "hangar": "Hangar",
    "lsia": "Airport", "rail": "Rail", "rails": "Rails", "railing": "Railing",
    "hedge": "Hedge", "house": "House", "mansion": "Mansion", "warehouse": "Warehouse",
    "factory": "Factory", "office": "Office", "shop": "Shop", "hotel": "Hotel",
    "station": "Station", "terminal": "Terminal", "runway": "Runway", "pier": "Pier",
    "dock": "Dock", "bridge": "Bridge", "tunnel": "Tunnel", "overpass": "Overpass",
    "underpass": "Underpass", "highway": "Highway", "road": "Road", "roads": "Roads",
    "sidewalk": "Sidewalk", "curb": "Curb", "kerb": "Curb", "drain": "Drain",
    "pipe": "Pipe", "pipes": "Pipes", "cable": "Cable", "wire": "Wire", "pole": "Pole",
    "lamp": "Lamp", "light": "Light", "lights": "Lights", "neon": "Neon Sign",
    "fence": "Fence", "gate": "Gate", "garage": "Garage", "door": "Door",
    "window": "Window", "wall": "Wall", "roof": "Roof", "floor": "Floor",
    "ceiling": "Ceiling", "stair": "Stairs", "stairs": "Stairs", "steps": "Steps",
    "pillar": "Pillar", "sign": "Sign", "billboard": "Billboard", "tree": "Tree",
    "bush": "Bush", "grass": "Grass", "rock": "Rock", "water": "Water", "pool": "Pool",
    "sea": "Sea", "beach": "Beach", "vine": "Vine", "vines": "Vines",
    "vinegrapes": "Grapevine", "barrier": "Barrier", "bollard": "Bollard",
    "hydrant": "Hydrant", "dumpster": "Dumpster", "detail": "Detail",
    "details": "Details", "tower": "Tower", "chimney": "Chimney", "balcony": "Balcony",
    "canopy": "Canopy", "porch": "Porch", "church": "Church", "school": "School",
    "hospital": "Hospital", "bank": "Bank", "stadium": "Stadium", "boat": "Boat",
    "ship": "Ship", "yacht": "Yacht", "plane": "Plane", "heli": "Helicopter",
    "wheel": "Wheel", "crate": "Crate", "barrel": "Barrel", "container": "Container",
    "scaffold": "Scaffold", "ramp": "Ramp", "platform": "Platform", "cargo": "Cargo",
    "crane": "Crane", "tank": "Tank", "silo": "Silo", "shed": "Shed", "barn": "Barn",
    "cabin": "Cabin", "antenna": "Antenna", "mast": "Mast", "fountain": "Fountain",
    "statue": "Statue", "bench": "Bench", "palm": "Palm", "river": "River",
    "lake": "Lake", "dam": "Dam", "cliff": "Cliff", "dirt": "Dirt", "sand": "Sand",
    "path": "Path", "track": "Track", "parking": "Parking", "lobby": "Lobby",
    "hall": "Hall", "entrance": "Entrance", "metro": "Metro", "subway": "Subway",
    "flag": "Flag", "park": "Park", "field": "Field", "farm": "Farm", "marina": "Marina",
    "helipad": "Helipad", "apron": "Apron", "railing": "Railing", "ivy": "Ivy",
    "shrub": "Shrub", "flower": "Flower", "planter": "Planter", "mailbox": "Mailbox",
    "cctv": "CCTV", "clock": "Clock", "curtain": "Curtain", "shutter": "Shutter",
    "skylight": "Skylight", "pylon": "Pylon", "alley": "Alley", "shore": "Shore",
    "canal": "Canal", "island": "Island", "boulder": "Boulder", "lawn": "Lawn",
    "cottage": "Cottage", "villa": "Villa", "facade": "Facade", "plaza": "Plaza",
    "museum": "Museum", "depot": "Depot", "workshop": "Workshop", "viaduct": "Viaduct",
    "terrace": "Terrace", "patio": "Patio", "deck": "Deck", "ledge": "Ledge",
    "grille": "Grille", "spire": "Spire", "monument": "Monument", "poster": "Poster",
    "rubble": "Rubble", "debris": "Debris", "wreck": "Wreck", "warehouse": "Warehouse",
    "factory": "Factory", "office": "Office", "shop": "Shop", "hotel": "Hotel",
    "station": "Station", "terminal": "Terminal", "runway": "Runway", "pier": "Pier",
    "dock": "Dock", "bridge": "Bridge", "tunnel": "Tunnel", "highway": "Highway",
    "road": "Road", "roads": "Roads", "window": "Window", "door": "Door",
    "garage": "Garage", "house": "House", "mansion": "Mansion", "hedge": "Hedge",
    "tree": "Tree", "bush": "Bush", "grass": "Grass", "water": "Water", "sea": "Sea",
    "pool": "Pool", "rock": "Rock", "sign": "Sign", "light": "Light", "lamp": "Lamp",
    "fence": "Fence", "gate": "Gate", "wall": "Wall", "roof": "Roof", "floor": "Floor",
    "stairs": "Stairs", "pillar": "Pillar", "tower": "Tower", "cable": "Cable",
    "wire": "Wire", "pipe": "Pipe", "pipes": "Pipes", "pole": "Pole", "vent": "Vent",
    "chimney": "Chimney", "balcony": "Balcony", "canopy": "Canopy", "porch": "Porch",
    "church": "Church", "school": "School", "hospital": "Hospital", "bank": "Bank",
    "boat": "Boat", "ship": "Ship", "yacht": "Yacht", "plane": "Plane",
    "car": "Car", "truck": "Truck", "bus": "Bus", "train": "Train", "wheel": "Wheel",
    "crate": "Crate", "box": "Box", "barrel": "Barrel", "container": "Container",
    "ladder": "Ladder", "ramp": "Ramp", "cargo": "Cargo", "crane": "Crane",
    "tank": "Tank", "shed": "Shed", "barn": "Barn", "cabin": "Cabin", "hut": "Hut",
    "sofa": "Sofa", "chair": "Chair", "table": "Table", "desk": "Desk", "bed": "Bed",
    "plant": "Plant", "toilet": "Toilet", "sink": "Sink", "frame": "Frame",
    "glass": "Glass", "metal": "Metal", "wood": "Wood", "concrete": "Concrete",
    "brick": "Brick", "stone": "Stone", "beam": "Beam", "column": "Column",
    "support": "Support", "bench": "Bench", "palm": "Palm", "river": "River",
    "lake": "Lake", "dam": "Dam", "cliff": "Cliff", "dirt": "Dirt", "sand": "Sand",
    "path": "Path", "track": "Track", "parking": "Parking", "lobby": "Lobby",
    "hall": "Hall", "entrance": "Entrance", "metro": "Metro", "subway": "Subway",
    "flag": "Flag", "park": "Park", "field": "Field", "farm": "Farm", "marina": "Marina",
    "helipad": "Helipad", "apron": "Apron", "hangar": "Hangar", "railing": "Railing",
    "ivy": "Ivy", "flower": "Flower", "mailbox": "Mailbox", "clock": "Clock",
    "curtain": "Curtain", "antenna": "Antenna", "mast": "Mast", "fountain": "Fountain",
    "statue": "Statue", "billboard": "Billboard", "poster": "Poster", "trash": "Trash",
    "bin": "Bin", "dumpster": "Dumpster", "hydrant": "Hydrant", "barrier": "Barrier",
    "bollard": "Bollard", "cone": "Cone", "detail": "Detail", "details": "Details",
    "vine": "Vine", "vines": "Vines", "vinegrapes": "Grapevine", "weed": "Weed",
    "weeds": "Weeds", "coast": "Coast", "beach": "Beach", "sea": "Sea", "ocean": "Ocean",
    "lsia": "Airport", "airport": "Airport", "sweed": "Seaweed", "aerial": "Aerial",
    "armco": "Guardrail", "fwysign": "Freeway Sign", "rdprops": "Roadside Objects",
    "props": "Objects", "fur": "Grass", "land": "Terrain", "grnd": "Ground",
    "build": "Building", "ovly": "Overlay", "dec": "Decal", "glue": "Seam",
    "ladd": "Ladder", "lad": "Ladder", "aprds": "Apron", "hanr": "Hangar",
    "ema": "Light", "emb": "Light", "emc": "Light", "emd": "Light", "eme": "Light",
    "grn": "Green", "lites": "Lights", "grnlites": "Green Lights",
    "side": "Side", "sidebit": "Side Piece", "bit": "Piece",
    "skid": "Skid", "skidz": "Skid", "hej": "Hedge",
    "nurod": "Rod", "rod": "Rod",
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


def capital(word: str) -> str:
    if word and "a" <= word[0] <= "z":
        return chr(ord(word[0]) - 32) + word[1:]
    return word


def load_words():
    text = (ROOT / "src" / "names.cpp").read_text(encoding="utf-8")
    block = text.split("void BuildWords()", 1)[1].split("void BuildPrefixes()", 1)[0]
    words = {a: b for a, b in re.findall(r'\{"([^"]*)",\s*"([^"]*)"\}', block)}
    prefix_block = text.split("void BuildPrefixes()", 1)[1].split("g_prefixes.clear()", 1)[0]
    prefixes = re.findall(r'\{"([^"]*)",\s*"([^"]*)"\}', prefix_block)
    prefixes.sort(key=lambda item: len(item[0]), reverse=True)
    return words, prefixes


def load_cefr():
    words = set()
    path = ROOT / "ObjectLabel.levels.txt"
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        if not line or line[0] == "#":
            continue
        word = line.split("\t", 1)[0].strip().lower()
        if len(word) >= 4 and word.isalpha():
            words.add(word)
    return words


def load_models():
    named = {}
    for line in (ROOT / "ObjectLabel.models.txt").read_text(encoding="utf-8", errors="replace").splitlines():
        if "#" in line:
            line = line.split("#", 1)[0]
        if "//" in line:
            line = line.split("//", 1)[0]
        line = line.strip()
        if not line or "=" not in line or line[0] == ";":
            continue
        spawn, english = line.split("=", 1)
        spawn, english = spawn.strip().lower(), english.strip()
        if spawn and english and " " not in spawn:
            named[spawn] = english
    return named


def cut_variant(token: str) -> str:
    i = len(token) - 1
    if i >= 1 and token[i].isalpha() and token[i - 1].isdigit():
        i -= 1
    end = i
    while i >= 0 and token[i].isdigit():
        i -= 1
    if 0 <= i < end:
        token = token[: i + 1]
    return token.lstrip("0123456789")


def area_code(token: str) -> bool:
    if token in DROP:
        return True
    letters = sum(ch.isalpha() for ch in token)
    digits = sum(ch.isdigit() for ch in token)
    if letters + digits == len(token) and digits and letters and letters <= 3:
        return True
    return token.startswith(("slod", "lod"))


def lookup(token, words):
    if token in GLOSS:
        return GLOSS[token]
    if token in words and len(token) >= 3:
        return words[token]
    return ""


def split_token(token, words, cefr):
    allowed = set(words) | set(GLOSS) | cefr
    parts = []
    i = 0
    while i < len(token):
        best = 0
        best_text = ""
        remain = len(token) - i
        for length in range(min(remain, 16), 2, -1):
            chunk = token[i : i + length]
            if chunk in DROP:
                continue
            if length < 4 and chunk not in words and chunk not in GLOSS:
                continue
            if chunk not in allowed:
                continue
            best = length
            best_text = lookup(chunk, words) or capital(chunk)
            break
        if best == 0:
            return ""
        if best_text not in parts:
            parts.append(best_text)
        i += best
    return " ".join(parts)


def letter_chunks(token: str):
    chunks = []
    current = []
    for char in token:
        if char.isalpha():
            current.append(char)
        elif current:
            chunks.append("".join(current))
            current = []
    if current:
        chunks.append("".join(current))
    return chunks


def name_chunk(token, words, cefr):
    if not token or token in DROP or area_code(token):
        return ""
    if len(token) <= 2 and token not in GLOSS and token not in words:
        return ""
    direct = lookup(token, words)
    if direct:
        return direct
    if len(token) >= 5 and token[-1] in "abcd" and token[:-1].isalpha():
        stem = lookup(token[:-1], words)
        if stem:
            return stem
        if token[:-1] in cefr:
            return capital(token[:-1])
    split = split_token(token, words, cefr)
    if split:
        return split
    for length in range(len(token) - 1, 3, -1):
        head, tail = token[:length], token[length:]
        if tail in DROP or len(tail) <= 2:
            named = lookup(head, words)
            if named:
                return named
    if len(token) >= 4 and token.isalpha() and token in cefr:
        return capital(token)
    if len(token) >= 6 and token.isalpha():
        return capital(token)
    return ""


def piece_of(token, words, cefr):
    token = cut_variant(token.lower())
    if not token or area_code(token):
        return ""
    named = name_chunk(token, words, cefr)
    if named:
        return named
    parts = []
    for chunk in letter_chunks(token):
        text = name_chunk(chunk, words, cefr)
        if text and text not in parts:
            parts.append(text)
    return " ".join(parts)


def humanize(spawn, words, cefr):
    parts = []
    for raw in spawn.lower().split("_"):
        text = piece_of(raw, words, cefr)
        if text and text not in parts and text != "Mesh":
            parts.append(text)
        if len(parts) == 4:
            break
    return " ".join(parts)


def from_prefix(spawn, prefixes):
    for prefix, english in prefixes:
        if spawn.startswith(prefix):
            return english
    return ""


def fallback(spawn, words, cefr):
    text = humanize(spawn, words, cefr)
    if text:
        return text
    bits = []
    for raw in spawn.lower().split("_"):
        token = cut_variant(raw)
        if len(token) >= 4 and token.isalpha() and not area_code(token):
            bits.append(GLOSS.get(token, capital(token)))
        if len(bits) == 3:
            break
    return " ".join(bits) if bits else "Building Part"


def main():
    assert joaat("adder") == 0xB779A091
    words, prefixes = load_words()
    cefr = load_cefr()
    models = load_models()
    names = [line.strip() for line in SRC.read_text(encoding="utf-8").splitlines() if line.strip()]
    english_lines = []
    hash_lines = []
    from_file = 0
    for name in names:
        key = name.lower()
        english = models.get(key)
        if english:
            from_file += 1
        else:
            english = from_prefix(key, prefixes) or humanize(key, words, cefr) or fallback(key, words, cefr)
        english_lines.append(f"{name} = {english}")
        hash_lines.append(f"0x{joaat(key):08X} = {english}")
    OUT_NAME.write_text("\n".join(english_lines) + "\n", encoding="utf-8", newline="\n")
    OUT_HASH.write_text("\n".join(hash_lines) + "\n", encoding="utf-8", newline="\n")
    print("lines", len(names), "from_models", from_file)


if __name__ == "__main__":
    main()
