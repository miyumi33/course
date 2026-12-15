/* =====================================================================
 *  report.c  ---  四个功能的输出
 *
 *  这个文件与题目要求一一对应:
 *      reportStats      -> 要求 1  统计单词个数与行数
 *      reportCommon     -> 要求 2  两篇文章重复的句子
 *      reportDiff       -> 要求 3  两篇文章的不同之处
 *      reportSimilarity -> 要求 4  相同之处 + 相似度
 * ===================================================================== */
#include "common.h"
#include "ui.h"

/* ------------------------------------------------------------------
 * 内部使用: 把两篇的句子整理成"已排序 + 已去重"的 KeyRef 集合
 * ------------------------------------------------------------------ */
typedef struct {
    KeyRef *a;
    KeyRef *b;
    int     na, nb;      /* 去重后的句子集合大小 */
    int     rawA, rawB;  /* 去重前的句子总数 */
} SentSets;

static void prepareSentSets(const Pair *p, SentSets *s)
{
    makeKeyRefs(&p->a.sent, &s->a, &s->na);
    makeKeyRefs(&p->b.sent, &s->b, &s->nb);

    s->rawA = s->na;
    s->rawB = s->nb;

    if (s->a != NULL && s->na > 0) {
        qsort(s->a, (size_t)s->na, sizeof(KeyRef), cmpKeyRef);
        s->na = dedupeKeyRefs(s->a, s->na);
    }
    if (s->b != NULL && s->nb > 0) {
        qsort(s->b, (size_t)s->nb, sizeof(KeyRef), cmpKeyRef);
        s->nb = dedupeKeyRefs(s->b, s->nb);
    }
}

static void releaseSentSets(SentSets *s)
{
    free(s->a);
    free(s->b);
    s->a = NULL;
    s->b = NULL;
}

/* 求交/求差的结果是按 key 的字典序出来的, 打印前排回原文顺序, 读起来才自然 */
static void sortMatchPair(CmpResult *r)
{
    for (int i = 1; i < r->nMatch; i++) {
        int ka = r->matchA[i];
        int kb = r->matchB[i];
        int j  = i - 1;

        while (j >= 0 && r->matchA[j] > ka) {
            r->matchA[j + 1] = r->matchA[j];
            r->matchB[j + 1] = r->matchB[j];
            j--;
        }
        r->matchA[j + 1] = ka;
        r->matchB[j + 1] = kb;
    }
}

static void sortIdx(int *a, int n)
{
    for (int i = 1; i < n; i++) {
        int k = a[i];
        int j = i - 1;

        while (j >= 0 && a[j] > k) {
            a[j + 1] = a[j];
            j--;
        }
        a[j + 1] = k;
    }
}

/* ------------------------------------------------------------------
 * 表格输出小工具
 * ------------------------------------------------------------------ */
static void rowStr(const char *label, const char *va, const char *vb)
{
    printf("  ");
    padRight(label, 20);
    padRight(va, 26);
    printf("%s\n", vb);
}

static void rowLong(const char *label, long va, long vb)
{
    char ba[32];
    char bb[32];

    snprintf(ba, sizeof ba, "%ld", va);
    snprintf(bb, sizeof bb, "%ld", vb);
    rowStr(label, ba, bb);
}

/* 按 f 的格式打印小数 */
static void rowDbl(const char *label, double va, double vb, const char *fmt)
{
    char ba[32];
    char bb[32];

    snprintf(ba, sizeof ba, fmt, va);
    snprintf(bb, sizeof bb, fmt, vb);
    rowStr(label, ba, bb);
}

/* 一行"词表"(词带词频) */
static void printWords(const char *label, const char **words,
                       const int *freq, int n, int limit)
{
    printf("      %s (%d 个): ", label, n);

    if (n == 0) {
        printf("(无)\n");
        return;
    }
    for (int i = 0; i < n && i < limit; i++) {
        printf("%s(%d) ", words[i], freq[i]);
    }
    if (n > limit) {
        printf("...");
    }
    printf("\n");
}

/* 一行"句子列表" */
static void printSentList(const SentList *sl, const int *idx, int n, int limit)
{
    for (int k = 0; k < n && k < limit; k++) {
        const Sentence *s = &sl->items[idx[k]];

        printf("      [%2d] 第 %2d 句(第 %2d 行)  ", k + 1, s->no, s->line);
        printTrunc(s->raw, 60);
        printf("\n");
    }
    if (n > limit) {
        printf("      ... 其余 %d 句省略\n", n - limit);
    }
}

