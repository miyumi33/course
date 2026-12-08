# -*- coding: utf-8 -*-
"""
根据《C语言研讨报告模板（钱院）》生成研讨报告正文。

策略：直接打开模板 docx（保留封面、三级标题与页面设置），
把正文插入到各标题与其下一个标题之间，最后删掉模板自带的
"附录：具体格式"示例段，换上真实参考文献。
"""
import re
import sys

from docx import Document
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_TAB_ALIGNMENT
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Cm, Pt, RGBColor

sys.stdout.reconfigure(encoding="utf-8")

WS = r"C:\Users\LENOVO\Desktop\课题1\C语言1"
TEMPLATE = WS + r"\模板.docx"
OUT = WS + r"\C语言研讨报告-文本相似度计算.docx"
SRC = WS + r"\TextSim"
FIG1 = WS + r"\报告生成脚本\fig1_flow.png"

SHOT_DIR = WS + r"\截图素材"
SHOT_A = SHOT_DIR + r"\fig_a.png"
SHOT_B = SHOT_DIR + r"\fig_b.png"
SHOT_C = SHOT_DIR + r"\fig_c.png"

TEXT_WIDTH_CM = 14.66
BODY_CN = "宋体"
BODY_EN = "Times New Roman"
CODE_EN = "Consolas"

doc = Document(TEMPLATE)


# ======================================================================
# 排版工具
# ======================================================================
def set_run(run, size=12, cn=BODY_CN, en=BODY_EN, bold=False, italic=False,
            color=None):
    run.font.size = Pt(size)
    run.font.bold = bold
    run.font.italic = italic
    rpr = run._element.get_or_add_rPr()
    rfonts = rpr.find(qn("w:rFonts"))
    if rfonts is None:
        rfonts = OxmlElement("w:rFonts")
        rpr.append(rfonts)
    rfonts.set(qn("w:ascii"), en)
    rfonts.set(qn("w:hAnsi"), en)
    rfonts.set(qn("w:eastAsia"), cn)
    if color is not None:
        run.font.color.rgb = color
    return run


def shade(paragraph, fill):
    ppr = paragraph._p.get_or_add_pPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), fill)
    ppr.append(shd)


def no_snap(paragraph):
    """关掉“对齐到网格”。

    模板的 sectPr 里有 docGrid(linePitch=312)，段落默认会吸附到 15.6pt 的
    行网格上，1.5 倍行距因此被撑成约 2 倍。正文段必须显式关闭，
    否则整篇会被拉长近一半。元素顺序上 snapToGrid 必须排在 spacing 前面。
    """
    ppr = paragraph._p.get_or_add_pPr()
    if ppr.find(qn("w:snapToGrid")) is None:
        el = OxmlElement("w:snapToGrid")
        el.set(qn("w:val"), "0")
        spacing = ppr.find(qn("w:spacing"))
        if spacing is not None:
            spacing.addprevious(el)
        else:
            ppr.append(el)


def add_body(anchor, text, indent=True):
    p = anchor.insert_paragraph_before()
    pf = p.paragraph_format
    pf.line_spacing = 1.5
    pf.first_line_indent = Pt(24) if indent else Pt(0)
    pf.space_before = Pt(0)
    pf.space_after = Pt(0)
    p.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
    set_run(p.add_run(text))
    return p


def add_subhead(anchor, text):
    p = anchor.insert_paragraph_before()
    pf = p.paragraph_format
    pf.line_spacing = 1.5
    pf.first_line_indent = Pt(0)
    pf.space_before = Pt(10)
    pf.space_after = Pt(2)
    pf.keep_with_next = True
    p.alignment = WD_ALIGN_PARAGRAPH.LEFT
    set_run(p.add_run(text), bold=True)
    return p


def add_note(anchor, text):
    """缩进一档的要点段(题目要求、改进建议等)。"""
    p = anchor.insert_paragraph_before()
    pf = p.paragraph_format
    pf.line_spacing = 1.5
    pf.left_indent = Pt(24)
    pf.first_line_indent = Pt(0)
    pf.space_before = Pt(0)
    pf.space_after = Pt(0)
    p.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
    set_run(p.add_run(text))
    return p


def add_code(anchor, code):
    p = anchor.insert_paragraph_before()
    pf = p.paragraph_format
    pf.line_spacing = 1.0
    pf.left_indent = Cm(0.3)
    pf.right_indent = Cm(0.3)
    pf.first_line_indent = Pt(0)
    pf.space_before = Pt(4)
    pf.space_after = Pt(4)
    p.alignment = WD_ALIGN_PARAGRAPH.LEFT
    shade(p, "F5F5F5")

    lines = code.rstrip("\n").split("\n")
    for i, line in enumerate(lines):
        run = p.add_run(line)
        set_run(run, size=8.5, cn=BODY_CN, en=CODE_EN)
        if i != len(lines) - 1:
            run.add_break()
    return p


def add_caption(anchor, text, before=4, after=8):
    p = anchor.insert_paragraph_before()
    pf = p.paragraph_format
    pf.line_spacing = 1.0
    pf.first_line_indent = Pt(0)
    pf.space_before = Pt(before)
    pf.space_after = Pt(after)
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    set_run(p.add_run(text), size=10.5, bold=True)
    return p


def add_todo(anchor, text):
    p = anchor.insert_paragraph_before()
    pf = p.paragraph_format
    pf.line_spacing = 1.5
    pf.first_line_indent = Pt(0)
    pf.space_before = Pt(6)
    pf.space_after = Pt(2)
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    shade(p, "FFF2E0")
    set_run(p.add_run(text), size=10.5, color=RGBColor(0xB0, 0x5A, 0x00))
    return p


MARKUP = re.compile(r"\*(.+?)\*|~(.+?)~|\^(.+?)\^")


def parse_markup(paragraph, text):
    pos = 0
    for m in MARKUP.finditer(text):
        if m.start() > pos:
            set_run(paragraph.add_run(text[pos:m.start()]))
        if m.group(1) is not None:
            set_run(paragraph.add_run(m.group(1)), italic=True)
        elif m.group(2) is not None:
            run = paragraph.add_run(m.group(2))
            set_run(run)
            run.font.subscript = True
        else:
            run = paragraph.add_run(m.group(3))
            set_run(run)
            run.font.superscript = True
        pos = m.end()
    if pos < len(text):
        set_run(paragraph.add_run(text[pos:]))


