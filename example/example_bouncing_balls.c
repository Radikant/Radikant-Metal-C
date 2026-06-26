#include <radikant_renderer.h>
#include <stdlib.h>
#include <stdio.h>

#define NUM_BALLS 3000

typedef struct {
    float x, y;
    float vx, vy;
    float radius;
    r_Color color;
} Ball;

// Global state for the example
static Ball balls[NUM_BALLS];

// Helper to get a random float between min and max
static float randf(float min, float max) {
    return min + (float)rand() / (float)RAND_MAX * (max - min);
}

void on_frame(r_Context *ctx) {
    // 1. Clear background
    r_clear((r_Color){20, 25, 30, 255}); // Dark slate background

    // 2. Update and draw all balls
    for (int i = 0; i < NUM_BALLS; i++) {
        Ball *b = &balls[i];

        // Update position
        b->x += b->vx;
        b->y += b->vy;

        // Bounce off walls
        if (b->x - b->radius <= 0) {
            b->x = b->radius;
            b->vx *= -1.0f;
        } else if (b->x + b->radius >= ctx->window_width) {
            b->x = ctx->window_width - b->radius;
            b->vx *= -1.0f;
        }

        if (b->y - b->radius <= 0) {
            b->y = b->radius;
            b->vy *= -1.0f;
        } else if (b->y + b->radius >= ctx->window_height) {
            b->y = ctx->window_height - b->radius;
            b->vy *= -1.0f;
        }

        // Draw the ball
        r_Vec2f center = { b->x, b->y };
        r_draw_circle(center, b->radius, b->color);
    }
    
    // Draw some UI over it
    char text[128];
    sprintf(text, "Bouncing Balls Demo: %d Balls", NUM_BALLS);
    r_draw_text(text, (r_Vec2){20, 20}, (r_Color){255, 255, 255, 255});
    
    r_RendererStats stats = r_get_stats();
    sprintf(text, "Vertices: %d | Draw Calls: %d", stats.drawn_vertices, stats.draw_calls);
    r_draw_text(text, (r_Vec2){20, 50}, (r_Color){255, 200, 100, 255});
}

int main() {
    printf("Starting bouncing balls example...\n");

    // Initialize 3000 random balls
    for (int i = 0; i < NUM_BALLS; i++) {
        balls[i].x = randf(100.0f, 700.0f);
        balls[i].y = randf(100.0f, 500.0f);
        balls[i].vx = randf(-4.0f, 4.0f);
        balls[i].vy = randf(-4.0f, 4.0f);
        balls[i].radius = randf(5.0f, 15.0f);
        
        balls[i].color = (r_Color){
            (unsigned char)randf(100.0f, 255.0f), // R
            (unsigned char)randf(100.0f, 255.0f), // G
            (unsigned char)randf(100.0f, 255.0f), // B
            200                                   // A (slightly transparent)
        };
    }

    r_loop_config config = {0};
    config.on_frame = on_frame;

    // We pass a dummy ctx to avoid null pointers in the renderer
    r_Context ctx = {0};
    config.ctx = &ctx;

    r_init("Radikant Metal C - 3000 Bouncing Balls!", 800, 600);
    r_run_loop(&config);

    return 0;
}
