#if !defined(KAB_INCLUDED)
#define KAB_INCLUDED

#pragma warning(disable:4201)

#define _CRT_SECURE_NO_WARNINGS
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <float.h>
#include <math.h>
#include <immintrin.h>

#if defined(_WIN64)
#include <windows.h>
#else
// LINUX
#endif

#if defined(KAB_IMPL)
#define STB_TRUETYPE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_PERLIN_IMPLEMENTATION
#endif

#include "stb_truetype.h"
#include "stb_image_write.h"
#include "stb_perlin.h"

typedef unsigned int bool;
#define  true (1!=0)
#define false (1==0)

#define unused(x) (void)(x)
#define kab_assert(x) if (!(x)) *((int *)0) = 1

/////////////////////////////////////////////////////////////////////////////////////
//
//                  @MEMORY
//
/////////////////////////////////////////////////////////////////////////////////////
typedef struct {
    uint8_t *data;
    size_t size;
} kab_buffer;
#define kab_buffer_is_valid(b) ((b).data != 0)

#define ARENA_RESERVE_CAP 2*1024*1024*1024ull
typedef struct {
    uint8_t *base;
    size_t used;
    size_t capacity;
} memory_arena;
#define arena_reset(a) (a)->used = 0
#define arena_clear(a) memset((a)->base, 0, (a)->capacity)
#define arena_push_array(arena, type, count) (type *)arena_push(arena, sizeof(type)*count)
#define arena_push_struct(arena, type) (type *)arena_push(arena, sizeof(type))
void *arena_push(memory_arena *arena, size_t size);

typedef struct {
    int count;
    int stride;
    int capacity;
} darray_header;
#define darray_header_cast(ptr) (((darray_header *)ptr) - 1)
#define darray_count(ptr) darray_header_cast(ptr)->count
#define darray_stride(ptr) darray_header_cast(ptr)->stride
#define darray_capacity(ptr) darray_header_cast(ptr)->capacity
#define darray_is_valid(ptr) (darray_header_cast(ptr) != 0)
#define darray_add(ptr, count) darray_add_(darray_header_cast(ptr), count)
void *darray_add_(darray_header *header, int count);
#define darray_alloc(type, count) (type *)darray_alloc_(count, sizeof(type), true)
void *darray_alloc_(int count, int stride, bool clear);


/////////////////////////////////////////////////////////////////////////////////////
//
//                  @STRINGS
//
/////////////////////////////////////////////////////////////////////////////////////
typedef struct {
    char *value;
    size_t length;
} kab_string;
#define string_lit(str) (kab_string){ .value = str, .length = sizeof(str) - 1 }
kab_string string_copy(memory_arena *arena, kab_string src);
kab_string string_copy_cstyle(memory_arena *arena, char *src);

typedef struct {
    kab_string string;
    size_t capacity;
} string_builder;
void sb_append(memory_arena *arena, string_builder *sb, kab_string str);
void sb_appendf(memory_arena *arena, string_builder *sb, kab_string str, ...);
void sb_append_cstyle(memory_arena *arena, string_builder *sb, char *str);
void sb_append_cstylef(memory_arena *arena, string_builder *sb, char *str, ...);


/////////////////////////////////////////////////////////////////////////////////////
//
//                  @MATH
//
/////////////////////////////////////////////////////////////////////////////////////
typedef struct {
    int x, y;
} vec2i;
typedef struct {
    float x, y;
} vec2;
//#define min(x, y) ((x) < (y) ? (x) : (y))
//#define max(x, y) ((x) > (y) ? (x) : (y))
#define clamp(v, lo, hi) ((v) < (lo) ? (lo) : (v) > (hi) ? (hi) : (v))
inline uint8_t lerp_uint8(uint8_t d, uint8_t s, float t);
inline float length2(vec2 v);
inline float dot2(vec2 a, vec2 b);
inline int length2i(vec2i v);
inline int dot2i(vec2i a, vec2i b);
inline vec2i ftoi2(vec2 v);
inline vec2i neg2i(vec2i a);
inline vec2i add2i(vec2i a, vec2i b);
inline vec2i sub2i(vec2i a, vec2i b);

/////////////////////////////////////////////////////////////////////////////////////
//
//                  @SOFTWARE RENDERING
//
/////////////////////////////////////////////////////////////////////////////////////
typedef union {
    struct {
        uint8_t b, g, r, a;
    };
    uint32_t v;
} kab_color;
#define kab_col(r, g, b, a)         (kab_color){   b,   g,   r,   a }
#define COLOR_RED                   (kab_color){   0,   0, 255, 255 }
#define COLOR_GREEN                 (kab_color){   0, 255,   0, 255 }
#define COLOR_BLUE                  (kab_color){ 255,   0,   0, 255 }
#define COLOR_WHITE                 (kab_color){ 255, 255, 255, 255 }
#define COLOR_BLACK                 (kab_color){   0,   0,   0, 255 }
#define COLOR_DARK_GRAY             (kab_color){  26,  24,  22, 255 }

typedef struct {
    int w, h;
    union {
        uint32_t *pixels;
        uint8_t  *bytes;
    };
} bitmap;

// renderer fat struct. Then, pull stuff out when when I try to support
// other hardware APIs
typedef struct {
    bitmap target;
} kabr_api;
inline kab_color color_blend_alpha(kab_color dest, kab_color src);
inline kab_color color_lerp(kab_color dest, kab_color src, float t);
inline kab_color color_scale(kab_color c, float t);
inline kab_color color_mix(kab_color c1, kab_color c2);
uint8_t texelfetch_uint8(bitmap texture, float u, float v);
void draw_bitmap_quickly(kabr_api *api, bitmap bmp, vec2 p, vec2 x_axis, vec2 y_axis, kab_color color);
void draw_bitmap_slowly(kabr_api *api, bitmap bmp, vec2 p, vec2 x_axis, vec2 y_axis, kab_color color);