def add_formula(anchor, expr, num):
    p = anchor.insert_paragraph_before()
    pf = p.paragraph_format
    pf.line_spacing = 1.5
    pf.first_line_indent = Pt(0)
    pf.space_before = Pt(4)
    pf.space_after = Pt(4)
    pf.tab_stops.add_tab_stop(Cm(7.33), WD_TAB_ALIGNMENT.CENTER)
    pf.tab_stops.add_tab_stop(Cm(TEXT_WIDTH_CM), WD_TAB_ALIGNMENT.RIGHT)
    p.add_run("\t")
    parse_markup(p, expr)
    p.add_run("\t" + num)
    return p


def set_table_borders(table):
    """模板由 .doc 转换而来，没有 Table Grid 样式，直接写边框。"""
    tbl_pr = table._tbl.tblPr
    borders = OxmlElement("w:tblBorders")
    for edge in ("top", "left", "bottom", "right", "insideH", "insideV"):
        el = OxmlElement(f"w:{edge}")
        el.set(qn("w:val"), "single")
        el.set(qn("w:sz"), "4")
        el.set(qn("w:space"), "0")
        el.set(qn("w:color"), "000000")
        borders.append(el)
    tbl_pr.append(borders)


def add_table(anchor, data, widths, caption, left_cols=(), size=10.5):
    # 表题在上（中文论文惯例），且必须和表格同页
    cap = add_caption(anchor, caption, before=8, after=2)
    cap.paragraph_format.keep_with_next = True

    rows, cols = len(data), len(data[0])
    table = doc.add_table(rows=rows, cols=cols)
    set_table_borders(table)
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    table.autofit = False

    for ri, row in enumerate(data):
        for ci, text in enumerate(row):
            cell = table.cell(ri, ci)
            cell.width = Cm(widths[ci])
            p = cell.paragraphs[0]
            pf = p.paragraph_format
            pf.line_spacing = 1.15
            pf.space_before = Pt(2)
            pf.space_after = Pt(2)
            p.alignment = (WD_ALIGN_PARAGRAPH.LEFT if ci in left_cols
                           else WD_ALIGN_PARAGRAPH.CENTER)
            set_run(p.add_run(str(text)), size=size, bold=(ri == 0))

    for ci, w in enumerate(widths):
        table.columns[ci].width = Cm(w)

    # 整张表不跨页断开
    for ri, row in enumerate(table.rows):
        tr_pr = row._tr.get_or_add_trPr()
        tr_pr.append(OxmlElement("w:cantSplit"))
        if ri < rows - 1:
            for cell in row.cells:
                for p in cell.paragraphs:
                    p.paragraph_format.keep_with_next = True

    anchor._p.addprevious(table._tbl)
    return table


def add_figure(anchor, path, width_cm, caption):
    p = anchor.insert_paragraph_before()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(8)
    p.paragraph_format.first_line_indent = Pt(0)
    p.add_run().add_picture(path, width=Cm(width_cm))
    add_caption(anchor, caption, before=2, after=10)


# ======================================================================
# 从源码抽取真实代码，保证报告与工程一致
# ======================================================================
def extract_func(filename, name):
    with open(f"{SRC}\\{filename}", encoding="utf-8") as fh:
        lines = fh.read().split("\n")

    pattern = re.compile(r"^[A-Za-z_][\w \t\*]*\b" + re.escape(name) + r"\s*\(")
    start = next((i for i, ln in enumerate(lines) if pattern.match(ln)), None)
    if start is None:
        raise SystemExit(f"没找到函数 {name} @ {filename}")

    depth, seen = 0, False
    for j in range(start, len(lines)):
        depth += lines[j].count("{") - lines[j].count("}")
        if "{" in lines[j]:
            seen = True
        if seen and depth == 0:
            return "\n".join(lines[start:j + 1])
    raise SystemExit(f"函数 {name} 括号不配平")


def extract_struct(filename, name):
    with open(f"{SRC}\\{filename}", encoding="utf-8") as fh:
        lines = fh.read().split("\n")
    for i, ln in enumerate(lines):
        if ln.strip() == "typedef struct {":
            for j in range(i, min(i + 14, len(lines))):
                if lines[j].startswith("} " + name + ";"):
                    return "\n".join(lines[i:j + 1])
    raise SystemExit(f"没找到结构体 {name}")


# ======================================================================
# 定位模板锚点
# ======================================================================
def find_para(prefix):
    for p in doc.paragraphs:
        if p.text.strip().startswith(prefix):
            return p
    raise SystemExit(f"找不到段落: {prefix}")


a_1 = find_para("1. 任务要求")
a_12 = find_para("1.2 题目要求")
a_2 = find_para("2. 程序设计")
a_22 = find_para("2.2 算法描述")
a_23 = find_para("2.3 程序源码")
a_24 = find_para("2.4 运行结果")
a_3 = find_para("3. 课程的学习体会与建议")
a_32 = find_para("3.2 有关课程的学习体会")
a_33 = find_para("3.3 有关课程的意见和建议")
a_ref = find_para("参考文献：")


def clean_heading(prefix, new_text):
    """去掉模板标题里红色的说明文字（如“不要只贴图”），只保留编号与标题。"""
    for p in doc.paragraphs:
        if p.text.strip().startswith(prefix):
            size = Pt(14)
            if p.runs and p.runs[0].font.size:
                size = p.runs[0].font.size
            for r in list(p.runs):
                r._element.getparent().remove(r._element)
            run = p.add_run(new_text)
            set_run(run, size=size.pt)
            run.font.bold = None          # 加粗继承自标题样式
            return p
    return None


clean_heading("2.3 程序源码", "2.3 程序源码")
clean_heading("2.4 运行结果", "2.4 运行结果")
a_ref.paragraph_format.keep_with_next = True