/* ==================================================================
 *  要求 1: 统计单词个数与行数
 * ================================================================== */
void reportStats(const Pair *p)
{
    const Stats *sa = &p->a.stat;
    const Stats *sb = &p->b.stat;
    char ba[64];
    char bb[64];

    printTitle("【要求 1】统计两篇文章的行数与单词个数");

    printf("  ");
    padRight("统计项目", 20);
    padRight("文章 A", 26);
    printf("文章 B\n");
    printRule('-', 66);

    rowStr("文件", p->a.doc.path, p->b.doc.path);
    rowLong("行数",       sa->lineCnt,  sb->lineCnt);
    rowLong("字符数",     sa->charCnt,  sb->charCnt);
    rowLong("句子数",     sa->sentCnt,  sb->sentCnt);
    rowLong("单词总数",   sa->wordCnt,  sb->wordCnt);
    rowLong("不同单词数", sa->vocabCnt, sb->vocabCnt);

    rowDbl("平均每句单词数",
           (sa->sentCnt > 0) ? (double)sa->wordCnt / (double)sa->sentCnt : 0.0,
           (sb->sentCnt > 0) ? (double)sb->wordCnt / (double)sb->sentCnt : 0.0,
           "%.1f");

    snprintf(ba, sizeof ba, "%d (第 %d 行)", sa->maxLineLen, sa->maxLineNo);
    snprintf(bb, sizeof bb, "%d (第 %d 行)", sb->maxLineLen, sb->maxLineNo);
    rowStr("最长行(列)", ba, bb);

    printRule('-', 66);
    printf("  说明: 单词按“连续字母/数字”切分, 词内 ' 与 - 不切断, 不区分大小写,\n");
    printf("        含字母的数字混合串(如 1960s)算一个词, 纯数字串不计入;\n");
    printf("        行数与字符数均不含换行符。\n\n");
}

/* ==================================================================
 *  要求 2: 两篇文章重复(共有)的句子
 * ================================================================== */
void reportCommon(const Pair *p)
{
    SentSets set;
    CmpResult r;
    double coverA, coverB;

    prepareSentSets(p, &set);
    r = cmpSentSet(set.a, set.na, set.b, set.nb);
    sortMatchPair(&r);

    printTitle("【要求 2】两篇文章重复（共有）的句子");

    printf("  A 共 %d 句(去重后 %d 句不同)   B 共 %d 句(去重后 %d 句不同)\n",
           set.rawA, set.na, set.rawB, set.nb);
    if (set.rawA > set.na) {
        printf("  提示: A 自身还有 %d 个重复句子; B 自身还有 %d 个重复句子\n",
               set.rawA - set.na, set.rawB - set.nb);
    }

    coverA = (set.na > 0) ? (double)r.nMatch / (double)set.na : 0.0;
    coverB = (set.nb > 0) ? (double)r.nMatch / (double)set.nb : 0.0;

    printf("\n  共有句子 %d 句, 占 A 的 %.1f%%, 占 B 的 %.1f%%\n",
           r.nMatch, coverA * 100.0, coverB * 100.0);
    printf("  ");
    printBar(coverA, 40);
    printf("   <- A 的覆盖率\n\n");

    if (r.nMatch == 0) {
        printf("  两篇文章没有完全相同的句子。\n\n");
    } else {
        printf("  ---- 重复句子清单 ----\n");
        for (int k = 0; k < r.nMatch && k < SHOW_LIMIT; k++) {
            const Sentence *x = &p->a.sent.items[r.matchA[k]];
            const Sentence *y = &p->b.sent.items[r.matchB[k]];

            printf("  [%2d] A 第 %2d 句(第 %2d 行)  =  B 第 %2d 句(第 %2d 行)\n",
                   k + 1, x->no, x->line, y->no, y->line);
            printf("       ");
            printTrunc(x->raw, 62);
            printf("\n");
        }
        if (r.nMatch > SHOW_LIMIT) {
            printf("  ... 其余 %d 句省略\n", r.nMatch - SHOW_LIMIT);
        }
        printf("\n");
    }

    if (p->approxMode) {
        ApproxPairs ap = findApproxPairs(&p->a.sent, &p->b.sent,
                                         p->approxThreshold);

        printf("  ---- 近似句匹配(可选, 词集合 Jaccard >= %.4f) ----\n",
               p->approxThreshold);
        if (ap.cnt == 0) {
            printf("  没有找到达到阈值的近似句对。\n\n");
        } else {
            printf("  找到 %d 对近似句(仅辅助参考, 不改变精确匹配口径):\n",
                   ap.cnt);
            for (int k = 0; k < ap.cnt && k < SHOW_LIMIT; k++) {
                const Sentence *x = &p->a.sent.items[ap.items[k].ai];
                const Sentence *y = &p->b.sent.items[ap.items[k].bi];

                printf("  [%2d] A 第 %2d 句(第 %2d 行) <-> B 第 %2d 句(第 %2d 行)"
                       "  Jaccard=%.4f\n",
                       k + 1, x->no, x->line, y->no, y->line,
                       ap.items[k].score);
                printf("       A: ");
                printTrunc(x->raw, 58);
                printf("\n       B: ");
                printTrunc(y->raw, 58);
                printf("\n");
            }
            if (ap.cnt > SHOW_LIMIT) {
                printf("  ... 其余 %d 对省略\n", ap.cnt - SHOW_LIMIT);
            }
            printf("\n");
        }
        freeApproxPairs(&ap);
    }

    freeCmpResult(&r);
    releaseSentSets(&set);
}