/////////////////////////////////////////////////////////////////////////////////////
//
//                  @PLATFORM
//
/////////////////////////////////////////////////////////////////////////////////////
typedef enum {
    TIME_BLOCK_draw_bitmap_slowly,
    TIME_BLOCK_fill_pixel_slowly,
    TIME_BLOCK_draw_bitmap_quickly,
    TIME_BLOCK_fill_pixel_quickly,

    TIME_BLOCK_MAX_COUNT
} time_block;
typedef struct {
    uint64_t cycle_read;
    uint64_t elapsed_cycles;
    int hit_count;
} block_timer;
block_timer timed_blocks[TIME_BLOCK_MAX_COUNT];
// TODO: #define away when in release branch
#define BEGIN_BLOCK(name) { \
    timed_blocks[TIME_BLOCK_##name].cycle_read = __rdtsc(); \
}
#define END_BLOCK(name) { \
    timed_blocks[TIME_BLOCK_##name].hit_count++; \
    timed_blocks[TIME_BLOCK_##name].elapsed_cycles += __rdtsc() - timed_blocks[TIME_BLOCK_##name].cycle_read; \
}
#define END_BLOCK_COUNTED(name, count) { \
    timed_blocks[TIME_BLOCK_##name].hit_count += count; \
    timed_blocks[TIME_BLOCK_##name].elapsed_cycles += __rdtsc() - timed_blocks[TIME_BLOCK_##name].cycle_read; \
}

typedef enum {
    BUTTON_KEY_SPACE,
    BUTTON_KEY_ESCAPE,
    BUTTON_KEY_SHIFT,

    BUTTON_KEY_W,
    BUTTON_KEY_A,
    BUTTON_KEY_S,
    BUTTON_KEY_D,

    BUTTON_KEY_LEFT,
    BUTTON_KEY_RIGHT,
    BUTTON_KEY_UP,
    BUTTON_KEY_DOWN,

    BUTTON_MOUSE_LEFT,
    BUTTON_MOUSE_RIGHT,

    BUTTON_TYPE_MAX_COUNT
} button_type;

typedef struct {
    bool pressed;
    bool released;
    bool down;
} button_state;

typedef struct {
    struct { 
        char *title;
        int width, height;
        bool is_open;
    } window;
    struct {
        uint64_t useconds;
        uint64_t mseconds;
        uint64_t seconds;
        float dt;
    } time;
    struct {
        button_state buttons[BUTTON_TYPE_MAX_COUNT];
    } input;
    kabr_api renderer;
} kabpf_api;
#if defined(_WIN64)
typedef struct {
    kabpf_api common;
    HWND window_handle;
    uint64_t counter_frequency;
    uint64_t ustart;
} kabpf_windows_api;
#define kabpf_virt_alloc(size) (uint8_t *)VirtualAlloc(NULL, size, MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE)
#define kabpf_reserve_memory(size) (uint8_t *)VirtualAlloc(NULL, size, MEM_RESERVE, PAGE_READWRITE)
#define kabpf_commit_memory(ptr, size) (uint8_t *)VirtualAlloc(ptr, size, MEM_COMMIT, PAGE_READWRITE)
#endif // _WIN64


/////////////////////////////////////////////////////////////////////////////////////
//
//                 @IMPLEMENTATION 
//
/////////////////////////////////////////////////////////////////////////////////////
#if defined(KAB_IMPL)

/////////////////////////////////////////////////////////////////////////////////////
//
//                  @MEMORY
//
/////////////////////////////////////////////////////////////////////////////////////
kab_buffer read_entire_file(const char *filename) { 
    kab_buffer buffer = {};
    FILE *file = fopen(filename, "rb");
    if (file) {
        fseek(file, 0, SEEK_END);
        size_t size = ftell(file);
        fseek(file, 0, SEEK_SET);
        buffer = (kab_buffer){
            .data = (unsigned char *)malloc(size + 1),
            .size = size,
        };
        buffer.data[size] = 0;
        fread(buffer.data, 1, size, file);
    }
    return buffer;
}

kab_buffer buffer_alloc(size_t size, bool clear_to_zero) {
    kab_buffer result = { .data = (uint8_t*)malloc(size), .size = size };
    if (clear_to_zero)
        memset(result.data, 0, size);
    return result;
}

inline void buffer_free(kab_buffer *buffer) {
    free(buffer->data);
    *buffer = (kab_buffer){};
}

void *arena_push(memory_arena *arena, size_t size) {
    kab_assert(arena);
    kab_assert(size < ARENA_RESERVE_CAP);
    kab_assert(arena->used < ARENA_RESERVE_CAP - size);
    if (!arena->base) {
        *arena = (memory_arena){};
        arena->base = kabpf_reserve_memory(ARENA_RESERVE_CAP);
    }
    if (arena->used + size > arena->capacity) {
        size_t new_cap = ((arena->used + size + 4095)/4096)*4096;
        arena->base = kabpf_commit_memory(arena->base, new_cap);
        arena->capacity = new_cap;
    }
    kab_assert(arena->base);
    void *result = arena->base + arena->used;
    arena->used += size;
    return result;
}

void *darray_alloc_(int count, int stride, bool clear) {
    darray_header *header = (darray_header *)malloc(count*stride);
    if (clear) 
        memset(header, 0, count*stride);
    header->count = 0;
    header->stride = stride;
    header->capacity = count;
    return (void *)(header + 1);
}

#if 0
void *darray_add_(darray_header *header, int count) {
    if (header->count + count > header->capacity)
        darray_grow(header);
    return header
}
#endif

/////////////////////////////////////////////////////////////////////////////////////
//
//                  @STRINGS
//
/////////////////////////////////////////////////////////////////////////////////////
kab_string string_copy(memory_arena *arena, kab_string src) {
    kab_string result = {};
    result.value = arena_push_array(arena, char, src.length);
    memcpy(result.value, src.value, src.length);
    result.length = src.length;
    return result;
}

kab_string string_copy_cstyle(memory_arena *arena, char *src) {
    kab_string result = {};
    size_t length = strlen(src);
    result.value = arena_push_array(arena, char, length);
    memcpy(result.value, src, length);
    result.length = length;
    return result;
}

void sb_append(memory_arena *arena, string_builder *sb, kab_string str) {
    if (sb->string.length + str.length > sb->capacity) {
        kab_string temp = sb->string;
        sb->string.value = arena_push_array(arena, char, str.length + 2*sb->capacity);
        // TODO: handle failure
        kab_assert(sb->string.value);
        sb->capacity = str.length + 2*sb->capacity;
        memcpy(sb->string.value, temp.value, temp.length);
        sb->string.length = temp.length;
    }
    char *at = sb->string.value + sb->string.length;
    memcpy(at, str.value, str.length);
    sb->string.length += str.length;
}

void sb_appendf(memory_arena *arena, string_builder *sb, kab_string fmt, ...) {
    char buffer[512] = {};
    char *end = buffer + sizeof(buffer);
    *end = 0; // null terminate
    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt.value, args);
    va_end(args);
    kab_assert(*end == 0); // check for overrun
    kab_string temp = { .value = buffer, .length = strlen(buffer) };
    sb_append(arena, sb, temp);

}

inline void sb_append_cstyle(memory_arena *arena, string_builder *sb, char *str) {
    kab_string string = { .value = str, .length = strlen(str) };
    sb_append(arena, sb, string);
}

inline void sb_append_cstylef(memory_arena *arena, string_builder *sb, char *fmt, ...) {
    char buffer[512] = {};
    char *end = buffer + sizeof(buffer);
    *end = 0; // null terminate
    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);
    kab_assert(*end == 0); // check for overrun
    kab_string temp = { .value = buffer, .length = strlen(buffer) };
    sb_append(arena, sb, temp);
}

