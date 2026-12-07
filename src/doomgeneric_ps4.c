/* doomgeneric platform layer for the PS4 (OpenOrbis toolchain).
 *
 *  - video : 1920x1080 linear framebuffer, Doom's 640x400 image is scaled
 *            (nearest neighbour) to 1440x1080, i.e. a 4:3 picture with black bars
 *  - input : DualShock 4 -> Doom keys (see input_map.c)
 *  - sound : none yet (the engine is built without FEATURE_SOUND)
 *
 * Hold L2 while the app starts to load Freedoom Phase 2, hold R2 for FreeDM.
 * Written against the OpenOrbis headers from memory and NOT yet run on a console:
 * where a constant may be missing in your toolchain release a numeric fallback is defined.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <orbis/libkernel.h>
#include <orbis/VideoOut.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>

#include "doomgeneric.h"
#include "doomkeys.h"
#include "input_map.h"

/* ---- numeric fallbacks for constants that differ between toolchain releases ---- */
#ifndef ORBIS_USER_SERVICE_USER_ID_SYSTEM
#define ORBIS_USER_SERVICE_USER_ID_SYSTEM 0xFF
#endif
#ifndef ORBIS_VIDEO_OUT_BUS_TYPE_MAIN
#define ORBIS_VIDEO_OUT_BUS_TYPE_MAIN 0
#endif
#ifndef ORBIS_VIDEO_OUT_PIXEL_FORMAT_B8_G8_R8_A8_SRGB
#define ORBIS_VIDEO_OUT_PIXEL_FORMAT_B8_G8_R8_A8_SRGB 0x80002200
#endif
#ifndef ORBIS_VIDEO_OUT_TILING_MODE_LINEAR
#define ORBIS_VIDEO_OUT_TILING_MODE_LINEAR 1
#endif
#ifndef ORBIS_VIDEO_OUT_ASPECT_RATIO_16_9
#define ORBIS_VIDEO_OUT_ASPECT_RATIO_16_9 0
#endif
#ifndef ORBIS_VIDEO_OUT_FLIP_MODE_VSYNC
#define ORBIS_VIDEO_OUT_FLIP_MODE_VSYNC 1
#endif
#ifndef ORBIS_PAD_PORT_TYPE_STANDARD
#define ORBIS_PAD_PORT_TYPE_STANDARD 0
#endif
#ifndef ORBIS_PAD_BUTTON_OPTIONS
#define ORBIS_PAD_BUTTON_OPTIONS   0x00000008
#endif
#ifndef ORBIS_PAD_BUTTON_UP
#define ORBIS_PAD_BUTTON_UP        0x00000010
#endif
#ifndef ORBIS_PAD_BUTTON_RIGHT
#define ORBIS_PAD_BUTTON_RIGHT     0x00000020
#endif
#ifndef ORBIS_PAD_BUTTON_DOWN
#define ORBIS_PAD_BUTTON_DOWN      0x00000040
#endif
#ifndef ORBIS_PAD_BUTTON_LEFT
#define ORBIS_PAD_BUTTON_LEFT      0x00000080
#endif
#ifndef ORBIS_PAD_BUTTON_L2
#define ORBIS_PAD_BUTTON_L2        0x00000100
#endif
#ifndef ORBIS_PAD_BUTTON_R2
#define ORBIS_PAD_BUTTON_R2        0x00000200
#endif
#ifndef ORBIS_PAD_BUTTON_L1
#define ORBIS_PAD_BUTTON_L1        0x00000400
#endif
#ifndef ORBIS_PAD_BUTTON_R1
#define ORBIS_PAD_BUTTON_R1        0x00000800
#endif
#ifndef ORBIS_PAD_BUTTON_TRIANGLE
#define ORBIS_PAD_BUTTON_TRIANGLE  0x00001000
#endif
#ifndef ORBIS_PAD_BUTTON_CIRCLE
#define ORBIS_PAD_BUTTON_CIRCLE    0x00002000
#endif
#ifndef ORBIS_PAD_BUTTON_CROSS
#define ORBIS_PAD_BUTTON_CROSS     0x00004000
#endif
#ifndef ORBIS_PAD_BUTTON_SQUARE
#define ORBIS_PAD_BUTTON_SQUARE    0x00008000
#endif
#ifndef ORBIS_PAD_BUTTON_TOUCH_PAD
#define ORBIS_PAD_BUTTON_TOUCH_PAD 0x00100000
#endif

