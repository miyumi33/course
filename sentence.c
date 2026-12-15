/* =====================================================================
 *  sentence.c  ---  把一篇文章切成句子, 并生成用于比较的归一化串
 *
 *  为什么需要"归一化"
 *  ------------------
 *  原文里的 "Hello, world!" 和 "hello world" 在字符层面并不相等,
 *  但它们是同一个句子。所以比较时不用原句, 而用归一化串 key:
 *      转小写 -> 非字母数字一律看成空格 -> 压缩连续空格 -> 去首尾空格
 *  显示的时候仍然用原句 raw, 所以不影响阅读。
 *
 *  断句规则(简化版, 写进报告 3.1 作为局限性)
 *  -----------------------------------------
 *  * '.' '!' '?' 后面是空白/引号/行尾, 才算句末;
 *  * 排除常见缩写: Mr. Dr. U.S. 等;
 *  * '.' 后面紧跟小写字母时不算句末(过滤 e.g. 这类情况);
 *  * 跨行句子会拼接, 空行视为段落结束并强制收尾。
 * ===================================================================== */
#include "common.h"

/* 判断 s[dot] 处的 '.' 是否属于缩写单词的一部分 */
static int isAbbrev(const char *s, int dot)
{
    int b = dot;

    while (b > 0 && isalpha((unsigned char)s[b - 1])) b--;

    int n = dot - b;
    if (n <= 0)  return 0;
    if (n == 1) {
        /* 单个字母: 只有大写才算缩写(U.S. 里的 "U."),
         * 小写多半是 "1960s." 这类, 应当算句末。 */
        return isupper((unsigned char)s[b]);
    }
    if (n >= 8)  return 0;          /* 太长的肯定不是缩写 */

    char w[16];
    for (int i = 0; i < n; i++) {
        w[i] = (char)tolower((unsigned char)s[b + i]);
    }
    w[n] = '\0';

    static const char *list[] = {
        "mr", "mrs", "ms", "dr", "prof", "st", "jr", "sr",
        "vs", "etc", "no", "fig", "inc", "ltd", "mt", "dept"
    };
    const int cnt = (int)(sizeof list / sizeof list[0]);

    for (int i = 0; i < cnt; i++) {
        if (strcmp(w, list[i]) == 0) return 1;
    }
    return 0;
}

/* 判断 s[i] 是不是一个句子的结尾字符 */
static int isSentEnd(const char *s, int i)
{
    char c = s[i];

    if (c != '.' && c != '!' && c != '?') return 0;

    char nx = s[i + 1];
    if (nx != '\0' && !isspace((unsigned char)nx) &&
        nx != '"' && nx != '\'' && nx != ')') {
        return 0;                   /* 小数点 "3.14"、省略号等 */
    }

    if (c == '.') {
        if (isAbbrev(s, i)) return 0;

        int j = i + 1;
        while (s[j] != '\0' && isspace((unsigned char)s[j])) j++;
        if (s[j] != '\0' && islower((unsigned char)s[j])) return 0;
    }
    return 1;
}

/* 生成归一化串 */
static char *makeKey(const char *raw)
{
    size_t cap = strlen(raw) + 1;           /* 输出一定不会比原文更长 */
    char *key = (char *)malloc(cap);
    if (key == NULL) return NULL;

    int n = 0;
    int pendingSpace = 0;

    for (const char *p = raw; *p != '\0'; p++) {
        unsigned char c = (unsigned char)*p;

        if (isalnum(c)) {
            if (pendingSpace && n > 0) key[n++] = ' ';
            pendingSpace = 0;
            key[n++] = (char)tolower(c);
        } else {
            pendingSpace = 1;               /* 标点/空白: 记一个待补的空格 */
        }
    }
    key[n] = '\0';
    return key;
}

/* 去掉首尾空白 */
static void trimInPlace(char *s)
{
    int i = 0;
    while (s[i] != '\0' && isspace((unsigned char)s[i])) i++;
    if (i > 0) {
        memmove(s, s + i, strlen(s + i) + 1);
    }

    int n = (int)strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) {
        s[--n] = '\0';
    }
}

/* 把 [s, s+len) 作为一个句子追加到 sl; lineMap 给出每个字符的来源行号 */
static int pushSentence(SentList *sl, const char *s, int len,
                        const int *lineMap)
{
    if (len <= 0) return 0;

    /* 跨行拼接时, 句子前面可能残留上一行句末后的空白。
     * 真正的起始行应取第一个非空白字符所在行, 而不是空白所在行。 */
    int off = 0;
    while (off < len && isspace((unsigned char)s[off])) off++;
    if (off >= len) return 0;
    int line = (lineMap != NULL) ? lineMap[off] : 1;
    s   += off;
    len -= off;

    char *raw = (char *)malloc((size_t)len + 1);
    if (raw == NULL) return 0;

    memcpy(raw, s, (size_t)len);
    raw[len] = '\0';
    trimInPlace(raw);
    if (raw[0] == '\0') {
        free(raw);
        return 0;
    }

    char *key = makeKey(raw);
    if (key == NULL || key[0] == '\0') {
        free(key);
        free(raw);
        return 0;
    }

    if (sl->cnt == sl->cap) {                   /* 动态扩容 */
        int nc = (sl->cap > 0) ? sl->cap * 2 : 64;
        Sentence *tmp = (Sentence *)realloc(sl->items,
                                            sizeof(Sentence) * (size_t)nc);
        if (tmp == NULL) {
            free(key);
            free(raw);
            return 0;
        }
        sl->items = tmp;
        sl->cap   = nc;
    }

    sl->items[sl->cnt].raw  = raw;
    sl->items[sl->cnt].key  = key;
    sl->items[sl->cnt].line = line;
    sl->items[sl->cnt].no   = sl->cnt + 1;
    sl->cnt++;
    return 1;
}