/* ==================================================================
 *  要求 3: 两篇文章的不同之处
 * ================================================================== */
void reportDiff(const Pair *p)
{
    SentSets set;
    CmpResult r;
    VocabCmp vc;
    const Vocab *va = p->filterStop ? &p->a.content : &p->a.vocab;
    const Vocab *vb = p->filterStop ? &p->b.content : &p->b.vocab;

    prepareSentSets(p, &set);
    r  = cmpSentSet(set.a, set.na, set.b, set.nb);
    vc = cmpVocab(va, vb);

    /* 打印前排回原文顺序 */
    sortMatchPair(&r);
    sortIdx(r.onlyA, r.nOnlyA);
    sortIdx(r.onlyB, r.nOnlyB);

    printTitle("【要求 3】两篇文章的不同之处");

    /* ---------------- 句子层面 ---------------- */
    printf("  一、句子层面    A 独有 %d 句, B 独有 %d 句\n\n", r.nOnlyA, r.nOnlyB);

    if (r.nOnlyA == 0) {
        printf("      A 的每一句都能在 B 中找到\n\n");
    } else {
        printf("      ---- 只在 A 中出现的句子 ----\n");
        printSentList(&p->a.sent, r.onlyA, r.nOnlyA, SHOW_LIMIT);
        printf("\n");
    }

    if (r.nOnlyB == 0) {
        printf("      B 的每一句都能在 A 中找到\n\n");
    } else {
        printf("      ---- 只在 B 中出现的句子 ----\n");
        printSentList(&p->b.sent, r.onlyB, r.nOnlyB, SHOW_LIMIT);
        printf("\n");
    }

    /* ---------------- 用词层面 ---------------- */
    if (p->filterStop) {
        printf("  二、用词层面（已过滤停用词，只比实词）\n");
    } else {
        printf("  二、用词层面\n");
    }
    printf("      共有词 %d 个, A 独有 %d 个, B 独有 %d 个\n\n",
           vc.nCommon, vc.nOnlyA, vc.nOnlyB);

    printWords("A 独有词", vc.onlyA, vc.freqOnlyA, vc.nOnlyA, 10);
    printWords("B 独有词", vc.onlyB, vc.freqOnlyB, vc.nOnlyB, 10);
    printf("\n");

    freeVocabCmp(&vc);
    freeCmpResult(&r);
    releaseSentSets(&set);
}

/* ==================================================================
 *  要求 4: 相同之处 + 相似度
 * ================================================================== */
