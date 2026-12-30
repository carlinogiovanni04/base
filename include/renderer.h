#ifndef RENDERER_H
#define RENDERER_H

#include "arena.h"
#include "memory.h"
#include "input.h"

typedef struct
{


    void *handle; 	// Points to SDL_Window on Linux
	                // Points to HWND on Windows

    void *renderer; // Points to SDL_Renderer on Linux
                    // NULLPTR on Windows
    
    i32 size_x;
    i32 size_y;
    i32 pos_x;
    i32 pos_y;
    b32 should_quit;
    Input *input;
    
    // Win32 / Direct2D / DirectWrite state
    // Used only by the Win32 layer
    void *message;
    void *d2d_factory;
    void *render_target;
    void *brush;
    void *dwrite_factory;
    void *text_format;

    // Linux / SDL3_ttf state
    // Used only by the Linux layer
    void *font;
} Window;


typedef enum{
    WINDOW_VISIBILITY_SHOWN,
    WINDOW_VISIBILITY_HIDDEN,
    WINDOW_VISIBILITY_MINIMIZED,
    WINDOW_VISIBILITY_MAXIMIZED,
    WINDOW_VISIBILITY_FULLSCREEN
} WindowVisibility;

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
void   renderer_window_poll_events(Window *window);
b32    renderer_window_should_quit(Window *window);
void   renderer_window_resize(Window *window, i32 size_x, i32 size_y);
void   renderer_window_set_visibility(Window* window, WindowVisibility visibility);
 
void renderer_init(Window *window);

void renderer_draw_begin(Window *window, Color clear_color);
void renderer_draw_end(Window *window);

void renderer_draw_rectangle(Window *window, f32 x, f32 y, f32 width, f32 height, f32 radius, Color color, b32 filled);
void renderer_draw_square(Window *window, f32 x, f32 y, f32 size, f32 radius, Color color, b32 filled);
void renderer_draw_line(Window *window, f32 x1, f32 y1, f32 x2, f32 y2, Color color);
void renderer_draw_circle(Window *window, f32 x, f32 y, f32 radius, Color color, b32 filled);

void renderer_font_switch(Window *window, const wchar_t* font_family, f32 font_size);

void renderer_draw_text(Window *window, const char *text, f32 x, f32 y, f32 max_width, f32 max_height, Color color);
void renderer_draw_text_aligned(Window *window, const char *text, f32 x, f32 y, f32 max_width, f32 max_height, Color color, TextAlign align);

Color renderer_color_from_hex(u32 hex);
u32   renderer_color_to_hex(Color color);

#endif // RENDERER_H