# 清掉标题之间的空占位段（只在 1. 任务要求 ~ 参考文献 之间）
paras = list(doc.paragraphs)
elements = [p._p for p in paras]
i1, i2 = elements.index(a_1._p), elements.index(a_ref._p)
for p in paras[i1:i2]:
    if p.text.strip() == "" and p.style.name == "Normal":
        p._p.getparent().remove(p._p)

# 删掉"参考文献："之后的全部内容（模板的附录示例 + 示例文献）
body = doc.element.body
started = False
for child in list(body):
    if child is a_ref._p:
        started = True
        continue
    if started and child.tag != qn("w:sectPr"):
        body.remove(child)


# ======================================================================
# 1.1 题目描述
# ======================================================================
add_body(a_12, "“判断两篇文章有多像”看起来是个简单的问题，但要让计算机给出一个可重复的数字，"
               "必须先把“相似”翻译成可以计算的东西。本课题要求用 C 语言写一个控制台程序，读入两篇英文文章，"
               "完成四项工作：统计每篇文章的行数与单词数；找出两篇文章中重复出现的句子；比较两篇文章的不同之处；"
               "比较两篇文章的相同之处并计算一个相似度。")
add_body(a_12, "这是文本挖掘中的一个基础问题。论文查重、作业查重、新闻去重、搜索结果的近似网页合并，"
               "本质上都是同一个计算：把文章切成若干片段，把片段当成集合的元素，用集合的重合程度衡量两篇文章的接近程度。"
               "工业界的查重系统与本课题的区别主要在于切分的粒度和规模，核心思路是一致的。")
add_body(a_12, "题目给出的四条要求并不是四个孤立的功能，而是一条从粗到细的线索：要求 1 只看文章规模，"
               "要求 2 看句子的完全重合，要求 3 看差异，要求 4 把前面得到的信息加权成一个 0～100% 的数值。"
               "把这条线索实现出来，也就完整地走了一遍“数据表示—集合运算—度量设计”的过程。")

# ======================================================================
# 1.2 题目要求
# ======================================================================
for item in [
    "（1）统计一篇英文文章中的单词的个数与行数；",
    "（2）分析比较一下两篇英文文章的重复的句子；",
    "（3）比较一下两篇英文文章的不同之处；",
    "（4）比较一下两篇英文文章的相同之处，计算一下这两篇文章的相似度。",
]:
    add_note(a_2, item)

add_body(a_2, "以上是题目给出的四条要求。除此之外，本人另加了三项实现要求，用来保证程序不只是“能跑”：")
for item in [
    "（1）交互友好：提供菜单式界面，输入非法时不崩溃、可重新输入；同时支持命令行参数 "
    "TextSim a1.txt a2.txt 直接跑完退出，便于演示和批量比较。",
    "（2）工程化组织：源码按功能拆分为 8 个 .c 文件与 2 个头文件，在 Code::Blocks 下用 gcc 编译，"
    "编译选项为 -std=c17 -Wall -Wextra，要求零警告。",
    "（3）可验证：准备三组已知答案的测试数据（完全相同、改写、主题无关），用预期结果检验程序的正确性，"
    "而不是用程序的输出反过来“解释”正确性。",
]:
    add_note(a_2, item)

# ======================================================================
# 2.1 设计思路
# ======================================================================
add_subhead(a_22, "2.1.1 总体流程")

add_body(a_22, "程序的处理流程如图 1 所示。整个过程是单向的：先“读”，再“拆”，然后“比”，最后“报”。"
               "这样划分的好处是任何一个环节都可以单独验证——若只关心分词是否正确，"
               "写一个十行的文本单独跑统计功能即可，不必等整条链路都打通。")

add_figure(a_22, FIG1, 14.2, "图1  程序总体数据流")

add_body(a_22, "三个阶段各自的产出是：读入阶段把磁盘上的字节变成行数组（Doc）；预处理阶段把行数组拆成句子对象"
               "（SentList）和词表（Vocab），并为每个句子准备一个归一化串（key）；"
               "比较阶段只认归一化串和词表，用排序归并得到交集与差集，再由四个指标合成相似度。")

add_body(a_22, "值得注意的是，要求 2、3、4 表面上要做三件事，实际共用同一个引擎：把句子当成集合元素，"
               "求一次交集就得到“重复的句子”，求一次差集就得到“不同之处”，交集的规模直接用于计算句子相似度。"
               "这样写出来的代码比分别实现三遍短得多，也不会出现三处逻辑各自演化、互相对不上的问题。")

add_subhead(a_22, "2.1.2 模块划分")

add_body(a_22, "模块按数据形态划分：一段文本从“字符流”到“句子对象”再到“可比较的集合”，每一步由一个文件负责，"
               "具体见表 1。")

add_table(a_22, [
    ["文件", "主要职责", "对应要求"],
    ["fileio.c", "整文件读入、跳过 BOM、处理 CRLF、释放内存", "—"],
    ["textstat.c", "分词、建立词表、统计行数/字符数/单词数/句子数", "要求 1"],
    ["sentence.c", "断句、归一化、跨行句子拼接", "要求 2、3、4"],
    ["compare.c", "排序归并，求交集与差集", "要求 2、3"],
    ["similarity.c", "四个相似度指标与加权综合", "要求 4"],
    ["stopword.c", "停用词表与查找（可选的词级过滤）", "要求 4"],
    ["report.c", "四个功能的格式化输出", "要求 1～4"],
    ["ui.c", "中文显示宽度对齐、进度条、输入校验", "—"],
    ["main.c", "入口、装配、菜单调度", "—"],
], [2.6, 8.4, 3.0], "表1  模块划分与职责", left_cols=(1,))

add_body(a_22, "有几个分工不那么显然。fileio.c 只负责“把文件变成行数组”，不做任何文本分析，"
               "将来若改成从管道读入，只需改这一个文件。sentence.c 同时承担断句和归一化，"
               "是因为这两件事共享同一个“哪些字符有意义”的判断。ui.c 单独抽出来，"
               "是因为中文在控制台里是双宽字符，用 printf(\"%-20s\") 对齐会错位，必须自己计算显示宽度；"
               "这个细节与题目本身无关，单独放一个文件才不会污染主逻辑。")

