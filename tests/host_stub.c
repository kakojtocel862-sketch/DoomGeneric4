/* Headless "platform" for the PC: runs the real engine with a real WAD, scripted
 * pad input and a virtual clock, then checks that something was drawn.
 *   usage: doom_host_smoke path/to/freedoom1.wad [frames] [out.ppm] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "doomgeneric.h"
#include "doomkeys.h"
#include "input_map.h"

static uint32_t s_now;
static int s_frame, s_max = 300, s_keys_seen;
static const char *s_ppm;

void DG_Init(void) {}
void DG_SleepMs(uint32_t ms) { s_now += ms; }
uint32_t DG_GetTicksMs(void) { return s_now; }
void DG_SetWindowTitle(const char *t) { (void)t; }
int DG_GetKey(int *pressed, unsigned char *key)
{
    int r = im_get_key(pressed, key);
    if (r && *pressed) s_keys_seen++;
    return r;
}

static void write_ppm(const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", DOOMGENERIC_RESX, DOOMGENERIC_RESY);
    for (int i = 0; i < DOOMGENERIC_RESX * DOOMGENERIC_RESY; i++) {
        uint32_t p = DG_ScreenBuffer[i];
        fputc((p >> 16) & 255, f); fputc((p >> 8) & 255, f); fputc(p & 255, f);
    }
    fclose(f);
}

void DG_DrawFrame(void)
{
    s_frame++;
    s_now += 5;
    im_pad_t p = { 0, 128, 128, 128, 128 };
    if (s_frame >= 60 && s_frame < 64) p.buttons = IM_CROSS;   /* skip title screen */
    if (s_frame >= 100 && s_frame < 104) p.buttons = IM_CROSS;
    im_update(&p);

    if (s_frame >= s_max) {
        long lit = 0;
        for (int i = 0; i < DOOMGENERIC_RESX * DOOMGENERIC_RESY; i++)
            if (DG_ScreenBuffer[i] & 0xFFFFFF) lit++;
        printf("frames=%d  non-black pixels=%ld/%d  key presses seen by engine=%d\n",
               s_frame, lit, DOOMGENERIC_RESX * DOOMGENERIC_RESY, s_keys_seen);
        if (s_ppm) write_ppm(s_ppm);
        exit(lit > 10000 && s_keys_seen > 0 ? 0 : 1);
    }
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "need a WAD path\n"); return 2; }
    if (argc > 2) s_max = atoi(argv[2]);
    if (argc > 3) s_ppm = argv[3];
    char *args[] = { "doom", "-iwad", argv[1], "-savedir", "/tmp/doom_saves/", "-config", "/tmp/doom_test.cfg", NULL };
    doomgeneric_Create(7, args);
    for (;;) doomgeneric_Tick();
}
