#define KAB_IMPL
#include "kab.h"

#define KAB_QUICK_FONT_IMPLEMENTATION
#include "kab_quick_font.h"

static uint8_t white_bitmap_bytes[4] = {255, 255, 255, 255};
static kabr_bitmap white_bitmap = { .w = 2, .h = 2, .bytes = white_bitmap_bytes };
static float white_bitmap_scale;
static float world_scale = 10.0f;
static kabr_api *renderer;

inline void render_glyph(char c, float x, float y, int points, kabr_color color) {
    int w, h, xoff, yoff;
    uint8_t *char_pixels = kabqf_get_glyph(c, &w, &h, &xoff, &yoff);
    kabr_bitmap bmp = { .w = w, .h = h, .bytes = char_pixels };
    float local_scale = points*96.0f/72.0f/kabqf_metrics.line_height;
    vec2 p = (vec2){ x, y };
    kabr_push_bitmap(renderer, bmp, p, 0.0f, local_scale, world_scale, color);
}

inline void render_text(kab_string text, float x, float y, int points, int flags, kabr_color color) {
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
                render_glyph(*at, at_x, at_y - 0.5f*yoff*scale*pixels_to_world, points, color);
            }
            at_x += (float)kabqf_metrics.advance*scale*pixels_to_world;
        }
        ++at;
    }
}

void render_frametime(kab_memory_arena *frame_arena, float dt) {
    kab_string_builder sb_debug_text = {};
    kab_sb_append_cstylef(frame_arena, &sb_debug_text, "dt: %.1f ms", dt);
    render_text(sb_debug_text.string, -5.0f, 9.0f, 16, 0, KABR_WHITE);
}

void render_corner_edge_test_thingy(uint64_t milliseconds) {
    float t = 2.5f*(sinf(milliseconds*0.001f) + 1.0f);
    render_glyph('C',      0.0f,      0.0f, 32, KABR_GREEN);
    render_glyph('0', -5.0f - t,  5.0f + t, 32, KABR_GREEN);
    render_glyph('1',  5.0f + t,  5.0f + t, 32, KABR_GREEN);
    render_glyph('2',  5.0f + t, -5.0f - t, 32, KABR_GREEN);
    render_glyph('3', -5.0f - t, -5.0f - t, 32, KABR_GREEN);
    render_glyph('T',  0.0f,  10.0f, 32, KABR_GREEN);
    render_glyph('B',  0.0f, -10.0f, 32, KABR_GREEN);
}

inline void render_unit_square(float x, float y, float angle, kabr_color color) {
    kabr_push_bitmap(renderer, white_bitmap, (vec2){ x, y }, angle, white_bitmap_scale, world_scale, color);
}

inline void render_spacing_pattern(float off) {
    kabr_color c[2] = { kabr_col(255, 128, 128, 255), kabr_col(255, 222, 222, 255) };
    for (int i = 0; i < 20; ++i) {
        kabr_push_bitmap(renderer, white_bitmap, (vec2){ (float)i - 9.5f, off }, 0.0f, white_bitmap_scale, world_scale, c[i%2]);
    }
    for (int i = 0; i < 20; ++i) {
        kabr_push_bitmap(renderer, white_bitmap, (vec2){ off, (float)i - 9.5f }, 0.0f, white_bitmap_scale, world_scale, c[i%2]);
    }
}

int WinMain(HINSTANCE inst, HINSTANCE prev_inst, PSTR cmdline, int cmdshow) {
    unused(inst); unused(prev_inst); unused(cmdline); unused(cmdshow);
    kabpf_api *pf = kabpf_create_window("test", 800, 820);
    renderer = &pf->renderer;
    white_bitmap_scale = renderer->target.w/4.0f/world_scale;
    kab_memory_arena _frame_arena = {};
    kab_memory_arena *frame_arena = &_frame_arena;
    while (pf->window.is_open) {
        kab_arena_reset(frame_arena);
        kabpf_process_events();
        kabr_clear(KABR_DARK_GRAY);
        render_frametime(frame_arena, pf->time.dt);
        render_unit_square(0.0f, 0.0f, 0.0f, KABR_WHITE);
        render_corner_edge_test_thingy(pf->time.mseconds);
        render_spacing_pattern(4.5f);
        kabpf_update_window();
    }
    return 0;
}