add_subhead(a_22, "2.1.3 数据结构")

add_body(a_22, "三个带有设计意味的核心结构如下（省略了与之无关的字段）。")

add_code(a_22, "\n\n".join([
    extract_struct("common.h", "Doc"),
    extract_struct("common.h", "Sentence"),
    extract_struct("common.h", "KeyRef"),
]))

add_body(a_22, "Doc 把整篇文章放进一块连续内存，lines 只是指向每一行行首的指针数组。"
               "读入时把每个换行符改写成字符 '\\0'，于是每一行天然就是一个 C 字符串，"
               "既不必为每行单独 malloc，释放时也只要两次 free。"
               "相比“逐行 fgets + 每行 malloc”，这种做法少了大量内存分配，也不会出现读到一半内存不足的中间状态。")
add_body(a_22, "Sentence 同时保存 raw 和 key：raw 是原句，用于屏幕显示；key 是归一化之后的串，只用于比较。"
               "把“给人看”和“给机器比”分开，是后面所有比较逻辑能写得简单的前提。"
               "若直接用原句比较，“Hello, world!” 与 “hello world” 会被判成两句毫不相干的话。")
add_body(a_22, "KeyRef 只有两个字段：一个指向归一化串的指针，一个原下标。排序时移动的是这两个字段，"
               "原句和行号留在 SentList 里不动，排完序仍可通过 idx 找回原句和行号。"
               "这一点很重要——否则打印“第几句”就得再维护一份映射，排序一次就得同步一次。")

add_subhead(a_22, "2.1.4 三个关键的设计决策")

add_body(a_22, "（1）用“排序 + 归并”而不是双重循环求交集。最直接的做法是两层循环逐对比较，复杂度 O(n·m)，"
               "两篇各 500 句时就是 25 万次 strcmp。改成两边各自 qsort 排序后用两个游标归并一次，"
               "复杂度降为 O(n log n + m)，且一次扫描同时得到交集、A 独有、B 独有三份结果。"
               "实测中后者的代码并不比前者长，但规模上去之后差距明显。")
add_body(a_22, "（2）用归一化串代替原句比较。原文比较过于严格：大小写、标点、多余空格的差异都会让本应相同的两句"
               "变成两句不同的话。归一化把这三类差异抹平，只保留“词序列”这一层信息，"
               "本质上是一种最朴素的特征提取——把句子映射到“它的词序列”这个特征空间里再比较。")
add_body(a_22, "（3）全部使用动态内存。文章长度事先未知，固定大小的数组要么浪费要么越界。"
               "所有容器都遵循同一个模式：初始为空，需要时翻倍扩容，程序结束时统一释放。"
               "代价是要自己管内存，好处是 1 KB 的文章和 1 MB 的文章共用同一份代码。")

# ======================================================================
# 2.2 算法描述
# ======================================================================
add_subhead(a_23, "2.2.1 分词")

add_body(a_23, "分词规则一共四条：")
for item in [
    "（1）一个单词是最长的一段连续字母；",
    "（2）单词内部的单引号和连字符不切断，don't、well-known 各算一个词；",
    "（3）大小写不敏感，统一转成小写后再统计；",
    "（4）纯数字串不算英文单词。",
]:
    add_note(a_23, item)
add_body(a_23, "第（2）条和第（4）条是为了让统计结果符合直觉。若按“字母之外都是分隔符”来切，"
               "don't 会变成 don 和 t 两个词，1960s 会被当成一个英文单词，统计出的词表就与人对不上。")
add_body(a_23, "实现上是一个简单的状态机：扫描到字母即进入“词内”状态，继续接收字母以及“前后都是字母的撇号或连字符”；"
               "遇到其他字符则退出“词内”状态，把攒下的串作为一个单词返回。")

add_code(a_23, """i = 0
while 未到行尾:
    跳过所有非字母字符
    若已到行尾: 结束本行
    n = 0
    while 当前字符是字母, 或 (是 ' 或 - 且前后都是字母):
        buf[n++] = tolower(当前字符)
        i++
    输出 buf[0..n) 作为一个单词""")

add_subhead(a_23, "2.2.2 断句与跨行拼接")

add_body(a_23, "断句比想象中难。英文里句号“.”的用途不止“句子结束”一种：它可以是小数点（3.14）、"
               "可以是缩写（Mr. / Dr. / U.S.）、也可以构成省略号。本程序采用三条启发式规则：")
for item in [
    "（1）句末符后面必须是空白、引号或行尾，否则不算句末——由此过滤 3.14；",
    "（2）句号前面是一个已知缩写或单个大写字母时不算句末——由此过滤 Mr. 与 U.S.；",
    "（3）句号后面跳过空格若是小写字母，也不算句末——由此过滤 e.g. 这类情况。",
]:
    add_note(a_23, item)

add_body(a_23, "另一个更容易被忽略的问题是折行。真实的英文文本文件通常按 78 列硬折行，一个句子很容易被拆到两行里。"
               "若只在单行内断句，“…the quick brown / fox jumps.” 这一句就会被当成两句，"
               "后面比较重复句子时永远匹配不上。")
add_body(a_23, "解决办法是引入一个 carry 缓冲：一行读完若末尾没有出现句末符，就把剩余部分留在 carry 里；"
               "下一行读进来先与 carry 拼接再判断。空行视为段落结束，此时强行把 carry 收尾成一句。"
               "这段逻辑让程序对“一段一行”和“按列折行”两种排版都能正确处理，"
               "而这两种排版在真实文件中都很常见。")

add_subhead(a_23, "2.2.3 归一化")

add_body(a_23, "归一化的目标，是把“看起来不同、实际相同”的两个句子映射到同一个串。规则是：转小写；"
               "非字母数字的字符一律视作分隔符；连续分隔符合并为一个空格；去掉首尾空白。"
               "例如 “Hello, world!” 与 “hello   world” 都归一化为 “hello world”。")