void reportSimilarity(const Pair *p)
{
    SentSets set;
    CmpResult r;
    VocabCmp vc;
    const Vocab *va = p->filterStop ? &p->a.content : &p->a.vocab;
    const Vocab *vb = p->filterStop ? &p->b.content : &p->b.vocab;
    double jw, cs, js, lc, sim;
    int    uniWord, uniSent;
    char   note[96];

    prepareSentSets(p, &set);
    r  = cmpSentSet(set.a, set.na, set.b, set.nb);
    vc = cmpVocab(va, vb);

    uniWord = va->cnt + vb->cnt - vc.nCommon;
    uniSent = set.na + set.nb - r.nMatch;

    jw = simJaccard(vc.nCommon, va->cnt, vb->cnt);
    cs = simCosine(va, vb);
    js = simJaccard(r.nMatch, set.na, set.nb);
    lc = simLengthCloseness(p->a.stat.wordCnt, p->b.stat.wordCnt);
    sim = simComposite(jw, cs, js, lc);

    printTitle("【要求 4】两篇文章的相同之处与相似度");
    if (p->filterStop) {
        printf("  * 停用词过滤: 开  —— 词级指标只统计实词，句级指标不受影响\n");
    }
    if (p->approxMode) {
        printf("  * 近似句匹配: 开  —— 词集合 Jaccard >= %.4f；"
               "仅辅助展示，不改变精确句级指标\n", p->approxThreshold);
    }
    if (p->filterStop || p->approxMode) {
        printf("\n");
    }

    /* ---------------- 相同之处 ---------------- */
    printf("  一、相同之处\n");
    printf("      共同句子   %3d / %3d 句   占 A 的 %.1f%%\n",
           r.nMatch, set.na,
           (set.na > 0) ? 100.0 * (double)r.nMatch / (double)set.na : 0.0);
    printf("      共同单词   %3d / %3d 个   占 A 词表的 %.1f%%\n",
           vc.nCommon, va->cnt,
           (va->cnt > 0) ? 100.0 * (double)vc.nCommon / va->cnt : 0.0);
    printf("      两篇单词数 %3ld / %3ld 个\n\n", p->a.stat.wordCnt, p->b.stat.wordCnt);

    /* ---------------- 四个指标 ---------------- */
    printf("  二、相似度指标\n");
    printf("      ");
    padRight("指标", 22);
    padRight("数值", 12);
    printf("计算依据\n");
    printRule('-', 66);

    snprintf(note, sizeof note, "|A∩B| = %d, |A∪B| = %d", vc.nCommon, uniWord);
    printf("      ");
    padRight("词集合 Jaccard", 22);
    printf("%.4f      %s\n", jw, note);

    printf("      ");
    padRight("词频余弦相似度", 22);
    printf("%.4f      TF 向量夹角余弦(只用共同词累加点积)\n", cs);

    snprintf(note, sizeof note, "|A∩B| = %d, |A∪B| = %d", r.nMatch, uniSent);
    printf("      ");
    padRight("句子集合 Jaccard", 22);
    printf("%.4f      %s\n", js, note);

    snprintf(note, sizeof note, "1 - |%ld-%ld| / max = %.4f",
             p->a.stat.wordCnt, p->b.stat.wordCnt, lc);
    printf("      ");
    padRight("篇幅接近度", 22);
    printf("%.4f      %s\n", lc, note);

    printRule('-', 66);

    /* ---------------- 加权综合 ---------------- */
    printf("  综合相似度 = 0.40*%.4f + 0.30*%.4f + 0.25*%.4f + 0.05*%.4f\n",
           jw, cs, js, lc);
    printf("             = %.4f\n\n", sim);

    printf("  ");
    printBar(sim, 50);
    printf("\n\n");

    printf("  判定结论: %s\n\n", simVerdict(sim));

    freeVocabCmp(&vc);
    freeCmpResult(&r);
    releaseSentSets(&set);
}

/* ==================================================================
 *  可选功能: 导出相似度结果与差异句 (TXT / CSV)
 * ================================================================== */
static int hasCsvExt(const char *path)
{
    const char *dot = strrchr(path, '.');
    char ext[8];
    size_t n;

    if (dot == NULL) return 0;
    n = strlen(dot);
    if (n >= sizeof ext) return 0;
    memcpy(ext, dot, n + 1);
    for (size_t i = 0; i < n; i++) {
        ext[i] = (char)tolower((unsigned char)ext[i]);
    }
    return strcmp(ext, ".csv") == 0;
}

static void csvField(FILE *fp, const char *s)
{
    fputc('"', fp);
    if (s != NULL) {
        for (; *s != '\0'; s++) {
            if (*s == '"') fputc('"', fp);
            fputc(*s, fp);
        }
    }
    fputc('"', fp);
}

/* 列固定为 type,label,index,line,score,text; 文本类数据放 text 列 */
static void csvTextRow(FILE *fp, const char *type, const char *label,
                       const char *text)
{
    fprintf(fp, "%s,%s,,,,", type, label);
    csvField(fp, text);
    fputc('\n', fp);
}