/////////////////////////////////////////////////////////////////////////////////////
//
//                  @MATH
//
/////////////////////////////////////////////////////////////////////////////////////
inline uint8_t lerp_uint8(uint8_t d, uint8_t s, float t) {
    t = clamp(t, 0.0f, 1.0f);
    float a = (float)d;
    float b = (float)s;
    int r = (int)roundf(t*(b - a));
    return d + (uint8_t)r;
}
inline float dot2(vec2 a, vec2 b) {
    return a.x*b.x + a.y*b.y;
}
inline float length2(vec2 v) {
    return sqrtf(v.x*v.x + v.y*v.y);
}
inline vec2 scale2(vec2 v, float t) {
    return (vec2){ v.x*t, v.y*t };
}
inline vec2 add2(vec2 a, vec2 b) {
    return (vec2){ a.x + b.x, a.y + b.y };
}
inline vec2 sub2(vec2 a, vec2 b) {
    return (vec2){ a.x - b.x, a.y - b.y };
}
inline vec2 itof2(vec2i v) {
    return (vec2){ (float)v.x, (float)v.y };
}
inline vec2 neg2(vec2 a) {
    return (vec2){ -a.x, -a.y };
}
inline int length2i(vec2i v) {
    return (int)roundf(sqrtf((float)v.x*v.x + (float)v.y*v.y));
}
inline int dot2i(vec2i a, vec2i b) {
    return a.x*b.x + a.y*b.y;
}
inline vec2i add2i(vec2i a, vec2i b) {
    return (vec2i){ a.x + b.x, a.y + b.y };
}
inline vec2i sub2i(vec2i a, vec2i b) {
    return (vec2i){ a.x - b.x, a.y - b.y };
}
inline vec2i ftoi2(vec2 v) {
    return (vec2i){ (int)roundf(v.x), (int)roundf(v.y) };
}
inline vec2i neg2i(vec2i a) {
    return (vec2i){ -a.x, -a.y };
}

/////////////////////////////////////////////////////////////////////////////////////
//
//                  @SOFTWARE RENDERING
//
/////////////////////////////////////////////////////////////////////////////////////
inline kab_color color_blend_alpha(kab_color dest, kab_color src) {
    float t = (float)src.a/255.0f;
    int alpha = (int)dest.a + (int)src.a;
    kab_color result = {};
    result.a = (uint8_t)clamp(alpha, 0, 255);
    result.r = lerp_uint8(dest.r, src.r, t);
    result.g = lerp_uint8(dest.g, src.g, t);
    result.b = lerp_uint8(dest.b, src.b, t);
    return result;
}

inline kab_color color_lerp(kab_color dest, kab_color src, float t) {
    kab_color result = {};
    result.a = lerp_uint8(dest.a, src.a, t);
    result.r = lerp_uint8(dest.r, src.r, t);
    result.g = lerp_uint8(dest.g, src.g, t);
    result.b = lerp_uint8(dest.b, src.b, t);
    return result;
}

inline kab_color color_scale(kab_color c, float t) {
    float a  = (float)(c.a)/255.0f;
    float r  = (float)(c.r)/255.0f;
    float g  = (float)(c.g)/255.0f;
    float b  = (float)(c.b)/255.0f;
    kab_color result = {};
    result.a = (uint8_t)((a*t)*255.0f);
    result.r = (uint8_t)((r*t)*255.0f);
    result.g = (uint8_t)((g*t)*255.0f);
    result.b = (uint8_t)((b*t)*255.0f);
    return result;
}

