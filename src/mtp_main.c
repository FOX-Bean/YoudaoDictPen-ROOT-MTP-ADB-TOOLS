#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include "mtp_impl.h"

#ifndef MOCK
#include <io.h>
#endif

static const char UI_BANNER[] =
    " __  __ _____ ____      _____ ___   ___  _     \n"
    "|  \\/  |_   _|  _ \\    |_   _/ _ \\ / _ \\| |    \n"
    "| |\\/| | | | | |_) |     | || | | | | | | |    \n"
    "| |  | | | | |  __/      | || |_| | |_| | |___ \n"
    "|_|  |_| |_| |_|         |_| \\___/ \\___/|_____|";
static const char UI_SUB[] = "\n Release Candidate v0.4.3";
static const char UI_MENU_TITLE[] = "请选择序号：\n";
static const char UI_MENU_G1[] = "[普通系列破解]\n";
static const char UI_MENU_1[] = "  1、临时 ROOT";
static const char UI_MENU_2[] = "  2、ADB ROOT 固化";
static const char UI_MENU_3[] = "  3、注入 ROOT 并且固化\n";
static const char UI_MENU_GX[] = "[X8系列破解]\n";
static const char UI_MENU_4[] = "  4、X8 解锁";
static const char UI_MENU_SEP[] =
    "- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - ";
static const char UI_MENU_0[] = "  0、退出工具箱";
static const char UI_MENU_PROMPT[] = "请输入序号 [0-4]: ";
static const char UI_MENU_INVALID[] = "无效序号，请重新输入";
static const char UI_ASK_YN_INVALID[] = "请输入 Y 或 N";
static const char UI_CONFIRM_TEMP[] =
    "请确认设备处于 MTP/WinUSB 模式，若开启了 ADB 调试请关机并且重启词典笔 [Y/N]: ";
static const char UI_CONFIRM_BOTH[] =
    "确保笔端开启 ADB 调试后重新插拔线,然后确认是否执行 ADB 固化操作[Y/N]: ";
static const char UI_CANCEL_TEMP[] = "已取消临时注入";
static const char UI_CANCEL[] = "已取消";
static const char UI_SKIP_PERSIST[] = "已跳过 ADB 固化";
static const char UI_RETURN_MENU[] = "按回车键返回菜单...";
static const char UI_EXIT_PROMPT[] = "按回车键退出";
static const char UI_YES[] = "y";
static const char UI_YES2[] = "yes";
static const char UI_NO[] = "n";
static const char UI_NO2[] = "no";
#ifndef MOCK
static const char UI_C_SKY[] = "\x1b[96m";
static const char UI_C_RED[] = "\x1b[91m";
static const char UI_C_GREEN[] = "\x1b[92m";
static const char UI_C_GOLD[] = "\x1b[93m";
static const char UI_C_RESET[] = "\x1b[0m";
#endif
static const char UI_C_CLEAR[] = "\x1b[2J\x1b[H";

#ifndef MOCK
int main(void)
{
    return mtp_main();
}
#endif

#ifndef MOCK
int uprintf(const char *fmt, ...)
{
    char buf[8200];
    wchar_t wbuf[8200];
    int n, wn;
    va_list ap;
    DWORD dw;
    HANDLE h;
    va_start(ap, fmt);
    n = vsnprintf(buf, (size_t)sizeof(buf), fmt, ap);
    va_end(ap);
    if (n < 0)
        return n;
    if (n > (int)sizeof(buf) - 1)
        n = (int)sizeof(buf) - 1;
    h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h != INVALID_HANDLE_VALUE && h != NULL &&
        GetFileType(h) == FILE_TYPE_CHAR) {
        wn = MultiByteToWideChar(CP_UTF8, 0, buf, n, wbuf, (int)(sizeof(wbuf) / sizeof(wbuf[0])));
        if (wn > 0) {
            WriteConsoleW(h, wbuf, (DWORD)wn, &dw, NULL);
            return n;
        }
    }
    fwrite(buf, 1, (size_t)n, stdout);
    return n;
}
#else
int uprintf(const char *fmt, ...)
{
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = vprintf(fmt, ap);
    va_end(ap);
    return r;
}
#endif

char g_sky[64] = { 0 };
char g_red[64] = { 0 };
char g_green[64] = { 0 };
char g_yellow[64] = { 0 };
char g_reset[64] = { 0 };
int g_use_color = 0;

void enable_ansi(void)
{
#ifdef MOCK
    g_use_color = 0;
#else
    DWORD m = 0;
    HANDLE h;
    int ok = 0;
    if (!isatty(_fileno(stdout)))
        return;
    h = GetStdHandle((DWORD)-11);
    if (h != INVALID_HANDLE_VALUE && h != NULL) {
        if (GetConsoleMode(h, &m)) {
            if (SetConsoleMode(h, m | 0x0004))
                ok = 1;
        }
    }
    if (!ok) {
        system("");
        ok = 1;
    }
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    setvbuf(stdout, NULL, _IONBF, 0);
    if (ok) {
        g_use_color = 1;
        snprintf(g_sky, sizeof(g_sky), "%s", UI_C_SKY);
        snprintf(g_red, sizeof(g_red), "%s", UI_C_RED);
        snprintf(g_green, sizeof(g_green), "%s", UI_C_GREEN);
        snprintf(g_yellow, sizeof(g_yellow), "%s", UI_C_GOLD);
        snprintf(g_reset, sizeof(g_reset), "%s", UI_C_RESET);
    }
#endif
}

