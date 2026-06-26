#include <radikant_renderer.h>
#include "../SRC/input.h"
#include <stdio.h>

// Player state
static float player_x = 400.0f;
static float player_y = 300.0f;
static float player_speed = 5.0f;

void on_frame(r_Context *ctx) {
    // 1. Update Input State
    // This consumes all raw events from the renderer and updates the global input state
    input_update(ctx);
    
    // 2. Handle Keyboard Input
    if (input_is_key_down(KEY_W) || input_is_key_down(KEY_UP)) {
        player_y -= player_speed;
    }
    if (input_is_key_down(KEY_S) || input_is_key_down(KEY_DOWN)) {
        player_y += player_speed;
    }
    if (input_is_key_down(KEY_A) || input_is_key_down(KEY_LEFT)) {
        player_x -= player_speed;
    }
    if (input_is_key_down(KEY_D) || input_is_key_down(KEY_RIGHT)) {
        player_x += player_speed;
    }
    
    // 3. Handle Mouse Input
    int mouse_x = 0, mouse_y = 0;
    input_get_mouse_pos(&mouse_x, &mouse_y);
    
    r_Color player_color = (r_Color){0, 200, 255, 255}; // Default Cyan
    
    // Change color if Left Mouse Button is clicked
    if (input_is_mouse_down(1)) {
        player_color = (r_Color){255, 50, 50, 255}; // Red
    }
    
    // 4. Render Graphics
    r_clear((r_Color){20, 20, 25, 255}); // Dark background
    
    // Draw the player
    r_Rect player_rect = { (int)player_x, (int)player_y, 60, 60 };
    r_draw_rounded_rect(player_rect, 10.0f, player_color);
    
    // Draw a small circle exactly at the mouse cursor
    r_Vec2f mouse_center = { (float)mouse_x, (float)mouse_y };
    r_draw_circle(mouse_center, 10.0f, (r_Color){255, 255, 0, 150}); // Semi-transparent yellow
}

int main() {
    printf("Starting input example... Use WASD to move and Left Click to interact.\n");
    
    r_Context ctx = {0};
    r_loop_config config = {0};
    config.ctx = &ctx;
    config.on_frame = on_frame;
    
    r_init("Radikant Metal C - Input & Movement", 800, 600);
    r_run_loop(&config);
    return 0;
}