inline kab_color color_mix(kab_color c1, kab_color c2) {
    float a1  = (float)(c1.a)/255.0f;
    float r1  = (float)(c1.r)/255.0f;
    float g1  = (float)(c1.g)/255.0f;
    float b1  = (float)(c1.b)/255.0f;
    float a2  = (float)(c2.a)/255.0f;
    float r2  = (float)(c2.r)/255.0f;
    float g2  = (float)(c2.g)/255.0f;
    float b2  = (float)(c2.b)/255.0f;
    kab_color result = {};
    result.a = (uint8_t)((a1*a2)*255.0f);
    result.r = (uint8_t)((r1*r2)*255.0f);
    result.g = (uint8_t)((g1*g2)*255.0f);
    result.b = (uint8_t)((b1*b2)*255.0f);
    return result;
}

uint8_t texelfetch_uint8(bitmap texture, float u, float v) {
    int w = texture.w, h = texture.h;
    uint8_t *pixels = texture.bytes;
    // TODO: clamping. SSE?
    float tx = 1.0f + (float)(w - 2)*u;
    float ty = 1.0f + (float)(h - 2)*v;
    int px = (int)tx;
    int py = (int)ty;
    float frac_x = tx - (float)px;
    float frac_y = ty - (float)py;
    uint8_t a = pixels[py*w + px];
    uint8_t b = pixels[py*w + px + 1];
    uint8_t c = pixels[(py + 1)*w + px];
    uint8_t d = pixels[(py + 1)*w + px + 1];
    uint8_t ab = lerp_uint8(a, b, frac_x);
    uint8_t cd = lerp_uint8(c, d, frac_x);
    return lerp_uint8(ab, cd, frac_y);
}

// normalized coordinates are (-1, 1) with origin at the center and y increasing up on the screen.
// doesn't actually handle arbitrary rotations.
void draw_bitmap_axis_aligned(kabr_api *api, bitmap bmp, vec2 p, vec2 x_axis, vec2 y_axis, kab_color color) {
    // converts normalized coordinates to screen space
    float scale_norm_to_pixels = api->target.w/2.0f;
    float scale_x = length2(x_axis);
    float scale_y = length2(y_axis);
    //vec2 x_hat = scale2(x_axis, 1.0f/scale_x);
    //vec2 y_hat = scale2(y_axis, 1.0f/scale_y);
    int pw = (int)roundf(bmp.w*scale_x);
    int ph = (int)roundf(bmp.h*scale_y);
    int px = (int)roundf( (p.x + 1.0f)*scale_norm_to_pixels - pw/2.0f);
    int py = (int)roundf(-(p.y - 1.0f)*scale_norm_to_pixels - ph/2.0f);
    int min_px = max(px, 0);
    int min_py = max(py, 0);
    int max_px = min(px + pw, api->target.w);
    int max_py = min(py + ph, api->target.h);
    uint32_t *dest_row = api->target.pixels + min_py*api->target.w + min_px;
    for (int j = min_py; j < max_py; ++j) {
        uint32_t *dest = dest_row;
        for (int i = min_px; i < max_px; ++i) {
            float u = (float)(i - px)/pw;
            float v = (float)(j - py)/ph;
            uint8_t a = texelfetch_uint8(bmp, u, v);
            kab_color src_alpha  = { a, a, a, a };
            kab_color src_color  = color_mix(src_alpha, color);
            kab_color dest_color = { .v = api->target.pixels[j*api->target.w + i] };
            *dest++ = color_blend_alpha(dest_color, src_color).v;
        }
        dest_row += api->target.w;
    }
}

