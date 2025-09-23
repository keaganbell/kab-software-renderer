#define KAB_IMPL
#include "kab.h"

#define KAB_QUICK_FONT_IMPLEMENTATION
#include "kab_quick_font.h"

#define  NOISE_TEXTURE_WIDTH 128
#define NOISE_TEXTURE_HEIGHT 128
static uint8_t noise_bitmap_bytes[NOISE_TEXTURE_WIDTH*NOISE_TEXTURE_HEIGHT];
static bitmap noise_bitmap = { .w = NOISE_TEXTURE_WIDTH, .h = NOISE_TEXTURE_HEIGHT, .bytes = noise_bitmap_bytes };
static uint8_t noise_bitmap_bytes2[NOISE_TEXTURE_WIDTH*NOISE_TEXTURE_HEIGHT];
static bitmap noise_bitmap2 = { .w = NOISE_TEXTURE_WIDTH, .h = NOISE_TEXTURE_HEIGHT, .bytes = noise_bitmap_bytes2 };
static uint8_t white_bitmap_bytes[4] = {255, 255, 255, 255};
static bitmap white_bitmap = { .w = 2, .h = 2, .bytes = white_bitmap_bytes };
static float white_bitmap_scale;
static float world_scale = 10.0f;
static kabr_api *renderer;
static bool slow_path = false;

inline void render_glyph(char c, float x, float y, float angle, int points, kab_color color) {
    int w, h, xoff, yoff;
    uint8_t *char_pixels = kabqf_get_glyph(c, &w, &h, &xoff, &yoff);
    bitmap bmp = { .w = w, .h = h, .bytes = char_pixels };
    float local_scale = points*96.0f/72.0f/kabqf_metrics.line_height;
    vec2 p = (vec2){ x, y };
    push_bitmap(renderer, bmp, p, angle, local_scale, world_scale, color, slow_path);
}

inline void render_text(kab_string text, float x, float y, int points, int flags, kab_color color) {
    unused(flags);
    float pixels_to_world = 2.0f/renderer->target.w*world_scale;
    float scale = points*96.0f/72.0f/kabqf_metrics.line_height;
    char *at = text.value;
    float at_x = x, at_y = y;
    for (int i = 0; i < text.length; ++i) {
        if (*at == '\n') {
            at_y += (float)(kabqf_metrics.line_gap + kabqf_metrics.line_height)*scale*pixels_to_world;
            at_x = x;
        }
        else {
            if (*at != ' ') {
                int w, h, xoff, yoff;
                kabqf_get_glyph(*at, &w, &h, &xoff, &yoff);
                render_glyph(*at, at_x, at_y - 0.5f*yoff*scale*pixels_to_world, 0.0f, points, color);
            }
            at_x += (float)kabqf_metrics.advance*scale*pixels_to_world;
        }
        ++at;
    }
}

void render_frametime(memory_arena *frame_arena, float dt) {
    string_builder sb_debug_text = {};
    sb_append_cstylef(frame_arena, &sb_debug_text, "dt: %.1f ms", dt);
    render_text(sb_debug_text.string, -8.5f, 9.0f, 16, 0, COLOR_WHITE);
}

void render_corner_edge_test_thingy(uint64_t milliseconds) {
    float t = 2.5f*(sinf(milliseconds*0.001f) + 1.0f);
    render_glyph('C',      0.0f,      0.0f, 0.0f, 32, COLOR_GREEN);
    render_glyph('0', -5.0f - t,  5.0f + t, 0.0f, 32, COLOR_GREEN);
    render_glyph('1',  5.0f + t,  5.0f + t, 0.0f, 32, COLOR_GREEN);
    render_glyph('2',  5.0f + t, -5.0f - t, 0.0f, 32, COLOR_GREEN);
    render_glyph('3', -5.0f - t, -5.0f - t, 0.0f, 32, COLOR_GREEN);
    render_glyph('T',  0.0f,  10.0f, 0.0f, 32, COLOR_GREEN);
    render_glyph('B',  0.0f, -10.0f, 0.0f, 32, COLOR_GREEN);
}

inline void render_unit_square(float x, float y, float angle, kab_color color) {
    push_bitmap(renderer, white_bitmap, (vec2){ x, y }, angle, white_bitmap_scale, world_scale, color, slow_path);
}

inline void render_spacing_pattern(float off) {
    kab_color c[2] = { kab_col(255, 128, 128, 255), kab_col(255, 222, 222, 255) };
    for (int i = 0; i < 20; ++i) {
        push_bitmap(renderer, white_bitmap, (vec2){ (float)i - 9.5f, off }, 0.0f, white_bitmap_scale, world_scale, c[i%2], slow_path);
    }
    for (int i = 0; i < 20; ++i) {
        push_bitmap(renderer, white_bitmap, (vec2){ off, (float)i - 9.5f }, 0.0f, white_bitmap_scale, world_scale, c[i%2], slow_path);
    }
}

