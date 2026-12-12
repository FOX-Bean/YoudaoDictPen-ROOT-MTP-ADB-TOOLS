#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "mtp_impl.h"

#ifdef MOCK
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/wait.h>
#else
#include <sys/stat.h>
#endif

#define PACE 50

static unsigned long last_err(void)
{
#ifdef MOCK
    return (unsigned long)errno;
#else
    return (unsigned long)GetLastError();
#endif
}

int file_exists(const char *p)
{
#ifdef MOCK
    struct stat st;
    return stat(p, &st) == 0 && S_ISREG(st.st_mode);
#else
    struct stat st;
    return stat(p, &st) == 0 && (st.st_mode & S_IFMT) == S_IFREG;
#endif
}

int script_dir_get(char *buf, int cap)
{
#ifdef MOCK
    char pth[2048];
    int n = (int)readlink("/proc/self/exe", pth, sizeof(pth) - 1);
    int i;
    if (n <= 0)
        return 0;
    pth[n] = 0;
    for (i = n - 1; i >= 0; i--)
        if (pth[i] == '/')
            break;
    if (i < 0)
        return 0;
    if (i >= cap)
        i = cap - 1;
    memcpy(buf, pth, (size_t)i);
    buf[i] = 0;
    return 1;
#else
    char pth[2048];
    int n, i;
    n = (int)GetModuleFileNameA(NULL, pth, sizeof(pth));
    if (n <= 0 || n >= (int)sizeof(pth))
        return 0;
    pth[n] = 0;
    for (i = n - 1; i >= 0; i--)
        if (pth[i] == '\\' || pth[i] == '/')
            break;
    if (i < 0)
        return 0;
    if (i >= cap)
        i = cap - 1;
    memcpy(buf, pth, (size_t)i);
    buf[i] = 0;
    return 1;
#endif
}

void path_join(char *dst, int cap, const char *dir, const char *name)
{
#ifdef MOCK
    snprintf(dst, (size_t)cap, "%s/%s", dir, name);
#else
    snprintf(dst, (size_t)cap, "%s\\%s", dir, name);
#endif
}

