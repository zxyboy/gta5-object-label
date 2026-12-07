#!/usr/bin/env python3
"""Build ObjectLabel.levels.txt from CEFR-J and the Octanove C1/C2 list.

CEFR-J Wordlist 1.5, Yukio Tono, Tono Laboratory, TUFS.
Octanove Vocabulary Profile 1.0, CC BY-SA 4.0.
"""

import csv
import re
import sys
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "ObjectLabel.levels.txt"
WORD = re.compile(r"^[a-z]{2,24}$")
RANK = {"A1": 1, "A2": 2, "B1": 3, "B2": 4, "C1": 5, "C2": 6}
POS = {
    "noun": "n",
    "n": "n",
    "verb": "v",
    "v": "v",
    "adjective": "adj",
    "adj": "adj",
    "adverb": "adv",
    "adv": "adv",
    "preposition": "prep",
    "prep": "prep",
    "conjunction": "conj",
    "conj": "conj",
    "pronoun": "pron",
    "pron": "pron",
    "determiner": "art",
    "article": "art",
    "number": "num",
    "numeral": "num",
    "interjection": "int",
    "exclamation": "int",
    "auxiliary": "aux",
    "modal": "aux",
}
SOURCES = (
    (
        "https://raw.githubusercontent.com/openlanguageprofiles/olp-en-cefrj/master/cefrj-vocabulary-profile-1.5.csv",
        Path("/tmp/cefrj-vocabulary-profile-1.5.csv"),
    ),
    (
        "https://raw.githubusercontent.com/openlanguageprofiles/olp-en-cefrj/master/octanove-vocabulary-profile-c1c2-1.0.csv",
        Path("/tmp/octanove-vocabulary-profile-c1c2-1.0.csv"),
    ),
)


def variants(headword: str) -> list[str]:
    words = []
    for part in headword.lower().split("/"):
        part = part.strip()
        if WORD.fullmatch(part):
            words.append(part)
    return words


def map_pos(raw: str) -> str:
    return POS.get(raw.strip().lower(), "")


def main() -> None:
    best: dict[tuple[str, str], str] = {}
    for url, cache in SOURCES:
        if not cache.exists() or cache.stat().st_size < 1000:
            print("downloading", url, file=sys.stderr)
            urllib.request.urlretrieve(url, cache)
        with cache.open(encoding="utf-8-sig", newline="") as src:
            for row in csv.DictReader(src):
                level = (row.get("CEFR") or "").strip().upper()
                if level not in RANK:
                    continue
                pos = map_pos(row.get("pos") or "")
                for word in variants(row.get("headword") or ""):
                    key = (word, pos)
                    current = best.get(key)
                    if current is None or RANK[level] < RANK[current]:
                        best[key] = level
    with OUT.open("w", encoding="utf-8") as dst:
        dst.write("# CEFR levels. word, pos, level.\n")
        dst.write("# CEFR-J Wordlist Version 1.5. Compiled by Yukio Tono, Tono Laboratory, TUFS.\n")
        dst.write("# Retrieved from http://www.cefr-j.org/download.html via Open Language Profiles.\n")
        dst.write("# C1 and C2: Octanove Vocabulary Profile 1.0, CC BY-SA 4.0, Octanove Labs.\n")
        for (word, pos), level in sorted(best.items()):
            dst.write(f"{word}\t{pos}\t{level}\n")
    print(f"levels {len(best)} -> {OUT} ({OUT.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
