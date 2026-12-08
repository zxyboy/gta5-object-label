
import re
from spellchecker import SpellChecker

# 英文拼写检查器
spell = SpellChecker()

# 原文件和输出文件
input_file = "ObjectLabel.models.txt"
output_file = "error_lines.txt"

# 自定义忽略词（根据需要添加）
ignore_words = {
    "stnt",
    "dwsh",
    "dwlong",
}

# 读取文件并提取
result = []

with open(input_file, "r", encoding="utf-8-sig") as f:
    for line in f:
        if "=" not in line:
            continue

        # 只检查等号右边
        right_text = line.split("=", 1)[1]

        # 提取英文单词
        words = re.findall(r"[a-zA-Z]+", right_text)

        # 检查是否存在拼写错误
        errors = [
            word for word in words
            if word.lower() not in ignore_words
            and word.lower() in spell.unknown([word.lower()])
        ]

        if errors:
            result.append(line)

# 写入新文件
with open(output_file, "w", encoding="utf-8") as f:
    f.writelines(result)

print(f"提取完成！共找到 {len(result)} 行疑似拼写错误。")
print(f"结果保存到：{output_file}")