static int find_adb(char *out, int cap)
{
    char dir[1024];
    char cand[1200];
    const char *pth;
    char seg[1024];
    int i, ls, ln;
    if (script_dir_get(dir, (int)sizeof(dir))) {
        path_join(cand, (int)sizeof(cand), dir, ds(ES_S_W_ADB_EXE));
        if (file_exists(cand)) {
            snprintf(out, (size_t)cap, "%s", cand);
            return 1;
        }
        path_join(cand, (int)sizeof(cand), dir, ds(ES_S_W_ADB));
        if (file_exists(cand)) {
            snprintf(out, (size_t)cap, "%s", cand);
            return 1;
        }
    }
    pth = getenv("PATH");
    if (pth == NULL)
        return 0;
    ln = (int)strlen(pth);
    ls = 0;
    for (i = 0; i <= ln; i++) {
#ifdef MOCK
        if (pth[i] == ':' || pth[i] == 0) {
#else
        if (pth[i] == ';' || pth[i] == 0) {
#endif
            int n = i - ls;
            if (n > 0 && n < (int)sizeof(seg)) {
                memcpy(seg, pth + ls, (size_t)n);
                seg[n] = 0;
                if (n >= 2 && seg[0] == '"' && seg[n - 1] == '"') {
                    memmove(seg, seg + 1, (size_t)(n - 2));
                    seg[n - 2] = 0;
                    n -= 2;
                }
            }
            if (n > 0 && n < (int)sizeof(seg)) {
#ifdef MOCK
                path_join(cand, (int)sizeof(cand), seg, ds(ES_S_W_ADB));
                if (file_exists(cand) && access(cand, X_OK) == 0) {
                    snprintf(out, (size_t)cap, "%s", cand);
                    return 1;
                }
#else
                path_join(cand, (int)sizeof(cand), seg, ds(ES_S_W_ADB_EXE));
                if (file_exists(cand)) {
                    snprintf(out, (size_t)cap, "%s", cand);
                    return 1;
                }
                path_join(cand, (int)sizeof(cand), seg, ds(ES_S_W_ADB));
                if (file_exists(cand)) {
                    snprintf(out, (size_t)cap, "%s", cand);
                    return 1;
                }
#endif
            }
            ls = i + 1;
        }
    }
    return 0;
}

static int get_serial(const char *exe, char *serial, int cap)
{
    char *av[3];
    static char outb[8192];
    int rc, unauth = 0, off = 0;
    char *p, *nl;
    int first = 1;
    av[0] = (char *)exe;
    av[1] = (char *)ds(ES_S_W_DEVICES);
    av[2] = NULL;
    outb[0] = 0;
    rc = proc_run(av, NULL, 0, outb, (int)sizeof(outb), 30000);
    if (rc < 0)
        return 0;
    p = outb;
    while (p != NULL && *p != 0) {
        nl = strchr(p, '\n');
        if (nl != NULL)
            *nl = 0;
        {
            char *tok1 = NULL, *tok2 = NULL;
            char *q = p;
            int ti = 0;
            if (!first) {
                while (*q == ' ' || *q == '\t' || *q == '\r')
                    q++;
                while (*q != 0) {
                    char *st = q;
                    while (*q != 0 && *q != ' ' && *q != '\t' && *q != '\r')
                        q++;
                    if (*q != 0)
                        *q++ = 0;
                    if (ti == 0)
                        tok1 = st;
                    else if (ti == 1)
                        tok2 = st;
                    ti++;
                    while (*q == ' ' || *q == '\t' || *q == '\r')
                        q++;
                }
                if (tok1 != NULL && tok2 != NULL) {
                    if (strcmp(tok2, ds(ES_S_W_DEVICE)) == 0) {
                        snprintf(serial, (size_t)cap, "%s", tok1);
                        return 1;
                    }
                    if (strcmp(tok2, ds(ES_S_W_UNAUTHORIZED)) == 0)
                        unauth = 1;
                    if (strcmp(tok2, ds(ES_S_W_OFFLINE)) == 0)
                        off = 1;
                }
            }
        }
        first = 0;
        if (nl != NULL)
            p = nl + 1;
        else
            break;
    }
    if (unauth) {
        uprintf("%s%s%s\n", g_red, txt(T_ADB_UNAUTHORIZED), g_reset);
        fflush(stdout);
    } else if (off) {
        uprintf("%s%s%s\n", g_red, txt(T_ADB_OFFLINE), g_reset);
        fflush(stdout);
    }
    return 0;
}

static int make_tmpdir(char *out, int cap)
{
#ifdef MOCK
    char tpl[256];
    snprintf(tpl, sizeof(tpl), "/tmp/mtp_%dXXXXXX", (int)getpid());
    {
        char *d = mkdtemp(tpl);
        if (d == NULL)
            return 0;
        snprintf(out, (size_t)cap, "%s", d);
        return 1;
    }
#else
    /* Python tempfile.mkdtemp-equivalent: probe candidates, unique names,
       verify real writability; never depend on %TEMP% alone. */
    char tb[1024];
    char exe[1024];
    char cand[1300];
    char probe[1340];
    const char *base[8];
    int nb = 0, i, k, ok = 0;
    UINT n;
    DWORD ec = 0;
    n = GetTempPathA((DWORD)sizeof(tb), tb);
    if (n > 0 && n < sizeof(tb))
        base[nb++] = tb;
    base[nb++] = "C:\\TEMP";
    base[nb++] = "C:\\TMP";
    base[nb++] = "\\TEMP";
    base[nb++] = "\\TMP";
    if (script_dir_get(exe, (int)sizeof(exe)))
        base[nb++] = exe;
    else
        base[nb++] = ".";
    for (i = 0; i < nb && !ok; i++) {
        size_t bl = strlen(base[i]);
        int slash = (bl > 0 && base[i][bl - 1] == '\\');
        for (k = 0; k < 64 && !ok; k++) {
            HANDLE h;
            snprintf(cand, sizeof(cand), "%s%smtp_%lu_%u",
                     base[i], slash ? "" : "\\",
                     (unsigned long)(GetTickCount() ^ (GetCurrentProcessId() * 2654435761u)),
                     (unsigned)k);
            if (!CreateDirectoryA(cand, NULL)) {
                ec = GetLastError();
                continue;
            }
            snprintf(probe, sizeof(probe), "%s\\probe.tmp", cand);
            h = CreateFileA(probe, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                            FILE_ATTRIBUTE_NORMAL, NULL);
            if (h != INVALID_HANDLE_VALUE) {
                CloseHandle(h);
                DeleteFileA(probe);
                snprintf(out, (size_t)cap, "%s", cand);
                ok = 1;
            } else {
                ec = GetLastError();
                RemoveDirectoryA(cand);
            }
        }
    }
    if (!ok) {
        uprintf("%s%s（错误码 %lu）%s\n", g_yellow, txt(T_TMP_FAIL), (unsigned long)ec, g_reset);
        fflush(stdout);
        return 0;
    }
    return 1;
#endif
}

static void rm_tmpdir(const char *dir, char (*names)[64], int n)
{
    char p[1300];
    int i;
    for (i = 0; i < n; i++) {
        path_join(p, (int)sizeof(p), dir, names[i]);
        remove(p);
    }
#ifdef MOCK
    rmdir(dir);
#else
    RemoveDirectoryA(dir);
#endif
}

#define X8C (((0x2C93u << 15) ^ 0x51B7u) + 0x0A47u)

static unsigned int X8V[3];
static volatile unsigned int g_x8init = 0;

static void x8cinit(void)
{
    if (g_x8init)
        return;
    g_x8init = 1;
    X8V[0] = 5381u ^ X8C;
    X8V[1] = 33u ^ X8C;
    X8V[2] = 0x64363532u ^ X8C;
}

static unsigned int x8c(int which) { x8cinit(); return X8V[which] ^ X8C; }

static int x8_serial(const char *text, char *out, int cap)
{
    const char *line = text;
    const char *key;
    int klen, found = 0;
    key = ds(ES_S_X8_KEY_SERIAL);
    klen = (int)strlen(key);
    while (*line != 0) {
        const char *e = strchr(line, '\n');
        const char *end = (e != NULL) ? e : line + strlen(line);
        if ((int)(end - line) > klen && strncmp(line, key, (size_t)klen) == 0) {
            const char *q = line + klen;
            const char *v, *vend;
            while (q < end && (*q == ' ' || *q == '\t'))
                q++;
            if (q < end && *q == ':') {
                q++;
                while (q < end && (*q == ' ' || *q == '\t'))
                    q++;
                v = q;
                vend = end;
                while (vend > v && (vend[-1] == ' ' || vend[-1] == '\t' || vend[-1] == '\r'))
                    vend--;
                if (vend > v && (int)(vend - v) < cap) {
                    memcpy(out, v, (size_t)(vend - v));
                    out[vend - v] = 0;
                    found = 1;
                }
            }
        }
        if (e == NULL)
            break;
        line = e + 1;
    }
    return found;
}

static unsigned int x8mk(const char *serial)
{
    const unsigned char *p = (const unsigned char *)serial;
    unsigned int v = x8c(0);
    while (*p != 0) {
        v = (v * x8c(1)) ^ (unsigned int)*p;
        p++;
    }
    return v ^ x8c(2);
}

static int x8_authok(const char *out)
{
    static char low[8192];
    int i;
    for (i = 0; out[i] != 0 && i < (int)sizeof(low) - 1; i++) {
        char c = out[i];
        if (c >= 'A' && c <= 'Z')
            c = (char)(c + 32);
        low[i] = c;
    }
    low[i] = 0;
    if (strstr(low, ds(ES_S_X8_AUTH_OK1)) != NULL)
        return 1;
    if (strstr(low, ds(ES_S_X8_AUTH_OK2)) != NULL)
        return 1;
    return 0;
}

static int x8_flow(const char *exe, const char *serial)
{
    anti_debug_check();
    static char cpuser[64];
    static char tmpdir[1088];
    static char local[1300];
    static char cookie[64];
    static char sbuf[16384];
    static char outb[8192];
    char dashs[8];
    char names[2][64];
    char *av[7];
    FILE *fp;
    int rc, clen;

    snprintf(dashs, (size_t)sizeof(dashs), "%s", ds(ES_S_W_DASH_S));
    if (!make_tmpdir(tmpdir, (int)sizeof(tmpdir)))
        return 0;
    snprintf(names[0], 64, "%s", ds(ES_S_X8_FN_CPU));
    snprintf(names[1], 64, "%s", ds(ES_S_X8_FN_MARK));
    cpuser[0] = 0;
    clen = -1;
    path_join(local, (int)sizeof(local), tmpdir, names[0]);
    av[0] = (char *)exe;
    av[1] = dashs;
    av[2] = (char *)serial;
    av[3] = (char *)ds(ES_S_X8_CMD_PULL);
    av[4] = (char *)ds(ES_S_X8_PATH_CPUINFO);
    av[5] = local;
    av[6] = NULL;
    rc = proc_run(av, NULL, 0, outb, (int)sizeof(outb), 60000);
    if (rc == 0) {
        fp = fopen(local, "rb");
        if (fp != NULL) {
            clen = (int)fread(sbuf, 1, sizeof(sbuf) - 1, fp);
            fclose(fp);
            sbuf[clen > 0 ? clen : 0] = 0;
        }
    }
    if (clen < 0 || !x8_serial(sbuf, cpuser, (int)sizeof(cpuser)) || cpuser[0] == 0) {
        uprintf("%s%s%s\n", g_red, txt(T_X8_SERIAL_BAD), g_reset);
        fflush(stdout);
        rm_tmpdir(tmpdir, names, 2);
        return 0;
    }
    uprintf("%s%s%s\n", g_sky, txt(T_X8_FP_OK), g_reset);
    fflush(stdout);
    snprintf(cookie, (int)sizeof(cookie), ds(ES_S_X8_FMT_MARK), x8mk(cpuser));
    uprintf("%s", g_sky);
    uprintf(txt(T_X8_COOKIE_INFO), cookie);
    uprintf("%s\n", g_reset);
    fflush(stdout);
    path_join(local, (int)sizeof(local), tmpdir, names[1]);
    fp = fopen(local, "wb");
    if (fp == NULL) {
        uprintf("%s%s%s\n", g_red, txt(T_X8_PUSH_FAIL), g_reset);
        fflush(stdout);
        rm_tmpdir(tmpdir, names, 2);
        return 0;
    }
    fclose(fp);
    mtp_msleep(PACE);
    av[3] = (char *)ds(ES_S_W_PUSH);
    av[4] = local;
    av[5] = cookie;
    rc = proc_run(av, NULL, 0, outb, (int)sizeof(outb), 60000);
    if (rc != 0) {
        uprintf("%s%s%s\n", g_red, txt(T_X8_PUSH_FAIL), g_reset);
        fflush(stdout);
        rm_tmpdir(tmpdir, names, 2);
        return 0;
    }
    mtp_msleep(PACE);
    av[3] = (char *)ds(ES_S_W_SHELL);
    av[4] = (char *)ds(ES_S_X8_CMD_AUTH);
    av[5] = NULL;
    outb[0] = 0;
    rc = proc_run(av, NULL, 0, outb, (int)sizeof(outb), 30000);
    if (rc < 0 || !x8_authok(outb)) {
        uprintf("%s%s%s\n", g_red, txt(T_X8_FAIL), g_reset);
        fflush(stdout);
        rm_tmpdir(tmpdir, names, 2);
        return 0;
    }
    mtp_msleep(PACE);
    av[4] = (char *)ds(ES_S_X8_CMD_ID);
    outb[0] = 0;
    rc = proc_run(av, NULL, 0, outb, (int)sizeof(outb), 30000);
    if (rc >= 0 && strstr(outb, ds(ES_S_X8_UID0)) != NULL) {
        uprintf("%s%s%s\n", g_green, txt(T_X8_OK), g_reset);
        fflush(stdout);
        uprintf("%s%s%s\n", g_sky, txt(T_X8_NOPERSIST), g_reset);
        fflush(stdout);
        rm_tmpdir(tmpdir, names, 2);
        return 1;
    }
    uprintf("%s%s%s\n", g_red, txt(T_X8_FAIL), g_reset);
    fflush(stdout);
    rm_tmpdir(tmpdir, names, 2);
    return 0;
}

int x8_stage(void)
{
    anti_debug_check();
    static char exe[2048];
    static char serial[256];
    char *av[3];

    if (!find_adb(exe, (int)sizeof(exe))) {
        uprintf("%s%s%s\n", g_red, txt(T_NO_ADB), g_reset);
        fflush(stdout);
        return 0;
    }
    av[0] = exe;
    av[1] = (char *)ds(ES_S_W_KILL_SERVER);
    av[2] = NULL;
    proc_run(av, NULL, 0, NULL, 0, 20000);
    mtp_msleep(PACE);
    av[1] = (char *)ds(ES_S_W_START_SERVER);
    proc_run(av, NULL, 0, NULL, 0, 20000);
    mtp_msleep(1000);
    if (!get_serial(exe, serial, (int)sizeof(serial))) {
        uprintf("%s%s%s\n", g_red, txt(T_NO_ADB_DEVICE), g_reset);
        fflush(stdout);
        return 0;
    }
    return x8_flow(exe, serial);
}

static const char B64T[65] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static int b64_encode(const unsigned char *src, int n, char *out)
{
    int i, o = 0;
    for (i = 0; i + 2 < n; i += 3) {
        unsigned int v = ((unsigned int)src[i] << 16) | ((unsigned int)src[i + 1] << 8) | src[i + 2];
        out[o++] = B64T[(v >> 18) & 63];
        out[o++] = B64T[(v >> 12) & 63];
        out[o++] = B64T[(v >> 6) & 63];
        out[o++] = B64T[v & 63];
    }
    {
        int rem = n - i;
        if (rem == 1) {
            unsigned int v = (unsigned int)src[i] << 16;
            out[o++] = B64T[(v >> 18) & 63];
            out[o++] = B64T[(v >> 12) & 63];
            out[o++] = '=';
            out[o++] = '=';
        } else if (rem == 2) {
            unsigned int v = ((unsigned int)src[i] << 16) | ((unsigned int)src[i + 1] << 8);
            out[o++] = B64T[(v >> 18) & 63];
            out[o++] = B64T[(v >> 12) & 63];
            out[o++] = B64T[(v >> 6) & 63];
            out[o++] = '=';
        }
    }
    out[o] = 0;
    return o;
}

static void rtrim(char *s)
{
    int n = (int)strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r' ||
                     s[n - 1] == ' ' || s[n - 1] == '\t')) {
        s[--n] = 0;
    }
}

