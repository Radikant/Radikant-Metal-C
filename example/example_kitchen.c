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
    
    // Draw a complex static object into the batch
    r_draw_rounded_rect((r_Rect){500, 400, 200, 150}, 15, (r_Color){80, 80, 100, 255});
    r_draw_rounded_rect_outline((r_Rect){500, 400, 200, 150}, 15, (r_Color){255, 255, 255, 255});
    r_draw_circle((r_Vec2f){600, 475}, 50, (r_Color){255, 100, 100, 255});
    r_draw_circle_outline((r_Vec2f){600, 475}, 40, (r_Color){100, 255, 100, 255});
    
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

    // --- 1. Render Target Pass ---
    if (state->rt_id == 0) {
        state->rt_id = r_create_render_target(256, 256);
    }
    
    r_set_render_target(state->rt_id);
    r_clear((r_Color){20, 20, 20, 255}); // Dark BG
    
    // Rotating star in Render Target
    r_Vec2 star[10];
    for (int i = 0; i < 10; i++) {
        float angle = (i * 36.0f) * (M_PI / 180.0f) + t * 2.0;
        float r = (i % 2 == 0) ? 100.0f : 40.0f;
        star[i].x = 128 + cos(angle) * r;
        star[i].y = 128 + sin(angle) * r;
    }
    r_draw_polygon(star, 10, (r_Color){255, 200, 50, 255});
    r_draw_icon(R_ICON_CHECK, (r_Rect){96, 96, 64, 64}, (r_Color){255, 255, 255, 255});

    // --- 2. Main Screen Pass ---
    r_set_render_target_screen();
    r_clear((r_Color){40, 45, 50, 255});

    // Retained geometry (draws what we baked earlier)
    r_draw_geometry_batch(state->batch_id);

    // Procedural Texture
    r_draw_image((r_Rect){50, 50, 256, 256}, state->texture_id);
    r_draw_rect_outline((r_Rect){50, 50, 256, 256}, (r_Color){255, 255, 255, 255});

    // Render Target Texture
    float rt_x = 50 + sin(t) * 20;
    r_draw_image((r_Rect){rt_x, 350, 256, 256}, state->rt_id);
    r_draw_rect_outline((r_Rect){rt_x, 350, 256, 256}, (r_Color){0, 255, 255, 255});

    // Polyline: Spiral
    r_Vec2 spiral[100];
    for (int i = 0; i < 100; i++) {
        float angle = i * 0.2f - t * 3.0f;
        float r = i * 1.5f;
        spiral[i].x = 600 + cos(angle) * r;
        spiral[i].y = 150 + sin(angle) * r;
    }
    r_draw_polyline(spiral, 100, (r_Color){100, 255, 255, 255});

    // Clipping Rect Test
    r_Rect clip = {state->mx - 100, state->my - 100, 200, 200};
    r_draw_rect_outline(clip, (r_Color){255, 0, 0, 128}); // Show clip bounds
    
    r_set_clip_rect(clip);
    // Draw lots of circles inside the clip area
    for (int i = 0; i < 50; i++) {
        r_draw_circle(
            (r_Vec2f){
                state->mx + (sin(t * 2 + i) * 150), 
                state->my + (cos(t * 3 + i) * 150)
            }, 
            15, 
            (r_Color){(i * 5) % 255, 200, 255 - (i * 5) % 255, 255}
        );
    }
    // Remove clipping for UI
    r_set_clip_rect((r_Rect){0, 0, ctx->window_width, ctx->window_height});
    
    // Animated Rounded Rect follow mouse
    r_draw_rounded_rect((r_Rect){state->mx - 20, state->my - 20, 40, 40}, 12 + sin(t*10)*5, (r_Color){255, 255, 255, 200});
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
