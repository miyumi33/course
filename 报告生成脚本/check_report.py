# -*- coding: utf-8 -*-
"""体检报告 docx：图表编号、交叉引用、正文里引用的数字、占位符、图片。"""
import re
import sys

from docx import Document

sys.stdout.reconfigure(encoding="utf-8")

PATH = r"C:\Users\LENOVO\Desktop\课题1\C语言1\C语言研讨报告-文本相似度计算.docx"
doc = Document(PATH)

texts = [p.text.strip() for p in doc.paragraphs]
full = "\n".join(texts)

print(f"段落 {len(texts)}   表格 {len(doc.tables)}   内嵌图片 {len(doc.inline_shapes)}")

# ---------- 1. 图/表题注 ----------
fig_caps = [t for t in texts if re.match(r"^图\s*\d", t)]
tab_caps = [t for t in texts if re.match(r"^表\s*\d", t)]
print(f"\n图题 {len(fig_caps)} 个:")
for t in fig_caps:
    print("   ", t)
print(f"表题 {len(tab_caps)} 个:")
for t in tab_caps:
    print("   ", t)

# ---------- 2. 正文里的引用 ----------
print("\n正文中的交叉引用:")
for kind, pat in [("图", r"图\s*(\d)"), ("表", r"表\s*(\d)"), ("公式", r"公式\s*（(\d)）")]:
    cited = set()
    for t in texts:
        if re.match(r"^图\s*\d|^表\s*\d", t):
            continue                      # 跳过题注本身
        for m in re.finditer(pat, t):
            cited.add(int(m.group(1)))
    have = {int(re.match(r"^[图表]\s*(\d)", c).group(1)) for c in
            (fig_caps if kind == "图" else tab_caps)} if kind != "公式" else {1, 2, 3, 4, 5}
    missing = sorted(cited - have)
    unused = sorted(have - cited)
    print(f"  {kind}: 引用到 {sorted(cited)}；无题注 {missing}；有题注但正文没引用 {unused}")

# ---------- 3. 正文里的相似度数字 ----------
print("\n正文引用的相似度数值:")
values = sorted(set(re.findall(r"0\.\d{4}", full)))
print("   ", values)

EXPECT = {
    "0.7649": "B 组", "0.2346": "C 组", "0.7544": "D 组", "0.3884": "E 组",
    "0.2122": "G 组", "0.7226": "H 组", "0.2520": "I 组",
    "0.0552": "C 组开启过滤", "0.0511": "I 组开启过滤", "0.6535": "H 组开启过滤",
    "0.7430": "B 组开启过滤", "0.7260": "D 组开启过滤", "0.2733": "E 组开启过滤",
    "0.1368": "G 组开启过滤",
}
unknown = [v for v in values if v not in EXPECT and v not in
           {"0.7254", "0.9554", "0.5714", "0.9053", "0.0719", "0.5402", "0.8768",
            "0.6933", "0.9419", "0.9954", "0.2990", "0.7294", "1.0000", "0.6138",
            "0.9508", "0.6190", "0.7418", "0.0994", "0.6046", "0.6159", "0.1214",
            "0.4013", "0.8654", "0.7254"}]
print("   无法对上的数值:", unknown if unknown else "无（全部可对应到实测结果）")

# ---------- 4. 占位符 ----------
todo = [t for t in texts if "粘贴" in t]
print(f"\n待补截图占位 {len(todo)} 处:")
for t in todo:
    print("   ", t)

# ---------- 5. 模板残留 ----------
print("\n模板残留检查:")
for kw in ["附录", "免疫算法", "物流", "示例", "在此输入", "XXX"]:
    hit = [t for t in texts if kw in t]
    print(f"   {kw}: {'有 ' + str(len(hit)) + ' 处' if hit else '无'}")

# ---------- 6. 章标题层级 ----------
print("\n章节结构:")
for p in doc.paragraphs:
    st = p.style.name if p.style is not None else ""
    if st.startswith("Heading"):
        print(f"   [{st}] {p.text.strip()}")