// input takes normalized coordinates where (0, 0) is the center of the screen and 
// -1 < x, y < 1, where y increases upward. this draw function does the y-axis flip.
void draw_bitmap_slowly(kabr_api *api, bitmap bmp, vec2 p, vec2 x_axis, vec2 y_axis, kab_color color) {
    BEGIN_BLOCK(draw_bitmap_slowly);
    int w = bmp.w, h = bmp.h;
    bitmap target = api->target;
    float scale_norm_to_pixels = target.w/2.0f;
    float inv_255 = 1.0f/255.0f;
    float x_axis_length = length2(x_axis);
    float y_axis_length = length2(y_axis);
    float uv_norm_x = 1.0f/(x_axis_length*scale_norm_to_pixels);
    float uv_norm_y = 1.0f/(y_axis_length*scale_norm_to_pixels);
    float xhat_x = x_axis.x/x_axis_length;
    float xhat_y = x_axis.y/x_axis_length;
    float yhat_x = y_axis.x/y_axis_length;
    float yhat_y = y_axis.y/y_axis_length;
    float px_x =  x_axis.x*scale_norm_to_pixels;
    float px_y = -x_axis.y*scale_norm_to_pixels;
    float py_x =  y_axis.x*scale_norm_to_pixels;
    float py_y = -y_axis.y*scale_norm_to_pixels;
    float po_x  = (1.0f + p.x)*scale_norm_to_pixels;
    float po_y  = (1.0f - p.y)*scale_norm_to_pixels; // origin is top left corner
    float bb_x[] = { po_x, po_x + px_x, po_x + py_x, po_x + px_x + py_x };
    float bb_y[] = { po_y, po_y + px_y, po_y + py_y, po_y + px_y + py_y };
    int min_x = api->target.w;
    int max_x = 0;
    int min_y = api->target.h;
    int max_y = 0;
    for (int i = 0; i < 4; ++i) {
        int floor_x = (int)floorf(bb_x[i]);
        int ceil_x  = (int)ceilf(bb_x[i]);
        int floor_y = (int)floorf(bb_y[i]);
        int ceil_y  = (int)ceilf(bb_y[i]);
        if (min_x > floor_x) min_x = floor_x;
        if (min_y > floor_y) min_y = floor_y;
        if (max_x < ceil_x) max_x = ceil_x;
        if (max_y < ceil_y) max_y = ceil_y;
    }
    min_x = max(min_x, 0);
    min_y = max(min_y, 0);
    max_x = min(max_x, target.w);
    max_y = min(max_y, target.h);
    uint32_t *dest_row = api->target.pixels + min_y*api->target.w + min_x;
    BEGIN_BLOCK(fill_pixel_slowly);
    for (int j = min_y; j < max_y; ++j) {
        uint32_t *dest = dest_row;
        for (int i = min_x; i < max_x; ++i) {
            int ppx = i;
            int ppy = j;
            float dx = ppx - po_x;
            float dy = -ppy + po_y;
            float u = (dx*xhat_x + dy*xhat_y)*uv_norm_x;
            float v = 1.0f - (dx*yhat_x + dy*yhat_y)*uv_norm_y;
            if (u >= 0.0f && u <= 1.0f && v >= 0.0f && v <= 1.0f) {
                uint8_t *pixels = bmp.bytes;
                float tx = (w - 1)*u;
                float ty = (h - 1)*v;
                int px = (int)tx;
                int py = (int)ty;
                float frac_x = tx - (float)px;
                float frac_y = ty - (float)py;
                float texel0 = (float)pixels[py*w + px];
                float texel1 = (float)pixels[py*w + px + 1];
                float texel2 = (float)pixels[(py + 1)*w + px];
                float texel3 = (float)pixels[(py + 1)*w + px + 1];
                float ab = texel0 + (texel1 - texel0)*frac_x;
                float cd = texel2 + (texel3 - texel2)*frac_x;
                float value = (ab + (cd - ab)*frac_y)*inv_255;
                float src_a = value*inv_255*color.a;
                float src_r = color.r*src_a*inv_255;
                float src_g = color.g*src_a*inv_255;
                float src_b = color.b*src_a*inv_255;
                kab_color dest_color = { .v = *dest };
                float dest_a = inv_255*dest_color.a;
                float dest_r = inv_255*dest_color.r;
                float dest_g = inv_255*dest_color.g;
                float dest_b = inv_255*dest_color.b;
                float final_r = (1.0f - src_a)*dest_r + src_r;
                float final_g = (1.0f - src_a)*dest_g + src_g;
                float final_b = (1.0f - src_a)*dest_b + src_b;
                float final_a = dest_a + (1.0f - dest_a)*src_a;
                uint8_t out_r = (uint8_t)clamp((int)roundf(final_r*255.0f), 0, 255);
                uint8_t out_g = (uint8_t)clamp((int)roundf(final_g*255.0f), 0, 255);
                uint8_t out_b = (uint8_t)clamp((int)roundf(final_b*255.0f), 0, 255);
                uint8_t out_a = (uint8_t)clamp((int)roundf(final_a*255.0f), 0, 255);
                *dest = kab_col(out_r, out_g, out_b, out_a).v;
            }
            ++dest;
        }
        dest_row += api->target.w;
    }
    END_BLOCK_COUNTED(fill_pixel_slowly, (max_x - min_x)*(max_y - min_y));
    END_BLOCK(draw_bitmap_slowly);
}