static int adb_run_cmd(char **base, const char *cmd)
{
    char *av[6];
    mtp_msleep(PACE);
    av[0] = base[0];
    av[1] = base[1];
    av[2] = base[2];
    av[3] = (char *)ds(ES_S_W_SHELL);
    av[4] = (char *)cmd;
    av[5] = NULL;
    return proc_run(av, NULL, 0, NULL, 0, 30000) >= 0;
}

static const unsigned int MD5K[64] = {
    0xD76AA478u, 0xE8C7B756u, 0x242070DBu, 0xC1BDCEEEu, 0xF57C0FAFu, 0x4787C62Au, 0xA8304613u, 0xFD469501u,
    0x698098D8u, 0x8B44F7AFu, 0xFFFF5BB1u, 0x895CD7BEu, 0x6B901122u, 0xFD987193u, 0xA679438Eu, 0x49B40821u,
    0xF61E2562u, 0xC040B340u, 0x265E5A51u, 0xE9B6C7AAu, 0xD62F105Du, 0x02441453u, 0xD8A1E681u, 0xE7D3FBC8u,
    0x21E1CDE6u, 0xC33707D6u, 0xF4D50D87u, 0x455A14EDu, 0xA9E3E905u, 0xFCEFA3F8u, 0x676F02D9u, 0x8D2A4C8Au,
    0xFFFA3942u, 0x8771F681u, 0x6D9D6122u, 0xFDE5380Cu, 0xA4BEEA44u, 0x4BDECFA9u, 0xF6BB4B60u, 0xBEBFBC70u,
    0x289B7EC6u, 0xEAA127FAu, 0xD4EF3085u, 0x04881D05u, 0xD9D4D039u, 0xE6DB99E5u, 0x1FA27CF8u, 0xC4AC5665u,
    0xF4292244u, 0x432AFF97u, 0xAB9423A7u, 0xFC93A039u, 0x655B59C3u, 0x8F0CCC92u, 0xFFEFF47Du, 0x85845DD1u,
    0x6FA87E4Fu, 0xFE2CE6E0u, 0xA3014314u, 0x4E0811A1u, 0xF7537E82u, 0xBD3AF235u, 0x2AD7D2BBu, 0xEB86D391u,
};
static const int MD5S[64] = {
    7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
    5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
    4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
    6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21,
};

