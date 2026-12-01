/* =====================================================================
 *  ui.c  ---  控制台输出/输入小工具
 * ===================================================================== */
#include "common.h"
#include "ui.h"

/* ---------------------------------------------------------------------
 * 计算显示宽度
 * 说明: 程序源码为 UTF-8, 一个汉字占 3 字节, 但在终端上占 2 列。
 *       printf("%-20s") 按"字节数"补空格, 对中文会错位, 所以自己算宽度。
 * ------------------------------------------------------------------ */
int dispWidth(const char *s)
{
    int w = 0;
    const unsigned char *p = (const unsigned char *)s;

    while (*p != '\0') {
        if (*p < 0x80) {                    /* 单字节 ASCII */
            w += 1; p += 1;
        } else if ((*p & 0xE0) == 0xC0) {   /* 2 字节 UTF-8 */
            w += 1; p += 2;
        } else if ((*p & 0xF0) == 0xE0) {   /* 3 字节 UTF-8: 汉字/全角 */
            w += 2; p += 3;
        } else if ((*p & 0xF8) == 0xF0) {   /* 4 字节 UTF-8 */
            w += 2; p += 4;
        } else {                            /* 非法字节, 跳过 */
            w += 1; p += 1;
        }
    }
    return w;
}

void padRight(const char *s, int width)
{
    int w = dispWidth(s);

    printf("%s", s);
    for (int i = w; i < width; i++) {
        putchar(' ');
    }
}

void printRule(char ch, int width)
{
    for (int i = 0; i < width; i++) {
        putchar(ch);
    }
    putchar('\n');
}

void printTitle(const char *title)
{
    printRule('=', 66);
    printf("  %s\n", title);
    printRule('=', 66);
}

void printTrunc(const char *s, int maxWidth)
{
    int w = 0;
    const unsigned char *p = (const unsigned char *)s;

    while (*p != '\0') {
        int bytes, cols;

        if (*p < 0x80)             { bytes = 1; cols = 1; }
        else if ((*p & 0xE0) == 0xC0) { bytes = 2; cols = 1; }
        else if ((*p & 0xF0) == 0xE0) { bytes = 3; cols = 2; }
        else if ((*p & 0xF8) == 0xF0) { bytes = 4; cols = 2; }
        else                          { bytes = 1; cols = 1; }

        if (w + cols > maxWidth) {      /* 放不下了, 截断 */
            printf("...");
            return;
        }
        fwrite(p, 1, (size_t)bytes, stdout);
        w += cols;
        p += bytes;
    }
}

void printBar(double ratio, int width)
{
    if (ratio < 0.0) ratio = 0.0;
    if (ratio > 1.0) ratio = 1.0;

    int fill = (int)(ratio * (double)width + 0.5);

    putchar('[');
    for (int i = 0; i < width; i++) {
        putchar(i < fill ? '#' : '-');
    }
    printf("] %5.1f%%", ratio * 100.0);
}

int promptInt(const char *prompt, int lo, int hi, int defVal)
{
    char line[128];

    for (;;) {
        printf("%s", prompt);
        fflush(stdout);

        if (fgets(line, sizeof line, stdin) == NULL) {
            return defVal;
        }

        char *p = line;
        while (*p == ' ' || *p == '\t') p++;

        if (*p == '\n' || *p == '\r' || *p == '\0') {   /* 直接回车 */
            return defVal;
        }

        char *end = NULL;
        long v = strtol(p, &end, 10);

        if (end != p) {                                  /* 至少读到一个数字 */
            char *q = end;
            while (*q == ' ' || *q == '\t') q++;
            if ((*q == '\n' || *q == '\r' || *q == '\0') && v >= lo && v <= hi) {
                return (int)v;
            }
        }
        printf("  [!] 输入无效, 请输入 %d ~ %d 之间的整数\n", lo, hi);
    }
}

void promptLine(const char *prompt, char *buf, int cap, const char *defVal)
{
    printf("%s", prompt);
    fflush(stdout);

    if (fgets(buf, cap, stdin) == NULL) {
        snprintf(buf, (size_t)cap, "%s", defVal);
        return;
    }

    size_t n = strlen(buf);
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) {
        buf[--n] = '\0';
    }
    if (n == 0) {
        snprintf(buf, (size_t)cap, "%s", defVal);
    }
}