// input takes normalized coordinates where (0, 0) is the center of the screen and 
// -1 < x, y < 1, where y increases upward. this draw function does the y-axis flip.
void draw_bitmap_quickly(kabr_api *api, bitmap bmp, vec2 p, vec2 x_axis, vec2 y_axis, kab_color color) {
    BEGIN_BLOCK(draw_bitmap_quickly);
    int w = bmp.w, h = bmp.h;
    bitmap target = api->target;
    float scale_norm_to_pixels = target.w/2.0f;
    float inv_255 = 1.0f/255.0f;
    __m128 two55_4x = _mm_set_ps1(255.0f);
    __m128 inv_255_4x = _mm_set_ps1(inv_255);
    __m128 one_4x = _mm_set_ps1(1.0f);
    __m128 zero_4x = _mm_set_ps1(0.0f);
    float colora = color.a*inv_255;
    float colorr = color.r*colora*inv_255;
    float colorg = color.g*colora*inv_255;
    float colorb = color.b*colora*inv_255;
    __m128 colorr_4x = _mm_set_ps1(colorr);
    __m128 colorg_4x = _mm_set_ps1(colorg);
    __m128 colorb_4x = _mm_set_ps1(colorb);
    __m128 colora_4x = _mm_set_ps1(colora);
    float x_axis_length = length2(x_axis);
    float y_axis_length = length2(y_axis);
    float uv_norm_x = 1.0f/(x_axis_length*scale_norm_to_pixels);
    float uv_norm_y = 1.0f/(y_axis_length*scale_norm_to_pixels);
    float xhat_x = x_axis.x/x_axis_length;
    float xhat_y = x_axis.y/x_axis_length;
    float yhat_x = y_axis.x/y_axis_length;
    float yhat_y = y_axis.y/y_axis_length;
    float px_x =  x_axis.x*scale_norm_to_pixels;
    float px_y = -x_axis.y*scale_norm_to_pixels;
    float py_x =  y_axis.x*scale_norm_to_pixels;
    float py_y = -y_axis.y*scale_norm_to_pixels;
    float po_x  = (1.0f + p.x)*scale_norm_to_pixels;
    float po_y  = (1.0f - p.y)*scale_norm_to_pixels; // origin is top left corner
    float bb_x[] = { po_x, po_x + px_x, po_x + py_x, po_x + px_x + py_x };
    float bb_y[] = { po_y, po_y + px_y, po_y + py_y, po_y + px_y + py_y };
    int min_x = api->target.w;
    int max_x = 0;
    int min_y = api->target.h;
    int max_y = 0;
    for (int i = 0; i < 4; ++i) {
        int floor_x = (int)floorf(bb_x[i]);
        int ceil_x  = (int)ceilf(bb_x[i]);
        int floor_y = (int)floorf(bb_y[i]);
        int ceil_y  = (int)ceilf(bb_y[i]);
        if (min_x > floor_x) min_x = floor_x;
        if (min_y > floor_y) min_y = floor_y;
        if (max_x < ceil_x) max_x = ceil_x;
        if (max_y < ceil_y) max_y = ceil_y;
    }
    min_x = max(min_x, 0);
    min_y = max(min_y, 0);
    max_x = min(max_x, target.w);
    max_y = min(max_y, target.h);
    uint32_t *dest_row = api->target.pixels + min_y*api->target.w + min_x;
    BEGIN_BLOCK(fill_pixel_quickly);
    for (int j = min_y; j < max_y; ++j) {
        uint32_t *dest = dest_row;
        for (int i = min_x; i < max_x; i += 4) {
            float texel0[4] = {};
            float texel1[4] = {};
            float texel2[4] = {};
            float texel3[4] = {};
            float frac_x[4] = {};
            float frac_y[4] = {};
            uint32_t masks[4] = {};
            for (int pidx = 0; pidx < 4; ++pidx) {
                int ppx = i + pidx;
                int ppy = j;
                float dx = ppx - po_x;
                float dy = -ppy + po_y;
                float u = (dx*xhat_x + dy*xhat_y)*uv_norm_x;
                float v = 1.0f - (dx*yhat_x + dy*yhat_y)*uv_norm_y;
                if (u >= 0.0f && u <= 1.0f && v >= 0.0f && v <= 1.0f) {
                    masks[pidx] = 0xffffffff;
                    uint8_t *pixels = bmp.bytes;
                    float tx = (w - 1)*u;
                    float ty = (h - 1)*v;
                    int px = (int)tx;
                    int py = (int)ty;
                    frac_x[pidx] = tx - (float)px;
                    frac_y[pidx] = ty - (float)py;
                    texel0[pidx] = (float)pixels[py*w + px];
                    texel1[pidx] = (float)pixels[py*w + px + 1];
                    texel2[pidx] = (float)pixels[(py + 1)*w + px];
                    texel3[pidx] = (float)pixels[(py + 1)*w + px + 1];
                }
            }
            kab_color *dest_color = (kab_color *)dest;
            __m128i dest_4x = _mm_loadu_epi32(dest);
            __m128 destr_4x = _mm_mul_ps(_mm_cvtepi32_ps(_mm_set_epi32(dest_color[0].r, dest_color[1].r, dest_color[2].r, dest_color[3].r)), inv_255_4x);
            __m128 destg_4x = _mm_mul_ps(_mm_cvtepi32_ps(_mm_set_epi32(dest_color[0].g, dest_color[1].g, dest_color[2].g, dest_color[3].g)), inv_255_4x);
            __m128 destb_4x = _mm_mul_ps(_mm_cvtepi32_ps(_mm_set_epi32(dest_color[0].b, dest_color[1].b, dest_color[2].b, dest_color[3].b)), inv_255_4x);
            __m128 desta_4x = _mm_mul_ps(_mm_cvtepi32_ps(_mm_set_epi32(dest_color[0].a, dest_color[1].a, dest_color[2].a, dest_color[3].a)), inv_255_4x);
            __m128i write_mask = _mm_loadu_epi32(masks);
            __m128 texel0_4x = _mm_mul_ps(_mm_loadu_ps(texel0), inv_255_4x);
            __m128 texel1_4x = _mm_mul_ps(_mm_loadu_ps(texel1), inv_255_4x);
            __m128 texel2_4x = _mm_mul_ps(_mm_loadu_ps(texel2), inv_255_4x);
            __m128 texel3_4x = _mm_mul_ps(_mm_loadu_ps(texel3), inv_255_4x);
            __m128 frac_x_4x = _mm_loadu_ps(frac_x);
            __m128 frac_y_4x = _mm_loadu_ps(frac_y);
            __m128 ab_4x  = _mm_add_ps(texel0_4x, _mm_mul_ps(_mm_sub_ps(texel1_4x, texel0_4x), frac_x_4x));
            __m128 cd_4x  = _mm_add_ps(texel2_4x, _mm_mul_ps(_mm_sub_ps(texel3_4x, texel2_4x), frac_x_4x));
            __m128 val_4x = _mm_add_ps(ab_4x, _mm_mul_ps(_mm_sub_ps(cd_4x, ab_4x), frac_y_4x));
            __m128 srcr_4x = _mm_mul_ps(colorr_4x, val_4x);
            __m128 srcg_4x = _mm_mul_ps(colorg_4x, val_4x);
            __m128 srcb_4x = _mm_mul_ps(colorb_4x, val_4x);
            __m128 srca_4x = _mm_mul_ps(colora_4x, val_4x);
            __m128 finalr_4x = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(one_4x, srca_4x), destr_4x), srcr_4x);
            __m128 finalg_4x = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(one_4x, srca_4x), destg_4x), srcg_4x);
            __m128 finalb_4x = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(one_4x, srca_4x), destb_4x), srcb_4x);
            __m128 finala_4x = _mm_add_ps(desta_4x, _mm_mul_ps(_mm_sub_ps(one_4x, desta_4x), srca_4x));
            __m128i finr = _mm_cvtps_epi32(_mm_min_ps(_mm_max_ps(_mm_mul_ps(finalr_4x, two55_4x), zero_4x), two55_4x));
            __m128i fing = _mm_cvtps_epi32(_mm_min_ps(_mm_max_ps(_mm_mul_ps(finalg_4x, two55_4x), zero_4x), two55_4x));
            __m128i finb = _mm_cvtps_epi32(_mm_min_ps(_mm_max_ps(_mm_mul_ps(finalb_4x, two55_4x), zero_4x), two55_4x));
            __m128i fina = _mm_cvtps_epi32(_mm_min_ps(_mm_max_ps(_mm_mul_ps(finala_4x, two55_4x), zero_4x), two55_4x));
            __m128i out_4x = _mm_or_si128(_mm_or_si128(_mm_or_si128(
                _mm_slli_epi32(fina, 24),
                _mm_slli_epi32(finr, 16)),
                _mm_slli_epi32(fing,  8)),
                finb
            );
            __m128i masked_out = _mm_or_si128(_mm_and_si128(write_mask, out_4x), _mm_andnot_si128(write_mask, dest_4x));
            _mm_storeu_epi32(dest, masked_out);
            dest += 4;
        }
        dest_row += api->target.w;
    }
    END_BLOCK_COUNTED(fill_pixel_quickly, (max_x - min_x)*(max_y - min_y));
    END_BLOCK(draw_bitmap_quickly);
}

