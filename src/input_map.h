/* Maps a DualShock 4 snapshot to Doom key events.
 * Pure C, no PS4 APIs, so it is unit-tested on the PC (make test). */
#ifndef INPUT_MAP_H
#define INPUT_MAP_H

#include <stdint.h>
#include "doomkeys.h"

/* Free keys used for "previous/next weapon" (the engine binds them in DG_Init). */
#define IM_KEY_PREVWEAPON KEY_PGUP
#define IM_KEY_NEXTWEAPON KEY_PGDN

/* Our own button bits; the PS4 layer converts ORBIS_PAD_BUTTON_* into these. */
enum {
    IM_UP       = 1u << 0,
    IM_DOWN     = 1u << 1,
    IM_LEFT     = 1u << 2,
    IM_RIGHT    = 1u << 3,
    IM_CROSS    = 1u << 4,
    IM_CIRCLE   = 1u << 5,
    IM_SQUARE   = 1u << 6,
    IM_TRIANGLE = 1u << 7,
    IM_L1       = 1u << 8,
    IM_R1       = 1u << 9,
    IM_L2       = 1u << 10,
    IM_R2       = 1u << 11,
    IM_OPTIONS  = 1u << 12,
    IM_TOUCHPAD = 1u << 13
};

typedef struct {
    uint32_t buttons;          /* IM_* bits */
    uint8_t  lx, ly, rx, ry;   /* sticks, 0..255, centre = 128 */
} im_pad_t;

/* Feed the current pad state; press/release events are queued on changes. */
void im_update(const im_pad_t *pad);
/* Release every held key (e.g. when the pad disconnects). */
void im_release_all(void);
/* Pop one event; same contract as DG_GetKey(). Returns 0 when the queue is empty. */
int  im_get_key(int *pressed, unsigned char *key);

#endif
