from pathlib import Path
import re
import sys


def extract_unique_phrases_sorted(input_path: str | Path) -> list[str]:
    text = Path(input_path).read_text(encoding="utf-8-sig")
    seen: set[str] = set()
    phrases: list[str] = []

    for line in text.splitlines():
        stripped = line.strip()
        # 跳过空行、# / ## 注释行、没有等号的行
        if not stripped or stripped.startswith("#") or "=" not in stripped:
            continue

        _, value = stripped.split("=", 1)
        # 去掉行尾注释（如不需要可删掉）
        value = value.split("#", 1)[0].strip()
        # 合并多余空白并转小写
        phrase = re.sub(r"\s+", " ", value).lower()

        if phrase and phrase not in seen:
            seen.add(phrase)
            phrases.append(phrase)

    # 按字母顺序排序（已全小写，等价于不区分大小写排序）
    phrases.sort()
    return phrases


def write_phrases_to_file(input_path: str | Path, output_path: str | Path) -> int:
    phrases = extract_unique_phrases_sorted(input_path)
    out = Path(output_path)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(phrases) + ("\n" if phrases else ""), encoding="utf-8")
    return len(phrases)

if __name__ == "__main__":
    input_file = sys.argv[1] if len(sys.argv) > 1 else "ObjectLabel.models.txt"
    output_file = sys.argv[2] if len(sys.argv) > 2 else "distinct_items.txt"

    count = write_phrases_to_file(input_file, output_file)
    print(f"已写入 {count} 条去重并排序后的内容到 {output_file}")
