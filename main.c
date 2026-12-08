/* =====================================================================
 *  main.c  ---  程序入口: 读入文件、建立派生数据、菜单调度
 *
 *  编译: gcc -std=c17 -Wall -Wextra *.c -o TextSim
 *  运行: TextSim                       (交互式, 默认 data/a1.txt 与 a2.txt)
 *        TextSim a1.txt a2.txt         (命令行直接对比, 跑完退出)
 * ===================================================================== */
#include "common.h"
#include "ui.h"
#include "stopword.h"

/* ---------------------------------------------------------------------
 * 释放一篇文章占用的所有内存
 * ------------------------------------------------------------------ */
static void freeArticle(Article *ar)
{
    freeSentList(&ar->sent);
    freeVocab(&ar->vocab);
    freeVocab(&ar->content);
    freeDoc(&ar->doc);
}

/* ---------------------------------------------------------------------
 * 读入两篇文章, 并准备好后续要用的全部派生数据
 * 返回 1 成功, 0 失败
 * ------------------------------------------------------------------ */
static int buildPair(Pair *p, const char *fileA, const char *fileB)
{
    memset(p, 0, sizeof(*p));

    if (!loadDoc(fileA, &p->a.doc)) {
        printf("\n  [!] 打不开文件: %s\n", fileA);
        return 0;
    }
    if (!loadDoc(fileB, &p->b.doc)) {
        printf("\n  [!] 打不开文件: %s\n", fileB);
        freeDoc(&p->a.doc);
        return 0;
    }

    buildVocab(&p->a.doc, &p->a.vocab);
    buildVocab(&p->b.doc, &p->b.vocab);

    buildContentVocab(&p->a.doc, &p->a.content);
    buildContentVocab(&p->b.doc, &p->b.content);

    p->filterStop = 0;                 /* 默认不过滤，与报告中的结果一致 */

    splitSentences(&p->a.doc, &p->a.sent);
    splitSentences(&p->b.doc, &p->b.sent);

    computeStats(&p->a.doc, &p->a.sent, &p->a.vocab, &p->a.stat);
    computeStats(&p->b.doc, &p->b.sent, &p->b.vocab, &p->b.stat);

    return 1;
}

static void showMenu(int filterStop)
{
    printRule('=', 66);
    printf("  功  能  菜  单\n");
    printRule('=', 66);
    printf("    1. 统计两篇文章 (行数 / 字符数 / 单词数)\n");
    printf("    2. 查找两篇文章重复(共有)的句子\n");
    printf("    3. 比较两篇文章的不同之处\n");
    printf("    4. 比较相同之处并计算相似度\n");
    printf("    5. 依次执行 1 - 4  (一键演示)\n");
    printf("    6. 切换停用词过滤        [当前: %s]\n", filterStop ? "开" : "关");
    printf("    0. 退出程序\n");
    printRule('=', 66);
}

int main(int argc, char *argv[])
{
#ifdef _WIN32
    /* 源码是 UTF-8, 让控制台也按 UTF-8 解释, 否则中文输出是乱码 */
    system("chcp 65001 > nul");
#endif

    printf("\n");
    printTitle("研讨题目 8 : 文本相似度计算");
    printf("  C语言程序设计(强) 课程研讨报告  |  比较两篇英文文章的相似度\n");

    /* ---------------- 取得两个文件名 ---------------- */
    char fileA[256];
    char fileB[256];
    int  batch = 0;

    if (argc >= 3) {                       /* 命令行方式: 直接给两个文件名 */
        snprintf(fileA, sizeof fileA, "%s", argv[1]);
        snprintf(fileB, sizeof fileB, "%s", argv[2]);
        batch = 1;
    } else {                               /* 交互方式: 直接回车用默认测试数据 */
        printf("\n  提示: 直接回车即使用默认测试文件 a1.txt / a2.txt\n");
        promptLine("  文章 A 的文件名: ", fileA, (int)sizeof fileA, "a1.txt");
        promptLine("  文章 B 的文件名: ", fileB, (int)sizeof fileB, "a2.txt");
    }

    /* ---------------- 读入并预处理 ---------------- */
    Pair p;
    if (!buildPair(&p, fileA, fileB)) {
        printf("  (请确认文件存在, 或把测试数据放在 data/ 目录下)\n\n");
        return 1;
    }

    /* 命令行第三个参数 -f / --filter 打开停用词过滤，方便批量对比 */
    if (argc >= 4 &&
        (strcmp(argv[3], "-f") == 0 || strcmp(argv[3], "--filter") == 0)) {
        p.filterStop = 1;
    }

    printf("\n  已读入:\n");
    printf("    A = %s   (%d 行, %ld 个单词, %d 句)\n",
           p.a.doc.path, p.a.doc.lineCnt, p.a.stat.wordCnt, p.a.sent.cnt);
    printf("    B = %s   (%d 行, %ld 个单词, %d 句)\n\n",
           p.b.doc.path, p.b.doc.lineCnt, p.b.stat.wordCnt, p.b.sent.cnt);

    if (p.filterStop) {
        printf("  停用词过滤: 开 —— 词级指标只统计实词(已排除 %d 个停用词)\n\n",
               stopwordCount());
    }

    /* ---------------- 命令行模式: 一次跑完 ---------------- */
    if (batch) {
        reportStats(&p);
        reportCommon(&p);
        reportDiff(&p);
        reportSimilarity(&p);

        freeArticle(&p.a);
        freeArticle(&p.b);
        return 0;
    }

    /* ---------------- 交互模式: 菜单循环 ---------------- */
    int running = 1;

    while (running) {
        showMenu(p.filterStop);

        int choice = promptInt("  请选择 [0-6]: ", 0, 6, 0);
        printf("\n");

        switch (choice) {
        case 1:
            reportStats(&p);
            break;
        case 2:
            reportCommon(&p);
            break;
        case 3:
            reportDiff(&p);
            break;
        case 4:
            reportSimilarity(&p);
            break;
        case 5:
            reportStats(&p);
            reportCommon(&p);
            reportDiff(&p);
            reportSimilarity(&p);
            break;
        case 6:
            p.filterStop = !p.filterStop;
            printf("  停用词过滤已%s。\n", p.filterStop ? "开启" : "关闭");
            if (p.filterStop) {
                printf("  词级指标只统计实词(共 %d 个停用词被排除)，"
                       "句级指标不受影响。\n", stopwordCount());
            }
            printf("  请重新执行 2 - 4 查看效果。\n\n");
            break;
        case 0:
        default:
            running = 0;
            printf("  程序结束, 再见!\n\n");
            break;
        }
    }

    freeArticle(&p.a);
    freeArticle(&p.b);
    return 0;
}
