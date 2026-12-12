#ifndef MTP_IMPL_H
#define MTP_IMPL_H

#include <stddef.h>
#include "obf_idx.h"

#ifndef MOCK
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

typedef void *usbh;

enum {
    T_NO_DEVICE = 0,
    T_CLAIM_FAIL,
    T_BUS_FAIL,
    T_EXC,
    T_ERR_OPEN,
    T_MATCHED,
    T_LBL_RK,
    T_LBL_CVI,
    T_LBL_CVI_ADB,
    T_LBL_CVG,
    T_OPEN_WRITE_FAIL,
    T_ERR_BULK,
    T_OPEN_SESSION_FAIL,
    T_INJECT_FAIL,
    T_FMT_FAIL_P,
    T_FMT_FAIL_PC,
    T_FMT_FAIL_C,
    T_FMT_BAD_HANDLE,
    T_MUSIC_OK,
    T_MUSIC_FALLBACK,
    T_INJECT_OK,
    T_NO_ADB,
    T_USE_ADB,
    T_ADB_UNAUTHORIZED,
    T_ADB_OFFLINE,
    T_NO_ADB_DEVICE,
    T_PUSH_EXC,
    T_PUSH_FAIL,
    T_PERSIST_DIR,
    T_PERSIST_OK,
    T_ADB_STAGE_FAIL,
    T_BOTH_PERSIST_FAIL,
    T_PERSIST_VERIFY_FAIL,
    T_ERR_SPAWN,
    T_X8_FP_OK,
    T_X8_COOKIE_INFO,
    T_X8_OK,
    T_X8_FAIL,
    T_X8_SERIAL_BAD,
    T_X8_PUSH_FAIL,
    T_X8_NOPERSIST,
    T_TMP_FAIL,
    T_TMP_FALLBACK,
    T_B64_TOO_BIG,
    T_LOCAL_WRITE_FAIL,
    T_COUNT
};

int usb_bus_open(void);
void usb_bus_close(void);
void *usb_first_match(int *prof);
usbh usb_dev_open(void *dev);
int usb_claim0(usbh h);
int usb_detach0(usbh h);
int usb_clear_halt_ep(usbh h, int ep);
int usb_bulk_write(usbh h, const unsigned char *d, int n, int tmo);
int usb_bulk_read(usbh h, unsigned char *b, int cap, int tmo);
void usb_dev_close(usbh h);

int proc_run(char **argv, const unsigned char *in, int inlen, char *out, int outcap, int timeout_ms);

const char *ds(int idx);
const char *txt(int idx);
void p32le(unsigned char *p, unsigned int v);
void p16le(unsigned char *p, unsigned int v);
unsigned int g32le(const unsigned char *p);
unsigned int g16le(const unsigned char *p);
unsigned int dk(int which);
unsigned int opk(int which);
unsigned int rsk(int which);
unsigned int typk(int which);
unsigned int epk(int which);
unsigned int fmtk(void);

void mtp_msleep(int ms);
int script_dir_get(char *buf, int cap);
int file_exists(const char *p);
void path_join(char *dst, int cap, const char *dir, const char *name);

int mtp_stage(void);
int adb_stage(void);
int x8_stage(void);
int run_temp(void);
int mtp_main(void);
int run_persist(void);
int run_x8(void);
int run_both(void);
int menu_choice(char *out, int cap);
int ask_yn(const char *prompt, int cmode);
int uprintf(const char *fmt, ...);
void enable_ansi(void);
void do_clear(void);
void anti_debug_check(void);

extern volatile unsigned int g_garble;
#ifdef MOCK
extern unsigned int g_pace_count;
#endif
extern char g_sky[64];
extern char g_red[64];
extern char g_green[64];
extern char g_yellow[64];
extern char g_reset[64];
extern int g_use_color;

#endif