typedef struct { unsigned int st[4]; unsigned long long nbits; unsigned char buf[64]; int blen; } md5_t;

static unsigned int rol32(unsigned int v, int s)
{
    return (v << s) | (v >> (32 - s));
}

static void md5_blk(md5_t *m, const unsigned char *p)
{
    unsigned int x[16], a = m->st[0], b = m->st[1], c = m->st[2], d = m->st[3], t, f, g;
    int i;
    for (i = 0; i < 16; i++)
        x[i] = (unsigned int)p[i * 4] | ((unsigned int)p[i * 4 + 1] << 8) |
               ((unsigned int)p[i * 4 + 2] << 16) | ((unsigned int)p[i * 4 + 3] << 24);
    for (i = 0; i < 64; i++) {
        if (i < 16) {
            f = (b & c) | (~b & d);
            g = i;
        } else if (i < 32) {
            f = (d & b) | (~d & c);
            g = (5 * i + 1) % 16;
        } else if (i < 48) {
            f = b ^ c ^ d;
            g = (3 * i + 5) % 16;
        } else {
            f = c ^ (b | ~d);
            g = (7 * i) % 16;
        }
        t = d;
        d = c;
        c = b;
        b = b + rol32(a + f + MD5K[i] + x[g], MD5S[i]);
        a = t;
    }
    m->st[0] += a;
    m->st[1] += b;
    m->st[2] += c;
    m->st[3] += d;
}

