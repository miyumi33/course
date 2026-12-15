/* =====================================================================
 *  textstat.c  ---  分词、建立词表、统计
 *
 *  分词规则(写进报告)
 *  ------------------
 *  * 一个单词 = 连续的字母/数字;
 *  * 数字和字母混合的串算一个词: 1960s / 1970s;
 *  * 纯数字串不算英文单词: 1969 / 1984;
 *  * 词内部的单引号和连字符不切断: don't / well-known 算一个词;
 *  * 大小写不敏感, 统一转小写。
 * ===================================================================== */
#include "common.h"
#include "ui.h"
#include "stopword.h"

/* ---------------------------------------------------------------------
 * 从 s 的 *pos 处取下一个单词, 转成小写写入 out
 * 返回 1 表示取到, 0 表示到达串尾
 * ------------------------------------------------------------------ */
static int nextWord(const char *s, int *pos, char *out, int cap)
{
    int i = *pos;

    for (;;) {
        /* 跳过单词之间的所有非字母/数字字符(空格、标点) */
        while (s[i] != '\0' && !isalnum((unsigned char)s[i])) {
            i++;
        }
        if (s[i] == '\0') {
            *pos = i;
            return 0;
        }

        int n = 0;
        int hasAlpha = 0;
        while (s[i] != '\0') {
            unsigned char c = (unsigned char)s[i];

            if (isalnum(c)) {
                if (isalpha(c)) hasAlpha = 1;
                if (n < cap - 1) out[n++] = (char)tolower(c);
                i++;
            } else if ((c == '\'' || c == '-') && n > 0 &&
                       isalnum((unsigned char)s[i + 1])) {
                /* 词内的 ' 或 -: 前后都是字母/数字才算单词的一部分 */
                if (n < cap - 1) out[n++] = (char)c;
                i++;
            } else {
                break;
            }
        }

        out[n] = '\0';
        if (hasAlpha) {
            *pos = i;
            return 1;
        }
        /* 纯数字串不返回, 继续读下一个候选词 */
    }
}

static int cmpWordFreq(const void *a, const void *b)
{
    const WordFreq *x = (const WordFreq *)a;
    const WordFreq *y = (const WordFreq *)b;

    return strcmp(x->word, y->word);
}

/* ---------------------------------------------------------------------
 * 建立词表: 先把所有词收进来(可重复), 再排序、合并相邻相同项。
 * 复杂度 O(n log n), 比每收一个词就线性查找 O(n^2) 快得多。
 *
 * skipStop 为 1 时跳过停用词，得到的是"实词表"，用于词级相似度比较。
 * ------------------------------------------------------------------ */
static void buildVocabCore(const Doc *d, Vocab *v, int skipStop)
{
    v->items = NULL;
    v->cnt   = 0;
    v->cap   = 0;

    char w[MAX_WORD_LEN];

    for (int li = 0; li < d->lineCnt; li++) {
        const char *s = d->lines[li];
        int pos = 0;

        while (nextWord(s, &pos, w, MAX_WORD_LEN)) {
            if (skipStop && isStopword(w)) {
                continue;
            }
            if (v->cnt == v->cap) {
                int nc = (v->cap > 0) ? v->cap * 2 : 256;
                WordFreq *tmp = (WordFreq *)realloc(v->items,
                                                    sizeof(WordFreq) * (size_t)nc);
                if (tmp == NULL) return;
                v->items = tmp;
                v->cap   = nc;
            }
            v->items[v->cnt].word = dupStr(w);
            v->items[v->cnt].freq = 1;
            v->cnt++;
        }
    }

    if (v->cnt <= 0) return;

    qsort(v->items, (size_t)v->cnt, sizeof(WordFreq), cmpWordFreq);

    /* 合并: 排好序后相同的词一定相邻 */
    int k = 0;
    for (int i = 0; i < v->cnt; i++) {
        if (k > 0 && strcmp(v->items[k - 1].word, v->items[i].word) == 0) {
            v->items[k - 1].freq += v->items[i].freq;   /* 累加词频 */
            free(v->items[i].word);                     /* 丢掉重复串 */
        } else {
            v->items[k] = v->items[i];                  /* 保留 */
            k++;
        }
    }
    v->cnt = k;
}

/* 全部单词(供要求 1 的统计使用) */
void buildVocab(const Doc *d, Vocab *v)
{
    buildVocabCore(d, v, 0);
}

/* 只保留实词(供可选的停用词过滤使用) */
void buildContentVocab(const Doc *d, Vocab *v)
{
    buildVocabCore(d, v, 1);
}

void freeVocab(Vocab *v)
{
    if (v == NULL) return;

    for (int i = 0; i < v->cnt; i++) {
        free(v->items[i].word);
    }
    free(v->items);
    v->items = NULL;
    v->cnt   = 0;
    v->cap   = 0;
}

/* ---------------------------------------------------------------------
 * 统计: 行数 / 字符数 / 句子数 / 单词总数 / 不同单词数 / 最长行
 * ------------------------------------------------------------------ */
void computeStats(const Doc *d, const SentList *sl, const Vocab *v, Stats *st)
{
    char w[MAX_WORD_LEN];

    st->lineCnt    = d->lineCnt;
    st->charCnt    = d->charCnt;
    st->sentCnt    = (sl != NULL) ? sl->cnt : 0;
    st->vocabCnt   = (v != NULL) ? v->cnt : 0;
    st->wordCnt    = 0;
    st->maxLineLen = 0;
    st->maxLineNo  = 0;

    for (int li = 0; li < d->lineCnt; li++) {
        int pos = 0;
        while (nextWord(d->lines[li], &pos, w, MAX_WORD_LEN)) {
            st->wordCnt++;
        }

        int len = dispWidth(d->lines[li]);
        if (len > st->maxLineLen) {
            st->maxLineLen = len;
            st->maxLineNo  = li + 1;
        }
    }
}
