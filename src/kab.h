#if !defined(KAB_INCLUDED)
#define KAB_INCLUDED

#pragma warning(disable:4201)

#define _CRT_SECURE_NO_WARNINGS
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <math.h>

#if defined(_WIN64)
#include <windows.h>
#else
// LINUX
#endif

#if defined(KAB_IMPL)
#define STB_TRUETYPE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#endif

#include "stb_truetype.h"
#include "stb_image_write.h"

typedef unsigned int bool;
#define  true (1!=0)
#define false (1==0)

#define unused(x) (void)(x)
#define kab_assert(x) if (!(x)) *((int *)0) = 1

///////////////////////    memory    //////////////////////////////////////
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
} kab_memory_arena;
#define kab_arena_reset(a) (a)->used = 0
#define kab_arena_clear(a) memset((a)->base, 0, (a)->capacity)
#define kab_arena_push_array(arena, type, count) (type *)kab_arena_push(arena, sizeof(type)*count)
#define kab_arena_push_struct(arena, type) (type *)kab_arena_push(arena, sizeof(type))
void *kab_arena_push(kab_memory_arena *arena, size_t size);

typedef struct {
    int count;
    int stride;
    int capacity;
} kab_array_header;
#define kab_array_header_cast(ptr) (((kab_array_header *)ptr) - 1)
#define kab_array_count(ptr) kab_array_header_cast(ptr)->count
#define kab_array_stride(ptr) kab_array_header_cast(ptr)->stride
#define kab_array_capacity(ptr) kab_array_header_cast(ptr)->capacity
#define kab_array_is_valid(ptr) (kab_array_header_cast(ptr) != 0)
#define kab_array_add(ptr, count) kab_array_add_(kab_array_header_cast(ptr), count)
void *kab_array_add_(kab_array_header *header, int count);
#define kab_array_alloc(type, count) (type *)kab_array_alloc_(count, sizeof(type), true)
void *kab_array_alloc_(int count, int stride, bool clear);


///////////////////////    strings    //////////////////////////////////////
typedef struct {
    char *value;
    size_t length;
} kab_string;
#define kab_string_lit(str) (kab_string){ .value = str, .length = sizeof(str) - 1 }
kab_string kab_string_copy(kab_memory_arena *arena, kab_string src);
kab_string kab_string_copy_cstyle(kab_memory_arena *arena, char *src);

typedef struct {
    kab_string string;
    size_t capacity;
} kab_string_builder;
void kab_sb_append(kab_memory_arena *arena, kab_string_builder *sb, kab_string str);
void kab_sb_appendf(kab_memory_arena *arena, kab_string_builder *sb, kab_string str, ...);
void kab_sb_append_cstyle(kab_memory_arena *arena, kab_string_builder *sb, char *str);
void kab_sb_append_cstylef(kab_memory_arena *arena, kab_string_builder *sb, char *str, ...);


/////////////////////////     math     ////////////////////////////////////////
typedef struct {
    int x, y;
} vec2i;
typedef struct {
    float x, y;
} vec2;
#define kabm_min(x, y) ((x) < (y) ? (x) : (y))
#define kabm_max(x, y) ((x) > (y) ? (x) : (y))
#define kabm_clamp(v, lo, hi) ((v) < (lo) ? (lo) : (v) > (hi) ? (hi) : (v))
inline uint8_t kabm_lerp_uint8(uint8_t d, uint8_t s, float t);
inline float kabm_vec2_length(vec2 v);
inline float kabm_vec2_dot(vec2 a, vec2 b);
inline int kabm_vec2i_length(vec2i v);
inline int kabm_vec2i_dot(vec2i a, vec2i b);
inline vec2i kabm_vec2_to_vec2i(vec2 v);
inline vec2i kabm_vec2i_neg(vec2i a);
inline vec2i kabm_vec2i_add(vec2i a, vec2i b);
inline vec2i kabm_vec2i_sub(vec2i a, vec2i b);

///////////////////////    rendering    //////////////////////////////////////
typedef union {
    struct {
        uint8_t b, g, r, a;
    };
    uint32_t v;
} kabr_color;
#define kabr_col(r, g, b, a)   (kabr_color){   b,   g,   r,   a }
#define KABR_RED               (kabr_color){   0,   0, 255, 255 }
#define KABR_GREEN             (kabr_color){   0, 255,   0, 255 }
#define KABR_BLUE              (kabr_color){ 255,   0,   0, 255 }
#define KABR_WHITE             (kabr_color){ 255, 255, 255, 255 }
#define KABR_BLACK             (kabr_color){   0,   0,   0, 255 }
#define KABR_DARK_GRAY         (kabr_color){  26,  24,  22, 255 }

