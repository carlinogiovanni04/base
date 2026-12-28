#ifndef RENDERER_H
#define RENDERER_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <Windowsx.h>

#include "arena.h"
#include "memory.h"
#include "input.h"

// NOTE(Giovanni) THANKS Martins Mozeiko
// https://github.com/mmozeiko/c_d2d_dwrite
//
#include "cd2d.h"
#include "cdwrite.h"

typedef struct
{
    MSG  message;
    HWND handle;
    i32 size_x;
    i32 size_y;
    i32 pos_x;
    i32 pos_y;
    b32 should_quit;
    Input *input;
    
    // Direct2D / DirectWrite state
    ID2D1Factory          *d2d_factory;
    ID2D1HwndRenderTarget *render_target;
    ID2D1SolidColorBrush  *brush;
    IDWriteFactory        *dwrite_factory;
    IDWriteTextFormat     *text_format;
} Window;

// NOTE(Giovanni): move to math or utils
typedef struct {
    f32 r, g, b, a;
} Color;

typedef enum {
    TEXT_ALIGN_LEFT,
    TEXT_ALIGN_CENTER,
    TEXT_ALIGN_RIGHT
} TextAlign;

Window *renderer_window_create(Arena *arena, const char *title, i32 size_x, i32 size_y);
void renderer_window_poll_events(Window *window);
b32 renderer_window_should_quit(Window *window);
void renderer_window_resize(Window *window, i32 size_x, i32 size_y);
void renderer_init(Window *window);
void renderer_draw_begin(Window *window, Color clear_color);
void renderer_draw_end(Window *window);
void renderer_draw_rectangle(Window *window, f32 x, f32 y, f32 width, f32 height, f32 radius, Color color);
void renderer_draw_text(Window *window, const char *text, f32 x, f32 y, f32 max_width, f32 max_height, Color color);
void renderer_draw_text_aligned(Window *window, const char *text, f32 x, f32 y, f32 max_width, f32 max_height, Color color, TextAlign align);

#endif // RENDERER_H