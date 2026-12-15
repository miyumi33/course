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

/* ---------------------------------------------------------------------
 * 可选功能: 近似句匹配
 *
 * 默认的句子比较要求归一化串完全相同。开启该模式后, 对没有精确匹配的
 * 句子两两计算"词集合 Jaccard", 超过阈值(默认 0.50)的句子按相似度
 * 从高到低贪心配成一对。它只用于辅助展示, 不改变默认的精确匹配口径。
 * ------------------------------------------------------------------ */
typedef struct {
    char  *buf;
    char **words;
    int    n;
} KeyWords;

static int makeKeyWords(const char *key, KeyWords *kw)
{
    kw->buf = dupStr(key);
    kw->words = NULL;
    kw->n = 0;
    if (kw->buf == NULL) return 0;

    int n = 0;
    for (char *p = kw->buf; *p != '\0'; ) {
        while (*p == ' ') p++;
        if (*p == '\0') break;
        n++;
        while (*p != '\0' && *p != ' ') p++;
    }

    kw->words = (char **)malloc(sizeof(char *) * (size_t)((n > 0) ? n : 1));
    if (kw->words == NULL) {
        free(kw->buf);
        kw->buf = NULL;
        return 0;
    }

    int k = 0;
    char *p = kw->buf;
    while (*p != '\0') {
        while (*p == ' ') p++;
        if (*p == '\0') break;
        kw->words[k++] = p;
        while (*p != '\0' && *p != ' ') p++;
        if (*p == ' ') *p++ = '\0';
    }
    kw->n = k;
    return 1;
}

static void freeKeyWords(KeyWords *kw)
{
    free(kw->buf);
    free(kw->words);
    kw->buf = NULL;
    kw->words = NULL;
    kw->n = 0;
}

static int wordIsUnique(char **words, int i)
{
    for (int j = 0; j < i; j++) {
        if (strcmp(words[j], words[i]) == 0) return 0;
    }
    return 1;
}

static int wordsContain(char **words, int n, const char *w)
{
    for (int i = 0; i < n; i++) {
        if (strcmp(words[i], w) == 0) return 1;
    }
    return 0;
}

double keyJaccard(const char *keyA, const char *keyB)
{
    if (keyA == NULL || keyB == NULL) return 0.0;

    KeyWords a;
    KeyWords b;
    if (!makeKeyWords(keyA, &a)) return 0.0;
    if (!makeKeyWords(keyB, &b)) {
        freeKeyWords(&a);
        return 0.0;
    }

    int uniqueA = 0;
    int uniqueB = 0;
    int common = 0;

    for (int i = 0; i < a.n; i++) {
        if (!wordIsUnique(a.words, i)) continue;
        uniqueA++;
        if (wordsContain(b.words, b.n, a.words[i])) common++;
    }
    for (int j = 0; j < b.n; j++) {
        if (wordIsUnique(b.words, j)) uniqueB++;
    }

    int uni = uniqueA + uniqueB - common;
    double score = (uni > 0) ? (double)common / (double)uni : 0.0;

    freeKeyWords(&a);
    freeKeyWords(&b);
    return score;
}

static int hasKeyInSentList(const SentList *sl, const char *key)
{
    if (sl == NULL) return 0;
    for (int i = 0; i < sl->cnt; i++) {
        if (strcmp(sl->items[i].key, key) == 0) return 1;
    }
    return 0;
}

static int cmpApproxPair(const void *a, const void *b)
{
    const ApproxPair *x = (const ApproxPair *)a;
    const ApproxPair *y = (const ApproxPair *)b;

    if (x->score < y->score) return 1;
    if (x->score > y->score) return -1;
    if (x->ai != y->ai) return x->ai - y->ai;
    return x->bi - y->bi;
}

ApproxPairs findApproxPairs(const SentList *a, const SentList *b, double threshold)
{
    ApproxPairs result;
    result.items = NULL;
    result.cnt = 0;

    if (a == NULL || b == NULL || a->cnt <= 0 || b->cnt <= 0) return result;
    if (threshold < 0.0) threshold = 0.0;
    if (threshold > 1.0) threshold = 1.0;

    int *ua = (int *)malloc(sizeof(int) * (size_t)a->cnt);
    int *ub = (int *)malloc(sizeof(int) * (size_t)b->cnt);
    if (ua == NULL || ub == NULL) {
        free(ua);
        free(ub);
        return result;
    }

    int nua = 0;
    int nub = 0;
    for (int i = 0; i < a->cnt; i++) {
        if (!hasKeyInSentList(b, a->items[i].key)) ua[nua++] = i;
    }
    for (int j = 0; j < b->cnt; j++) {
        if (!hasKeyInSentList(a, b->items[j].key)) ub[nub++] = j;
    }

    if (nua == 0 || nub == 0) {
        free(ua);
        free(ub);
        return result;
    }

    size_t capCand = (size_t)nua * (size_t)nub;
    ApproxPair *cand = (ApproxPair *)malloc(sizeof(ApproxPair) * capCand);
    if (cand == NULL) {
        free(ua);
        free(ub);
        return result;
    }

    int nc = 0;
    for (int ii = 0; ii < nua; ii++) {
        for (int jj = 0; jj < nub; jj++) {
            double s = keyJaccard(a->items[ua[ii]].key,
                                  b->items[ub[jj]].key);
            if (s > 0.0 && s >= threshold) {
                cand[nc].ai = ua[ii];
                cand[nc].bi = ub[jj];
                cand[nc].score = s;
                nc++;
            }
        }
    }

    if (nc > 1) qsort(cand, (size_t)nc, sizeof(ApproxPair), cmpApproxPair);

    int cap = (nua < nub) ? nua : nub;
    ApproxPair *out = (ApproxPair *)malloc(sizeof(ApproxPair) * (size_t)cap);
    char *usedA = (char *)calloc((size_t)a->cnt, 1);
    char *usedB = (char *)calloc((size_t)b->cnt, 1);
    if (out == NULL || usedA == NULL || usedB == NULL) {
        free(out);
        free(usedA);
        free(usedB);
        free(cand);
        free(ua);
        free(ub);
        return result;
    }

    int cnt = 0;
    for (int k = 0; k < nc && cnt < cap; k++) {
        if (!usedA[cand[k].ai] && !usedB[cand[k].bi]) {
            out[cnt++] = cand[k];
            usedA[cand[k].ai] = 1;
            usedB[cand[k].bi] = 1;
        }
    }

    free(usedA);
    free(usedB);
    free(cand);
    free(ua);
    free(ub);

    result.items = out;
    result.cnt = cnt;
    return result;
}

void freeApproxPairs(ApproxPairs *ap)
{
    if (ap == NULL) return;
    free(ap->items);
    ap->items = NULL;
    ap->cnt = 0;
}