/* ---- video ---- */
#define SCR_W    1920
#define SCR_H    1080
#define VIEW_W   1440                       /* 4:3 picture, centred */
#define VIEW_H   1080
#define OFF_X    ((SCR_W - VIEW_W) / 2)
#define FB_COUNT 2
#define MB2      (2u * 1024u * 1024u)
#define ALIGN_UP(v, a) (((v) + (a) - 1u) / (a) * (a))

typedef char assert_pixel_is_32bit[(sizeof(pixel_t) == 4) ? 1 : -1];

static int       s_video = -1;
static uint32_t *s_fb[FB_COUNT];
static int       s_cur;
static uint16_t  s_xmap[VIEW_W];
static uint16_t  s_ymap[VIEW_H];

/* ---- pad ---- */
static int s_pad = -1;
static int s_pad_connected;

static const char *DATA_DIR = "/data/doomps4";
static const char *SAVE_DIR = "/data/doomps4/saves";

static void pad_open(void)
{
    int userId = 0;
    sceUserServiceInitialize(NULL);
    scePadInit();
    if (sceUserServiceGetInitialUser(&userId) == 0)
        s_pad = scePadOpen(userId, ORBIS_PAD_PORT_TYPE_STANDARD, 0, NULL);
}

/* Returns 1 and fills `out` when a pad state could be read. */
static int pad_read(im_pad_t *out)
{
    OrbisPadData d;
    memset(&d, 0, sizeof d);
    memset(out, 0, sizeof *out);
    out->lx = out->ly = out->rx = out->ry = 128;
    if (s_pad < 0 || scePadReadState(s_pad, &d) != 0) return 0;

    uint32_t b = d.buttons, o = 0;
    if (b & ORBIS_PAD_BUTTON_UP)        o |= IM_UP;
    if (b & ORBIS_PAD_BUTTON_DOWN)      o |= IM_DOWN;
    if (b & ORBIS_PAD_BUTTON_LEFT)      o |= IM_LEFT;
    if (b & ORBIS_PAD_BUTTON_RIGHT)     o |= IM_RIGHT;
    if (b & ORBIS_PAD_BUTTON_CROSS)     o |= IM_CROSS;
    if (b & ORBIS_PAD_BUTTON_CIRCLE)    o |= IM_CIRCLE;
    if (b & ORBIS_PAD_BUTTON_SQUARE)    o |= IM_SQUARE;
    if (b & ORBIS_PAD_BUTTON_TRIANGLE)  o |= IM_TRIANGLE;
    if (b & ORBIS_PAD_BUTTON_L1)        o |= IM_L1;
    if (b & ORBIS_PAD_BUTTON_R1)        o |= IM_R1;
    if (b & ORBIS_PAD_BUTTON_OPTIONS)   o |= IM_OPTIONS;
    if (b & ORBIS_PAD_BUTTON_TOUCH_PAD) o |= IM_TOUCHPAD;
    /* triggers: digital bit or analog value, whichever reports first */
    if ((b & ORBIS_PAD_BUTTON_L2) || d.analogButtons.l2 > 64) o |= IM_L2;
    if ((b & ORBIS_PAD_BUTTON_R2) || d.analogButtons.r2 > 64) o |= IM_R2;

    out->buttons = o;
    out->lx = d.leftStick.x;  out->ly = d.leftStick.y;
    out->rx = d.rightStick.x; out->ry = d.rightStick.y;
    return 1;
}

static void pad_poll(void)
{
    im_pad_t p;
    if (pad_read(&p)) { s_pad_connected = 1; im_update(&p); }
    else if (s_pad_connected) { s_pad_connected = 0; im_release_all(); }
}