// world coordinates are basically just normalized coordinates, but scaled by world_scale
// world coordinates have origin at the center, but normalized coordinates are from the bottom left
inline void push_bitmap(kabr_api *api, bitmap bmp, vec2 p, float rot, float local_scale, float world_scale, kab_color color, bool slow) {
    // converts world to normalized coordinates
    float scale_world_to_norm  = 1.0f/world_scale;
    float scale_pixels_to_norm = 2.0f/api->target.w;
    float world_w = bmp.w*scale_pixels_to_norm*world_scale*local_scale;
    float world_h = bmp.h*scale_pixels_to_norm*world_scale*local_scale;
    vec2 x_axis   = { .x = cosf(rot), .y = sinf(rot) };
    vec2 y_axis   = { .x = -x_axis.y, .y = x_axis.x };
    vec2 scaled_p = { .x = p.x*scale_world_to_norm, .y = p.y*scale_world_to_norm };
    x_axis   = scale2(scale2(x_axis, world_w), scale_world_to_norm);
    y_axis   = scale2(scale2(y_axis, world_h), scale_world_to_norm);
    scaled_p = add2(scaled_p, scale2(x_axis, -0.5f));
    scaled_p = add2(scaled_p, scale2(y_axis, -0.5f));
    if (slow)
        draw_bitmap_slowly(api, bmp, scaled_p, x_axis, y_axis, color);
    else
        draw_bitmap_quickly(api, bmp, scaled_p, x_axis, y_axis, color);
}

inline void clear_target(bitmap target, kab_color color) {
    uint32_t *buffer = target.pixels;
    int w = target.w;
    int h = target.h;
    for (int j = 0; j < h; ++j) {
        for(int i = 0; i < w; ++i) {
            buffer[j*w + i] = color.v;
        }
    }
}


/////////////////////////////////////////////////////////////////////////////////////
//
//                  @PLATFORM
//
/////////////////////////////////////////////////////////////////////////////////////
static inline void kabpf_update_button(button_type type, button_state *buttons, bool is_up) {
    buttons[type].pressed = !is_up;
    buttons[type].down = !is_up;
    buttons[type].released = is_up;
}
static inline bool button_pressed(button_state *buttons, button_type type) {
    return buttons[type].pressed;
}
static inline bool button_down(button_state *buttons, button_type type) {
    return buttons[type].down;
}
static inline bool button_up(button_state *buttons, button_type type) {
    return !buttons[type].down;
}
static inline bool button_released(button_state *buttons, button_type type) {
    return buttons[type].released;
}


/////////////////////////////////////////////////////////////////////////////////////
//
//                  @WINDOWS
//
/////////////////////////////////////////////////////////////////////////////////////
#if defined(_WIN64)
static kabpf_windows_api global_kabpf_api;

LRESULT CALLBACK main_callback(HWND window, UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
        case WM_CREATE: {
        } break;
        case WM_SIZE: {
            RECT rect;
            GetClientRect(window, &rect);
            global_kabpf_api.common.window.width  = rect.right - rect.left;
            global_kabpf_api.common.window.height = rect.bottom - rect.top;
        } break;
        case WM_CLOSE: {
            global_kabpf_api.common.window.is_open = false;
        } break;
        case WM_DESTROY: {
            global_kabpf_api.common.window.is_open = false;
        } break;
        case WM_QUIT: {
            global_kabpf_api.common.window.is_open = false;
        } break;

        default:
            return DefWindowProc(window, msg, wparam, lparam);
    }
    return 0;
}

