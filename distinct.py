#!/usr/bin/env python3
"""Deduplicate GTA ObjectLabel mapping files by model ID, keeping the last occurrence."""

from __future__ import annotations

import argparse
from pathlib import Path


def deduplicate_mappings(lines: list[str], case_insensitive: bool = True) -> tuple[list[str], int]:
    entries: list[tuple[str | None, str]] = []
    last_index_by_key: dict[str, int] = {}

    for raw_line in lines:
        stripped = raw_line.strip()
        if not stripped or stripped.startswith("#") or "=" not in raw_line:
            entries.append((None, raw_line))
            continue

        key_part, _ = raw_line.split("=", 1)
        key = key_part.strip()
        lookup_key = key.lower() if case_insensitive else key

        if lookup_key in last_index_by_key:
            # 标记旧位置为已删除，稍后在最后出现的位置保留
            old_idx = last_index_by_key[lookup_key]
            entries[old_idx] = (None, "")

        new_idx = len(entries)
        entries.append((lookup_key, raw_line))
        last_index_by_key[lookup_key] = new_idx

    output_lines: list[str] = []
    removed_count = 0
    had_entry_key: set[str] = set()

    # 统计被覆盖的重复数量
    total_key_lines = sum(1 for k, _ in entries if k is not None)
    unique_key_lines = len(last_index_by_key)
    removed_count = total_key_lines - unique_key_lines

    for key, raw_line in entries:
        if key is None and raw_line == "":
            continue
        if key is not None:
            if key in had_entry_key:
                continue
            had_entry_key.add(key)
        output_lines.append(raw_line)

    return output_lines, removed_count


def main() -> None:
    parser = argparse.ArgumentParser(description="去重 ObjectLabel 映射文件（相同 ID 保留最后一行）")
    parser.add_argument("input_file", type=Path, help="输入文件路径")
    parser.add_argument("-o", "--output", type=Path, help="输出文件路径（默认生成 *.dedup.txt）")
    parser.add_argument("--in-place", action="store_true", help="直接覆盖原文件")
    parser.add_argument("--case-sensitive", action="store_true", help="区分 ID 大小写（默认不区分）")
    args = parser.parse_args()

    content = args.input_file.read_text(encoding="utf-8-sig")
    lines = content.splitlines(keepends=True)

    dedup_lines, removed = deduplicate_mappings(
        lines,
        case_insensitive=not args.case_sensitive,
    )

    output_path = args.input_file if args.in_place else (
        args.output or args.input_file.with_suffix(f".dedup{args.input_file.suffix}")
    )
    output_path.write_text("".join(dedup_lines), encoding="utf-8")

    print(f"完成: {output_path} | 移除重复 ID 行数: {removed}")


if __name__ == "__main__":
    main()