static void md5_up(md5_t *m, const unsigned char *p, int n)
{
    m->nbits += (unsigned long long)n * 8u;
    while (n > 0) {
        int take = 64 - m->blen;
        if (take > n)
            take = n;
        memcpy(m->buf + m->blen, p, (size_t)take);
        m->blen += take;
        p += take;
        n -= take;
        if (m->blen == 64) {
            md5_blk(m, m->buf);
            m->blen = 0;
        }
    }
}

static void md5_end(md5_t *m, unsigned char out[16])
{
    unsigned char tail[8];
    unsigned long long bits = m->nbits;
    int i, padn;
    memset(tail, 0, sizeof(tail));
    {
        unsigned char pad[72];
        padn = (m->blen < 56) ? (56 - m->blen) : (120 - m->blen);
        memset(pad, 0, sizeof(pad));
        pad[0] = 0x80;
        md5_up(m, pad, padn);
    }
    m->nbits = bits;
    for (i = 0; i < 8; i++)
        tail[i] = (unsigned char)((bits >> (i * 8)) & 0xFF);
    md5_up(m, tail, 8);
    for (i = 0; i < 4; i++) {
        out[i * 4] = (unsigned char)(m->st[i] & 0xFF);
        out[i * 4 + 1] = (unsigned char)((m->st[i] >> 8) & 0xFF);
        out[i * 4 + 2] = (unsigned char)((m->st[i] >> 16) & 0xFF);
        out[i * 4 + 3] = (unsigned char)((m->st[i] >> 24) & 0xFF);
    }
}

static void md5_hex(const unsigned char *p, int n, char out[33])
{
    md5_t m;
    unsigned char d[16];
    int i;
    m.st[0] = 0x67452301u;
    m.st[1] = 0xEFCDAB89u;
    m.st[2] = 0x98BADCFEu;
    m.st[3] = 0x10325476u;
    m.nbits = 0;
    m.blen = 0;
    memset(m.buf, 0, sizeof(m.buf));
    md5_up(&m, p, n);
    md5_end(&m, d);
    for (i = 0; i < 16; i++)
        sprintf(out + i * 2, "%02x", d[i]);
    out[32] = 0;
}

