/* =====================================================================
 *  compare.c  ---  集合求交 / 求差
 *
 *  核心思想
 *  --------
 *  两个集合都先按 key 排序, 然后用两个游标一次归并扫描:
 *      key 相等  -> 交集
 *      A 的 key 小 -> A 独有
 *      B 的 key 小 -> B 独有
 *  一次扫描同时得到"交集""A 独有""B 独有"三份结果,
 *  复杂度 O(n log n + m log m), 比两重循环 O(n*m) 快得多。
 * ===================================================================== */
#include "common.h"

/* 分配下标数组(长度至少 1, 避免 malloc(0) 的可移植性问题) */
static int *allocIdx(int n)
{
    return (int *)malloc(sizeof(int) * (size_t)((n > 0) ? n : 1));
}

int cmpKeyRef(const void *a, const void *b)
{
    const KeyRef *x = (const KeyRef *)a;
    const KeyRef *y = (const KeyRef *)b;

    int c = strcmp(x->key, y->key);
    if (c != 0) return c;
    return x->idx - y->idx;          /* key 相同时按下标稳定排序 */
}

/* 为一篇文章的句子建立 (key, 下标) 引用数组 */
void makeKeyRefs(const SentList *sl, KeyRef **out, int *n)
{
    *out = NULL;
    *n   = 0;

    if (sl == NULL || sl->cnt <= 0) return;

    KeyRef *r = (KeyRef *)malloc(sizeof(KeyRef) * (size_t)sl->cnt);
    if (r == NULL) return;

    for (int i = 0; i < sl->cnt; i++) {
        r[i].key = sl->items[i].key;
        r[i].idx = i;
    }
    *out = r;
    *n   = sl->cnt;
}

/* 去掉排序后相邻的重复 key, 返回剩下几个 */
int dedupeKeyRefs(KeyRef *refs, int n)
{
    if (refs == NULL || n <= 0) return 0;

    int k = 1;
    for (int i = 1; i < n; i++) {
        if (strcmp(refs[i].key, refs[k - 1].key) != 0) {
            refs[k] = refs[i];
            k++;
        }
    }
    return k;
}

/* ---------------------------------------------------------------------
 * 句子集合比较: 一次归并算出共有句 / A 独有 / B 独有
 * 要求 a、b 都已按 key 升序排好, 且各自内部无重复 key。
 * ------------------------------------------------------------------ */
CmpResult cmpSentSet(const KeyRef *a, int na, const KeyRef *b, int nb)
{
    CmpResult r;
    int capMatch = (na < nb) ? na : nb;

    r.matchA = allocIdx(capMatch);
    r.matchB = allocIdx(capMatch);
    r.onlyA  = allocIdx(na);
    r.onlyB  = allocIdx(nb);
    r.nMatch = 0;
    r.nOnlyA = 0;
    r.nOnlyB = 0;

    if (r.matchA == NULL || r.matchB == NULL ||
        r.onlyA == NULL || r.onlyB == NULL) {
        free(r.matchA); free(r.matchB); free(r.onlyA); free(r.onlyB);
        r.matchA = r.matchB = r.onlyA = r.onlyB = NULL;
        return r;
    }

    int i = 0;
    int j = 0;

    while (i < na && j < nb) {
        int c = strcmp(a[i].key, b[j].key);

        if (c == 0) {                       /* 交集 */
            r.matchA[r.nMatch] = a[i].idx;
            r.matchB[r.nMatch] = b[j].idx;
            r.nMatch++;
            i++;
            j++;
        } else if (c < 0) {                 /* A 独有 */
            r.onlyA[r.nOnlyA++] = a[i].idx;
            i++;
        } else {                            /* B 独有 */
            r.onlyB[r.nOnlyB++] = b[j].idx;
            j++;
        }
    }
    while (i < na) { r.onlyA[r.nOnlyA++] = a[i].idx; i++; }
    while (j < nb) { r.onlyB[r.nOnlyB++] = b[j].idx; j++; }

    return r;
}

