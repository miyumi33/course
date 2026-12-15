/* =====================================================================
 *  main.c  ---  程序入口: 读入文件、建立派生数据、菜单调度
 *
 *  编译: gcc -std=c17 -Wall -Wextra *.c -o TextSim
 *  运行: TextSim                       (交互式, 默认 data/a1.txt 与 a2.txt)
 *        TextSim a1.txt a2.txt         (命令行直接对比, 跑完退出)
 *        TextSim a1.txt a2.txt [选项]  (支持 -f / -a / -t / -o, 详见 --help)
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
    p->approxMode = 0;                 /* 默认不开启近似句匹配 */
    p->approxThreshold = 0.50;         /* 近似句的词集合 Jaccard 阈值 */

    splitSentences(&p->a.doc, &p->a.sent);
    splitSentences(&p->b.doc, &p->b.sent);

    computeStats(&p->a.doc, &p->a.sent, &p->a.vocab, &p->a.stat);
    computeStats(&p->b.doc, &p->b.sent, &p->b.vocab, &p->b.stat);

    return 1;
}

static void showMenu(int filterStop, int approxMode, double approxThreshold)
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
    printf("    7. 切换近似句匹配        [当前: %s, 阈值 %.2f]\n",
           approxMode ? "开" : "关", approxThreshold);
    printf("    8. 导出结果 (TXT / CSV)\n");
    printf("    0. 退出程序\n");
    printRule('=', 66);
}