static int remote_check(char **base, const char *remote, const char *data, int dlen)
{
    static char outb[8192];
    static char hex[33];
    char cmd[512], sz[24], *av[6], *tok, *sp;
    int rc, found;
    md5_hex((const unsigned char *)data, dlen, hex);
    snprintf(cmd, (int)sizeof(cmd), ds(ES_S_CMD_MD5), remote);
    av[0] = base[0];
    av[1] = base[1];
    av[2] = base[2];
    av[3] = (char *)ds(ES_S_W_SHELL);
    av[4] = cmd;
    av[5] = NULL;
    outb[0] = 0;
    rc = proc_run(av, NULL, 0, outb, (int)sizeof(outb), 30000);
    if (rc >= 0 && strstr(outb, hex) != NULL)
        return 1;
    mtp_msleep(PACE);
    snprintf(cmd, (int)sizeof(cmd), ds(ES_S_CMD_WC), remote);
    snprintf(sz, (int)sizeof(sz), "%d", dlen);
    av[4] = cmd;
    outb[0] = 0;
    rc = proc_run(av, NULL, 0, outb, (int)sizeof(outb), 30000);
    if (rc < 0)
        return 0;
    tok = outb;
    found = 0;
    while (*tok != 0 && !found) {
        while (*tok == ' ' || *tok == '\t' || *tok == '\r' || *tok == '\n')
            tok++;
        sp = tok;
        while (*sp != 0 && *sp != ' ' && *sp != '\t' && *sp != '\r' && *sp != '\n')
            sp++;
        if (*sp != 0)
            *sp++ = 0;
        if (*tok != 0) {
            if (strcmp(tok, sz) == 0)
                found = 1;
            else
                tok = sp;
        }
    }
    return found;
}

static int push_file(char **base, const char *local, const char *remote,
                     const char *content, int clen, const char *b64cmd)
{
    static char outb[8192];
    static char b64b[4608];
    static char indata[4610];
    char cmd[512], *av[7];
    int rc, n, datalen;
    int have_local = (local != NULL && local[0] != 0);
    av[0] = base[0];
    av[1] = base[1];
    av[2] = base[2];
    if (have_local) {
        av[3] = (char *)ds(ES_S_W_PUSH);
        av[4] = (char *)local;
        av[5] = (char *)remote;
        av[6] = NULL;
        outb[0] = 0;
        rc = proc_run(av, NULL, 0, outb, (int)sizeof(outb), 120000);
        if (rc == 0 && remote_check(base, remote, content, clen))
            return 1;
        if (rc < 0) {
            uprintf("%s", g_red);
            uprintf(txt(T_PUSH_EXC), txt(T_ERR_SPAWN));
            uprintf("%s\n", g_reset);
            fflush(stdout);
        }
    }
    mtp_msleep(PACE);
    snprintf(cmd, (int)sizeof(cmd), ds(ES_S_CMD_CHATTR), remote, remote);
    av[3] = (char *)ds(ES_S_W_SHELL);
    av[4] = cmd;
    av[5] = NULL;
    proc_run(av, NULL, 0, NULL, 0, 30000);
    mtp_msleep(PACE);
    if (((clen + 2) / 3) * 4 + 2 > (int)sizeof(b64b)) {
        uprintf("%s%s%s\n", g_red, txt(T_B64_TOO_BIG), g_reset);
        fflush(stdout);
        return 0;
    }
    n = b64_encode((const unsigned char *)content, clen, b64b);
    datalen = n + 1;
    memcpy(indata, b64b, (size_t)n);
    indata[n] = '\n';
    av[3] = (char *)ds(ES_S_W_SHELL);
    av[4] = (char *)b64cmd;
    av[5] = NULL;
    rc = proc_run(av, (const unsigned char *)indata, datalen, NULL, 0, 60000);
    if (rc == 0 && remote_check(base, remote, content, clen))
        return 1;
    if (!have_local)
        return 0;
    mtp_msleep(PACE);
    av[3] = (char *)ds(ES_S_W_PUSH);
    av[4] = (char *)local;
    av[5] = (char *)remote;
    av[6] = NULL;
    outb[0] = 0;
    rc = proc_run(av, NULL, 0, outb, (int)sizeof(outb), 120000);
    if (rc == 0 && remote_check(base, remote, content, clen))
        return 1;
    rtrim(outb);
    if (outb[0] != 0) {
        uprintf("%s\n", outb);
        fflush(stdout);
    }
    return 0;
}

