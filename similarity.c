/* =====================================================================
 *  similarity.c  ---  四种相似度指标 + 加权综合
 *
 *    (1) 词集合 Jaccard      |A∩B| / |A∪B|
 *    (2) 词频余弦相似度      (a·b) / (|a|·|b|)
 *    (3) 句子集合 Jaccard    |A∩B| / |A∪B|
 *    (4) 篇幅接近度          1 - |lenA-lenB| / max(lenA,lenB)
 *
 *  综合: Sim = 0.40*(1) + 0.30*(2) + 0.25*(3) + 0.05*(4)
 * ===================================================================== */
#include "common.h"

/* (1) Jaccard: 交集大小 / 并集大小; 并集 = |A| + |B| - |A∩B| */
double simJaccard(int inter, int sizeA, int sizeB)
{
    int uni = sizeA + sizeB - inter;

    if (uni <= 0) return 0.0;
    return (double)inter / (double)uni;
}

/* ---------------------------------------------------------------------
 * (2) 词频余弦相似度
 *
 * 技巧: 不需要真的构造两个完整的向量。
 *   分子 a·b 只有"共同词"才有非零贡献 -> 归并求交集时顺带累加;
 *   分母是两个范数, 各自扫一遍自己的词表即可。
 * ------------------------------------------------------------------ */
double simCosine(const Vocab *a, const Vocab *b)
{
    double normA = 0.0;
    double normB = 0.0;
    double dot   = 0.0;

    for (int i = 0; i < a->cnt; i++) {
        double f = (double)a->items[i].freq;
        normA += f * f;
    }
    for (int i = 0; i < b->cnt; i++) {
        double f = (double)b->items[i].freq;
        normB += f * f;
    }
    if (normA <= 0.0 || normB <= 0.0) return 0.0;

    int i = 0;
    int j = 0;
    while (i < a->cnt && j < b->cnt) {
        int c = strcmp(a->items[i].word, b->items[j].word);

        if (c == 0) {
            dot += (double)a->items[i].freq * (double)b->items[j].freq;
            i++;
            j++;
        } else if (c < 0) {
            i++;
        } else {
            j++;
        }
    }

    return dot / (sqrt(normA) * sqrt(normB));
}

/* (3) 篇幅接近度: 两篇单词数越接近越接近 1 */
double simLengthCloseness(long a, long b)
{
    long mx = (a > b) ? a : b;
    long df = (a > b) ? (a - b) : (b - a);

    if (mx <= 0) return 0.0;
    return 1.0 - (double)df / (double)mx;
}

/* (4) 加权综合 */
double simComposite(double jw, double cs, double js, double lc)
{
    return 0.40 * jw + 0.30 * cs + 0.25 * js + 0.05 * lc;
}

/* 按综合相似度给出结论 */
const char *simVerdict(double s)
{
    if (s >= 0.80) return "高度相似 (>=0.80)  : 两篇极可能同源, 可判为抄袭/同一稿件";
    if (s >= 0.50) return "相关     (0.50~0.80): 主题一致, 存在大量改写或引用";
    if (s >= 0.20) return "弱相关   (0.20~0.50): 只有少量共同内容";
    return                "基本无关 (<0.20)   : 两篇文章主题不同";
}