void freeCmpResult(CmpResult *r)
{
    if (r == NULL) return;

    free(r->matchA); free(r->matchB);
    free(r->onlyA);  free(r->onlyB);
    r->matchA = r->matchB = r->onlyA = r->onlyB = NULL;
    r->nMatch = r->nOnlyA = r->nOnlyB = 0;
}

/* ---------------------------------------------------------------------
 * 词表比较: 两个词表都按 word 升序, 同样一次归并
 * ------------------------------------------------------------------ */
VocabCmp cmpVocab(const Vocab *a, const Vocab *b)
{
    VocabCmp c;
    int capMatch = (a->cnt < b->cnt) ? a->cnt : b->cnt;

    c.common    = (const char **)calloc((size_t)((capMatch > 0) ? capMatch : 1),
                                        sizeof(char *));
    c.freqA     = (int *)calloc((size_t)((capMatch > 0) ? capMatch : 1), sizeof(int));
    c.freqB     = (int *)calloc((size_t)((capMatch > 0) ? capMatch : 1), sizeof(int));
    c.onlyA     = (const char **)calloc((size_t)((a->cnt > 0) ? a->cnt : 1),
                                        sizeof(char *));
    c.freqOnlyA = (int *)calloc((size_t)((a->cnt > 0) ? a->cnt : 1), sizeof(int));
    c.onlyB     = (const char **)calloc((size_t)((b->cnt > 0) ? b->cnt : 1),
                                        sizeof(char *));
    c.freqOnlyB = (int *)calloc((size_t)((b->cnt > 0) ? b->cnt : 1), sizeof(int));
    c.nCommon = 0;
    c.nOnlyA  = 0;
    c.nOnlyB  = 0;

    if (c.common == NULL || c.freqA == NULL || c.freqB == NULL ||
        c.onlyA == NULL || c.freqOnlyA == NULL ||
        c.onlyB == NULL || c.freqOnlyB == NULL) {
        freeVocabCmp(&c);
        return c;
    }

    int i = 0;
    int j = 0;

    while (i < a->cnt && j < b->cnt) {
        int k = strcmp(a->items[i].word, b->items[j].word);

        if (k == 0) {
            c.common[c.nCommon] = a->items[i].word;
            c.freqA[c.nCommon]  = a->items[i].freq;
            c.freqB[c.nCommon]  = b->items[j].freq;
            c.nCommon++;
            i++;
            j++;
        } else if (k < 0) {
            c.onlyA[c.nOnlyA]     = a->items[i].word;
            c.freqOnlyA[c.nOnlyA] = a->items[i].freq;
            c.nOnlyA++;
            i++;
        } else {
            c.onlyB[c.nOnlyB]     = b->items[j].word;
            c.freqOnlyB[c.nOnlyB] = b->items[j].freq;
            c.nOnlyB++;
            j++;
        }
    }
    while (i < a->cnt) {
        c.onlyA[c.nOnlyA]     = a->items[i].word;
        c.freqOnlyA[c.nOnlyA] = a->items[i].freq;
        c.nOnlyA++;
        i++;
    }
    while (j < b->cnt) {
        c.onlyB[c.nOnlyB]     = b->items[j].word;
        c.freqOnlyB[c.nOnlyB] = b->items[j].freq;
        c.nOnlyB++;
        j++;
    }

    return c;
}

void freeVocabCmp(VocabCmp *c)
{
    if (c == NULL) return;

    free(c->common);    free(c->freqA);     free(c->freqB);
    free(c->onlyA);     free(c->freqOnlyA);
    free(c->onlyB);     free(c->freqOnlyB);

    c->common = c->onlyA = c->onlyB = NULL;
    c->freqA = c->freqB = c->freqOnlyA = c->freqOnlyB = NULL;
    c->nCommon = c->nOnlyA = c->nOnlyB = 0;
}
