#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>
#include <radikant_renderer.h>

#ifdef __cplusplus
extern "C" {
#endif

// Common Mac Keycodes
#define KEY_A 0
#define KEY_S 1
#define KEY_D 2
#define KEY_W 13
#define KEY_SPACE 49
#define KEY_ESC 53
#define KEY_LEFT 123
#define KEY_RIGHT 124
#define KEY_DOWN 125
#define KEY_UP 126

// Call this once per frame (e.g. at the start of your on_frame callback)
// This will consume all events from the renderer's queue and update internal state
void input_update(r_Context *ctx);

// Returns true if the key is currently held down
bool input_is_key_down(int keycode);

// Returns true if the mouse button is currently held down (1 = Left)
bool input_is_mouse_down(int button);

// Gets the current mouse cursor position in window coordinates
void input_get_mouse_pos(int *x, int *y);

#ifdef __cplusplus
}
#endif
#endif