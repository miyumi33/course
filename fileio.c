/* =====================================================================
 *  fileio.c  ---  读文件 / 释放
 *
 *  设计要点
 *  ----------
 *  1) 用 "rb" 打开, 自己处理换行: Windows 文本模式下 fgets 会留下 '\r',
 *     若不清掉, 两篇完全相同的文章 strcmp 也会判为不相等(最常见的坑)。
 *  2) 一次性把整个文件读进内存, 再把每个 '\n' 改成 '\0', 行首指针存进
 *     lines[] 数组 —— 每行不必单独 malloc, 释放时只要 free 两次。
 *  3) 跳过 UTF-8 BOM(EF BB BF), 否则第一行第一个单词会被污染。
 * ===================================================================== */
#include "common.h"

/* 复制一个字符串(strdup 是 POSIX 函数, 严格 -std=c17 下不保证有声明) */
char *dupStr(const char *s)
{
    if (s == NULL) return NULL;

    size_t n = strlen(s) + 1;
    char *p = (char *)malloc(n);
    if (p != NULL) {
        memcpy(p, s, n);
    }
    return p;
}

/* ---------------------------------------------------------------------
 * 打开文件: 先按给出的名字开, 失败再依次尝试 data/ ../data/ ../../data/。
 * 这样无论 Code::Blocks 的"执行工作目录"设成什么, 都能找到测试数据。
 * ------------------------------------------------------------------ */
static FILE *openWithFallback(const char *name, char *resolved, size_t cap)
{
    static const char *prefix[] = { "", "data/", "../data/", "../../data/" };
    const int nCase = (int)(sizeof prefix / sizeof prefix[0]);

    for (int i = 0; i < nCase; i++) {
        snprintf(resolved, cap, "%s%s", prefix[i], name);
        FILE *fp = fopen(resolved, "rb");
        if (fp != NULL) {
            return fp;
        }
    }

    snprintf(resolved, cap, "%s", name);
    return NULL;
}

/* 统计 UTF-8 字符串的字符(码位)个数: 非"后续字节"(0x80~0xBF)即一个字 */
static long countCodePoints(const char *s)
{
    long n = 0;
    const unsigned char *p = (const unsigned char *)s;

    while (*p != '\0') {
        if ((*p & 0xC0) != 0x80) n++;
        p++;
    }
    return n;
}

/* ---------------------------------------------------------------------
 * 读入一篇文本
 * 返回值: 1 成功, 0 失败
 * ------------------------------------------------------------------ */
int loadDoc(const char *name, Doc *d)
{
    memset(d, 0, sizeof(*d));

    char resolved[512];
    FILE *fp = openWithFallback(name, resolved, sizeof resolved);
    if (fp == NULL) {
        return 0;
    }
    snprintf(d->path, sizeof d->path, "%s", resolved);

    /* ---- 取文件长度 ---- */
    if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return 0; }
    long size = ftell(fp);
    if (size < 0) { fclose(fp); return 0; }
    rewind(fp);

    /* ---- 整个读进内存 ---- */
    char *buf = (char *)malloc((size_t)size + 1);
    if (buf == NULL) { fclose(fp); return 0; }

    size_t got = fread(buf, 1, (size_t)size, fp);
    fclose(fp);
    buf[got] = '\0';

    /* ---- 跳过 UTF-8 BOM ---- */
    long begin = 0;
    if (got >= 3 &&
        (unsigned char)buf[0] == 0xEF &&
        (unsigned char)buf[1] == 0xBB &&
        (unsigned char)buf[2] == 0xBF) {
        begin = 3;
    }

    /* ---- 按 '\n' 切行 ---- */
    int cap = 64;
    char **lines = (char **)malloc(sizeof(char *) * (size_t)cap);
    if (lines == NULL) { free(buf); return 0; }

    int lineCnt = 0;
    long pos = begin;
    long last = (long)got;

    while (pos < last) {
        long head = pos;
        while (pos < last && buf[pos] != '\n') pos++;
        long tail = pos;                         /* tail 指向 '\n' 或串尾 */

        if (tail > head && buf[tail - 1] == '\r') {
            tail--;                              /* 去掉 CRLF 中的 '\r' */
        }
        buf[tail] = '\0';

        if (pos < last) pos++;                   /* 跳过 '\n' */

        d->charCnt += countCodePoints(buf + head);

        if (lineCnt == cap) {                    /* 行指针数组扩容 */
            cap *= 2;
            char **tmp = (char **)realloc(lines, sizeof(char *) * (size_t)cap);
            if (tmp == NULL) { free(lines); free(buf); return 0; }
            lines = tmp;
        }
        lines[lineCnt++] = buf + head;
    }

    d->buf     = buf;
    d->lines   = lines;
    d->lineCnt = lineCnt;
    return 1;
}

void freeDoc(Doc *d)
{
    if (d == NULL) return;

    free(d->lines);
    free(d->buf);
    d->lines   = NULL;
    d->buf     = NULL;
    d->lineCnt = 0;
    d->charCnt = 0;
}
