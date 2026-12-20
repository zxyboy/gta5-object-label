"""Build ObjectLabel.items.txt from the unique English names in ObjectLabel.models.txt."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MODELS = ROOT / "ObjectLabel.models.txt"
DICT = ROOT / "ObjectLabel.dict.txt"
OUT = ROOT / "ObjectLabel.items.txt"

GLOSSARY = {
    "road": "道路", "roads": "道路", "hills": "山丘", "hill": "山丘", "detail": "细节",
    "details": "细节", "door": "门", "doors": "门", "decal": "贴花", "decals": "贴花",
    "beach": "海滩", "building": "建筑", "buildings": "建筑", "light": "灯", "lights": "灯",
    "terrain": "地形", "office": "办公室", "sea": "海", "wall": "墙", "walls": "墙",
    "yacht": "游艇", "sign": "标志", "signs": "标志", "house": "房屋", "houses": "房屋",
    "interior": "室内", "shell": "外壳", "industrial": "工业", "overlay": "覆盖层",
    "mount": "山", "frame": "框架", "frames": "框架", "magazine": "弹匣", "small": "小型",
    "lamp": "灯", "icon": "图标", "track": "赛道", "tracks": "赛道", "apartment": "公寓",
    "box": "箱", "boxes": "箱", "bar": "酒吧", "table": "桌子", "tables": "桌子",
    "stairs": "楼梯", "tunnel": "隧道", "port": "港口", "room": "房间", "rooms": "房间",
    "glass": "玻璃", "exterior": "室外", "car": "汽车", "rail": "栏杆", "rails": "栏杆",
    "bed": "床", "right": "右侧", "left": "左侧", "bedroom": "卧室", "hedge": "树篱",
    "fence": "栅栏", "gate": "大门", "gates": "大门", "window": "窗户", "windows": "窗户",
    "bag": "包", "security": "安保", "screen": "屏幕", "screens": "屏幕", "kitchen": "厨房",
    "flag": "旗帜", "flags": "旗帜", "front": "前部", "cable": "电缆", "weed": "大麻",
    "club": "俱乐部", "crate": "板条箱", "ceiling": "天花板", "dirt": "泥土", "large": "大型",
    "ground": "地面", "bay": "湾", "floor": "地板", "floors": "地板", "gun": "枪",
    "card": "卡牌", "cards": "卡牌", "trophy": "奖杯", "trophies": "奖杯", "high": "高",
    "rifle": "步枪", "air": "空气", "residence": "住宅", "end": "末端", "base": "底座",
    "hall": "大厅", "new": "新", "main": "主", "super": "超级", "downtown": "市中心",
    "lod": "远景", "emissive": "发光", "prop": "道具", "objects": "物体", "object": "物体",
    "metro": "地铁", "abattoir": "屠宰场", "airport": "机场", "lounge": "休息室",
    "bench": "长椅", "bin": "垃圾桶", "trash": "垃圾", "park": "公园", "fire": "火",
    "pit": "坑", "guardrail": "护栏", "barrier": "路障", "block": "块", "blocks": "块",
    "chair": "椅子", "sofa": "沙发", "couch": "沙发", "desk": "书桌", "shelf": "架子",
    "cabinet": "柜子", "counter": "柜台", "sink": "水槽", "toilet": "马桶", "bath": "浴缸",
    "shower": "淋浴", "mirror": "镜子", "plant": "植物", "tree": "树", "bush": "灌木",
    "rock": "岩石", "stone": "石头", "sand": "沙子", "water": "水", "pool": "水池",
    "boat": "船", "ship": "船", "plane": "飞机", "heli": "直升机", "helicopter": "直升机",
    "bike": "自行车", "bicycle": "自行车", "wheel": "轮子", "tire": "轮胎", "tyre": "轮胎",
    "engine": "发动机", "doorway": "门口", "garage": "车库", "shop": "商店", "store": "商店",
    "warehouse": "仓库", "factory": "工厂", "bridge": "桥", "ramp": "坡道", "stairs": "楼梯",
    "step": "台阶", "steps": "台阶", "ladder": "梯子", "roof": "屋顶", "chimney": "烟囱",
    "balcony": "阳台", "porch": "门廊", "pillar": "柱子", "pillars": "柱子", "column": "柱",
    "beam": "梁", "pipe": "管道", "pipes": "管道", "vent": "通风口", "duct": "风管",
    "wire": "电线", "wires": "电线", "pole": "杆", "post": "柱", "fence": "栅栏",
    "wall": "墙", "brick": "砖", "concrete": "混凝土", "metal": "金属", "wood": "木",
    "wooden": "木制", "plastic": "塑料", "paper": "纸", "cloth": "布", "leather": "皮革",
    "canopy": "顶棚", "awning": "遮阳篷", "tent": "帐篷", "umbrella": "伞",
    "bottle": "瓶子", "cup": "杯子", "glass": "玻璃杯", "plate": "盘子", "bowl": "碗",
    "can": "罐", "soda": "汽水", "food": "食物", "burger": "汉堡", "pizza": "披萨",
    "hot": "热", "dog": "狗", "coffee": "咖啡", "beer": "啤酒", "wine": "酒",
    "cigarette": "香烟", "ashtray": "烟灰缸", "bin": "箱", "dumpster": "垃圾箱",
    "barrel": "桶", "drum": "桶", "tank": "罐", "crate": "箱", "pallet": "托盘",
    "case": "箱子", "suitcase": "手提箱", "briefcase": "公文包", "backpack": "背包",
    "weapon": "武器", "pistol": "手枪", "shotgun": "霰弹枪", "smg": "冲锋枪",
    "ammo": "弹药", "ammunition": "弹药", "bullet": "子弹", "shell": "弹壳",
    "armor": "护甲", "armour": "护甲", "health": "治疗", "pack": "包",
    "waste": "废料", "radioactive": "放射性", "nuclear": "核", "letter": "信件",
    "document": "文件", "documents": "文件", "paper": "纸", "scrap": "碎片",
    "spaceship": "飞船", "space": "太空", "sub": "潜艇", "chunk": "碎块",
    "part": "零件", "parts": "零件", "piece": "碎片", "fragment": "碎片",
    "sign": "招牌", "billboard": "广告牌", "poster": "海报", "neon": "霓虹",
    "traffic": "交通", "signal": "信号", "cone": "锥桶", "hydrant": "消防栓",
    "bench": "长椅", "seat": "座位", "stool": "凳子", "mattress": "床垫",
    "pillow": "枕头", "blanket": "毯子", "curtain": "窗帘", "carpet": "地毯",
    "rug": "地毯", "tile": "瓷砖", "tiles": "瓷砖", "paint": "油漆",
    "camera": "摄像头", "cctv": "监控", "alarm": "警报", "safe": "保险箱",
    "cash": "现金", "money": "钱", "gold": "金", "safe": "保险箱",
    "computer": "电脑", "monitor": "显示器", "keyboard": "键盘", "phone": "电话",
    "radio": "收音机", "tv": "电视", "television": "电视", "speaker": "扬声器",
    "clock": "钟", "fan": "风扇", "heater": "加热器", "ac": "空调",
    "fridge": "冰箱", "refrigerator": "冰箱", "oven": "烤箱", "stove": "炉子",
    "microwave": "微波炉", "washer": "洗衣机", "dryer": "烘干机",
    "vending": "自动售货", "machine": "机器", "atm": "自动取款机",
    "pump": "泵", "fuel": "燃油", "gas": "汽油", "oil": "油",
    "boat": "船", "dock": "码头", "pier": "码头", "anchor": "锚",
    "plane": "飞机", "jet": "喷气机", "wing": "机翼", "propeller": "螺旋桨",
    "heli": "直升机", "rotor": "旋翼", "skid": "滑橇",
    "vinewood": "好麦坞", "strawberry": "草莓镇", "venice": "威尼斯",
    "beverly": "比佛利", "hollywood": "好莱坞", "chumash": "丘马什",
    "tataviam": "塔塔维阿姆", "perico": "佩里科", "cayo": "卡约",
    "chiliad": "乞力耶德", "paleto": "佩立托", "sandy": "沙滩",
    "shores": "海岸", "senora": "塞诺拉", "harmony": "和谐镇",
    "koreatown": "韩国城", "alamo": "阿拉莫", "monica": "莫尼卡",
    "mesa": "梅萨", "salton": "索尔顿", "grapeseed": "葡萄籽镇",
    "rockford": "罗克福德", "vespucci": "维斯普奇", "davis": "戴维斯",
    "pillbox": "圆顶医院", "burro": "布罗", "puerta": "普埃塔",
    "mirror": "米罗", "seoul": "首尔", "del": "德尔", "perro": "佩罗",
    "los": "洛", "santos": "圣都", "blaine": "布莱恩", "county": "县",
    "degree": "度", "bend": "弯道", "curb": "路缘", "jump": "跳台",
    "slope": "斜坡", "tube": "管道", "wide": "宽", "short": "短",
    "declining": "下坡", "inclining": "上坡", "checkpoint": "检查点",
    "flagpole": "旗杆", "weight": "砝码", "barbell": "杠铃", "kilogram": "千克",
    "chip": "筹码", "chips": "筹码", "plaque": "牌匾", "dollar": "美元",
    "thousand": "千", "pile": "堆", "year": "年", "years": "年",
    "clubs": "梅花", "diamonds": "方块", "hearts": "红心", "spades": "黑桃",
    "race": "比赛", "races": "比赛", "trophy": "奖杯", "shell": "炮弹",
    "titan": "泰坦", "barrier": "路障", "corner": "转角", "tube": "管",
    "furniture": "家具", "mansion": "豪宅", "pillars": "柱列",
    "emissive": "发光", "proxy": "代理", "generic": "通用", "gen": "通用",
    "int": "室内", "ext": "室外", "mod": "改装", "kit": "套件",
    "set": "套", "panel": "面板", "trim": "饰条", "cover": "盖",
    "cap": "盖", "lid": "盖子", "handle": "把手", "knob": "旋钮",
    "switch": "开关", "button": "按钮", "lever": "操纵杆",
    "open": "打开", "closed": "关闭", "broken": "损坏", "old": "旧",
    "dirty": "脏", "clean": "干净", "rust": "锈", "rusty": "生锈",
    "damaged": "损坏", "destroyed": "毁坏", "burnt": "烧焦",
    "white": "白色", "black": "黑色", "red": "红色", "blue": "蓝色",
    "green": "绿色", "yellow": "黄色", "orange": "橙色", "pink": "粉色",
    "brown": "棕色", "grey": "灰色", "gray": "灰色", "gold": "金色",
    "silver": "银色", "chrome": "镀铬",
    "north": "北", "south": "南", "east": "东", "west": "西",
    "upper": "上层", "lower": "下层", "top": "顶部", "bottom": "底部",
    "inner": "内侧", "outer": "外侧", "side": "侧面", "center": "中央",
    "centre": "中央", "middle": "中间", "back": "后部", "rear": "后部",
    "double": "双", "single": "单", "pair": "一对", "extra": "额外",
    "big": "大", "huge": "巨大", "tiny": "微小", "mini": "迷你",
    "long": "长", "tall": "高", "low": "低", "flat": "平",
    "round": "圆", "square": "方", "curve": "弯", "curved": "弯曲",
    "straight": "直", "vertical": "垂直", "horizontal": "水平",
}

GLOSSARY["bin"] = "垃圾桶"
GLOSSARY["shell"] = "外壳"
GLOSSARY["glass"] = "玻璃"
GLOSSARY["crate"] = "板条箱"
GLOSSARY["mirror"] = "镜子"
GLOSSARY["port"] = "港口"

PHRASES = {
    "letter box": "信箱",
    "trash bin": "垃圾桶",
    "park bench": "公园长椅",
    "fire pit": "火坑",
    "fire escape": "消防梯",
    "mirror park": "米罗公园",
    "radioactive waste barrel": "放射性废料桶",
    "body armour": "护甲",
    "body armor": "护甲",
    "health pack": "治疗包",
    "spaceship part": "飞船碎片",
    "letter scrap": "信件碎片",
}

SKIP = {"of", "the", "a", "an", "and", "or", "to", "for", "in", "on", "at", "with"}


def load_dict():
    chinese = {}
    phonetic = {}
    if not DICT.exists():
        return chinese, phonetic
    with DICT.open(encoding="utf-8", errors="replace") as handle:
        for line in handle:
            line = line.rstrip("\r\n")
            if not line or line.startswith("#"):
                continue
            parts = line.split("\t")
            if not parts:
                continue
            word = parts[0].strip().lower()
            if not word:
                continue
            spoken = parts[2].strip() if len(parts) > 2 else ""
            gloss = parts[3].strip() if len(parts) > 3 else ""
            if gloss and word not in chinese:
                chinese[word] = gloss
            if spoken and word not in phonetic:
                phonetic[word] = spoken
    return chinese, phonetic


def has_cjk(text):
    return any("\u4e00" <= ch <= "\u9fff" for ch in text)


def translate_token(token, dictionary):
    key = token.lower()
    if key in GLOSSARY:
        return GLOSSARY[key]
    if key in SKIP:
        return ""
    if key.isdigit():
        return token
    chinese = dictionary.get(key, "")
    if has_cjk(chinese):
        return chinese
    return token


def translate_name(name, dictionary):
    key = name.lower()
    if key in PHRASES:
        return PHRASES[key]
    if key in GLOSSARY:
        return GLOSSARY[key]
    whole = dictionary.get(key, "")
    if has_cjk(whole) and " " not in name:
        return whole
    pieces = []
    for chunk in name.replace("/", " ").split():
        bits = chunk.split("-")
        translated = [translate_token(bit, dictionary) for bit in bits if bit]
        translated = [bit for bit in translated if bit]
        if not translated:
            continue
        joiner = "" if all(has_cjk(bit) or bit.isdigit() for bit in translated) else "-"
        pieces.append(joiner.join(translated) if joiner else "".join(translated))
    text = "".join(pieces)
    return text or name


def unwrap(raw):
    text = raw.strip()
    if len(text) >= 2 and text[0] == "/" and text[-1] == "/":
        text = text[1:-1].strip()
    return text


LETTER = {
    "a": "ei", "b": "bi:", "c": "si:", "d": "di:", "e": "i:",
    "f": "ef", "g": "dʒi:", "h": "eitʃ", "i": "ai", "j": "dʒei",
    "k": "kei", "l": "el", "m": "em", "n": "en", "o": "әu",
    "p": "pi:", "q": "kju:", "r": "ɑ:", "s": "es", "t": "ti:",
    "u": "ju:", "v": "vi:", "w": "dʌblju:", "x": "eks", "y": "wai",
    "z": "zed",
}

DIGIT_WORD = [
    "zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine",
]
ONES = DIGIT_WORD + [
    "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen",
    "seventeen", "eighteen", "nineteen",
]
TENS = [
    "", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety",
]
ROMAN = {
    "ii": 2, "iii": 3, "iv": 4, "vi": 6, "vii": 7, "viii": 8, "ix": 9, "xi": 11, "xii": 12,
}
UNITS = {"mm": "millimetre", "cm": "centimetre", "kg": "kilogram", "km": "kilometre"}

# Names the dictionary does not know how to say. Symbols match ObjectLabel.dict.txt.
SPECIAL = {
    "vinewood": "vainwud",
    "tataviam": "tɑ:tә'vi:әm",
    "chumash": "'tʃu:mæʃ",
    "perico": "pә'ri:kәu",
    "cayo": "'kaiәu",
    "salton": "'sɔ:ltәn",
    "paleto": "pә'li:tәu",
    "koreatown": "kә'riәtaun",
    "fleeca": "'fli:kә",
    "graffiti": "grә'fi:ti",
    "laptop": "'læptɒp",
    "micro": "'maikrәu",
    "submachine": "sʌbmә'ʃi:n",
    "bullpup": "'bulpʌp",
    "cluckin": "'klʌkin",
    "hazmat": "'hæzmæt",
    "lysergic": "lai'sә:dʒik",
    "diethylamide": "dai'eθilәmaid",
    "mugshot": "'mʌgʃɒt",
    "enforcer": "in'fɔ:sә",
    "fierro": "fi'erәu",
    "stilits": "'stilitz",
    "struct": "strʌkt",
    "camhedz": "'kæmhedz",
    "soloff": "'sɒlɒf",
    "lod": "lɒd",
    "veh": "'vi:ikl",
    "vfx": "vi: ef eks",
    "smg": "es em dʒi:",
    "lsd": "el es di:",
    "fmj": "ef em dʒei",
    "atm": "ei ti: em",
    "mk": "mɑ:k",
    "heist": "haist",
    "dlc": "di: el si:",
}


def piece_of(word, phonetic):
    raw = phonetic.get(word, "")
    return unwrap(raw) if raw else ""


def spell_number_words(number):
    if number < 0 or number > 999999:
        return None
    if number < 20:
        return [ONES[number]]
    if number < 100:
        words = [TENS[number // 10]]
        if number % 10:
            words.append(ONES[number % 10])
        return words
    if number < 1000:
        words = [ONES[number // 100], "hundred"]
        if number % 100:
            words.extend(spell_number_words(number % 100))
        return words
    words = spell_number_words(number // 1000) + ["thousand"]
    if number % 1000:
        words.extend(spell_number_words(number % 1000))
    return words


def join_words(words, phonetic):
    spoken = []
    for word in words:
        said = piece_of(word, phonetic) or g2p(word)
        if said:
            spoken.append(said)
    return " ".join(spoken)


def stripped(text):
    return text.replace("'", "").replace(",", "").replace(".", "").replace(" ", "")


def plural_suffix(stem_phon):
    tail = stripped(stem_phon)
    if tail.endswith(("tʃ", "dʒ", "ʃ", "ʒ", "s", "z")):
        return "iz"
    if tail.endswith(("p", "t", "k", "f", "θ")):
        return "s"
    return "z"


def ed_suffix(stem_phon):
    tail = stripped(stem_phon)
    if tail.endswith(("t", "d")):
        return "id"
    if tail.endswith(("p", "k", "f", "s", "θ", "ʃ", "tʃ")):
        return "t"
    return "d"


def stem_of(word, suffix, phonetic):
    body = word[:-len(suffix)]
    if len(body) >= 3 and body in phonetic:
        return piece_of(body, phonetic)
    if suffix in ("ing", "ed") and len(body) >= 3 and body + "e" in phonetic:
        return piece_of(body + "e", phonetic)
    if (
        len(body) >= 4
        and body[-1] == body[-2]
        and body[-1] not in "aeiou"
        and body[:-1] in phonetic
    ):
        return piece_of(body[:-1], phonetic)
    return ""


def inflect(word, phonetic):
    if len(word) >= 5 and word.endswith("ies"):
        stem = word[:-3] + "y"
        said = piece_of(stem, phonetic)
        if said:
            return said + "z"
    if len(word) >= 5 and word.endswith("es"):
        said = stem_of(word, "es", phonetic)
        if said and stripped(said).endswith(("s", "z", "ʃ", "ʒ", "tʃ", "dʒ")):
            return said + "iz"
    if len(word) >= 6 and word.endswith("ing"):
        said = stem_of(word, "ing", phonetic)
        if said:
            return said + "iŋ"
    if len(word) >= 5 and word.endswith("ed"):
        said = stem_of(word, "ed", phonetic)
        if said:
            return said + ed_suffix(said)
    if len(word) >= 4 and word.endswith("s") and not word.endswith("ss"):
        said = stem_of(word, "s", phonetic)
        if said:
            return said + plural_suffix(said)
    return ""


def compound(word, phonetic):
    if len(word) < 6 or not word.isalpha():
        return ""
    size = len(word)
    memo = {size: []}

    def solve(start):
        if start in memo:
            return memo[start]
        best = None
        for length in range(size - start, 2, -1):
            end = start + length
            if end != size and size - end < 3:
                continue
            chunk = word[start:end]
            if chunk not in phonetic:
                continue
            rest = solve(end)
            if rest is None:
                continue
            cand = [unwrap(phonetic[chunk])] + rest
            if best is None or len(cand) < len(best):
                best = cand
            if end == size:
                break
        memo[start] = best
        return best

    found = solve(0)
    if not found or len(found) < 2:
        return ""
    return " ".join(found)


def g2p(word):
    text = word.lower()
    if not text.isalpha():
        return ""
    out = []
    index = 0
    size = len(text)

    def at(offset=0):
        pos = index + offset
        return text[pos] if 0 <= pos < size else ""

    def is_vowel(char):
        return char in "aeiouy"

    def long_vowel(pos):
        if pos + 2 < size and text[pos + 1] not in "aeiou" and text[pos + 2] == "e":
            if pos + 3 == size or (pos + 4 == size and text[-1] == "s"):
                return True
        if (
            pos + 2 < size
            and text[pos + 1] not in "aeiouy"
            and text[pos + 2] in "aeiouy"
            and text[pos + 1] != text[pos + 2]
        ):
            return True
        return False

    def vowel_mark(char, long):
        table = {
            "a": ("ei", "æ"),
            "e": ("i:", "e"),
            "i": ("ai", "i"),
            "o": ("әu", "ɒ"),
            "u": ("ju:", "ʌ"),
            "y": ("ai", "i"),
        }
        pair = table.get(char)
        if not pair:
            return ""
        return pair[0] if long else pair[1]

    while index < size:
        rest = text[index:]
        if rest.startswith("tion"):
            out.append("ʃәn")
            index += 4
            continue
        if rest.startswith("sion"):
            out.append("ʒәn")
            index += 4
            continue
        if rest.startswith("sure"):
            out.append("ʒә")
            index += 4
            continue
        if rest.startswith("ture"):
            out.append("tʃә")
            index += 4
            continue
        four = text[index:index + 4]
        three = text[index:index + 3]
        two = text[index:index + 2]
        if four == "eigh":
            out.append("ei")
            index += 4
            continue
        if four in ("augh", "ough"):
            out.append("ɔ:")
            index += 4
            continue
        if three == "igh":
            out.append("ai")
            index += 3
            continue
        if three == "tch":
            out.append("tʃ")
            index += 3
            continue
        if three == "dge":
            out.append("dʒ")
            index += 3
            continue
        if three in ("air", "are", "ear", "eer", "oor", "our"):
            out.append({"air": "eә", "are": "eә", "ear": "iә", "eer": "iә", "oor": "ɔ:", "our": "auә"}[three])
            index += 3
            continue
        if two == "ar":
            out.append("ɔ:" if index > 0 and text[index - 1] == "w" else "ɑ:")
            index += 2
            continue
        if two in ("er", "ir", "ur"):
            out.append("ә:")
            index += 2
            continue
        if two == "or":
            out.append("ɔ:")
            index += 2
            continue
        teams = {
            "ee": "i:", "ea": "i:", "oa": "әu", "oi": "ɔi", "oy": "ɔi",
            "ai": "ei", "ay": "ei", "au": "ɔ:", "aw": "ɔ:", "ei": "ei", "ey": "ei",
            "ie": "i:", "ui": "u:",
        }
        if two in teams:
            out.append(teams[two])
            index += 2
            continue
        if two == "oo":
            out.append("u" if at(2) == "k" else "u:")
            index += 2
            continue
        if two == "ou":
            out.append("au")
            index += 2
            continue
        if two == "ow":
            out.append("әu" if index + 2 >= size or text[index + 2] in "nel" else "au")
            index += 2
            continue
        if two == "le" and index > 0 and text[index - 1] not in "aeiou" and index + 1 == size - 1:
            out.append("әl")
            index += 2
            continue
        if index == 0 and two in ("kn", "wr", "gn", "ps"):
            out.append({"kn": "n", "wr": "r", "gn": "n", "ps": "s"}[two])
            index += 2
            continue
        if two == "ph":
            out.append("f")
            index += 2
            continue
        if two == "sh":
            out.append("ʃ")
            index += 2
            continue
        if two == "ch":
            out.append("k" if at(2) == "r" else "tʃ")
            index += 2
            continue
        if two == "th":
            out.append("ð" if index == 0 and text in ("the", "this", "that", "them", "then", "there", "these", "those") else "θ")
            index += 2
            continue
        if two == "wh":
            out.append("h" if at(2) == "o" else "w")
            index += 2
            continue
        if two == "qu":
            out.append("kw")
            index += 2
            continue
        if two == "ck":
            out.append("k")
            index += 2
            continue
        if two == "ng":
            out.append("ŋ")
            index += 2
            continue
        if two == "gh":
            if index == 0:
                out.append("g")
            index += 2
            continue
        char = text[index]
        if (
            index + 1 < size
            and char == text[index + 1]
            and char not in "aeiou"
        ):
            index += 1
            continue
        if char == "e" and index == size - 1 and index >= 2 and text[index - 1] not in "aeiou" and text[index - 2] in "aeiou":
            index += 1
            continue
        if char in "aeiouy":
            if char == "y" and index == 0 and at(1) in "aeiou":
                out.append("j")
            else:
                out.append(vowel_mark(char, long_vowel(index)))
            index += 1
            continue
        if char == "c":
            out.append("s" if at(1) in "eiy" else "k")
        elif char == "g":
            out.append("dʒ" if at(1) in "eiy" else "g")
        elif char == "x":
            out.append("ks")
        elif char == "s" and at(1) == "h":
            out.append("ʃ")
            index += 1
        else:
            out.append(CONS.get(char, char))
        index += 1
    spoken = "".join(out)
    return add_stress(text, spoken)


CONS = {
    "b": "b", "d": "d", "f": "f", "h": "h", "j": "dʒ", "k": "k",
    "l": "l", "m": "m", "n": "n", "p": "p", "r": "r", "s": "s",
    "t": "t", "v": "v", "w": "w", "z": "z", "q": "k",
}


def add_stress(word, spoken):
    if not spoken or "'" in spoken or "," in spoken:
        return spoken
    groups = 0
    previous = False
    for char in word:
        vowel = char in "aeiouy"
        if vowel and not previous:
            groups += 1
        previous = vowel
    if word.endswith("e") and len(word) > 2 and word[-2] not in "aeiou":
        groups -= 1
    if groups >= 2:
        return "'" + spoken
    return spoken


def speak_mixed(word, phonetic):
    spoken = []
    index = 0
    while index < len(word):
        char = word[index]
        if char.isdigit():
            end = index + 1
            while end < len(word) and word[end].isdigit():
                end += 1
            number = word[index:end]
            if len(number) > 1 and number.startswith("0"):
                spoken.append(spell_code(number, phonetic))
            else:
                words = spell_number_words(int(number))
                spoken.append(join_words(words, phonetic) if words else spell_code(number, phonetic))
            index = end
            continue
        if char.isalpha():
            end = index + 1
            while end < len(word) and word[end].isalpha():
                end += 1
            chunk = word[index:end]
            if any(item in "aeiouy" for item in chunk) and len(chunk) >= 3:
                spoken.append(phonetic_token(chunk, phonetic))
            else:
                spoken.append(spell_code(chunk, phonetic))
            index = end
            continue
        index += 1
    return " ".join(bit for bit in spoken if bit)


def spell_code(token, phonetic):
    spoken = []
    for char in token:
        if char.isdigit():
            spoken.append(piece_of(DIGIT_WORD[int(char)], phonetic) or LETTER.get(char, char))
        elif char in LETTER:
            spoken.append(LETTER[char])
        elif char == ".":
            said = piece_of("point", phonetic)
            if said:
                spoken.append(said)
    return " ".join(bit for bit in spoken if bit)


def phonetic_token(token, phonetic):
    word = token.lower().strip("'")
    if not word:
        return ""
    if word in SPECIAL:
        return SPECIAL[word]
    said = piece_of(word, phonetic)
    if said:
        return said
    if word.endswith("'s") and len(word) > 3:
        stem = word[:-2]
        said = piece_of(stem, phonetic) or SPECIAL.get(stem, "")
        if said:
            return said + plural_suffix(said)
    if word in ROMAN:
        return join_words(spell_number_words(ROMAN[word]), phonetic)
    if word in UNITS:
        return piece_of(UNITS[word], phonetic) or g2p(UNITS[word])
    unit = ""
    number = word
    for suffix, name in UNITS.items():
        if word.endswith(suffix) and word[:-len(suffix)].isdigit():
            number = word[:-len(suffix)]
            unit = name
            break
    if number.isdigit():
        if len(number) > 1 and number.startswith("0"):
            spoken = spell_code(number, phonetic)
        else:
            words = spell_number_words(int(number))
            spoken = join_words(words, phonetic) if words else spell_code(number, phonetic)
        if unit:
            unit_said = piece_of(unit, phonetic) or g2p(unit)
            if unit_said:
                spoken = (spoken + " " + unit_said).strip()
        return spoken
    if number.count(".") == 1:
        left, right = number.split(".")
        if left.isdigit() and right.isdigit():
            words = spell_number_words(int(left)) or []
            words.append("point")
            words.extend(DIGIT_WORD[int(char)] for char in right)
            return join_words(words, phonetic)
    inflected = inflect(word, phonetic)
    if inflected:
        return inflected
    if word.isalpha() and len(word) >= 6:
        joined = compound(word, phonetic)
        if joined:
            return joined
    if any(char.isdigit() for char in word):
        return speak_mixed(word, phonetic)
    if not any(char in "aeiouy" for char in word):
        return spell_code(word, phonetic)
    if len(word) <= 2:
        return spell_code(word, phonetic)
    return g2p(word)


def name_tokens(name):
    tokens = []
    for chunk in name.lower().replace("/", " ").split():
        for bit in chunk.split("-"):
            bit = bit.strip(".,_()[]")
            if bit:
                tokens.append(bit)
    return tokens


def phonetic_name(name, phonetic):
    spoken = [phonetic_token(token, phonetic) for token in name_tokens(name)]
    spoken = [bit for bit in spoken if bit]
    if not spoken:
        return ""
    return "/" + " ".join(spoken) + "/"


def unique_names():
    names = set()
    with MODELS.open(encoding="utf-8") as handle:
        for line in handle:
            line = line.strip()
            if not line or line.startswith("#") or "=" not in line:
                continue
            right = line.split("=", 1)[1].strip()
            if right:
                names.add(right)
    return sorted(names, key=str.lower)


def main():
    dictionary, phonetic = load_dict()
    names = unique_names()
    lines = [
        "# Item names from ObjectLabel.models.txt. word, pos, phonetic, Chinese.",
        "# Loaded after ObjectLabel.dict.txt. Existing dictionary words are kept.",
    ]
    empty = 0
    for name in names:
        chinese = translate_name(name, dictionary)
        spoken = phonetic_name(name, phonetic)
        if not spoken:
            empty += 1
        lines.append(f"{name.lower()}\tn\t{spoken}\t{chinese}")
    OUT.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"wrote {len(names)} entries to {OUT.name}, empty phonetic {empty}")


if __name__ == "__main__":
    main()
