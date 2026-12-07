#include "input_map.h"

#define STICK_DEAD 50u            /* distance from centre (128) that counts as "pushed" */

#define SRC_LS_UP    (1u << 16)
#define SRC_LS_DOWN  (1u << 17)
#define SRC_LS_LEFT  (1u << 18)
#define SRC_LS_RIGHT (1u << 19)
#define SRC_RS_LEFT  (1u << 20)
#define SRC_RS_RIGHT (1u << 21)

typedef struct { uint32_t src; unsigned char key; } binding_t;

/* One source may press several keys, one key may have several sources. */
static const binding_t bindings[] = {
    /* D-pad: arrows (movement and menus) */
    { IM_UP,       KEY_UPARROW    },
    { IM_DOWN,     KEY_DOWNARROW  },
    { IM_LEFT,     KEY_LEFTARROW  },
    { IM_RIGHT,    KEY_RIGHTARROW },
    /* Left stick: move + strafe, right stick: turn */
    { SRC_LS_UP,    KEY_UPARROW    },
    { SRC_LS_DOWN,  KEY_DOWNARROW  },
    { SRC_LS_LEFT,  KEY_STRAFE_L   },
    { SRC_LS_RIGHT, KEY_STRAFE_R   },
    { SRC_RS_LEFT,  KEY_LEFTARROW  },
    { SRC_RS_RIGHT, KEY_RIGHTARROW },
    /* Cross: open doors / confirm in menus ('y' answers "quit? y/n") */
    { IM_CROSS,    KEY_USE   },
    { IM_CROSS,    KEY_ENTER },
    { IM_CROSS,    'y'       },
    { IM_SQUARE,   KEY_USE   },
    /* Circle / Options: menu / back ('n' answers "no") */
    { IM_CIRCLE,   KEY_ESCAPE },
    { IM_CIRCLE,   'n'        },
    { IM_OPTIONS,  KEY_ESCAPE },
    { IM_TRIANGLE, KEY_TAB    },          /* automap */
    { IM_R2,       KEY_FIRE   },
    { IM_L2,       KEY_RSHIFT },          /* run */
    { IM_L1,       IM_KEY_PREVWEAPON },
    { IM_R1,       IM_KEY_NEXTWEAPON },
    { IM_TOUCHPAD, KEY_F11    }           /* gamma correction */
};
#define NBIND ((unsigned)(sizeof(bindings) / sizeof(bindings[0])))

#define QSIZE 64u
static unsigned short s_queue[QSIZE];
static unsigned s_head, s_tail;
static unsigned char s_down[256];

static void push(int pressed, unsigned char key)
{
    unsigned next = (s_head + 1u) % QSIZE;
    if (next == s_tail) return;           /* full: drop (should not happen) */
    s_queue[s_head] = (unsigned short)((pressed << 8) | key);
    s_head = next;
}

static uint32_t sources(const im_pad_t *p)
{
    uint32_t s = p->buttons & 0x3FFFu;
    if (p->ly < 128u - STICK_DEAD) s |= SRC_LS_UP;
    if (p->ly > 128u + STICK_DEAD) s |= SRC_LS_DOWN;
    if (p->lx < 128u - STICK_DEAD) s |= SRC_LS_LEFT;
    if (p->lx > 128u + STICK_DEAD) s |= SRC_LS_RIGHT;
    if (p->rx < 128u - STICK_DEAD) s |= SRC_RS_LEFT;
    if (p->rx > 128u + STICK_DEAD) s |= SRC_RS_RIGHT;
    return s;
}

void im_update(const im_pad_t *pad)
{
    uint32_t s = sources(pad);
    for (unsigned i = 0; i < NBIND; i++) {
        unsigned char k = bindings[i].key;
        int first = 1, held = 0;
        for (unsigned j = 0; j < i; j++)
            if (bindings[j].key == k) { first = 0; break; }
        if (!first) continue;             /* each key is handled once */
        for (unsigned j = 0; j < NBIND; j++)
            if (bindings[j].key == k && (s & bindings[j].src)) held = 1;
        if (held != s_down[k]) {
            s_down[k] = (unsigned char)held;
            push(held, k);
        }
    }
}

void im_release_all(void)
{
    for (unsigned k = 0; k < 256; k++)
        if (s_down[k]) { s_down[k] = 0; push(0, (unsigned char)k); }
}

int im_get_key(int *pressed, unsigned char *key)
{
    if (s_head == s_tail) return 0;
    unsigned short v = s_queue[s_tail];
    s_tail = (s_tail + 1u) % QSIZE;
    *pressed = v >> 8;
    *key = (unsigned char)(v & 0xFF);
    return 1;
}
