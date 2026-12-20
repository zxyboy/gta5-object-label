from collections import Counter

path = r"C:\Users\nolsw\Documents\gta5-object-label\ObjectLabel.models.txt"
names = set()
with open(path, encoding="utf-8") as handle:
    for line in handle:
        line = line.strip()
        if not line or line.startswith("#") or "=" not in line:
            continue
        right = line.split("=", 1)[1].strip()
        if right:
            names.add(right)
counts = Counter()
for name in names:
    for word in name.replace("-", " ").replace("/", " ").split():
        word = word.strip("'\",.")
        if word:
            counts[word.lower()] += 1
for word, count in counts.most_common(150):
    print(f"{count:5} {word}")
