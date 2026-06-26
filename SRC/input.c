#include "input.h"
#include <string.h>

static bool g_keys[256] = {false};
static bool g_mouse_btns[5] = {false};
static int g_mouse_x = 0;
static int g_mouse_y = 0;

void input_update(r_Context *ctx) {
    if (!ctx) return;
    
    r_Event ev;
    while (r_poll_event(ctx, &ev)) {
        if (ev.type == R_EVENT_KEY_DOWN) {
            if (ev.key >= 0 && ev.key < 256) {
                g_keys[ev.key] = true;
            }
        } else if (ev.type == R_EVENT_KEY_UP) {
            if (ev.key >= 0 && ev.key < 256) {
                g_keys[ev.key] = false;
            }
        } else if (ev.type == R_EVENT_MOUSE_DOWN) {
            if (ev.button >= 0 && ev.button < 5) {
                g_mouse_btns[ev.button] = true;
            }
        } else if (ev.type == R_EVENT_MOUSE_UP) {
            if (ev.button >= 0 && ev.button < 5) {
                g_mouse_btns[ev.button] = false;
            }
        } else if (ev.type == R_EVENT_MOUSE_MOTION) {
            g_mouse_x = ev.mouse_x;
            g_mouse_y = ev.mouse_y;
        }
    }
}

bool input_is_key_down(int keycode) {
    if (keycode >= 0 && keycode < 256) {
        return g_keys[keycode];
    }
    return false;
}

bool input_is_mouse_down(int button) {
    if (button >= 0 && button < 5) {
        return g_mouse_btns[button];
    }
    return false;
}

void input_get_mouse_pos(int *x, int *y) {
    if (x) *x = g_mouse_x;
    if (y) *y = g_mouse_y;
}