add_body(a_23, "这一步会把标点完全丢掉，因此 “It's fine.” 与 “Its fine” 也会被判为同一句。"
               "这是一个有意的取舍：在查重场景下，标点差异通常不值得区分；"
               "代价是对确实以标点为语义的文本（比如源代码）这个程序就无能为力了。这一点在 3.1 节还会提到。")

add_subhead(a_23, "2.2.4 集合求交与求差")

add_body(a_23, "把两篇的句子归一化串各自排序后，用两个游标 i、j 从头归并：")
add_code(a_23, """i = j = 0
while i < nA and j < nB:
    c = strcmp(A[i].key, B[j].key)
    if   c == 0: 记录交集;      i++; j++
    elif c <  0: 记录 A 独有;   i++
    else:        记录 B 独有;   j++
把 A、B 各自剩余的一截全部记为“独有”""")

add_body(a_23, "一次扫描同时产出三种结果，与题目的对应关系见表 2。求词表的交集与差集用的是完全相同的逻辑，"
               "只是元素从“句子”换成了“单词”，比较字段从 Sentence.key 换成 WordFreq.word。")

add_table(a_23, [
    ["集合运算", "含义", "对应要求"],
    ["交集 A ∩ B", "两篇都出现的句子", "要求 2、4"],
    ["差集 A − B", "只在 A 中出现的句子", "要求 3"],
    ["差集 B − A", "只在 B 中出现的句子", "要求 3"],
], [4.2, 6.4, 3.4], "表2  三种集合运算与题目要求的对应关系")

add_subhead(a_23, "2.2.5 相似度模型")

add_body(a_23, "单个指标都不足以描述“相似”。只看句子集合的交集，改动几个词就能让交集变空；"
               "只看词集合的交集，把整段话的语序打乱也不影响得分。因此本程序用四个指标加权。"
               "设 SA、SB 为两篇的去重词集合，TA、TB 为去重句子集合，fA(w) 为单词 w 在 A 中出现的次数。")

add_body(a_23, "词集合 Jaccard 相似度衡量两篇用词的重合程度，见公式（1）：")
add_formula(a_23, "*J*~word~ = |*S*~A~ ∩ *S*~B~| / |*S*~A~ ∪ *S*~B~|", "（1）")

add_body(a_23, "词频余弦相似度，在重合程度之外再考虑每个词出现的次数：")
add_formula(a_23, "cos(*A*, *B*) = Σ *f*~A~(*w*)·*f*~B~(*w*) / (‖*f*~A~‖·‖*f*~B~‖)，*w* ∈ *S*~A~ ∩ *S*~B~",
            "（2）")

add_body(a_23, "句子集合 Jaccard 相似度衡量整句的重合程度，见公式（3）：")
add_formula(a_23, "*J*~sent~ = |*T*~A~ ∩ *T*~B~| / |*T*~A~ ∪ *T*~B~|", "（3）")

add_body(a_23, "篇幅接近度，两篇长度越接近越接近 1：")
add_formula(a_23, "*L* = 1 − |*l*~A~ − *l*~B~| / max(*l*~A~, *l*~B~)", "（4）")

add_body(a_23, "公式（2）的实现有一个小技巧。若按定义真的构造两个高维词频向量，需要先建立一张公共词表再逐维相乘，"
               "空间开销是两篇词表大小之和。但实际上只有共同词的那几维乘积不为零，"
               "因此分子只需在归并求交集的那一遍顺带累加，两个分母各自扫一遍自己的词表求平方和即可，"
               "不需要任何额外的向量存储。")

add_body(a_23, "四个指标按公式（5）加权：")
add_formula(a_23, "Sim = 0.40·*J*~word~ + 0.30·cos + 0.25·*J*~sent~ + 0.05·*L*", "（5）")

add_body(a_23, "权重依据见表 3。")

add_table(a_23, [
    ["指标", "权重", "依据"],
    ["词集合 Jaccard", "0.40", "最能反映用词重合，对同义替换也有部分敏感性"],
    ["词频余弦", "0.30", "考虑词的复现次数，能区分“提过一次”与“通篇在讲”"],
    ["句子集合 Jaccard", "0.25", "对整段照抄最敏感，是查重最直接的证据"],
    ["篇幅接近度", "0.05", "仅作参考，两篇长度差距过大时略微降分"],
], [3.8, 1.6, 9.0], "表3  各相似度指标的权重与依据", left_cols=(2,))

add_body(a_23, "判定阈值定为：Sim ≥ 0.80 判为高度相似；0.50～0.80 判为相关；0.20～0.50 判为弱相关；"
               "小于 0.20 判为基本无关。这几个阈值参考了常见查重系统的经验值（一般把 30% 以上标为可疑），"
               "并针对本程序“未做停用词过滤”这一特点做了适当上调。")

add_subhead(a_23, "2.2.6 复杂度")

add_body(a_23, "各步骤的时间与空间开销汇总于表 4。")

add_table(a_23, [
    ["步骤", "时间复杂度", "空间复杂度"],
    ["读入全文", "O(n)", "O(n)"],
    ["分词并建立词表", "O(n log n)（排序）", "O(V)"],
    ["断句", "O(n)", "O(S)"],
    ["求交 / 求差", "O(n log n + m log m)", "O(n + m)"],
    ["余弦相似度", "O(VA + VB)", "O(1)"],
    ["整体", "O(n log n)", "O(n)"],
], [4.4, 5.6, 4.2], "表4  各步骤的时间与空间复杂度")

add_body(a_23, "其中 n 为字符总数，V 为不同单词数，S 为句子数。整个程序的瓶颈在两次排序，"
               "其余都是线性扫描，因此规模主要由排序决定。")

# ======================================================================
# 2.3 程序源码
# ======================================================================
add_body(a_24, "下面按 2.2 节的顺序列出四个核心函数。代码与工程中的源文件完全一致，"
               "只去掉了与本段逻辑无关的头文件与辅助函数。")

add_subhead(a_24, "（1）分词函数 nextWord（textstat.c）")
add_code(a_24, extract_func("textstat.c", "nextWord"))
add_body(a_24, "nextWord 用一个游标在行内前进，返回下一个单词并写入 out。值得说明的是 "
               "((c == '\\'' || c == '-') && n > 0 && isalpha(s[i + 1])) 这个判断："
               "n > 0 保证单词不会以撇号开头，isalpha(s[i + 1]) 保证撇号后面必须仍然是字母。"
               "于是“word's”末尾的撇号会被正确丢弃，而“don't”中间的那个会被保留。")

