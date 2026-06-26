#include <radikant_renderer.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

typedef struct {
    int texture_id;
    int rt_id;
    r_BatchID batch_id;
    double start_time;
    float mx, my;
} AppState;

void generate_texture(AppState *state) {
    state->texture_id = r_create_texture(64, 64);
    unsigned char pixels[64 * 64 * 4];
    for (int y = 0; y < 64; y++) {
        for (int x = 0; x < 64; x++) {
            int i = (y * 64 + x) * 4;
            unsigned char c = ((x / 8) % 2 == (y / 8) % 2) ? 255 : 128;
            pixels[i + 0] = c;         // R
            pixels[i + 1] = 50;        // G
            pixels[i + 2] = 255 - c;   // B
            pixels[i + 3] = 255;       // A
        }
    }
    r_update_texture(state->texture_id, 64, 64, pixels);
}

void build_batch(AppState *state) {
    state->batch_id = r_create_geometry_batch();
    r_begin_geometry_batch(state->batch_id);
    
    // Draw some static geometry into the batch
    r_draw_rect((r_Rect){500, 350, 40, 40}, (r_Color){255, 0, 255, 255});
    r_draw_circle((r_Vec2f){570, 370}, 20, (r_Color){0, 255, 255, 255});
    r_draw_rounded_rect_outline((r_Rect){500, 400, 90, 40}, 10, (r_Color){255, 255, 0, 255});
    
    r_end_geometry_batch();
}

void on_frame(r_Context *ctx) {
    AppState *state = (AppState*)ctx->user_data;
    double t = r_get_time() - state->start_time;
    
    // Input Handling
    r_Event event;
    while (r_poll_event(ctx, &event)) {
        if (event.type == R_EVENT_MOUSE_MOTION || event.type == R_EVENT_MOUSE_DOWN) {
            state->mx = event.mouse_x;
            state->my = event.mouse_y;
        }
    }

    r_set_render_target_screen();
    r_clear((r_Color){40, 45, 50, 255});

    // --- Row 1: Rectangles ---
    // Filled Rectangle
    r_draw_text("Filled Rect", (r_Vec2){50, 30}, (r_Color){255, 255, 255, 255});
    r_draw_rect((r_Rect){50, 50, 100, 100}, (r_Color){255, 100, 100, 255});

    // Rectangle Outline
    r_draw_text("Rect Outline", (r_Vec2){200, 30}, (r_Color){255, 255, 255, 255});
    r_draw_rect_outline((r_Rect){200, 50, 100, 100}, (r_Color){100, 255, 100, 255});

    // Rounded Rectangle
    r_draw_text("Rounded Rect", (r_Vec2){350, 30}, (r_Color){255, 255, 255, 255});
    r_draw_rounded_rect((r_Rect){350, 50, 100, 100}, 20, (r_Color){100, 100, 255, 255});

    // Gradient Rectangle
    r_draw_text("Gradient Rect", (r_Vec2){500, 30}, (r_Color){255, 255, 255, 255});
    r_draw_rect_gradient((r_Rect){500, 50, 100, 100}, 
                         (r_Color){255, 0, 0, 255}, (r_Color){0, 255, 0, 255}, 
                         (r_Color){0, 0, 255, 255}, (r_Color){255, 255, 0, 255});

    // --- Row 2: Circles and Lines ---
    // Filled Circle
    r_draw_text("Filled Circle", (r_Vec2){50, 180}, (r_Color){255, 255, 255, 255});
    r_draw_circle((r_Vec2f){100, 250}, 50, (r_Color){255, 200, 50, 255});

    // Circle Outline
    r_draw_text("Circle Outline", (r_Vec2){200, 180}, (r_Color){255, 255, 255, 255});
    r_draw_circle_outline((r_Vec2f){250, 250}, 50, (r_Color){50, 200, 255, 255});

    // Line
    r_draw_text("Line", (r_Vec2){350, 180}, (r_Color){255, 255, 255, 255});
    r_draw_line(350, 200, 450, 300, (r_Color){255, 255, 255, 255});

    // Polyline
    r_draw_text("Polyline", (r_Vec2){500, 180}, (r_Color){255, 255, 255, 255});
    r_Vec2 pts[] = {{550, 200}, {600, 250}, {550, 300}, {500, 250}, {550, 200}};
    r_draw_polyline(pts, 5, (r_Color){255, 100, 255, 255});

    // --- Row 3: Polygons, Icons, Images ---
    // Filled Polygon (Animated Star)
    r_draw_text("Polygon", (r_Vec2){50, 330}, (r_Color){255, 255, 255, 255});
    r_Vec2 poly[10];
    for (int i = 0; i < 10; i++) {
        float angle = (i * 36.0f) * (M_PI / 180.0f) + t;
        float r = (i % 2 == 0) ? 50.0f : 20.0f;
        poly[i].x = 100 + cos(angle) * r;
        poly[i].y = 400 + sin(angle) * r;
    }
    r_draw_polygon(poly, 10, (r_Color){100, 255, 200, 255});

    // Icons
    r_draw_text("Icons", (r_Vec2){200, 330}, (r_Color){255, 255, 255, 255});
    r_draw_icon(R_ICON_CHECK, (r_Rect){200, 350, 32, 32}, (r_Color){100, 255, 100, 255});
    r_draw_icon(R_ICON_CLOSE, (r_Rect){250, 350, 32, 32}, (r_Color){255, 100, 100, 255});
    r_draw_icon(R_ICON_EXPANDED, (r_Rect){200, 400, 32, 32}, (r_Color){200, 200, 255, 255});

    // Texture/Image
    r_draw_text("Texture", (r_Vec2){350, 330}, (r_Color){255, 255, 255, 255});
    r_draw_image((r_Rect){350, 350, 100, 100}, state->texture_id);

    // Geometry Batch Test
    r_draw_text("Geometry Batch", (r_Vec2){500, 330}, (r_Color){255, 255, 255, 255});
    r_draw_geometry_batch(state->batch_id);

    // Interactive Element following mouse
    r_draw_circle_outline((r_Vec2f){state->mx, state->my}, 15 + sin(t*10)*5, (r_Color){255, 255, 255, 200});
}

int main() {
    r_init("Radikant Kitchen Sink Example", 800, 600);
    r_set_vsync(true);
    
    AppState state = {0};
    state.start_time = r_get_time();
    state.mx = 400;
    state.my = 300;
    
    generate_texture(&state);
    build_batch(&state);
    
    r_Context ctx = {0};
    ctx.user_data = &state;
    
    r_loop_config config = {
        .ctx = &ctx,
        .on_frame = on_frame,
        .target_fps = 60
    };
    
    printf("Starting kitchen sink rendering loop...\n");
    r_run_loop(&config);
    
    r_shutdown();
    return 0;
}
