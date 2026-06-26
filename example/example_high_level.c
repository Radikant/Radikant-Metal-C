#include <radikant_renderer.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define NUM_BALLS 30

typedef struct {
    float x, y;
    float vx, vy;
    float radius;
    r_Color color;
} Ball;

typedef struct {
    Ball balls[NUM_BALLS];
    int rt; // Render Target ID
} AppState;

void init_state(AppState *state) {
    for (int i = 0; i < NUM_BALLS; i++) {
        state->balls[i].x = 400 + (rand() % 200 - 100);
        state->balls[i].y = 300 + (rand() % 200 - 100);
        state->balls[i].vx = ((rand() % 100) / 50.0f - 1.0f) * 5.0f;
        state->balls[i].vy = ((rand() % 100) / 50.0f - 1.0f) * 5.0f;
        state->balls[i].radius = 10 + (rand() % 20);
        
        state->balls[i].color.r = rand() % 255;
        state->balls[i].color.g = rand() % 255;
        state->balls[i].color.b = rand() % 255;
        state->balls[i].color.a = 255;
    }
}

void on_frame(r_Context *ctx) {
    AppState *state = (AppState*)ctx->user_data;
    
    // Process input
    r_Event event;
    while (r_poll_event(ctx, &event)) {
        if (event.type == R_EVENT_MOUSE_DOWN) {
            // Repel balls from mouse
            for (int i = 0; i < NUM_BALLS; i++) {
                float dx = state->balls[i].x - event.mouse_x;
                float dy = state->balls[i].y - event.mouse_y;
                float dist = sqrtf(dx*dx + dy*dy);
                if (dist < 150.0f && dist > 0.1f) {
                    state->balls[i].vx += (dx / dist) * 10.0f;
                    state->balls[i].vy += (dy / dist) * 10.0f;
                }
            }
        }
    }

    // --- Offscreen rendering ---
    if (state->rt == 0) {
        state->rt = r_create_render_target(256, 256);
    }
    
    r_set_render_target(state->rt);
    r_clear((r_Color){100, 50, 50, 255}); // Dark red background for offscreen
    r_draw_circle((r_Vec2f){128, 128}, 100, (r_Color){255, 200, 0, 255});
    r_draw_icon(R_ICON_CLOSE, (r_Rect){64, 64, 128, 128}, (r_Color){255, 255, 255, 255});

    // --- Main screen rendering ---
    r_set_render_target_screen();
    r_clear((r_Color){30, 30, 40, 255});
    
    // Draw grid lines
    r_Color grid_color = {50, 50, 60, 255};
    for (int x = 0; x < ctx->window_width; x += 50) r_draw_line(x, 0, x, ctx->window_height, grid_color);
    for (int y = 0; y < ctx->window_height; y += 50) r_draw_line(0, y, ctx->window_width, y, grid_color);
    
    // Draw the offscreen render target as a texture!
    r_draw_image((r_Rect){20, 20, 256, 256}, state->rt);
    r_draw_rect_outline((r_Rect){20, 20, 256, 256}, (r_Color){255, 255, 255, 255});

    // Clipping test
    r_set_clip_rect((r_Rect){300, 100, 400, 400});
    r_draw_rounded_rect((r_Rect){300, 100, 400, 400}, 30, (r_Color){20, 20, 30, 255}); // Clipped background
    
    // Update and draw balls inside clipping rect
    for (int i = 0; i < NUM_BALLS; i++) {
        Ball *b = &state->balls[i];
        b->x += b->vx;
        b->y += b->vy;
        
        // Bounce within window (ignore clip bounds for physics, only for render)
        if (b->x - b->radius < 0) { b->x = b->radius; b->vx *= -1; }
        if (b->x + b->radius > ctx->window_width) { b->x = ctx->window_width - b->radius; b->vx *= -1; }
        if (b->y - b->radius < 0) { b->y = b->radius; b->vy *= -1; }
        if (b->y + b->radius > ctx->window_height) { b->y = ctx->window_height - b->radius; b->vy *= -1; }
        
        r_draw_circle((r_Vec2f){b->x, b->y}, b->radius, b->color);
    }
    
    // Remove clipping for UI
    r_set_clip_rect((r_Rect){0, 0, ctx->window_width, ctx->window_height});
    
    // Draw a rounded rectangle tracking mouse
    r_draw_rounded_rect((r_Rect){ctx->mouse_x - 15, ctx->mouse_y - 15, 30, 30}, 8, (r_Color){255, 255, 255, 128});
    
    // Draw stats
    r_RendererStats stats = r_get_stats();
    // (printf removed to avoid spam, normally we'd draw text here)
}

int main() {
    r_init("Radikant Renderer API - Advanced", 800, 600);
    r_set_vsync(true);
    
    AppState state = {0};
    init_state(&state);
    
    r_Context ctx = {0};
    ctx.user_data = &state;
    
    r_loop_config config = {
        .ctx = &ctx,
        .on_frame = on_frame,
        .target_fps = 60
    };
    
    printf("Starting high-level API rendering loop...\n");
    r_run_loop(&config);
    r_shutdown();
    
    return 0;
}
