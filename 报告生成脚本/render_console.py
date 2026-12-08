# -*- coding: utf-8 -*-
"""
把程序的真实输出渲染成"控制台窗口"样式的 PNG。

说明：这不是屏幕抓图——沙箱拿不到交互桌面。内容全部是程序 stdout 的原文，
只是用 Windows 控制台的外观（标题栏 + 黑底 + 等宽字体）重排成图片。

为了适配 A4 版面，只截取"【要求 4】"这一段（相同之处 + 四个指标 + 综合判定），
这一点在报告图注里写了"（节选）"。
"""
import os
import sys
import unicodedata

from PIL import Image, ImageDraw, ImageFont

sys.stdout.reconfigure(encoding="utf-8")

DIR = r"C:\Users\LENOVO\Desktop\课题1\C语言1\截图素材"
PAIRS = {"a": "A 组", "b": "B 组", "c": "C 组"}

FONT_CANDIDATES = [
    (r"C:\Windows\Fonts\simsun.ttc", 1),   # NSimSun，等宽，中文占 2 格
    (r"C:\Windows\Fonts\simsun.ttc", 0),
    (r"C:\Windows\Fonts\msyh.ttc", 0),
]

BG = (12, 12, 12)
FG = (204, 204, 204)
TITLE_BG = (240, 240, 240)
TITLE_FG = (32, 32, 32)


def load_font(size):
    for path, idx in FONT_CANDIDATES:
        if not os.path.exists(path):
            continue
        try:
            return ImageFont.truetype(path, size, index=idx)
        except OSError:
            continue
    raise SystemExit("找不到可用的等宽中文字体")


def crop_requirement4(lines):
    """从"【要求 4】"上方的分隔线开始，截到文件末尾。"""
    start = None
    for i, ln in enumerate(lines):
        if "【要求 4】" in ln:
            start = max(0, i - 1)
    if start is None:
        raise SystemExit("输出里没找到【要求 4】")
    out = lines[start:]
    while out and out[-1].strip() == "":
        out.pop()
    return out


def disp_width(s):
    """控制台显示宽度：中日韩全角字符占 2 格，其余占 1 格。"""
    w = 0
    for ch in s:
        w += 2 if unicodedata.east_asian_width(ch) in ("W", "F") else 1
    return w


def render(lines, path):
    size = 20
    font = load_font(size)
    cell = font.getlength("M")
    line_h = int(size * 1.35)

    cols = max(disp_width(x) for x in lines) if lines else 40
    pad_x, pad_y = 12, 10
    title_h = 34
    close = 12

    w = int(pad_x * 2 + cell * cols + 8)
    h = int(title_h + pad_y * 2 + line_h * len(lines) + 8)

    img = Image.new("RGB", (w, h), BG)
    d = ImageDraw.Draw(img)

    # 标题栏
    d.rectangle([0, 0, w, title_h], fill=TITLE_BG)
    d.line([0, title_h, w, title_h], fill=(160, 160, 160), width=1)
    title = "D:\\C\\TextSim\\bin\\Release\\TextSim.exe"
    d.text((12, 8), title, font=load_font(17), fill=TITLE_FG)
    # 关闭按钮
    cx, cy = w - 24, title_h // 2 - close // 2
    d.line([cx, cy, cx + close, cy + close], fill=(90, 90, 90), width=2)
    d.line([cx + close, cy, cx, cy + close], fill=(90, 90, 90), width=2)

    # 正文
    y = title_h + pad_y
    for ln in lines:
        d.text((pad_x, y), ln, font=font, fill=FG)
        y += line_h

    # 右下角光标
    end_cols = disp_width(lines[-1]) if lines else 0
    cur_x = pad_x + cell * end_cols + 4
    cur_y = title_h + pad_y + line_h * (len(lines) - 1)
    d.rectangle([cur_x, cur_y + 4, cur_x + cell * 0.55, cur_y + line_h - 4],
                fill=(160, 160, 160))

    img.save(path, "PNG")
    return w, h, len(lines)


def main():
    for key, label in PAIRS.items():
        with open(os.path.join(DIR, f"{key}.txt"), encoding="utf-8") as fh:
            lines = [ln.rstrip("\n").replace("\t", "    ") for ln in fh]
        block = crop_requirement4(lines)
        out = os.path.join(DIR, f"fig_{key}.png")
        w, h, n = render(block, out)
        print(f"{label}: {n} 行 -> {os.path.basename(out)}  {w}x{h}")


if __name__ == "__main__":
    main()