typedef struct {
    int w, h;
    union {
        uint32_t *pixels;
        uint8_t  *bytes;
    };
} kabr_bitmap;

// renderer fat struct. Then, pull stuff out when when I try to support
// other hardware APIs
typedef struct {
    kabr_bitmap target;
} kabr_api;

inline kabr_color kabr_color_blend_alpha(kabr_color dest, kabr_color src);
inline kabr_color kabr_color_lerp(kabr_color dest, kabr_color src, float t);
inline kabr_color kabr_color_scale(kabr_color c, float t);
inline kabr_color kabr_color_mix(kabr_color c1, kabr_color c2);
uint8_t kabr_texelfetch_uint8(kabr_bitmap texture, float u, float v);


///////////////////////    platform    //////////////////////////////////////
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
    kabr_api renderer;
} kabpf_api;
#if defined(_WIN64)
typedef struct {
    kabpf_api common;
    HWND window_handle;
    uint64_t counter_frequency;
} kabpf_windows_api;
#define kabpf_virt_alloc(size) (uint8_t *)VirtualAlloc(NULL, size, MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE)
#define kabpf_reserve_memory(size) (uint8_t *)VirtualAlloc(NULL, size, MEM_RESERVE, PAGE_READWRITE)
#define kabpf_commit_memory(ptr, size) (uint8_t *)VirtualAlloc(ptr, size, MEM_COMMIT, PAGE_READWRITE)
#endif // _WIN64


/////////////////////////////////////////////////////////////////////////////////////
//
//                 IMPLEMENTATION 
//
/////////////////////////////////////////////////////////////////////////////////////
#if defined(KAB_IMPL)

