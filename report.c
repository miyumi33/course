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
    printf("  说明: 单词按“连续字母”切分, 词内 ' 与 - 不切断, 不区分大小写,\n");
    printf("        纯数字串不计入单词; 行数与字符数均不含换行符。\n\n");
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
        printf("  * 停用词过滤: 开  —— 词级指标只统计实词，句级指标不受影响\n\n");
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