int adb_stage(void)
{
    anti_debug_check();
    static char exe[2048];
    static char serial[256];
    static char tmpdir[1088];
    static char local[1300];
    static char dashs[8];
    char *base[3];
    char *av[6];
    static char outb[8192];
    char names[3][64];
    FILE *fp;
    int i, rc, k;
    int ok = 0;
    int have_tmp = 0;
    static const int name_idx[3] = { ES_S_FNAME_SH, ES_S_FNAME_AUTH, ES_S_FNAME_SHADOW };
    static const int cont_idx[3] = { ES_S_BOOT_SCRIPT, ES_S_AUTH_SCRIPT, ES_S_SHADOW };
    static const int rem_idx[3] = { ES_S_REMOTE_SH, ES_S_REMOTE_AUTH, ES_S_REMOTE_SHADOW };
    static const int b64_idx[3] = { ES_S_B64_SH, ES_S_B64_AUTH, ES_S_B64_SHADOW };
    static const int cmd_idx[9] = { ES_S_CMD_ECHO_VERIFIED, ES_S_CMD_CHMOD_SH, ES_S_CMD_CHMOD_SHADOW,
                                    ES_S_CMD_MKDIR_UD, ES_S_CMD_CP_BOTH, ES_S_CMD_MOUNT_AUTH,
                                    ES_S_CMD_MOUNT_SHADOW, ES_S_CMD_TOUCH_LOOP, ES_S_CMD_SYNC };

    if (!find_adb(exe, (int)sizeof(exe))) {
        uprintf("%s%s%s\n", g_red, txt(T_NO_ADB), g_reset);
        fflush(stdout);
        return 0;
    }
    uprintf("%s", g_sky);
    uprintf(txt(T_USE_ADB), exe);
    uprintf("%s\n", g_reset);
    fflush(stdout);

    av[0] = exe;
    av[1] = (char *)ds(ES_S_W_START_SERVER);
    av[2] = NULL;
    proc_run(av, NULL, 0, NULL, 0, 20000);
    mtp_msleep(PACE);

    if (!get_serial(exe, serial, (int)sizeof(serial))) {
        uprintf("%s%s%s\n", g_red, txt(T_NO_ADB_DEVICE), g_reset);
        fflush(stdout);
        return 0;
    }
    snprintf(dashs, (size_t)sizeof(dashs), "%s", ds(ES_S_W_DASH_S));
    base[0] = exe;
    base[1] = dashs;
    base[2] = serial;

    if (!make_tmpdir(tmpdir, (int)sizeof(tmpdir))) {
        uprintf("%s%s%s\n", g_yellow, txt(T_TMP_FALLBACK), g_reset);
        fflush(stdout);
        have_tmp = 0;
    } else {
        have_tmp = 1;
    }

    adb_run_cmd(base, ds(ES_S_CMD_MKDIR_SKIP));

    for (i = 0; i < 3; i++)
        snprintf(names[i], 64, "%s", ds(name_idx[i]));

    for (i = 0; i < 3; i++) {
        const char *content;
        int clen;
        local[0] = 0;
        if (have_tmp)
            path_join(local, (int)sizeof(local), tmpdir, names[i]);
        content = ds(cont_idx[i]);
        clen = (int)strlen(content);
        if (local[0] != 0) {
            fp = fopen(local, "wb");
            if (fp == NULL) {
                uprintf("%s%s（错误码 %lu）%s\n", g_yellow, txt(T_LOCAL_WRITE_FAIL),
                        (unsigned long)last_err(), g_reset);
                fflush(stdout);
                local[0] = 0;
            } else {
                if ((int)fwrite(content, 1, (size_t)clen, fp) != clen) {
                    fclose(fp);
                    remove(local);
                    uprintf("%s%s（错误码 %lu）%s\n", g_yellow, txt(T_LOCAL_WRITE_FAIL),
                            (unsigned long)last_err(), g_reset);
                    fflush(stdout);
                    local[0] = 0;
                } else {
                    fclose(fp);
                }
            }
        }
        if (!push_file(base, (local[0] != 0) ? local : NULL, ds(rem_idx[i]),
                       content, clen, ds(b64_idx[i]))) {
            uprintf("%s", g_red);
            uprintf(txt(T_PUSH_FAIL), names[i]);
            uprintf("%s\n", g_reset);
            fflush(stdout);
            if (have_tmp)
                rm_tmpdir(tmpdir, names, 3);
            return 0;
        }
    }

    for (k = 0; k < 9; k++)
        adb_run_cmd(base, ds(cmd_idx[k]));

    uprintf("%s%s%s\n", g_sky, txt(T_PERSIST_DIR), g_reset);
    fflush(stdout);
    mtp_msleep(PACE);
    av[0] = base[0];
    av[1] = base[1];
    av[2] = base[2];
    av[3] = (char *)ds(ES_S_W_SHELL);
    av[4] = (char *)ds(ES_S_CMD_LS);
    av[5] = NULL;
    outb[0] = 0;
    rc = proc_run(av, NULL, 0, outb, (int)sizeof(outb), 30000);
    if (rc >= 0) {
        rtrim(outb);
        if (outb[0] != 0) {
            uprintf("%s\n", outb);
            fflush(stdout);
        }
    }
    mtp_msleep(PACE);
    outb[0] = 0;
    av[4] = (char *)ds(ES_S_X8_CMD_ID);
    av[5] = NULL;
    rc = proc_run(av, NULL, 0, outb, (int)sizeof(outb), 30000);
    if (rc >= 0 && strstr(outb, ds(ES_S_X8_UID0)) != NULL) {
        uprintf("%s%s%s\n", g_green, txt(T_PERSIST_OK), g_reset);
        fflush(stdout);
        ok = 1;
    } else {
        rtrim(outb);
        if (outb[0] != 0) {
            uprintf("%s\n", outb);
            fflush(stdout);
        }
        uprintf("%s%s%s\n", g_red, txt(T_PERSIST_VERIFY_FAIL), g_reset);
        fflush(stdout);
        ok = 0;
    }
    if (have_tmp)
        rm_tmpdir(tmpdir, names, 3);
    return ok;
}