void do_clear(void)
{
    if (g_use_color) {
        uprintf("%s", UI_C_CLEAR);
        fflush(stdout);
        return;
    }
#ifdef MOCK
    system("clear");
#else
    system("cls");
#endif
}

static void print_plain(const char *s)
{
    uprintf("%s\n", s);
    fflush(stdout);
}

int ask_yn(const char *prompt, int cmode)
{
    static char line[512];
    for (;;) {
        char *p;
        uprintf("%s%s%s", cmode == 2 ? g_yellow : (cmode == 1 ? g_red : g_sky), prompt, g_reset);
        fflush(stdout);
        if (fgets(line, (int)sizeof(line), stdin) == NULL)
            return 0;
        p = line;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
            p++;
        {
            char *e = p + strlen(p);
            while (e > p && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n'))
                e--;
            *e = 0;
        }
        {
            char *q;
            for (q = p; *q; q++) {
                if (*q >= 'A' && *q <= 'Z')
                    *q = (char)(*q + 32);
            }
        }
        if (strcmp(p, UI_YES) == 0 || strcmp(p, UI_YES2) == 0)
            return 1;
        if (p[0] == 0 || strcmp(p, UI_NO) == 0 || strcmp(p, UI_NO2) == 0)
            return 0;
        uprintf("%s%s%s\n", g_red, UI_ASK_YN_INVALID, g_reset);
        fflush(stdout);
    }
}

int menu_choice(char *out, int cap)
{
    static char line[512];
    char *p, *e;
    do_clear();
    uprintf("%s%s%s\n", g_sky, UI_BANNER, g_reset);
    uprintf("%s%s%s\n", g_sky, UI_SUB, g_reset);
    uprintf("\n");
    uprintf("%s%s%s\n", g_sky, UI_MENU_TITLE, g_reset);
    uprintf("%s%s%s\n", g_sky, UI_MENU_G1, g_reset);
    print_plain(UI_MENU_1);
    print_plain(UI_MENU_2);
    print_plain(UI_MENU_3);
    uprintf("%s%s%s\n", g_sky, UI_MENU_GX, g_reset);
    print_plain(UI_MENU_4);
    print_plain(UI_MENU_SEP);
    uprintf("\n");
    print_plain(UI_MENU_0);
    uprintf("\n");
    for (;;) {
        uprintf("%s%s%s", g_sky, UI_MENU_PROMPT, g_reset);
        fflush(stdout);
        if (fgets(line, (int)sizeof(line), stdin) == NULL) {
            out[0] = 0;
            return 0;
        }
        p = line;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
            p++;
        e = p + strlen(p);
        while (e > p && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n'))
            e--;
        *e = 0;
        if ((p[0] >= '0' && p[0] <= '4') && p[1] == 0) {
            snprintf(out, (size_t)cap, "%s", p);
            return 1;
        }
        uprintf("%s%s%s\n", g_red, UI_MENU_INVALID, g_reset);
        fflush(stdout);
    }
}

int run_temp(void)
{
    if (!ask_yn(UI_CONFIRM_TEMP, 2)) {
        print_plain(UI_CANCEL_TEMP);
        return 1;
    }
    return mtp_stage();
}

int run_persist(void)
{
    return adb_stage();
}

int run_x8(void)
{
    return x8_stage();
}

int run_both(void)
{
    if (!ask_yn(UI_CONFIRM_TEMP, 2)) {
        print_plain(UI_CANCEL);
        return 1;
    }
    if (!mtp_stage())
        return 0;
    if (!ask_yn(UI_CONFIRM_BOTH, 2)) {
        print_plain(UI_SKIP_PERSIST);
        return 1;
    }
    if (!adb_stage()) {
        uprintf("%s%s%s\n", g_red, txt(T_BOTH_PERSIST_FAIL), g_reset);
        fflush(stdout);
        return 0;
    }
    return 1;
}

int mtp_main(void)
{
    int code = 0;
    char choice[16];
    enable_ansi();
    anti_debug_check();
    for (;;) {
        int r = menu_choice(choice, (int)sizeof(choice));
        if (r == 0 || choice[0] == '0') {
            code = 0;
            break;
        }
        if (choice[0] == '1')
            run_temp();
        else if (choice[0] == '2')
            run_persist();
        else if (choice[0] == '3')
            run_both();
        else
            run_x8();
        uprintf("%s", UI_RETURN_MENU);
        fflush(stdout);
        if (fgets(choice, (int)sizeof(choice), stdin) == NULL)
            break;
    }
    uprintf("%s", UI_EXIT_PROMPT);
    fflush(stdout);
    if (fgets(choice, (int)sizeof(choice), stdin) == NULL) {
    }
    return code;
}