static void csvMetricRow(FILE *fp, const char *label, double value)
{
    fprintf(fp, "metric,%s,,,%.4f,\n", label, value);
}

int exportResult(const Pair *p, const char *path)
{
    SentSets set;
    CmpResult r;
    VocabCmp vc;
    ApproxPairs ap;
    const Vocab *va;
    const Vocab *vb;
    double jw, cs, js, lc, sim;
    int uniWord, uniSent;
    int ok;
    char buf[64];

    if (p == NULL || path == NULL || path[0] == '\0') return 0;

    FILE *fp = fopen(path, "w");
    if (fp == NULL) return 0;

    va = p->filterStop ? &p->a.content : &p->a.vocab;
    vb = p->filterStop ? &p->b.content : &p->b.vocab;
    prepareSentSets(p, &set);
    r  = cmpSentSet(set.a, set.na, set.b, set.nb);
    vc = cmpVocab(va, vb);
    sortIdx(r.onlyA, r.nOnlyA);
    sortIdx(r.onlyB, r.nOnlyB);

    uniWord = va->cnt + vb->cnt - vc.nCommon;
    uniSent = set.na + set.nb - r.nMatch;
    jw = simJaccard(vc.nCommon, va->cnt, vb->cnt);
    cs = simCosine(va, vb);
    js = simJaccard(r.nMatch, set.na, set.nb);
    lc = simLengthCloseness(p->a.stat.wordCnt, p->b.stat.wordCnt);
    sim = simComposite(jw, cs, js, lc);

    ap.items = NULL;
    ap.cnt = 0;
    if (p->approxMode) {
        ap = findApproxPairs(&p->a.sent, &p->b.sent, p->approxThreshold);
    }

    if (hasCsvExt(path)) {
        fprintf(fp, "type,label,index,line,score,text\n");
        csvTextRow(fp, "meta", "file_a", p->a.doc.path);
        csvTextRow(fp, "meta", "file_b", p->b.doc.path);
        csvTextRow(fp, "meta", "filter_stop", p->filterStop ? "on" : "off");
        csvTextRow(fp, "meta", "approx_mode", p->approxMode ? "on" : "off");

        snprintf(buf, sizeof buf, "%d", p->a.stat.lineCnt);
        csvTextRow(fp, "stat", "line_count_a", buf);
        snprintf(buf, sizeof buf, "%d", p->b.stat.lineCnt);
        csvTextRow(fp, "stat", "line_count_b", buf);
        snprintf(buf, sizeof buf, "%ld", p->a.stat.wordCnt);
        csvTextRow(fp, "stat", "word_count_a", buf);
        snprintf(buf, sizeof buf, "%ld", p->b.stat.wordCnt);
        csvTextRow(fp, "stat", "word_count_b", buf);
        snprintf(buf, sizeof buf, "%d", r.nMatch);
        csvTextRow(fp, "stat", "common_sentences", buf);
        snprintf(buf, sizeof buf, "%d", r.nOnlyA);
        csvTextRow(fp, "stat", "only_a_sentences", buf);
        snprintf(buf, sizeof buf, "%d", r.nOnlyB);
        csvTextRow(fp, "stat", "only_b_sentences", buf);
        snprintf(buf, sizeof buf, "%d", vc.nCommon);
        csvTextRow(fp, "stat", "common_words", buf);
        snprintf(buf, sizeof buf, "%d", uniWord);
        csvTextRow(fp, "stat", "union_words", buf);
        snprintf(buf, sizeof buf, "%d", uniSent);
        csvTextRow(fp, "stat", "union_sentences", buf);

        csvMetricRow(fp, "word_jaccard", jw);
        csvMetricRow(fp, "word_cosine", cs);
        csvMetricRow(fp, "sentence_jaccard", js);
        csvMetricRow(fp, "length_closeness", lc);
        csvMetricRow(fp, "composite_similarity", sim);
        csvTextRow(fp, "meta", "verdict", simVerdict(sim));

        for (int k = 0; k < r.nOnlyA; k++) {
            const Sentence *s = &p->a.sent.items[r.onlyA[k]];
            fprintf(fp, "diff_a,sentence,%d,%d,,", s->no, s->line);
            csvField(fp, s->raw);
            fputc('\n', fp);
        }
        for (int k = 0; k < r.nOnlyB; k++) {
            const Sentence *s = &p->b.sent.items[r.onlyB[k]];
            fprintf(fp, "diff_b,sentence,%d,%d,,", s->no, s->line);
            csvField(fp, s->raw);
            fputc('\n', fp);
        }
        for (int k = 0; k < ap.cnt; k++) {
            const Sentence *x = &p->a.sent.items[ap.items[k].ai];
            const Sentence *y = &p->b.sent.items[ap.items[k].bi];
            size_t need = strlen(x->raw) + strlen(y->raw) + 16;
            char *joined = (char *)malloc(need);
            fprintf(fp, "approx,sentence,%d,%d,%.4f,", x->no, y->no,
                    ap.items[k].score);
            if (joined != NULL) {
                snprintf(joined, need, "%s || %s", x->raw, y->raw);
                csvField(fp, joined);
                free(joined);
            } else {
                csvField(fp, "");
            }
            fputc('\n', fp);
        }
    } else {
        fprintf(fp, "TextSim 文本相似度导出结果\n");
        fprintf(fp, "========================================\n");
        fprintf(fp, "文章 A: %s\n", p->a.doc.path);
        fprintf(fp, "文章 B: %s\n", p->b.doc.path);
        fprintf(fp, "停用词过滤: %s\n", p->filterStop ? "开" : "关");
        fprintf(fp, "近似句匹配: %s (阈值 %.4f)\n\n",
                p->approxMode ? "开" : "关", p->approxThreshold);

        fprintf(fp, "[统计]\n");
        fprintf(fp, "行数: A=%d, B=%d\n",
                p->a.stat.lineCnt, p->b.stat.lineCnt);
        fprintf(fp, "单词总数: A=%ld, B=%ld\n",
                p->a.stat.wordCnt, p->b.stat.wordCnt);
        fprintf(fp, "句子数: A=%d(去重 %d), B=%d(去重 %d)\n",
                p->a.sent.cnt, set.na, p->b.sent.cnt, set.nb);
        fprintf(fp, "共有句子: %d, A 独有: %d, B 独有: %d\n",
                r.nMatch, r.nOnlyA, r.nOnlyB);
        fprintf(fp, "共有词: %d, 词并集: %d\n\n", vc.nCommon, uniWord);

        fprintf(fp, "[相似度]\n");
        fprintf(fp, "词集合 Jaccard : %.4f\n", jw);
        fprintf(fp, "词频余弦相似度 : %.4f\n", cs);
        fprintf(fp, "句子集合 Jaccard: %.4f\n", js);
        fprintf(fp, "篇幅接近度     : %.4f\n", lc);
        fprintf(fp, "综合相似度     : %.4f\n", sim);
        fprintf(fp, "判定结论       : %s\n\n", simVerdict(sim));

        fprintf(fp, "[只在 A 中出现的句子] %d 句\n", r.nOnlyA);
        for (int k = 0; k < r.nOnlyA; k++) {
            const Sentence *s = &p->a.sent.items[r.onlyA[k]];
            fprintf(fp, "  %d. 第 %d 句(第 %d 行): %s\n",
                    k + 1, s->no, s->line, s->raw);
        }
        fprintf(fp, "\n[只在 B 中出现的句子] %d 句\n", r.nOnlyB);
        for (int k = 0; k < r.nOnlyB; k++) {
            const Sentence *s = &p->b.sent.items[r.onlyB[k]];
            fprintf(fp, "  %d. 第 %d 句(第 %d 行): %s\n",
                    k + 1, s->no, s->line, s->raw);
        }

        if (p->approxMode) {
            fprintf(fp, "\n[近似句匹配] 阈值 %.4f, 共 %d 对\n",
                    p->approxThreshold, ap.cnt);
            for (int k = 0; k < ap.cnt; k++) {
                const Sentence *x = &p->a.sent.items[ap.items[k].ai];
                const Sentence *y = &p->b.sent.items[ap.items[k].bi];
                fprintf(fp, "  %d. Jaccard=%.4f\n",
                        k + 1, ap.items[k].score);
                fprintf(fp, "     A 第 %d 句(第 %d 行): %s\n",
                        x->no, x->line, x->raw);
                fprintf(fp, "     B 第 %d 句(第 %d 行): %s\n",
                        y->no, y->line, y->raw);
            }
        }
    }

    ok = !ferror(fp);
    if (fclose(fp) != 0) ok = 0;
    freeApproxPairs(&ap);
    freeVocabCmp(&vc);
    freeCmpResult(&r);
    releaseSentSets(&set);
    return ok;
}
