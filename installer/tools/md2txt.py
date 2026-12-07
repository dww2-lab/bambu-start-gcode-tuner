#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
把 DISCLAIMER.md 转成安装程序内嵌用的纯文本 disclaimer.txt。

保持单一来源：安装器里显示的文本永远由仓库根目录的 DISCLAIMER.md 生成，
不允许两边各写一份。

用法:
    python md2txt.py <DISCLAIMER.md> <disclaimer.txt> [en]
    第三个参数为 en 时使用英文版页眉（用于 DISCLAIMER.en.md）。
"""
import re
import sys
import unicodedata
import pathlib

HEADERS = {
    "zh": (
        "以下为完整免责声明与使用条款（v2.0）。\n"
        "必须滚动至最底部、勾选确认后，才能进行下一步操作。\n"
        "本文件由仓库根目录 DISCLAIMER.md 自动生成，中文版本为唯一准据文本。\n"
    ),
    "en": (
        "Full disclaimer and terms of use (v2.0), English translation.\n"
        "You must scroll to the bottom and check the consent box before continuing.\n"
        "Generated from DISCLAIMER.en.md at the repository root. The Chinese original prevails.\n"
    ),
}

# 分隔线的目标宽度（按半角字符计）。
# 安装器里的文本框大约只有 55~60 个半角字符宽，写 78 会被折成两行，很难看。
RULE_W = 52


def dwidth(s):
    """按终端显示宽度计算（中日韩全角算 2）。"""
    return sum(2 if unicodedata.east_asian_width(c) in ("W", "F") else 1 for c in s)


def strip_inline(s):
    # 图片 ![alt](url) -> alt
    s = re.sub(r"!\[([^\]]*)\]\(([^)]*)\)", r"\1", s)
    # 链接 [text](url) -> text (url)，若 text 与 url 相同则只留 url
    def link(m):
        t, u = m.group(1), m.group(2)
        if not t or t == u:
            return u
        return "%s (%s)" % (t, u)
    s = re.sub(r"\[([^\]]*)\]\(([^)]*)\)", link, s)
    s = s.replace("**", "").replace("__", "")
    s = re.sub(r"`([^`]*)`", r"\1", s)
    return s.rstrip()


def convert(md_text):
    lines = md_text.replace("\r\n", "\n").replace("\r", "\n").split("\n")
    out = []
    i = 0
    n = len(lines)

    while i < n:
        raw = lines[i]
        line = raw.rstrip()
        stripped = line.strip()

        # 空行
        if not stripped:
            if out and out[-1] != "":
                out.append("")
            i += 1
            continue

        # 水平线
        if re.fullmatch(r"-{3,}|\*{3,}|_{3,}", stripped):
            out.append("")
            out.append("─" * RULE_W)
            out.append("")
            i += 1
            continue

        # 表格
        if stripped.startswith("|") and stripped.endswith("|"):
            block = []
            while i < n and lines[i].strip().startswith("|") and lines[i].strip().endswith("|"):
                block.append(lines[i].strip())
                i += 1
            for row in block:
                if re.fullmatch(r"\|[\s:\-|]+\|", row):
                    continue  # 分隔行
                cells = [c.strip() for c in row.strip("|").split("|")]
                out.append("  " + " │ ".join(strip_inline(c) for c in cells))
            out.append("")
            continue

        # 标题
        m = re.match(r"^(#{1,6})\s+(.*)$", stripped)
        if m:
            level = len(m.group(1))
            text = strip_inline(m.group(2)).strip()
            out.append("")
            if level == 1:
                out.append("=" * RULE_W)
                out.append(text)
                out.append("=" * RULE_W)
            elif level == 2:
                out.append(text)
                out.append("-" * min(RULE_W, max(20, dwidth(text))))
            elif level == 3:
                out.append("")
                out.append("【%s】" % text if not text.startswith("English") else text)
                out.append("·" * 40)
            else:
                out.append("")
                out.append("▸ " + text)
            out.append("")
            i += 1
            continue

        # 引用
        if stripped.startswith(">"):
            body = strip_inline(stripped.lstrip(">").strip())
            out.append("    " + body)
            i += 1
            continue

        # 有序列表：保持原样，仅去粗体
        m = re.match(r"^(\s*)(\d+(?:\.\d+)*\.?)\s+(.*)$", line)
        if m:
            indent, num, body = m.group(1), m.group(2), strip_inline(m.group(3))
            out.append("%s%s %s" % (indent, num, body))
            i += 1
            continue

        # 无序列表
        m = re.match(r"^(\s*)[-*+]\s+(.*)$", line)
        if m:
            indent, body = m.group(1), strip_inline(m.group(2))
            out.append("%s• %s" % (indent, body))
            i += 1
            continue

        # 普通段落
        out.append(strip_inline(line))
        i += 1

    # 收尾：压缩连续空行到最多 1 行
    cleaned = []
    for ln in out:
        if ln == "" and cleaned and cleaned[-1] == "":
            continue
        cleaned.append(ln)
    while cleaned and cleaned[0] == "":
        cleaned.pop(0)
    while cleaned and cleaned[-1] == "":
        cleaned.pop()

    header = HEADERS["en"] if len(sys.argv) > 3 and sys.argv[3] == "en" else HEADERS["zh"]
    return header + "\n".join(cleaned) + "\n"


def main():
    if len(sys.argv) not in (3, 4):
        print(__doc__)
        return 2
    src = pathlib.Path(sys.argv[1])
    dst = pathlib.Path(sys.argv[2])
    text = src.read_text(encoding="utf-8")
    result = convert(text)
    dst.write_text(result, encoding="utf-8", newline="\r\n")
    print("wrote %s: %d lines, %d chars" % (dst.name, result.count("\n") + 1, len(result)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
