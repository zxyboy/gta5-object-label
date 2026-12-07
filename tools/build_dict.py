#!/usr/bin/env python3
"""Build ObjectLabel.dict.txt from the MIT-licensed ECDICT word list.

The result is an offline English entry: word, part of speech, phonetic, Chinese.
"""

import csv
import re
import sys
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "ObjectLabel.dict.txt"
SOURCE = "https://raw.githubusercontent.com/skywind3000/ECDICT/master/ecdict.csv"
CACHE = Path("/tmp/ecdict.csv")
WORD = re.compile(r"^[a-z]{2,24}$")
# These show up on objects as whole words, but ECDICT files them as abbreviations.
KEEP_BARE = {
    "atm", "atv", "cctv", "cd", "ceo", "dj", "dvd", "ems", "fbi", "fib",
    "gps", "iaa", "id", "lcd", "led", "pc", "rv", "suv", "swat", "tv",
    "ufo", "usb", "vip",
}
SENSE = re.compile(r"^([a-z]+)\.\s*(.+)$", re.IGNORECASE)
POS = {
    "n": "n",
    "v": "v",
    "a": "adj",
    "j": "adj",
    "adj": "adj",
    "adv": "adv",
    "r": "adv",
    "prep": "prep",
    "conj": "conj",
    "pron": "pron",
    "art": "art",
    "num": "num",
    "int": "int",
    "aux": "aux",
}


def column_pos(raw: str) -> str:
    best = ""
    score = -1
    for part in raw.split("/"):
        name, _, num = part.partition(":")
        name = name.strip().lower()
        try:
            value = int(num) if num else 0
        except ValueError:
            value = 0
        if name and value >= score:
            best, score = name, value
    return POS.get(best, best)


def first_sense(text: str) -> tuple[str, str]:
    text = text.replace("\\n", "\n").replace("\\r", "\n").replace("\r", "\n")
    line = text.split("\n", 1)[0].strip()
    line = re.sub(r"^\[[^\]]+\]\s*", "", line)
    line = re.sub(r"^abbr\.\s*", "", line, flags=re.IGNORECASE)
    match = SENSE.match(line)
    pos = ""
    chinese = line
    if match:
        pos = POS.get(match.group(1).lower(), match.group(1).lower())
        chinese = match.group(2).strip()
    chinese = re.sub(r"^[（(][^）)]*[）)]\s*", "", chinese)
    for sep in ("；", ";", "，", ",", "\\", "（", "("):
        chinese = chinese.split(sep, 1)[0]
    return pos, chinese.strip()[:40]


def phonetic(text: str) -> str:
    text = text.strip()
    if not text or text == ",":
        return ""
    if text[0] not in "/[":
        text = "/" + text.strip("/") + "/"
    return text


def main() -> None:
    if not CACHE.exists() or CACHE.stat().st_size < 1000000:
        print("downloading ECDICT", file=sys.stderr)
        urllib.request.urlretrieve(SOURCE, CACHE)
    kept = 0
    with CACHE.open(encoding="utf-8", newline="") as src, OUT.open("w", encoding="utf-8") as dst:
        dst.write("# Offline English dictionary derived from ECDICT (MIT). word, pos, phonetic, Chinese.\n")
        for row in csv.DictReader(src):
            word = (row.get("word") or "").strip().lower()
            if not WORD.match(word):
                continue
            pos, chinese = first_sense(row.get("translation") or "")
            if not pos:
                pos = column_pos(row.get("pos") or "")
            if not chinese:
                continue
            sound = phonetic(row.get("phonetic") or "")
            if not sound and not pos and word not in KEEP_BARE:
                continue
            dst.write(f"{word}\t{pos}\t{sound}\t{chinese}\n")
            kept += 1
    print(f"entries {kept} -> {OUT} ({OUT.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