add_subhead(a_24, "（2）断句函数 splitSentences（sentence.c）")
add_code(a_24, extract_func("sentence.c", "splitSentences"))
add_body(a_24, "这段代码的重点在 carry。每一行先判断是不是空行：是空行说明段落结束，把 carry 收尾；"
               "不是则与 carry 拼接，然后在新串里正常断句；断完若还剩尾巴，再存回 carry。"
               "整个函数只有一个循环加一个缓冲，没有递归，也不会因为某一行特别长而退化。"
               "断句与归一化的细节由 isSentEnd 和 makeKey 完成，限于篇幅未列出。")

add_subhead(a_24, "（3）求交与求差函数 cmpSentSet（compare.c）")
add_code(a_24, extract_func("compare.c", "cmpSentSet"))
add_body(a_24, "三个数组的大小都是按上界一次分配好的（交集最多 min(na, nb) 个，A 独有最多 na 个），"
               "因此循环内不需要 realloc，逻辑最简单，也不会因为中途分配失败而留下半成品。"
               "主循环结束后两个 while 负责把剩余的一截整体归入“独有”。")

add_subhead(a_24, "（4）余弦相似度 simCosine（similarity.c）")
add_code(a_24, extract_func("similarity.c", "simCosine"))
add_body(a_24, "这里体现了 2.2.5 节提到的小技巧：分子 dot 在归并过程中累加，normA 与 normB 各扫一遍自己的词表，"
               "全程不需要构造向量。分母为零时提前返回 0，避免空文章导致的除零。")

# ======================================================================
# 2.4 运行结果
# ======================================================================
add_body(a_24, "为了验证正确性，准备了三组测试数据，设计思路见表 5。三组的预期值在写程序之前就已确定——"
               "先有答案再写代码，才能用答案检验代码，而不是用代码输出去“解释”正确性。")

add_table(a_24, [
    ["组别", "文件", "构造方式", "预期"],
    ["A", "a1.txt / a2.txt", "完全相同的两篇文章（水循环，15 行 / 140 词 / 14 句）", "接近 100%"],
    ["B", "b1.txt / b2.txt", "同一篇（互联网简史），改写 4 句并新增 1 句", "70%～85%"],
    ["C", "c1.txt / c2.txt", "两篇主题无关的文章（太阳能 / 罗马水道），各 12 句", "低于 30%"],
], [1.2, 4.0, 7.0, 2.2], "表5  测试数据的设计与预期结果", left_cols=(1, 2))

add_subhead(a_24, "（一）A 组：两篇完全相同")

add_figure(a_24, SHOT_A, 12.4, "图2  A 组（完全相同两篇文章）的运行结果（节选）")

add_body(a_24, "A 组的运行结果如图 2 所示。两个文件内容逐字节相同，程序给出 1.0000 的综合相似度，"
               "四个分项指标全为满分，"
               "判定为“高度相似”。这个结果的作用是验证正确性：如果连完全相同的文件都算不出 100%，"
               "说明中间某一环（读入、断句或求交）存在系统性偏差，后面两组的结果也就不值得相信。")

add_subhead(a_24, "（二）B 组：同一篇文章的改写版本")

add_figure(a_24, SHOT_B, 12.4, "图3  B 组（改写后文章）的运行结果（节选）")

add_body(a_24, "B 组的运行结果如图 3 所示。程序正确找出 12 句共有句子，并在“不同之处”中列出 A 独有的 4 句"
               "与 B 独有的 5 句——其中 4 句确实对应改写前后的位置，另 1 句是 B 组新增的。"
               "综合相似度 0.7649，落在“相关”区间，与预期一致。")
add_body(a_24, "这里有一个值得分析的细节：句子集合的 Jaccard 只有 0.5714，而词频余弦高达 0.9554。"
               "原因是被改写的 4 句在句子层面完全对不上（一句也没匹配上），但它们使用的词有相当一部分是重复的"
               "（例如 electronic mail、computers），因此词级别的相似度仍然很高。"
               "这正说明单一指标不够用：只看句子会低估改写，只看词会高估抄袭，两个指标必须配合。")

add_subhead(a_24, "（三）C 组：两篇主题无关的文章")

add_figure(a_24, SHOT_C, 12.4, "图4  C 组（主题无关两篇文章）的运行结果（节选）")

add_body(a_24, "C 组的运行结果如图 4 所示。两篇文章一篇讲太阳能电池板，一篇讲古罗马水道，主题完全无关。"
               "程序给出的综合相似度为 0.2346，"
               "判定为“弱相关”。但看分项就会发现一个问题：句子集合的交集是 0，词集合的 Jaccard 只有 0.0719，"
               "可词频余弦却有 0.5402，单这一项就把总分抬高了约 0.16。")
add_body(a_24, "原因是 the、a、of、and、water 这类高频词在两篇里都大量出现。余弦按词频计算，"
               "这些词贡献了大部分的分母与分子，于是两篇毫无关系的文章也能拿到 0.54 的余弦值。"
               "这个现象在 3.1 节作为主要局限性进一步讨论。")

add_body(a_24, "三组结果汇总见表 6。")

add_table(a_24, [
    ["指标", "A 组", "B 组", "C 组"],
    ["词集合 Jaccard", "1.0000", "0.7254", "0.0719"],
    ["词频余弦", "1.0000", "0.9554", "0.5402"],
    ["句子集合 Jaccard", "1.0000", "0.5714", "0.0000"],
    ["篇幅接近度", "1.0000", "0.9053", "0.8768"],
    ["综合相似度", "1.0000", "0.7649", "0.2346"],
    ["判定结论", "高度相似", "相关", "弱相关"],
], [4.4, 3.2, 3.2, 3.2], "表6  三组测试的相似度指标实测值")