/* ---------------------------------------------------------------------
 * 逐行扫描, 遇到句末就把 [start, i) 切出来
 *
 * 跨行句子
 * --------
 * 英文文本常常按 78 列硬折行, 一个句子会被拆到两行里。
 * 如果只在一行内断句, "The quick brown\nfox jumps." 会被当成两个句子,
 * 后面比较重复句就会出错。所以这里用一个 carry 缓冲:
 * 一行读完若末尾没有句末符, 就把残余部分留到下一行拼起来再判断。
 * 为了在拼接后仍能显示每句真正的起始行, carry 同时保存
 * 每个字符来自第几行的映射 lineMap。
 * 空行视为段落的结束, 会把 carry 强行收尾。
 * ------------------------------------------------------------------ */
void splitSentences(const Doc *d, SentList *sl)
{
    char *carry = NULL;         /* 上一行没说完的部分 */
    int  *carryLines = NULL;    /* carry 中每个字符的来源行号 */

    sl->items = NULL;
    sl->cnt   = 0;
    sl->cap   = 0;

    for (int li = 0; li < d->lineCnt; li++) {
        const char *line = d->lines[li];

        /* ---- 空行: 段落结束, carry 收尾 ---- */
        int blank = 1;
        for (const char *q = line; *q != '\0'; q++) {
            if (!isspace((unsigned char)*q)) { blank = 0; break; }
        }
        if (blank) {
            if (carry != NULL) {
                pushSentence(sl, carry, (int)strlen(carry), carryLines);
                free(carry);
                free(carryLines);
                carry = NULL;
                carryLines = NULL;
            }
            continue;
        }

        /* ---- 接上上一行的残余 ---- */
        size_t clen = (carry != NULL) ? strlen(carry) : 0;
        size_t llen = strlen(line);
        size_t n = clen + ((carry != NULL) ? 1 : 0) + llen;
        char *buf = (char *)malloc(n + 1);
        int  *lineMap = (int *)malloc(sizeof(int) * ((n > 0) ? n : 1));

        if (buf == NULL || lineMap == NULL) {
            free(buf);
            free(lineMap);
            free(carry);
            free(carryLines);
            carry = NULL;
            carryLines = NULL;
            continue;
        }

        if (carry != NULL) {
            memcpy(buf, carry, clen);
            memcpy(lineMap, carryLines, sizeof(int) * clen);
            buf[clen] = ' ';
            lineMap[clen] = carryLines[clen - 1];
            memcpy(buf + clen + 1, line, llen);
            for (size_t k = 0; k < llen; k++) {
                lineMap[clen + 1 + k] = li + 1;
            }
            free(carry);
            free(carryLines);
            carry = NULL;
            carryLines = NULL;
        } else {
            memcpy(buf, line, llen);
            for (size_t k = 0; k < llen; k++) {
                lineMap[k] = li + 1;
            }
        }
        buf[n] = '\0';

        /* ---- 在本行(含拼接部分)里断句 ---- */
        int len = (int)strlen(buf);
        int start = 0;
        int i = 0;

        while (i < len) {
            if (isSentEnd(buf, i)) {
                int j = i + 1;
                /* 句末引号、右括号跟着句子走 */
                while (j < len && (buf[j] == '"' || buf[j] == '\'' ||
                                   buf[j] == ')')) {
                    j++;
                }

                pushSentence(sl, buf + start, j - start, lineMap + start);
                start = j;
                i = j;
            } else {
                i++;
            }
        }

        if (start < len) {                  /* 末尾没说完, 留到下一行 */
            size_t remain = (size_t)(len - start);
            char *nc = (char *)malloc(remain + 1);
            int  *nl = (int *)malloc(sizeof(int) * remain);
            if (nc != NULL && nl != NULL) {
                memcpy(nc, buf + start, remain);
                nc[remain] = '\0';
                memcpy(nl, lineMap + start, sizeof(int) * remain);
                carry = nc;
                carryLines = nl;
            } else {
                free(nc);
                free(nl);
            }
        }
        free(buf);
        free(lineMap);
    }

    if (carry != NULL) {                    /* 文件最后还有残留 */
        pushSentence(sl, carry, (int)strlen(carry), carryLines);
        free(carry);
        free(carryLines);
    }
}

void freeSentList(SentList *sl)
{
    if (sl == NULL) return;

    for (int i = 0; i < sl->cnt; i++) {
        free(sl->items[i].raw);
        free(sl->items[i].key);
    }
    free(sl->items);
    sl->items = NULL;
    sl->cnt   = 0;
    sl->cap   = 0;
}
