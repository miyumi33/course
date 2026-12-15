/* =====================================================================
 *  common.h  ---  文本相似度计算(研讨题目 8) 公共类型与接口声明
 *  课程 : C语言程序设计(强)
 *  编译 : gcc -std=c17 -Wall -Wextra
 * ===================================================================== */
#ifndef TEXTSIM_COMMON_H
#define TEXTSIM_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

#define MAX_WORD_LEN   64      /* 单个单词的缓冲上限 */
#define SHOW_LIMIT     20      /* 列表类结果最多显示的条数 */

/* ------------------------- 一篇文章 ------------------------- */
typedef struct {
    char  *buf;        /* 全文缓冲; 每个换行已被替换成 '\0' */
    char **lines;      /* 指向每一行的行首 */
    int    lineCnt;    /* 行数 */
    long   charCnt;    /* 字符数(不含换行, 不计 BOM) */
    char   path[512];  /* 实际打开的文件路径 */
} Doc;

/* --------------------------- 句子 --------------------------- */
typedef struct {
    char *raw;   /* 原句, 用于显示 */
    char *key;   /* 归一化串: 小写 + 去标点 + 压缩空白, 用于比较 */
    int   line;  /* 起始行号, 从 1 起 */
    int   no;    /* 本篇内的句序号, 从 1 起 */
} Sentence;

typedef struct {
    Sentence *items;
    int       cnt;
    int       cap;      /* 已分配的容量 */
} SentList;

/* --------------------------- 词表 --------------------------- */
typedef struct {
    char *word;         /* 已转小写 */
    int   freq;         /* 出现次数 */
} WordFreq;

typedef struct {
    WordFreq *items;
    int       cnt;
    int       cap;
} Vocab;

/* ------------- 排序用的"归一化串 + 原下标"引用 ------------- */
typedef struct {
    const char *key;
    int         idx;
} KeyRef;

/* --------------------- 句子集合的比较结果 --------------------- */
typedef struct {
    int *matchA;  int *matchB;  int nMatch;   /* 两篇共有的句子 */
    int *onlyA;   int  nOnlyA;                /* 只在 A 中 */
    int *onlyB;   int  nOnlyB;                /* 只在 B 中 */
} CmpResult;

/* ---------------------- 词表比较的结果 ----------------------- */
typedef struct {
    const char **common;  int *freqA;  int *freqB;  int nCommon;
    const char **onlyA;   int *freqOnlyA;           int nOnlyA;
    const char **onlyB;   int *freqOnlyB;           int nOnlyB;
} VocabCmp;

/* --------------------------- 统计 --------------------------- */
typedef struct {
    int  lineCnt;        /* 行数 */
    long charCnt;        /* 字符数 */
    int  sentCnt;        /* 句子数 */
    long wordCnt;        /* 单词总数(含重复) */
    int  vocabCnt;       /* 不同单词数 */
    int  maxLineLen;     /* 最长行的显示宽度 */
    int  maxLineNo;      /* 最长行所在行号 */
} Stats;

/* ---------------------- 一篇文章 + 派生数据 ---------------------- */
typedef struct {
    Doc      doc;
    SentList sent;
    Vocab    vocab;      /* 全部单词 */
    Vocab    content;    /* 去掉停用词之后的实词(可选功能用) */
    Stats    stat;
} Article;

/* ------------------------- 一对文章 ------------------------- */
typedef struct {
    Article a;
    Article b;
    int     filterStop;  /* 1 = 词级指标只统计实词 */
    int     approxMode;  /* 1 = 额外列出近似句对(可选) */
    double  approxThreshold; /* 近似句的词集合 Jaccard 阈值 */
} Pair;

/* --------------------- 近似重复句(可选功能) --------------------- */
typedef struct {
    int    ai;           /* A 句下标 */
    int    bi;           /* B 句下标 */
    double score;        /* 两句词集合的 Jaccard 相似度 */
} ApproxPair;

typedef struct {
    ApproxPair *items;
    int         cnt;
} ApproxPairs;

/* --------------------------- fileio.c --------------------------- */
char *dupStr(const char *s);
int   loadDoc(const char *name, Doc *d);
void  freeDoc(Doc *d);

/* -------------------------- textstat.c -------------------------- */
void  buildVocab(const Doc *d, Vocab *v);
void  buildContentVocab(const Doc *d, Vocab *v);   /* 跳过停用词 */
void  freeVocab(Vocab *v);
void  computeStats(const Doc *d, const SentList *sl, const Vocab *v, Stats *st);

/* -------------------------- sentence.c -------------------------- */
void  splitSentences(const Doc *d, SentList *sl);
void  freeSentList(SentList *sl);

/* --------------------------- compare.c -------------------------- */
int        cmpKeyRef(const void *a, const void *b);
void       makeKeyRefs(const SentList *sl, KeyRef **out, int *n);
int        dedupeKeyRefs(KeyRef *refs, int n);
CmpResult  cmpSentSet(const KeyRef *a, int na, const KeyRef *b, int nb);
void       freeCmpResult(CmpResult *r);
VocabCmp   cmpVocab(const Vocab *a, const Vocab *b);
void       freeVocabCmp(VocabCmp *c);
double     keyJaccard(const char *keyA, const char *keyB);
ApproxPairs findApproxPairs(const SentList *a, const SentList *b, double threshold);
void       freeApproxPairs(ApproxPairs *ap);

/* ------------------------- similarity.c ------------------------- */
double      simJaccard(int inter, int sizeA, int sizeB);
double      simCosine(const Vocab *a, const Vocab *b);
double      simLengthCloseness(long a, long b);
double      simComposite(double jw, double cs, double js, double lc);
const char *simVerdict(double s);

/* ---------------------------- report.c --------------------------- */
void reportStats(const Pair *p);        /* 要求 1 */
void reportCommon(const Pair *p);       /* 要求 2 */
void reportDiff(const Pair *p);         /* 要求 3 */
void reportSimilarity(const Pair *p);   /* 要求 4 */
int  exportResult(const Pair *p, const char *path); /* 导出 TXT/CSV */

#endif /* TEXTSIM_COMMON_H */
