#include <stdio.h>
#include <string.h>
#include "input_map.h"

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

static int has_event(int want_pressed, unsigned char want_key, int consume_all)
{
    int p; unsigned char k, found = 0;
    while (im_get_key(&p, &k)) if (p == want_pressed && k == want_key) found = 1;
    (void)consume_all;
    return found;
}

int main(void)
{
    im_pad_t idle = { 0, 128, 128, 128, 128 };
    im_pad_t p;
    int pr; unsigned char k;

    im_update(&idle);
    CHECK(!im_get_key(&pr, &k));                       /* idle: no events */

    p = idle; p.buttons = IM_CROSS; im_update(&p);     /* Cross = use + enter + y */
    int use = 0, enter = 0, yes = 0;
    while (im_get_key(&pr, &k)) { if (pr && k == KEY_USE) use = 1; if (pr && k == KEY_ENTER) enter = 1; if (pr && k == 'y') yes = 1; }
    CHECK(use && enter && yes);
    im_update(&p);                                     /* still held: nothing new */
    CHECK(!im_get_key(&pr, &k));
    im_update(&idle);                                  /* release */
    CHECK(has_event(0, KEY_USE, 1));

    p = idle; p.ly = 0; im_update(&p);                 /* left stick up = forward */
    CHECK(has_event(1, KEY_UPARROW, 1));
    p.buttons = IM_UP; im_update(&p);                  /* D-pad up too: still one held key */
    CHECK(!im_get_key(&pr, &k));
    p.ly = 128; im_update(&p);                         /* stick released, D-pad still holds it */
    CHECK(!im_get_key(&pr, &k));
    im_update(&idle);
    CHECK(has_event(0, KEY_UPARROW, 1));

    p = idle; p.lx = 255; im_update(&p);               /* left stick right = strafe */
    CHECK(has_event(1, KEY_STRAFE_R, 1));
    p = idle; p.rx = 0;   im_update(&p);               /* right stick left = turn left */
    CHECK(has_event(1, KEY_LEFTARROW, 1));

    im_update(&idle);
    while (im_get_key(&pr, &k)) {}
    p = idle; p.lx = 128 + 40; im_update(&p);          /* inside the dead zone: ignored */
    CHECK(!im_get_key(&pr, &k));

    p = idle; p.buttons = IM_R2 | IM_L2; im_update(&p);
    int fire = 0, run = 0;
    while (im_get_key(&pr, &k)) { if (pr && k == KEY_FIRE) fire = 1; if (pr && k == KEY_RSHIFT) run = 1; }
    CHECK(fire && run);
    im_release_all();                                  /* pad unplugged */
    int rel = 0;
    while (im_get_key(&pr, &k)) if (!pr) rel++;
    CHECK(rel == 2);

    printf(fails ? "input_map: %d FAILED\n" : "input_map: all tests passed\n", fails);
    return fails ? 1 : 0;
}
