# -*- coding: utf-8 -*-
"""生成报告用的图1：程序总体数据流图。"""
import os

from PIL import Image, ImageDraw, ImageFont

OUT = r"C:\Users\LENOVO\Desktop\课题1\C语言1\fig1_flow.png"

CANDIDATES = [
    r"C:\Windows\Fonts\msyh.ttc",
    r"C:\Windows\Fonts\msyhbd.ttc",
    r"C:\Windows\Fonts\simhei.ttf",
    r"C:\Windows\Fonts\simsun.ttc",
]


def pick_font(size):
    for p in CANDIDATES:
        if os.path.exists(p):
            try:
                return ImageFont.truetype(p, size)
            except OSError:
                continue
    raise SystemExit("找不到可用的中文字体")


def main():
    labels = ["读入文件", "分词断句", "归一化", "求交求差", "相似度", "输出结果"]
    notes = ["Doc", "SentList", "Sentence.key", "CmpResult", "4 个指标", "报告"]

    bw, bh, gap = 150, 74, 34
    n = len(labels)
    total = n * bw + (n - 1) * gap
    pad = 26
    W, H = total + pad * 2, 210

    img = Image.new("RGB", (W, H), "white")
    d = ImageDraw.Draw(img)
    f_box = pick_font(26)
    f_note = pick_font(15)

    x0 = pad
    y0 = 42

    for i, lab in enumerate(labels):
        x = x0 + i * (bw + gap)
        fill = (235, 242, 250) if i not in (0, n - 1) else (245, 245, 245)
        d.rounded_rectangle([x, y0, x + bw, y0 + bh], radius=12,
                            outline=(90, 90, 90), width=2, fill=fill)
        tw = d.textlength(lab, font=f_box)
        d.text((x + (bw - tw) / 2, y0 + 12), lab, font=f_box, fill=(20, 20, 20))

        nw = d.textlength(notes[i], font=f_note)
        d.text((x + (bw - nw) / 2, y0 + bh + 8), notes[i], font=f_note, fill=(110, 110, 110))

        if i < n - 1:
            ax = x + bw + 6
            ay = y0 + bh // 2
            d.line([ax, ay, ax + gap - 12, ay], fill=(90, 90, 90), width=2)
            d.polygon([(ax + gap - 13, ay - 5), (ax + gap - 5, ay), (ax + gap - 13, ay + 5)],
                      fill=(90, 90, 90))

    img.save(OUT, "PNG")
    print(f"saved {OUT}  {W}x{H}")


if __name__ == "__main__":
    main()