static void printUsage(const char *prog)
{
    printf("用法:\n");
    printf("  %s                         交互式菜单\n", prog);
    printf("  %s 文件A 文件B              批量输出 1 - 4 后退出\n", prog);
    printf("  %s 文件A 文件B [选项]       批量输出并可选导出\n\n", prog);
    printf("选项:\n");
    printf("  -f, --filter         词级指标过滤停用词(句子指标不变)\n");
    printf("  -a, --approx         额外列出近似句对(不改变默认精确匹配口径)\n");
    printf("  -t, --threshold X    近似句的词集合 Jaccard 阈值, 0.0-1.0\n");
    printf("                       (默认 0.50; 使用 -t 会自动开启近似匹配)\n");
    printf("  -o, --export 文件    导出结果; 后缀 .csv 输出 CSV, 其余输出 TXT\n");
    printf("  -h, --help           显示本帮助\n\n");
    printf("示例:\n");
    printf("  %s data/a1.txt data/a2.txt -a -t 0.5 -o result.csv\n", prog);
    printf("  %s data/a1.txt data/b1.txt -f -o result.txt\n", prog);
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

    if (argc >= 2 &&
        (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)) {
        printf("\n");
        printUsage(argv[0]);
        printf("\n");
        return 0;
    }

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

    /* ---------------- 解析命令行选项 ---------------- */
    int  exportRequested = 0;
    char exportPath[512] = "";

    for (int i = 3; i < argc; i++) {
        if (strcmp(argv[i], "-f") == 0 || strcmp(argv[i], "--filter") == 0) {
            p.filterStop = 1;
        } else if (strcmp(argv[i], "-a") == 0 ||
                   strcmp(argv[i], "--approx") == 0) {
            p.approxMode = 1;
        } else if (strcmp(argv[i], "-t") == 0 ||
                   strcmp(argv[i], "--threshold") == 0) {
            if (i + 1 >= argc) {
                printf("  [!] 选项 %s 缺少阈值参数。\n\n", argv[i]);
                printUsage(argv[0]);
                freeArticle(&p.a);
                freeArticle(&p.b);
                return 2;
            }
            const char *arg = argv[++i];
            char *end = NULL;
            double v = strtod(arg, &end);
            while (end != NULL && *end != '\0' &&
                   isspace((unsigned char)*end)) {
                end++;
            }
            if (end == arg || end == NULL || *end != '\0' ||
                v < 0.0 || v > 1.0) {
                printf("  [!] 阈值无效: %s (应为 0.0 - 1.0 的小数)\n\n", arg);
                printUsage(argv[0]);
                freeArticle(&p.a);
                freeArticle(&p.b);
                return 2;
            }
            p.approxThreshold = v;
            p.approxMode = 1;
        } else if (strcmp(argv[i], "-o") == 0 ||
                   strcmp(argv[i], "--export") == 0) {
            if (i + 1 >= argc) {
                printf("  [!] 选项 %s 缺少导出文件名。\n\n", argv[i]);
                printUsage(argv[0]);
                freeArticle(&p.a);
                freeArticle(&p.b);
                return 2;
            }
            const char *arg = argv[++i];
            if (strlen(arg) >= sizeof exportPath) {
                printf("  [!] 导出路径过长。\n\n");
                freeArticle(&p.a);
                freeArticle(&p.b);
                return 2;
            }
            snprintf(exportPath, sizeof exportPath, "%s", arg);
            exportRequested = 1;
        } else {
            printf("  [!] 未知选项: %s\n\n", argv[i]);
            printUsage(argv[0]);
            freeArticle(&p.a);
            freeArticle(&p.b);
            return 2;
        }
    }

    printf("\n  已读入:\n");
    printf("    A = %s   (%d 行, %ld 个单词, %d 句)\n",
           p.a.doc.path, p.a.doc.lineCnt, p.a.stat.wordCnt, p.a.sent.cnt);
    printf("    B = %s   (%d 行, %ld 个单词, %d 句)\n\n",
           p.b.doc.path, p.b.doc.lineCnt, p.b.stat.wordCnt, p.b.sent.cnt);

    if (p.filterStop) {
        printf("  停用词过滤: 开 —— 词级指标只统计实词(已排除 %d 个停用词)\n",
               stopwordCount());
    }
    if (p.approxMode) {
        printf("  近似句匹配: 开 —— 词集合 Jaccard >= %.4f"
               " (仅辅助展示，不改变综合相似度口径)\n", p.approxThreshold);
    }
    if (p.filterStop || p.approxMode) {
        printf("\n");
    }

    /* ---------------- 命令行模式: 一次跑完 ---------------- */
    if (batch) {
        reportStats(&p);
        reportCommon(&p);
        reportDiff(&p);
        reportSimilarity(&p);

        if (exportRequested) {
            if (!exportResult(&p, exportPath)) {
                printf("  [!] 导出失败: %s\n\n", exportPath);
                freeArticle(&p.a);
                freeArticle(&p.b);
                return 1;
            }
            printf("  结果已导出: %s\n\n", exportPath);
        }

        freeArticle(&p.a);
        freeArticle(&p.b);
        return 0;
    }

    /* ---------------- 交互模式: 菜单循环 ---------------- */
    int running = 1;

    while (running) {
        showMenu(p.filterStop, p.approxMode, p.approxThreshold);

        int choice = promptInt("  请选择 [0-8]: ", 0, 8, 0);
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
        case 7: {
            p.approxMode = !p.approxMode;
            printf("  近似句匹配已%s。\n", p.approxMode ? "开启" : "关闭");
            if (p.approxMode) {
                char def[32];
                char input[32];
                snprintf(def, sizeof def, "%.2f", p.approxThreshold);
                promptLine("  近似阈值 (0.00 - 1.00): ", input,
                           (int)sizeof input, def);

                char *end = NULL;
                double v = strtod(input, &end);
                while (end != NULL && *end != '\0' &&
                       isspace((unsigned char)*end)) {
                    end++;
                }
                if (end != input && end != NULL && *end == '\0' &&
                    v >= 0.0 && v <= 1.0) {
                    p.approxThreshold = v;
                } else {
                    printf("  [!] 阈值无效，沿用 %.2f。\n", p.approxThreshold);
                }
                printf("  查找重复句子时会额外列出词集合 Jaccard >= %.2f "
                       "的近似句。\n", p.approxThreshold);
                printf("  精确匹配结果和综合相似度口径不变。\n");
            }
            printf("  请重新执行 2 或 4 查看效果。\n\n");
            break;
        }
        case 8: {
            char path[256];
            promptLine("  导出文件名 (如 result.txt 或 result.csv): ",
                       path, (int)sizeof path, "result.txt");
            if (exportResult(&p, path)) {
                printf("  结果已导出: %s\n\n", path);
            } else {
                printf("  [!] 导出失败: %s\n\n", path);
            }
            break;
        }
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