add_body(a_24, "从表 6 看，程序的区分度是可以接受的：完全相同与完全无关之间拉开了 0.77 的差距，"
               "改写版本稳定落在中间。同时也能看出 C 组的 0.2346 偏高，主要来自余弦项的贡献，"
               "这为下一步改进提供了明确的方向。")
add_body(a_24, "需要说明的是，工程实际附带 9 组样本。A、B、C 三组是本节重点分析的对象；"
               "另外六组（D 部分抄袭、E 全篇改写、F 排版差异、G 同主题不同作者、"
               "H 拼接式抄袭、I 小说对新闻）是为第 3 章的分析准备的，"
               "其结果汇总在 3.1 节的表 7 中，此处不再逐一展开。")

# ======================================================================
# 3.1 问题与局限性
# ======================================================================
add_body(a_32, "（1）停用词抬高了不相关文本的分数（已实现可选过滤）。")
add_body(a_32, "如 2.4 节所见，C 组两篇主题无关的文章仍得到 0.2346。根本原因是 the、a、of 这类功能词"
               "在英文中占比极高（通常 40% 以上），几乎出现在任何一篇英文文章里，"
               "基于词频的余弦和基于词集合的 Jaccard 都会被它们“托底”。"
               "为此程序实现了一张 122 词的停用词表（stopword.c），可以把词级指标改成只统计实词，"
               "由菜单第 6 项切换，默认关闭以保证与 2.4 节的结果一致。实测开启后，"
               "C 组从 0.2346 降到 0.0552、H 组从 0.7226 降到 0.6535、"
               "而完全相同的 A 组仍是 1.0000 不变（见表 7）。这说明原来的高分解确实主要由功能词贡献。")

add_table(a_32, [
    ["测试组", "关闭过滤", "开启过滤"],
    ["A 两篇完全相同", "1.0000", "1.0000"],
    ["B 原文改写 4 句", "0.7649", "0.7430"],
    ["D 照抄 11/15 句", "0.7544", "0.7260"],
    ["H 拼接式抄袭", "0.7226", "0.6535"],
    ["E 全篇同义改写", "0.3884", "0.2733"],
    ["I 小说 vs 新闻", "0.2520", "0.0511"],
    ["C 主题完全无关", "0.2346", "0.0552"],
    ["G 同主题不同作者", "0.2122", "0.1368"],
], [5.2, 4.4, 4.4], "表7  停用词过滤前后的综合相似度对比")

add_body(a_32, "不过过滤并不能解决更根本的问题。E 组那种“换了说法、内容一样”的样本，"
               "开启过滤后反而从 0.3884 降到 0.2733——它失去了功能词这层最后的字面联系。"
               "要处理这种情况必须引入语义层面的表示，已经超出字面比较的范畴。")

add_body(a_32, "（2）没有做词形还原。")
add_body(a_32, "run、runs、running、ran 在本程序里是四个完全不同的词。英文中同一概念的词形变化很常见，"
               "这会让词集合的 Jaccard 偏低。改进方向是引入简单的词干化（去掉 -ing、-ed、-s 后缀），"
               "或在词表里维护一张词根映射表。")

add_body(a_32, "（3）同义词无法识别。")
add_body(a_32, "car 与 automobile、buy 与 purchase 语义相同却字面不同，本程序完全基于字面，"
               "遇到同义替换就判为差异。要做到这一点需要引入词向量或同义词词典，已超出 C 语言课程作业的范围。")

add_body(a_32, "（4）只到“字面”层面，识别不了整句改写。")
add_body(a_32, "B 组里被改写的那 4 句，语义上仍说的是同一件事，但因为有几个词不同，句子层面的匹配就全部失败。"
               "这说明“句子完全相等”这个判据过于严格。一种可行的改进是计算句子之间的编辑距离，"
               "把相似度超过阈值的句子也算作“近似重复”；另一种是计算两句的词集合 Jaccard，用阈值判断。")

add_body(a_32, "（5）断句仍然依赖启发式规则。")
add_body(a_32, "缩写表只收了十几个常见词，遇到人名缩写（如 J. K. Rowling）、机构缩写（如 Inc.、Co.）"
               "或特殊写法时仍可能误断；省略号会被当作小数点处理，可能把一个句子切成几段。"
               "这些属于自然语言处理的边界情况，用规则很难穷尽。")

add_body(a_32, "（6）只支持英文。")
add_body(a_32, "分词规则完全建立在“字母”之上，遇到中文文本会把整段话当成一个“词”或全部丢弃。"
               "若要支持中文，必须先分词（如 jieba），那是另一个量级的工作。")

add_body(a_32, "（7）篇幅接近度会给出“免费分”。")
add_body(a_32, "公式（4）使得两篇长度相近的文章无论内容如何都能得到接近 1.0 的分数，乘以 0.05 的权重后，"
               "相当于给所有长度接近的文本对送了 0.05 分。这个设计本意是避免长文与短文被硬性拉开，"
               "但确实削弱了区分度。更合理的做法可能是把它作为系数而非加项。")

add_body(a_32, "（8）工程实现层面踩过的坑。")
add_body(a_32, "程序的编译一度直接失败，报错为 ld.exe: cannot open output file ...: No such file or directory。"
               "原因不在代码，而是工程放在含中文的目录下——MinGW 的链接器无法处理这样的路径，"
               "移到纯英文路径后立即恢复正常。另外，Windows 文本模式下 fgets 会在行尾留下 '\\r'，"
               "若不清理，两篇完全相同的文章做 strcmp 也会判为不相等；UTF-8 文件带 BOM 时，"
               "第一个单词会多出三个不可见字节。这两个问题都在 fileio.c 中做了处理，"
               "但它们提醒我：文件读入这一层比想象中更容易出错。")

# ======================================================================
# 3.2 学习体会
# ======================================================================
add_body(a_33, "这学期最大的收获是真正理解了指针对应的“所有权”概念。以前写程序习惯用全局数组，因为“反正够大”。"
               "这次由于文章长度未知，被迫把所有容器都写成 malloc/realloc 的动态数组，才意识到动态内存的真正难点"
               "不是分配，而是“谁负责释放、什么时候释放”。程序里每一个 free 都对应一次明确的归属转移："
               "SentList 里每个 Sentence 拥有自己的 raw 和 key，由 freeSentList 逐个释放；"
               "Doc 的 buf 是整块内存，lines 只是它的视图，因此 freeDoc 只做两次 free。"
               "一旦把“视图”和“所有者”混淆，就会 double free 或者内存泄漏。")