#ifndef MOCK

static void qarg(char *dst, int cap, const char *a)
{
    int i, needs = 0, n = (int)strlen(a);
    for (i = 0; i < n; i++)
        if (a[i] == ' ' || a[i] == '\t')
            needs = 1;
    if (n == 0)
        needs = 1;
    if (needs)
        _snprintf(dst, (size_t)cap, "\"%s\"", a);
    else
        _snprintf(dst, (size_t)cap, "%s", a);
}

int proc_run(char **argv, const unsigned char *in, int inlen, char *out, int outcap, int timeout_ms)
{
    SECURITY_ATTRIBUTES sa;
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    HANDLE inr = NULL, inw = NULL, outr = NULL, outw = NULL;
    char cmd[8192];
    char q[2600];
    DWORD start_tick, state;
    int i, rc = -1, total = 0;
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;
    sa.lpSecurityDescriptor = NULL;
    cmd[0] = 0;
    for (i = 0; argv[i] != NULL && i < 32; i++) {
        qarg(q, (int)sizeof(q), argv[i]);
        if (i > 0)
            strncat(cmd, " ", sizeof(cmd) - strlen(cmd) - 1);
        strncat(cmd, q, sizeof(cmd) - strlen(cmd) - 1);
    }
    if (!CreatePipe(&inr, &inw, &sa, 0))
        return -1;
    if (!CreatePipe(&outr, &outw, &sa, 0)) {
        CloseHandle(inr);
        CloseHandle(inw);
        return -1;
    }
    SetHandleInformation(inw, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(outr, HANDLE_FLAG_INHERIT, 0);
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = inr;
    si.hStdOutput = outw;
    si.hStdError = outw;
    ZeroMemory(&pi, sizeof(pi));
    if (!CreateProcessA(NULL, cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        CloseHandle(inr);
        CloseHandle(inw);
        CloseHandle(outr);
        CloseHandle(outw);
        return -1;
    }
    CloseHandle(inr);
    CloseHandle(outw);
    if (in != NULL && inlen > 0) {
        int sent = 0;
        while (sent < inlen) {
            DWORD wr = 0;
            if (!WriteFile(inw, in + sent, (DWORD)(inlen - sent), &wr, NULL) || wr == 0)
                break;
            sent += (int)wr;
        }
    }
    CloseHandle(inw);
    start_tick = GetTickCount();
    for (;;) {
        DWORD avail = 0, got = 0;
        if (!PeekNamedPipe(outr, NULL, 0, NULL, &avail, NULL))
            break;
        if (avail > 0) {
            char chunk[4096];
            if (ReadFile(outr, chunk, (DWORD)sizeof(chunk), &got, NULL) && got > 0) {
                int cp = (int)got;
                if (out != NULL && outcap > 0) {
                    if (total + cp > outcap - 1)
                        cp = outcap - 1 - total;
                    if (cp > 0)
                        memcpy(out + total, chunk, (size_t)cp);
                }
                total += cp;
            }
            continue;
        }
        if (WaitForSingleObject(pi.hProcess, 50) == WAIT_OBJECT_0)
            break;
        if ((int)(GetTickCount() - start_tick) > timeout_ms) {
            TerminateProcess(pi.hProcess, 1);
            WaitForSingleObject(pi.hProcess, 2000);
            rc = -2;
            break;
        }
    }
    if (rc != -2) {
        for (;;) {
            DWORD avail = 0, got = 0;
            if (!PeekNamedPipe(outr, NULL, 0, NULL, &avail, NULL) || avail == 0)
                break;
            {
                char chunk[4096];
                if (ReadFile(outr, chunk, (DWORD)sizeof(chunk), &got, NULL) && got > 0) {
                    int cp = (int)got;
                    if (out != NULL && outcap > 0) {
                        if (total + cp > outcap - 1)
                            cp = outcap - 1 - total;
                        if (cp > 0)
                            memcpy(out + total, chunk, (size_t)cp);
                    }
                    total += cp;
                }
            }
        }
        WaitForSingleObject(pi.hProcess, 5000);
        if (GetExitCodeProcess(pi.hProcess, &state) && state != STILL_ACTIVE)
            rc = (state == STILL_ACTIVE) ? -1 : (int)state;
        else
            rc = -1;
    }
    if (out != NULL && outcap > 0)
        out[total < outcap ? total : outcap - 1] = 0;
    CloseHandle(outr);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return rc;
}

#endif