void generate_noise(uint8_t *bytes, int width, int height, float lacunarity, float gain, int octaves) {
    unused(lacunarity); unused(gain); unused(octaves);
    float *temp = malloc(width*height*4);
    float min = FLT_MAX;
    float max = FLT_MIN;
    float *at = temp;
    for (float j = 0; j < (float)height; j += 1.0f) {
        for (float i = 0; i < (float)width; i += 1.0f) {
            float x = (i)*0.5f, y = (j)*0.5f, z = 0.5f;
            //*at = stb_perlin_noise3(x, y, z, 32, 32, 32);
            //*at = stb_perlin_ridge_noise3(x, y, z, lacunarity, gain, 1.0f, octaves);
            *at = stb_perlin_fbm_noise3(x, y, z, lacunarity, gain, octaves);
            //*at = stb_perlin_turbulence_noise3(x, y, z, lacunarity, gain, octaves);
            if (*at > max)
                max = *at;
            else if (*at < min)
                min = *at;
            ++at;
        }
    }
    float scale = 1.0f/max;
    at = temp;
    for (int j = 0; j < height; ++j) {
        for (int i = 0; i < width; ++i) {
            *bytes++ = (uint8_t)((*at++)*scale*255);
        }
    }
    free(temp);
}

void render_funny_fog_effect_thing(float zoom, float time) {
    uint8_t alpha = 50;
    {
        kab_color c = kab_col(245, 245, 245, alpha);
        vec2 p = {};
        float s = 50.0f + time*expf(-time);
        float a = 360.0f*sinf(time*0.00001f);
        push_bitmap(renderer, noise_bitmap, p, a, s*zoom, world_scale, c, slow_path);
    }
    {
        kab_color c = kab_col(245, 245, 245, alpha);
        vec2 p = {};
        float s = 70.0f - time*0.0001f;
        float a = -360.0f*sinf(time*0.00008f);
        push_bitmap(renderer, noise_bitmap, p, a, s*zoom, world_scale, c, slow_path);
    }
    {
        kab_color c = kab_col(243, 242, 240, alpha);
        vec2 p = { .x = 0.0f, .y = 10.0f*sinf(time*0.0018f) };
        float s = 70.0f - time*0.0001f;
        float a = 4.0f;
        push_bitmap(renderer, noise_bitmap2, p, a, s*zoom, world_scale, c, slow_path);
    }
    {
        kab_color c = kab_col(243, 242, 240, alpha);
        vec2 p = { .x = 8.0f*sinf(time*0.0024f), .y = 0.0f };
        float s = 70.0f - time*0.0001f;
        float a = -2.0f;
        push_bitmap(renderer, noise_bitmap2, p, a, s*zoom, world_scale, c, slow_path);
    }
}

void render_debug_timers(memory_arena *scratch) {
    int offset = 0;
    for (int i = 0; i < TIME_BLOCK_MAX_COUNT; ++i) {
        if (timed_blocks[i].hit_count > 0) {
            string_builder sb = {};
            sb_append_cstylef(scratch, &sb, "ID %d: %d hits, %zu cycles/hit", i, timed_blocks[i].hit_count, timed_blocks[i].elapsed_cycles/timed_blocks[i].hit_count);
            render_text(sb.string, -1.0f, 9.0f - 0.75f*(i - offset), 16, 0, kab_col(255, 255, 0, 255));
            timed_blocks[i] = (block_timer){};
        }
        else {
            ++offset;
        }
    }
}

int WinMain(HINSTANCE inst, HINSTANCE prev_inst, PSTR cmdline, int cmdshow) {
    unused(inst); unused(prev_inst); unused(cmdline); unused(cmdshow);
    kabpf_api *pf = kabpf_create_window("test", 800, 820);
    renderer = &pf->renderer;
    button_state *buttons = pf->input.buttons;
    white_bitmap_scale = renderer->target.w/4.0f/world_scale;
    memory_arena _frame_arena = {};
    memory_arena *frame_arena = &_frame_arena;
    generate_noise(noise_bitmap_bytes, NOISE_TEXTURE_WIDTH, NOISE_TEXTURE_HEIGHT, 2.0f, 0.5f, 6);
    generate_noise(noise_bitmap_bytes2, NOISE_TEXTURE_WIDTH, NOISE_TEXTURE_HEIGHT, 1.0f, 0.25f, 8);
    float zoom = 1.0f;
    while (pf->window.is_open) {
        arena_reset(frame_arena);
        kabpf_process_events();
        float seconds = pf->time.useconds*0.000001f;
        float dt = pf->time.dt;

        if (button_down(buttons, BUTTON_KEY_UP))
            zoom += 0.00016f*dt;
        if (button_down(buttons, BUTTON_KEY_DOWN))
            zoom -= 0.00016f*dt;
        if (button_pressed(buttons, BUTTON_KEY_SPACE))
            slow_path = !slow_path;

        clear_target(renderer->target, kab_col(12, 12, 12, 0));
        render_funny_fog_effect_thing(zoom, seconds);
        render_spacing_pattern(-9.5f);
        static float angle;
        angle += 0.0004f*dt;
        render_glyph('C', 0.0f, 0.0f, angle, 64, COLOR_GREEN);
        render_frametime(frame_arena, dt);
        render_debug_timers(frame_arena);
        kabpf_update_window();
    }
    return 0;
}