add_body(a_33, "第二个收获是关于字符串。C 字符串以 '\\0' 结尾这个设计，写小程序时感觉不到麻烦，"
               "一旦做文本处理就处处是坑：截断要考虑长度、拷贝要考虑越界、UTF-8 的多字节让 strlen 不再等于“字数”。"
               "实现 dispWidth 这个函数时我才明白，为什么终端里的中文表格总是对不齐——"
               "printf 的宽度按字节算，而汉字在屏幕上占两列。这个函数只有二十来行，"
               "却让我第一次认真对待“编码”这件事。")
add_body(a_33, "第三个收获是算法思维。一开始我用双重循环求交集，两篇文章各一百多句时也没觉得慢。"
               "后来想清楚“排序之后可以归并”这个思路，同样的功能代码反而更短，而且文章再长也不会退化。"
               "这件事让我体会到，算法课上的复杂度分析不是纸上的数学，它决定了程序在真实规模下是能用还是不能用。")
add_body(a_33, "最后是调试方法。程序最初跑出的 B 组相似度明显偏低，我没有直接去改公式，"
               "而是先构造了一个只有三句话的最小样例，逐段打印中间结果，最后发现是断句时把折行的句子切断了。"
               "把问题隔离到最小可复现样例，再逐层验证，比盯着完整输出猜要有效得多。"
               "这大概是这次研讨里最实用的一条经验。")

# ======================================================================
# 3.3 意见与建议（插在"参考文献"之前）
# ======================================================================
add_body(a_ref, "（1）建议增加“多文件工程”的训练。")
add_body(a_ref, "课程作业目前多为单个 .c 文件，但真实的 C 项目都是多文件加头文件组织的。"
                "这次把程序拆成 8 个文件之后，我才理解头文件里的声明、extern 的作用，"
                "以及为什么不应该把函数定义直接写进头文件。建议在学期中安排一次“把已有程序拆成多文件”的练习，"
                "成本不高，但对理解编译与链接过程帮助很大。")

add_body(a_ref, "（2）建议补充调试工具的使用。")
add_body(a_ref, "课程讲了语法和算法，但对 gdb、断点、watch 变量的介绍比较少。"
                "实际上，一个用 printf 调试不了的问题，在 gdb 里可能三十秒就能定位。"
                "哪怕只安排一节“如何用 gdb 观察数组越界”，也能显著减少同学在调试上浪费的时间。")

add_body(a_ref, "（3）建议把“文件与编码”作为一个独立小节。")
add_body(a_ref, "这次遇到的 CRLF、BOM、中文路径、控制台代码页这四个问题，"
                "本质上都属于“文本在不同层之间的编码转换”，但课程中没有系统讲过。"
                "它们不涉及算法难度，却是初学者最容易卡住、又最难自己搜索到答案的一类问题。")

add_body(a_ref, "（4）建议研讨课增加互评环节。")
add_body(a_ref, "同一道题不同小组的解法差异很大：同样计算相似度，有的组用编辑距离，有的组用词频，有的组用集合运算。"
                "如果能在答辩后安排一次小组互评，让每组看一份别人的代码并提一条改进建议，"
                "收获会比只听老师点评更大。")

# ======================================================================
# 参考文献
# ======================================================================
REFERENCES = [
    "[1]  Jaccard P. The Distribution of the Flora in the Alpine Zone[J]. "
    "New Phytologist, 1912, 11(2): 37-50.",
    "[2]  Salton G, McGill M J. Introduction to Modern Information Retrieval[M]. "
    "New York: McGraw-Hill, 1983.",
    "[3]  Manning C D, Raghavan P, Schütze H. Introduction to Information Retrieval[M]. "
    "Cambridge: Cambridge University Press, 2008.",
    "[4]  Kernighan B W, Ritchie D M. The C Programming Language[M]. 2nd ed. "
    "Englewood Cliffs: Prentice Hall, 1988.",
    "[5]  Prata S. C Primer Plus[M]. 6th ed. Indianapolis: Addison-Wesley, 2013.",
    "[6]  ISO/IEC 9899:2018. Programming Languages — C[S]. Geneva: ISO, 2018.",
    "[7]  谭浩强. C程序设计[M]. 第5版. 北京: 清华大学出版社, 2017.",
]

for ref in REFERENCES:
    p = doc.add_paragraph()
    pf = p.paragraph_format
    pf.line_spacing = 1.3
    pf.left_indent = Cm(0.62)
    pf.first_line_indent = Cm(-0.62)
    pf.space_before = Pt(0)
    pf.space_after = Pt(0)
    p.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
    set_run(p.add_run(ref), size=10.5)

# 正文全部关掉“对齐到网格”，否则行距被文档网格撑到约 2 倍
all_paras = list(doc.paragraphs)
_start = next(i for i, p in enumerate(all_paras)
              if p.text.strip().startswith("1. 任务要求"))
for p in all_paras[_start:]:
    try:
        is_heading = p.style is not None and p.style.name.startswith("Heading")
    except Exception:
        is_heading = False
    if not is_heading:
        no_snap(p)

doc.save(OUT)

# ======================================================================
# 自检
# ======================================================================
check = Document(OUT)
texts = [p.text for p in check.paragraphs]
print(f"已保存: {OUT}")
print(f"段落数: {len(texts)}  表格数: {len(check.tables)}")
print(f"仍含“附录”：{'是' if any('附录' in t for t in texts) else '否'}")
print(f"仍含“。”占位：{'是' if any(t.strip() == '。' for t in texts) else '否'}")
print(f"图题数量: {sum(1 for t in texts if t.startswith('图'))}")
print(f"表题数量: {sum(1 for t in texts if t.startswith('表'))}")
print(f"待补截图: {sum(1 for t in texts if '粘贴' in t)} 处")