kabpf_api *kabpf_create_window(char *title, int width, int height) {
    HINSTANCE instance = GetModuleHandle(0);
    WNDCLASS window_class = {};
    window_class.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    window_class.lpfnWndProc = main_callback;
    window_class.hInstance = instance;
    window_class.hIcon = NULL;
    window_class.hCursor = NULL;
    window_class.lpszClassName = "Main Window Class";
    RegisterClassA(&window_class);
    HWND window = CreateWindowA(
        window_class.lpszClassName,
        title,
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        width, height/2, width, height,
        NULL, NULL, instance, NULL
    );
    if (window) {
        global_kabpf_api.window_handle  = window;
        global_kabpf_api.common.window.is_open = true;
        RECT rect;
        GetClientRect(window, &rect);
        global_kabpf_api.common.window.width  = rect.right - rect.left;
        global_kabpf_api.common.window.height = rect.bottom - rect.top;

        LARGE_INTEGER frequency, counter;
        QueryPerformanceFrequency(&frequency);
        QueryPerformanceCounter(&counter);
        global_kabpf_api.ustart = (counter.QuadPart*1000000)/frequency.QuadPart;
        global_kabpf_api.counter_frequency = frequency.QuadPart;

        int buffer_w = global_kabpf_api.common.window.width;
        int buffer_h = global_kabpf_api.common.window.height;
        global_kabpf_api.common.renderer.target.pixels = (uint32_t *)kabpf_virt_alloc(buffer_w*buffer_h*sizeof(uint32_t));
        kab_assert(global_kabpf_api.common.renderer.target.pixels);
        global_kabpf_api.common.renderer.target.w = buffer_w;
        global_kabpf_api.common.renderer.target.h = buffer_h;
    }
    // TODO: stand up hardware here
    return (kabpf_api *)(&global_kabpf_api);
}

void kabpf_process_events() {
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    uint64_t old_us = global_kabpf_api.common.time.useconds;
    uint64_t us = (counter.QuadPart*1000000)/global_kabpf_api.counter_frequency;
    uint64_t uelapsed = us - global_kabpf_api.ustart;
    global_kabpf_api.common.time.useconds = uelapsed;
    global_kabpf_api.common.time.mseconds = uelapsed/1000;
    global_kabpf_api.common.time.seconds = uelapsed/1000/1000;
    global_kabpf_api.common.time.dt = (float)(uelapsed - old_us)/1000.0f;

    
    button_state temp[BUTTON_TYPE_MAX_COUNT] = {};
    memcpy(temp, global_kabpf_api.common.input.buttons, sizeof(temp));
    memset(global_kabpf_api.common.input.buttons, 0, sizeof(global_kabpf_api.common.input.buttons));
    for (int i = 0; i < BUTTON_TYPE_MAX_COUNT; ++i) {
        global_kabpf_api.common.input.buttons[i].down = temp[i].down;
    }

    MSG msg;
    while (PeekMessageA(&msg, global_kabpf_api.window_handle, 0, 0, PM_REMOVE)) {
        switch (msg.message) {
            case WM_KEYDOWN:
            case WM_KEYUP: {
                bool was_down = ((msg.lParam & (1 << 30)) == 0);
                bool is_up    = ((msg.lParam & (1 << 31)) != 0);
                if (was_down != is_up) {
                    if (msg.wParam == VK_SPACE) {
                        kabpf_update_button(BUTTON_KEY_SPACE, global_kabpf_api.common.input.buttons, is_up);
                    }
                    else if (msg.wParam == VK_ESCAPE) {
                        kabpf_update_button(BUTTON_KEY_ESCAPE, global_kabpf_api.common.input.buttons, is_up);
                    }
                    else if (msg.wParam == 'W') {
                        kabpf_update_button(BUTTON_KEY_W, global_kabpf_api.common.input.buttons, is_up);
                    }
                    else if (msg.wParam == 'A') {
                        kabpf_update_button(BUTTON_KEY_A, global_kabpf_api.common.input.buttons, is_up);
                    }
                    else if (msg.wParam == 'S') {
                        kabpf_update_button(BUTTON_KEY_S, global_kabpf_api.common.input.buttons, is_up);
                    }
                    else if (msg.wParam == 'D') {
                        kabpf_update_button(BUTTON_KEY_D, global_kabpf_api.common.input.buttons, is_up);
                    }
                    else if (msg.wParam == VK_LEFT) {
                        kabpf_update_button(BUTTON_KEY_LEFT, global_kabpf_api.common.input.buttons, is_up);
                    }
                    else if (msg.wParam == VK_RIGHT) {
                        kabpf_update_button(BUTTON_KEY_RIGHT, global_kabpf_api.common.input.buttons, is_up);
                    }
                    else if (msg.wParam == VK_UP) {
                        kabpf_update_button(BUTTON_KEY_UP, global_kabpf_api.common.input.buttons, is_up);
                    }
                    else if (msg.wParam == VK_DOWN) {
                        kabpf_update_button(BUTTON_KEY_DOWN, global_kabpf_api.common.input.buttons, is_up);
                    }
                }
            }
            default: {
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
            }
        }
    }
}

void kabpf_update_window() {
    void *buffer = global_kabpf_api.common.renderer.target.pixels;
    int width = global_kabpf_api.common.renderer.target.w;
    int height = global_kabpf_api.common.renderer.target.h;
    float aspect = (float)width/height;
    int window_x = global_kabpf_api.common.window.width;
    int window_y = (int)(global_kabpf_api.common.window.height*aspect);
    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = width;
    bmi.bmiHeader.biHeight = -height;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    HDC hdc = GetDC(global_kabpf_api.window_handle);
    StretchDIBits(hdc,
        0, 0, window_x, window_y, // dest
        0, 0, width, height, // src
        buffer, &bmi,
        DIB_RGB_COLORS, SRCCOPY
    );
    ReleaseDC(global_kabpf_api.window_handle, hdc);
}

#else

/////////////////////////////////////////////////////////////////////////////////////
//
//                  @LINUX
//
/////////////////////////////////////////////////////////////////////////////////////
// TODO: linux layer
#endif // END PLATFORM CODE

#endif // KAB_IMPL

#endif // KAB_INCLUDED