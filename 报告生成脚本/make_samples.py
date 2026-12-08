# -*- coding: utf-8 -*-
"""
把抓取到的真实素材整理成程序可用的纯文本样本。

素材来源（均已注明出处）：
  * Project Gutenberg Australia, eBook 0100021 "Nineteen eighty-four"（公版）
  * China Daily, 2026-11-27, "Reporter's log: The past, present and future of
    thrift shame in Europe"（已手工摘录到 samples/chinadaily_secondhand.txt）

本脚本做三件事：
  1) 从抓取缓存里切出 1984 的两段正文，清洗成 ASCII 纯文本并按 78 列折行；
  2) 用这两段真实文本拼出测试用例 h1/h2（拼接抄袭）、i1/i2（完全无关）；
  3) 把原始素材同样写进 samples/ 供自由组合。
"""
import re
import sys

sys.stdout.reconfigure(encoding="utf-8")

WS = r"C:\Users\LENOVO\Desktop\课题1\C语言1"
SAMPLES = WS + r"\TextSim\samples"
DATA = WS + r"\TextSim\data"
SPILL = (r"C:\Users\LENOVO\AppData\Local\Temp\dsh-spill-BZ1Q5s"
         r"\session-5c1083b44460\de0885b1a9d6-web_fetch.txt")

# 常见排版字符统一成 ASCII，避免词内被切断
TRANS = {
    "\u2018": "'", "\u2019": "'", "\u201c": '"', "\u201d": '"',
    "\u2013": "-", "\u2014": "-", "\u2026": "...", "\u00e9": "e",
    "\u00e8": "e", "\u00e0": "a", "\u00fc": "u", "\u00f6": "o",
    "\u00e4": "a", "\u00e7": "c", "\u00a0": " ",
}


def clean(text):
    for k, v in TRANS.items():
        text = text.replace(k, v)
    text = text.replace("[", "").replace("]", "")
    text = re.sub(r"[^\x00-\x7f]", "", text)          # 其余非 ASCII 一律去掉
    text = re.sub(r"[ \t]+", " ", text)
    return text.strip()


def wrap(paragraphs, width=78):
    out = []
    for p in paragraphs:
        words = p.split()
        if not words:
            continue
        lines, cur = [], ""
        for w in words:
            if not cur:
                cur = w
            elif len(cur) + 1 + len(w) <= width:
                cur += " " + w
            else:
                lines.append(cur)
                cur = w
        if cur:
            lines.append(cur)
        out.append("\n".join(lines))
    return "\n\n".join(out) + "\n"


def read_book():
    with open(SPILL, encoding="utf-8") as fh:
        raw = fh.read()
    body = raw[raw.index("Chapter 1"):]
    paras = [clean(p.replace("\n", " "))
             for p in re.split(r"\n\s*\n", body)]
    return [p for p in paras if len(p.split()) > 12]


def take(paras, start, target_words):
    """从 start 段开始往后凑够 target_words 个词。"""
    picked, total = [], 0
    for p in paras[start:]:
        if p.lower().startswith("chapter"):
            break
        picked.append(p)
        total += len(p.split())
        if total >= target_words:
            break
    return picked


def main():
    paras = read_book()
    print(f"抓到 {len(paras)} 个正文段落")

    ch1 = take(paras, 0, 240)           # 第 1 章开头
    ch1_text = wrap(ch1)

    # 找第 5 章附近的一段，作为"同作者不同内容"的对照
    idx = next((i for i, p in enumerate(paras) if p.lower().startswith("chapter 5")), None)
    later = take(paras, idx + 1, 240) if idx else take(paras, 40, 240)
    later_text = wrap(later)

    with open(SAMPLES + r"\gutenberg_1984_ch1.txt", "w", encoding="utf-8") as fh:
        fh.write(ch1_text)
    with open(SAMPLES + r"\gutenberg_1984_later.txt", "w", encoding="utf-8") as fh:
        fh.write(later_text)

    # 新闻素材：清洗 + 折行
    with open(SAMPLES + r"\chinadaily_secondhand.txt", encoding="utf-8") as fh:
        news_paras = [clean(p.replace("\n", " "))
                      for p in re.split(r"\n\s*\n", fh.read())]
    news_paras = [p for p in news_paras if p]
    news_text = wrap(news_paras)
    with open(SAMPLES + r"\chinadaily_secondhand.txt", "w", encoding="utf-8") as fh:
        fh.write(news_text)

    # ---------------- 测试用例 ----------------
    # h1 = 1984 原文；h2 = 前半照抄 + 中间插入新闻一段 + 末尾照抄
    h1_paras = [p for p in re.split(r"\n\s*\n", ch1_text) if p.strip()]
    h2_paras = h1_paras[:2] + [news_paras[1]] + h1_paras[3:]
    with open(DATA + r"\h1.txt", "w", encoding="utf-8") as fh:
        fh.write(ch1_text)
    with open(DATA + r"\h2.txt", "w", encoding="utf-8") as fh:
        fh.write(wrap(h2_paras))

    # i1 = 1984 另一段；i2 = 新闻（完全无关）
    with open(DATA + r"\i1.txt", "w", encoding="utf-8") as fh:
        fh.write(later_text)
    with open(DATA + r"\i2.txt", "w", encoding="utf-8") as fh:
        fh.write(news_text)

    for name, path in [
        ("samples/1984_ch1", SAMPLES + r"\gutenberg_1984_ch1.txt"),
        ("samples/1984_later", SAMPLES + r"\gutenberg_1984_later.txt"),
        ("samples/chinadaily", SAMPLES + r"\chinadaily_secondhand.txt"),
        ("data/h1", DATA + r"\h1.txt"),
        ("data/h2", DATA + r"\h2.txt"),
        ("data/i1", DATA + r"\i1.txt"),
        ("data/i2", DATA + r"\i2.txt"),
    ]:
        with open(path, encoding="utf-8") as fh:
            t = fh.read()
        print(f"{name:22s} {len(t.split()):4d} 词  {len(t.splitlines()):3d} 行")


if __name__ == "__main__":
    main()