/* ---- doomgeneric platform functions ---- */
void DG_Init(void)
{
    size_t fbBytes = ALIGN_UP((size_t)SCR_W * SCR_H * 4u, MB2);
    size_t total   = fbBytes * FB_COUNT;
    off_t  phys    = 0;
    void  *base    = NULL;

    /* 3 = write-combined (Garlic) memory, 0x33 = CPU and GPU read/write */
    if (sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), total, MB2, 3, &phys) != 0) return;
    if (sceKernelMapDirectMemory(&base, total, 0x33, 0, phys, MB2) != 0) return;

    void *addrs[FB_COUNT];
    for (int i = 0; i < FB_COUNT; i++) {
        s_fb[i] = (uint32_t *)((char *)base + (size_t)i * fbBytes);
        addrs[i] = s_fb[i];
        for (size_t k = 0; k < (size_t)SCR_W * SCR_H; k++) s_fb[i][k] = 0xFF000000u;  /* opaque black */
    }

    s_video = sceVideoOutOpen(ORBIS_USER_SERVICE_USER_ID_SYSTEM, ORBIS_VIDEO_OUT_BUS_TYPE_MAIN, 0, NULL);
    if (s_video < 0) return;

    OrbisVideoOutBufferAttribute attr;
    sceVideoOutSetBufferAttribute(&attr,
        ORBIS_VIDEO_OUT_PIXEL_FORMAT_B8_G8_R8_A8_SRGB,
        ORBIS_VIDEO_OUT_TILING_MODE_LINEAR,
        ORBIS_VIDEO_OUT_ASPECT_RATIO_16_9,
        SCR_W, SCR_H, SCR_W);
    sceVideoOutRegisterBuffers(s_video, 0, addrs, FB_COUNT, &attr);

    for (int x = 0; x < VIEW_W; x++) s_xmap[x] = (uint16_t)((x * DOOMGENERIC_RESX) / VIEW_W);
    for (int y = 0; y < VIEW_H; y++) s_ymap[y] = (uint16_t)((y * DOOMGENERIC_RESY) / VIEW_H);

    /* weapon cycling keys (the engine reads them as ordinary key bindings) */
    {
        extern int key_prevweapon, key_nextweapon;
        key_prevweapon = IM_KEY_PREVWEAPON;
        key_nextweapon = IM_KEY_NEXTWEAPON;
    }
}

void DG_DrawFrame(void)
{
    if (s_video >= 0 && s_fb[0]) {
        uint32_t *dst = s_fb[s_cur];
        for (int y = 0; y < VIEW_H; y++) {
            const pixel_t *src = DG_ScreenBuffer + (size_t)s_ymap[y] * DOOMGENERIC_RESX;
            uint32_t *row = dst + (size_t)y * SCR_W + OFF_X;
            for (int x = 0; x < VIEW_W; x++) row[x] = src[s_xmap[x]] | 0xFF000000u;
        }
        sceVideoOutSubmitFlip(s_video, s_cur, ORBIS_VIDEO_OUT_FLIP_MODE_VSYNC, 0);
        s_cur ^= 1;   /* next frame goes to the other buffer */
    }
    pad_poll();
}

void DG_SleepMs(uint32_t ms)       { sceKernelUsleep(ms * 1000u); }
uint32_t DG_GetTicksMs(void)       { return (uint32_t)(sceKernelGetProcessTime() / 1000u); }
int DG_GetKey(int *pressed, unsigned char *key) { return im_get_key(pressed, key); }
void DG_SetWindowTitle(const char *title) { (void)title; }

/* ---- entry point ---- */
static const char *pick_wad(void)
{
    uint32_t held = 0;
    im_pad_t p;
    for (int i = 0; i < 10; i++) {          /* ~200 ms: the first reads may be empty */
        if (pad_read(&p)) held |= p.buttons;
        sceKernelUsleep(20000);
    }
    if (held & IM_L2) return "/app0/assets/freedoom2.wad";
    if (held & IM_R2) return "/app0/assets/freedm.wad";
    return "/app0/assets/freedoom1.wad";
}

int main(void)
{
    pad_open();
    const char *wad = pick_wad();

    mkdir(DATA_DIR, 0777);                  /* ignore errors: may already exist */
    mkdir(SAVE_DIR, 0777);

    char *argv[] = {
        "doom",
        "-iwad", (char *)wad,
        "-savedir", (char *)SAVE_DIR,
        "-config", "/data/doomps4/default.cfg",
        NULL
    };
    int argc = 7;

    doomgeneric_Create(argc, argv);
    for (;;) doomgeneric_Tick();
    return 0;
}