///////////////////////    memory    //////////////////////////////////////
kab_buffer kab_read_entire_file(const char *filename) { 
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

kab_buffer kab_buffer_alloc(size_t size, bool clear_to_zero) {
    kab_buffer result = { .data = (uint8_t*)malloc(size), .size = size };
    if (clear_to_zero)
        memset(result.data, 0, size);
    return result;
}

inline void kab_buffer_free(kab_buffer *buffer) {
    free(buffer->data);
    *buffer = (kab_buffer){};
}

void *kab_arena_push(kab_memory_arena *arena, size_t size) {
    kab_assert(arena);
    kab_assert(size < ARENA_RESERVE_CAP);
    kab_assert(arena->used < ARENA_RESERVE_CAP - size);
    if (!arena->base) {
        *arena = (kab_memory_arena){};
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

void *kab_array_alloc_(int count, int stride, bool clear) {
    kab_array_header *header = (kab_array_header *)malloc(count*stride);
    if (clear) 
        memset(header, 0, count*stride);
    header->count = 0;
    header->stride = stride;
    header->capacity = count;
    return (void *)(header + 1);
}

#if 0
void *kab_array_add_(kab_array_header *header, int count) {
    if (header->count + count > header->capacity)
        kab_array_grow(header);
    return header
}
#endif

///////////////////////    strings    //////////////////////////////////////
kab_string kab_string_copy(kab_memory_arena *arena, kab_string src) {
    kab_string result = {};
    result.value = kab_arena_push_array(arena, char, src.length);
    memcpy(result.value, src.value, src.length);
    result.length = src.length;
    return result;
}

kab_string kab_string_copy_cstyle(kab_memory_arena *arena, char *src) {
    kab_string result = {};
    size_t length = strlen(src);
    result.value = kab_arena_push_array(arena, char, length);
    memcpy(result.value, src, length);
    result.length = length;
    return result;
}

void kab_sb_append(kab_memory_arena *arena, kab_string_builder *sb, kab_string str) {
    if (sb->string.length + str.length > sb->capacity) {
        kab_string temp = sb->string;
        sb->string.value = kab_arena_push_array(arena, char, str.length + 2*sb->capacity);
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

void kab_sb_appendf(kab_memory_arena *arena, kab_string_builder *sb, kab_string fmt, ...) {
    char buffer[512] = {};
    char *end = buffer + sizeof(buffer);
    *end = 0; // null terminate
    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt.value, args);
    va_end(args);
    kab_assert(*end == 0); // check for overrun
    kab_string temp = { .value = buffer, .length = strlen(buffer) };
    kab_sb_append(arena, sb, temp);

}

inline void kab_sb_append_cstyle(kab_memory_arena *arena, kab_string_builder *sb, char *str) {
    kab_string string = { .value = str, .length = strlen(str) };
    kab_sb_append(arena, sb, string);
}

inline void kab_sb_append_cstylef(kab_memory_arena *arena, kab_string_builder *sb, char *fmt, ...) {
    char buffer[512] = {};
    char *end = buffer + sizeof(buffer);
    *end = 0; // null terminate
    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);
    kab_assert(*end == 0); // check for overrun
    kab_string temp = { .value = buffer, .length = strlen(buffer) };
    kab_sb_append(arena, sb, temp);
}

///////////////////////    platform windows    ///////////////////////////////////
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
        uint64_t us = (counter.QuadPart*1000000)/frequency.QuadPart;
        global_kabpf_api.common.time.useconds = us;
        global_kabpf_api.common.time.mseconds = us/1000;
        global_kabpf_api.common.time.seconds = us/1000/1000;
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
    global_kabpf_api.common.time.useconds = us;
    global_kabpf_api.common.time.mseconds = us/1000;
    global_kabpf_api.common.time.seconds = us/1000/1000;
    global_kabpf_api.common.time.dt = (float)(us - old_us)/1000.0f;
    MSG msg;
    while (PeekMessageA(&msg, global_kabpf_api.window_handle, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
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

///////////////////////    platform linux     ///////////////////////////////////
// TODO: linux layer
#endif // END PLATFORM CODE

///////////////////////////     math      ///////////////////////////////////////
inline uint8_t kabm_lerp_uint8(uint8_t d, uint8_t s, float t) {
    t = kabm_clamp(t, 0.0f, 1.0f);
    float a = (float)d;
    float b = (float)s;
    int r = (int)roundf(t*(b - a));
    return d + (uint8_t)r;
}
inline float kabm_vec2_dot(vec2 a, vec2 b) {
    return a.x*b.x + a.y*b.y;
}
inline float kabm_vec2_length(vec2 v) {
    return sqrtf(v.x*v.x + v.y*v.y);
}
inline vec2 kabm_vec2_scale(vec2 v, float t) {
    return (vec2){ v.x*t, v.y*t };
}
inline vec2 kabm_vec2_add(vec2 a, vec2 b) {
    return (vec2){ a.x + b.x, a.y + b.y };
}
inline vec2 kabm_vec2_sub(vec2 a, vec2 b) {
    return (vec2){ a.x - b.x, a.y - b.y };
}
inline vec2 kabm_vec2i_to_vec2(vec2i v) {
    return (vec2){ (float)v.x, (float)v.y };
}
inline vec2 kabm_vec2_neg(vec2 a) {
    return (vec2){ -a.x, -a.y };
}
inline int kabm_vec2i_length(vec2i v) {
    return (int)roundf(sqrtf((float)v.x*v.x + (float)v.y*v.y));
}
inline int kabm_vec2i_dot(vec2i a, vec2i b) {
    return a.x*b.x + a.y*b.y;
}
inline vec2i kabm_vec2i_add(vec2i a, vec2i b) {
    return (vec2i){ a.x + b.x, a.y + b.y };
}
inline vec2i kabm_vec2i_sub(vec2i a, vec2i b) {
    return (vec2i){ a.x - b.x, a.y - b.y };
}
inline vec2i kabm_vec2_to_vec2i(vec2 v) {
    return (vec2i){ (int)roundf(v.x), (int)roundf(v.y) };
}
inline vec2i kabm_vec2i_neg(vec2i a) {
    return (vec2i){ -a.x, -a.y };
}

///////////////////////    rendering    //////////////////////////////////////
inline kabr_color kabr_color_blend_alpha(kabr_color dest, kabr_color src) {
    float t = (float)src.a/255.0f;
    int alpha = (int)dest.a + (int)src.a;
    kabr_color result = {};
    result.a = (uint8_t)kabm_clamp(alpha, 0, 255);
    result.r = kabm_lerp_uint8(dest.r, src.r, t);
    result.g = kabm_lerp_uint8(dest.g, src.g, t);
    result.b = kabm_lerp_uint8(dest.b, src.b, t);
    return result;
}

inline kabr_color kabr_color_lerp(kabr_color dest, kabr_color src, float t) {
    kabr_color result = {};
    result.a = kabm_lerp_uint8(dest.a, src.a, t);
    result.r = kabm_lerp_uint8(dest.r, src.r, t);
    result.g = kabm_lerp_uint8(dest.g, src.g, t);
    result.b = kabm_lerp_uint8(dest.b, src.b, t);
    return result;
}

inline kabr_color kabr_color_scale(kabr_color c, float t) {
    float a  = (float)(c.a)/255.0f;
    float r  = (float)(c.r)/255.0f;
    float g  = (float)(c.g)/255.0f;
    float b  = (float)(c.b)/255.0f;
    kabr_color result = {};
    result.a = (uint8_t)((a*t)*255.0f);
    result.r = (uint8_t)((r*t)*255.0f);
    result.g = (uint8_t)((g*t)*255.0f);
    result.b = (uint8_t)((b*t)*255.0f);
    return result;
}

inline kabr_color kabr_color_mix(kabr_color c1, kabr_color c2) {
    float a1  = (float)(c1.a)/255.0f;
    float r1  = (float)(c1.r)/255.0f;
    float g1  = (float)(c1.g)/255.0f;
    float b1  = (float)(c1.b)/255.0f;
    float a2  = (float)(c2.a)/255.0f;
    float r2  = (float)(c2.r)/255.0f;
    float g2  = (float)(c2.g)/255.0f;
    float b2  = (float)(c2.b)/255.0f;
    kabr_color result = {};
    result.a = (uint8_t)((a1*a2)*255.0f);
    result.r = (uint8_t)((r1*r2)*255.0f);
    result.g = (uint8_t)((g1*g2)*255.0f);
    result.b = (uint8_t)((b1*b2)*255.0f);
    return result;
}

uint8_t kabr_texelfetch_uint8(kabr_bitmap texture, float u, float v) {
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
    uint8_t ab = kabm_lerp_uint8(a, b, frac_x);
    uint8_t cd = kabm_lerp_uint8(c, d, frac_x);
    return kabm_lerp_uint8(ab, cd, frac_y);
}

// normalized coordinates are (-1, 1) with origin at the center and y increasing up on the screen.
void kabr_draw_bitmap(kabr_api *api, kabr_bitmap bmp, vec2 p, vec2 x_axis, vec2 y_axis, kabr_color color) {
    // converts normalized coordinates to screen space
    float scale_norm_to_pixels = api->target.w/2.0f;
    float scale_x = kabm_vec2_length(x_axis);
    float scale_y = kabm_vec2_length(y_axis);
    //vec2 x_hat = kabm_vec2_scale(x_axis, 1.0f/scale_x);
    //vec2 y_hat = kabm_vec2_scale(y_axis, 1.0f/scale_y);
    int pw = (int)roundf(bmp.w*scale_x);
    int ph = (int)roundf(bmp.h*scale_y);
    int px = (int)roundf( (p.x + 1.0f)*scale_norm_to_pixels - pw/2.0f);
    int py = (int)roundf(-(p.y - 1.0f)*scale_norm_to_pixels - ph/2.0f);
    int min_px = kabm_max(px, 0);
    int min_py = kabm_max(py, 0);
    int max_px = kabm_min(px + pw, api->target.w);
    int max_py = kabm_min(py + ph, api->target.h);
    uint32_t *dest_row = api->target.pixels + min_py*api->target.w + min_px;
    for (int j = min_py; j < max_py; ++j) {
        uint32_t *dest = dest_row;
        for (int i = min_px; i < max_px; ++i) {
            float u = (float)(i - px)/pw;
            float v = (float)(j - py)/ph;
            uint8_t a = kabr_texelfetch_uint8(bmp, u, v);
            kabr_color src_alpha  = { a, a, a, a };
            kabr_color src_color  = kabr_color_mix(src_alpha, color);
            kabr_color dest_color = { .v = api->target.pixels[j*api->target.w + i] };
            *dest++ = kabr_color_blend_alpha(dest_color, src_color).v;
        }
        dest_row += api->target.w;
    }
}

// input takes normalized coordinates where (0, 0) is the center of the screen and 
// -1 < x, y < 1, where y increases upward. this draw function does the y-axis flip.
void kabr_draw_bitmap_slowly(kabr_api *api, kabr_bitmap bmp, vec2 p, vec2 x_axis, vec2 y_axis, kabr_color color) {
    float scale_norm_to_pixels = api->target.w/2.0f;
    vec2i origin  = kabm_vec2_to_vec2i(kabm_vec2_scale(p, scale_norm_to_pixels));
    vec2i px_axis = kabm_vec2_to_vec2i(kabm_vec2_scale(x_axis, scale_norm_to_pixels));
    vec2i py_axis = kabm_vec2_to_vec2i(kabm_vec2_scale(y_axis, scale_norm_to_pixels));
    px_axis = (vec2i){ px_axis.x, px_axis.y };
    py_axis = (vec2i){ py_axis.x, py_axis.y };
    origin  = (vec2i){ origin.x + (int)scale_norm_to_pixels, -origin.y + (int)scale_norm_to_pixels };
    vec2i edge0 = kabm_vec2i_add(origin, px_axis);
    vec2i edge1 = kabm_vec2i_add(kabm_vec2i_add(origin, px_axis), py_axis);
    vec2i edge2 = kabm_vec2i_add(origin, py_axis);
    vec2i edge3 = origin;
    int min_x = kabm_min(kabm_min(kabm_min(edge0.x, edge1.x), edge2.x), edge3.x);
    int max_x = kabm_max(kabm_max(kabm_max(edge0.x, edge1.x), edge2.x), edge3.x);
    int min_y = kabm_min(kabm_min(kabm_min(edge0.y, edge1.y), edge2.y), edge3.y);
    int max_y = kabm_max(kabm_max(kabm_max(edge0.y, edge1.y), edge2.y), edge3.y);
    min_x = kabm_max(min_x, 0);
    max_x = kabm_min(max_x, api->target.w);
    min_y = kabm_max(min_y, 0);
    max_y = kabm_min(max_y, api->target.h);
    uint32_t *dest_row = api->target.pixels + min_y*api->target.w + min_x;
    for (int j = min_y; j < max_y; ++j) {
        uint32_t *dest = dest_row;
        for (int i = min_x; i < max_x; ++i) {
            vec2i pp = { i, j };
            int test0 = kabm_vec2i_dot(kabm_vec2i_sub(pp, edge0), px_axis);
            int test1 = kabm_vec2i_dot(kabm_vec2i_sub(pp, edge1), py_axis);
            int test2 = kabm_vec2i_dot(kabm_vec2i_sub(pp, edge2), kabm_vec2i_neg(px_axis));
            int test3 = kabm_vec2i_dot(kabm_vec2i_sub(pp, edge3), kabm_vec2i_neg(py_axis));
            if (test0 < 0 && test1 < 0 && test2 < 0 && test3 < 0) {
                vec2i d = kabm_vec2i_sub(pp, origin);
                float u = (float)kabm_vec2i_dot(d, px_axis)/kabm_vec2i_dot(px_axis, px_axis);
                float v = (float)kabm_vec2i_dot(d, py_axis)/kabm_vec2i_dot(py_axis, py_axis);
                uint8_t a = kabr_texelfetch_uint8(bmp, u, v);
                kabr_color src_alpha  = { a, a, a, a };
                kabr_color src_color  = kabr_color_mix(src_alpha, color);
                kabr_color dest_color = { .v = api->target.pixels[j*api->target.w + i] };
                *dest = kabr_color_blend_alpha(dest_color, src_color).v;
            }
            ++dest;
        }
        dest_row += api->target.w;
    }
}

// TODO: add z for depth buffer
// world coordinates are basically just normalized coordinates, but scaled by world_scale
// world coordinates have origin at the center, but normalized coordinates are from the top left
inline void kabr_push_bitmap(kabr_api *api, kabr_bitmap bmp, vec2 p, float rot, float local_scale, float world_scale, kabr_color color) {
    // converts world to normalized coordinates
    float scale_world_to_norm  = 1.0f/world_scale;
    float scale_pixels_to_norm = 2.0f/api->target.w;
    float world_w = bmp.w*scale_pixels_to_norm*world_scale*local_scale;
    float world_h = bmp.h*scale_pixels_to_norm*world_scale*local_scale;
    vec2 x_axis   = { .x = cosf(rot), .y = sinf(rot) };
    vec2 y_axis   = { .x = -x_axis.y, .y = x_axis.x };
    vec2 scaled_p = { .x = (p.x - world_w*0.5f)*scale_world_to_norm, .y = (p.y + world_h*0.5f)*scale_world_to_norm };
    x_axis   = kabm_vec2_scale(kabm_vec2_scale(x_axis, world_w), scale_world_to_norm);
    y_axis   = kabm_vec2_scale(kabm_vec2_scale(y_axis, world_h), scale_world_to_norm);
    kabr_draw_bitmap_slowly(api, bmp, scaled_p, x_axis, y_axis, color);
}

inline void kabr_clear(kabr_color color) {
    uint32_t *buffer = global_kabpf_api.common.renderer.target.pixels;
    int w = global_kabpf_api.common.renderer.target.w;
    int h = global_kabpf_api.common.renderer.target.h;
    for (int j = 0; j < h; ++j) {
        for(int i = 0; i < w; ++i) {
            buffer[j*w + i] = color.v;
        }
    }
}

#endif // KAB_IMPL

#endif // KAB_INCLUDED