/* =====================================================================
 *  ui.h  ---  控制台输出与输入的小工具(对齐、进度条、菜单输入)
 * ===================================================================== */
#ifndef TEXTSIM_UI_H
#define TEXTSIM_UI_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* 字符串在终端上占多少列: ASCII 1 列, 汉字/全角 2 列 */
int  dispWidth(const char *s);

/* 输出 s, 不足 width 列时补空格(中文表格对齐的关键) */
void padRight(const char *s, int width);

/* 输出一整行分隔符 */
void printRule(char ch, int width);

/* 输出带上下分隔线的标题 */
void printTitle(const char *title);

/* 输出 s, 超过 maxWidth 列则截断并加 "..." */
void printTrunc(const char *s, int maxWidth);

/* 输出比例条, 例如 [######----]  62.5% */
void printBar(double ratio, int width);

/* 读一个 [lo, hi] 区间内的整数; 直接回车返回 defVal, 非法输入会提示重输 */
int  promptInt(const char *prompt, int lo, int hi, int defVal);

/* 读一行字符串; 直接回车返回 defVal */
void promptLine(const char *prompt, char *buf, int cap, const char *defVal);

#endif /* TEXTSIM_UI_H */
