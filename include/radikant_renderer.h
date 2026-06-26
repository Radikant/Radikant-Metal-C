#ifndef RADIKANT_RENDERER_H
#define RADIKANT_RENDERER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

/* Renderer Basic Types */
typedef struct {
  int x, y;
} r_Vec2;
typedef struct {
  int x, y, w, h;
} r_Rect;
typedef struct {
  float x, y;
} r_Vec2f;
typedef struct {
  float x, y, w, h;
} r_Rectf;
typedef struct {
  unsigned char r, g, b, a;
} r_Color;

/* Icon IDs */
enum {
  R_ICON_CLOSE = 1,
  R_ICON_CHECK,
  R_ICON_COLLAPSED,
  R_ICON_EXPANDED,
  R_ICON_MAX
};

/* Raw Renderer Events */
typedef enum {
  R_EVENT_NONE,
  R_EVENT_MOUSE_MOTION,
  R_EVENT_MOUSE_DOWN,
  R_EVENT_MOUSE_UP,
  R_EVENT_MOUSE_WHEEL,
  R_EVENT_KEY_DOWN,
  R_EVENT_KEY_UP,
  R_EVENT_TEXT_INPUT
} r_EventType;

typedef struct {
  r_EventType type;
  int mouse_x, mouse_y;
  int button;               // For MOUSE_DOWN/UP
  int scroll_dx, scroll_dy; // For MOUSE_WHEEL
  int key;                  // For KEY_DOWN/UP
  char text[32];            // For TEXT_INPUT
} r_Event;

#define R_MAX_EVENTS 128

/* Renderer context holding input and window state */
typedef struct r_Context {
  r_Event event_queue[R_MAX_EVENTS];
  int event_head;
  int event_tail;

  // Current pointer state is still useful for tracking without iterating the queue
  int mouse_x;
  int mouse_y;

  int window_width;
  int window_height;
  void *user_data; // Pointer to custom app state
} r_Context;

/* Abstract Framework & Renderer API */
typedef struct {
  r_Context *ctx;
  void (*on_frame)(r_Context *ctx);
  int target_fps;
} r_loop_config;

typedef struct {
  int draw_calls;
  int drawn_vertices;
  int drawn_elements;
} r_RendererStats;

r_RendererStats r_get_stats(void);
void r_reset_stats(void);
double r_get_time(void);

void r_run_loop(r_loop_config *config);

/* Window & System */
void r_init(const char *title, int width, int height);
void r_shutdown(void);
void r_set_vsync(bool vsync);

/* Input */
bool r_poll_event(r_Context *ctx, r_Event *e);
void r_clear_events(r_Context *ctx);

void r_clear(r_Color color);
void r_present(void);
void r_draw_text(const char *text, r_Vec2 pos, r_Color color);
void r_draw_rect(r_Rect rect, r_Color color);
void r_draw_rect_outline(r_Rect rect, r_Color color);
void r_draw_line(int x0, int y0, int x1, int y1, r_Color color);
void r_draw_polyline(const r_Vec2 *pts, int n, r_Color color);
void r_draw_polygon(const r_Vec2 *pts, int n, r_Color color);
void r_draw_icon(int id, r_Rect rect, r_Color color);
void r_set_clip_rect(r_Rect rect);

/* Retained-Mode Geometry Batching */
typedef int r_BatchID;
r_BatchID r_create_geometry_batch(void);
void r_begin_geometry_batch(r_BatchID batch);
void r_end_geometry_batch(void);
void r_draw_geometry_batch(r_BatchID batch);
void r_destroy_geometry_batch(r_BatchID batch);
void r_clear_geometry_batch(r_BatchID batch);

/* Advanced Geometry */
void r_draw_circle(r_Vec2f center, float radius, r_Color color);
void r_draw_circle_outline(r_Vec2f center, float radius, r_Color color);
void r_draw_rounded_rect(r_Rect rect, float radius, r_Color color);
void r_draw_rounded_rect_outline(r_Rect rect, float radius, r_Color color);
void r_draw_rect_gradient(r_Rect rect, r_Color topleft, r_Color topright,
                          r_Color bottomright, r_Color bottomleft);

int r_get_text_width(const char *text, int len);
int r_get_text_height(void);

/* Advanced Text & Fonts */
int r_load_font(const char *filepath, float size);
void r_draw_text_ex(int font_id, const char *text, r_Vec2 pos, r_Color color,
                    float fontSize);
int r_get_text_width_ex(int font_id, const char *text, int len, float fontSize);

/* Texture API */
void r_draw_image(r_Rect rect, int texture_id);
int r_create_texture(int w, int h);
void r_update_texture(int id, int w, int h, const void *pixels);

int r_create_render_target(int w, int h);
void r_destroy_render_target(int id);
void r_set_render_target(int id);
void r_set_render_target_screen(void);

#ifdef __cplusplus
}
#endif

#endif // RADIKANT_RENDERER_H
