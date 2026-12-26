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


static const GUID MY_IID_IDWriteFactory = {
    0xb859ee5a, 0xd838, 0x4b5b, { 0xa2, 0xe8, 0x1a, 0xdc, 0x7d, 0x93, 0xdb, 0x48 }
};

static LRESULT CALLBACK window_procedure(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    Window *window = NULL;

    if (uMsg == WM_NCCREATE) {
        CREATESTRUCT *create_struct = (CREATESTRUCT *)lParam;
        window = (Window *)create_struct->lpCreateParams;
        SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)window);
    } else {
        window = (Window *)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    }
    
    LRESULT result = 0;
    switch(uMsg) 
    {
       case WM_MOUSEMOVE: {
            window->input->mouse->x = GET_X_LPARAM(lParam);
            window->input->mouse->y = GET_Y_LPARAM(lParam);
        } break;
        
        case WM_MOUSEWHEEL: {
            // NOTE(Giovanni): Accumulate delta in case multiple wheel messages arrive in one frame
            window->input->mouse->wheel_delta += GET_WHEEL_DELTA_WPARAM(wParam);
        } break;
        
        case WM_LBUTTONDOWN: {
            window->input->mouse->buttons[MOUSE_LEFT].is_down = true;
            SetCapture(hwnd); // NOTE(Giovanni): keeps tracking if dragged outside window
        } break;
        case WM_LBUTTONUP: {
            window->input->mouse->buttons[MOUSE_LEFT].is_down = false;
            if (GetCapture() == hwnd) {
                ReleaseCapture();
            }
        } break;
        
        case WM_RBUTTONDOWN: {
            window->input->mouse->buttons[MOUSE_RIGHT].is_down = true;
        } break;
        case WM_RBUTTONUP: {
            window->input->mouse->buttons[MOUSE_RIGHT].is_down = false;
        } break;
        
        case WM_MBUTTONDOWN: {
            window->input->mouse->buttons[MOUSE_MIDDLE].is_down = true;
        } break;
        case WM_MBUTTONUP: {
            window->input->mouse->buttons[MOUSE_MIDDLE].is_down = false;
        } break;
        
        case WM_XBUTTONDOWN: {
            u32 button = GET_XBUTTON_WPARAM(wParam);
            if (button == XBUTTON1) window->input->mouse->buttons[MOUSE_X1].is_down = true;
            if (button == XBUTTON2) window->input->mouse->buttons[MOUSE_X2].is_down = true;
            return TRUE;
        } break;
        case WM_XBUTTONUP: {
            u32 button = GET_XBUTTON_WPARAM(wParam);
            if (button == XBUTTON1) window->input->mouse->buttons[MOUSE_X1].is_down = false;
            if (button == XBUTTON2) window->input->mouse->buttons[MOUSE_X2].is_down = false;
            return TRUE;
        } break;
        
        case WM_CAPTURECHANGED:
        case WM_KILLFOCUS: {
            // NOTE(Giovanni): Clear held inputs if window loses focus (e.g. Alt-Tab)
            for (i32 i = 0; i < MOUSE_BUTTON_COUNT; ++i) {
                window->input->mouse->buttons[i].is_down = false;
            }
            for (i32 i = 0; i < 256; ++i) {
                window->input->keyboard->keys[i].is_down = false;
            }
        } break;
        
        case WM_SYSKEYDOWN:
        case WM_SYSKEYUP:
        case WM_KEYDOWN:
        case WM_KEYUP: {
            u32 vk_code = (u32)wParam;
            b32 was_down = ((lParam & (1 << 30)) != 0);
            b32 is_down  = ((lParam & (1 << 31)) == 0);
        
            if (was_down != is_down && vk_code < 256) {
                window->input->keyboard->keys[vk_code].is_down = is_down;
            }
        } break;
        
        case WM_DESTROY: { PostQuitMessage(0); break; }   
        case WM_SIZE: {
            if (window) {
                window->size_x = GET_X_LPARAM(lParam);
                window->size_y = GET_Y_LPARAM(lParam);
            }
        } break;
        case WM_MOVE: {
            if (window) {
                window->pos_x = GET_X_LPARAM(lParam);
                window->pos_y = GET_Y_LPARAM(lParam);
            }
        } break;
        default:
          result = DefWindowProc(hwnd, uMsg, wParam, lParam);
        break;
    }
    
    return result;
}

HEADER_IMPLEMENTATION Window *renderer_window_create(Arena *arena, const char *title, i32 size_x, i32 size_y)
{
    WNDCLASS window_class = {0};
    window_class.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    window_class.lpfnWndProc = window_procedure;
    window_class.hInstance = GetModuleHandle(0);
    window_class.lpszClassName = "RendererWindowClass";
   
    ATOM atom = RegisterClass(&window_class);
    ASSERT(atom != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS);
    (void)atom;
    
    Window *window = (Window *)arena_push(arena, sizeof(Window));
    memory_zero(window, sizeof(Window));
    
    window->input = input_create(arena);
    window->size_x = size_x;
    window->size_y = size_y;
    window->pos_x  = CW_USEDEFAULT;
    window->pos_y  = CW_USEDEFAULT;
    window->handle = CreateWindow(
        window_class.lpszClassName,
        title,
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        window->pos_x,
        window->pos_y,
        window->size_x,
        window->size_y,
        NULL,
        NULL,
        window_class.hInstance,
        window 
    );
    
    ASSERT(window->handle);
    return window;    
}


HEADER_IMPLEMENTATION void renderer_window_poll_events(Window *window)
{
    Input *input = window->input;

    for (i32 i = 0; i < 256; ++i) {
        input->keyboard->keys[i].was_down = input->keyboard->keys[i].is_down;
    }
    for (i32 i = 0; i < MOUSE_BUTTON_COUNT; ++i) {
        input->mouse->buttons[i].was_down = input->mouse->buttons[i].is_down;
    }
    input->mouse->dx = 0;
    input->mouse->dy = 0;
    input->mouse->wheel_delta = 0;

    while (PeekMessage(&window->message, NULL, 0, 0, PM_REMOVE)) {
        if (window->message.message == WM_QUIT) {
            window->should_quit = true;
        }
        TranslateMessage(&window->message);
        DispatchMessage(&window->message);
    }
}

HEADER_IMPLEMENTATION b32 renderer_window_should_quit(Window *window)
{
    return window->should_quit;
}

HEADER_IMPLEMENTATION void renderer_window_resize(Window *window, i32 size_x, i32 size_y)
{
    SetWindowPos(window->handle, NULL, 0, 0, size_x, size_y, SWP_NOMOVE | SWP_NOZORDER);
}


HEADER_IMPLEMENTATION void renderer_init(Window *window)
{
    HRESULT hr = D2D1CreateFactory(
        D2D1_FACTORY_TYPE_SINGLE_THREADED,
        &IID_ID2D1Factory,
        NULL,
        (void **)&window->d2d_factory
    );
    ASSERT(SUCCEEDED(hr));

    D2D1_RENDER_TARGET_PROPERTIES rt_props = {
        .type        = D2D1_RENDER_TARGET_TYPE_DEFAULT,
        .pixelFormat = { DXGI_FORMAT_UNKNOWN, D2D1_ALPHA_MODE_UNKNOWN },
        .dpiX        = 0.0f,
        .dpiY        = 0.0f,
        .usage       = D2D1_RENDER_TARGET_USAGE_NONE,
        .minLevel    = D2D1_FEATURE_LEVEL_DEFAULT
    };

    D2D1_HWND_RENDER_TARGET_PROPERTIES hwnd_props = {
        .hwnd           = window->handle,
        .pixelSize      = { (UINT32)window->size_x, (UINT32)window->size_y },
        .presentOptions = D2D1_PRESENT_OPTIONS_NONE
    };

    hr = ID2D1Factory_CreateHwndRenderTarget(
        window->d2d_factory,
        &rt_props,
        &hwnd_props,
        &window->render_target
    );
    ASSERT(SUCCEEDED(hr));

    D2D1_COLOR_F white = { 1.0f, 1.0f, 1.0f, 1.0f };
    hr = ID2D1HwndRenderTarget_CreateSolidColorBrush(
        window->render_target,
        &white,
        NULL,
        &window->brush
    );
    ASSERT(SUCCEEDED(hr));

    hr = DWriteCreateFactory(
        DWRITE_FACTORY_TYPE_SHARED,
        &MY_IID_IDWriteFactory,
        (IUnknown **)&window->dwrite_factory
    );
    ASSERT(SUCCEEDED(hr));

    hr = IDWriteFactory_CreateTextFormat(
        window->dwrite_factory,
        L"Segoe UI", // NOTE(Giovanni): Allow font changing, setting default font???
        NULL,
        DWRITE_FONT_WEIGHT_NORMAL,
        DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL,
        18.0f,     // NOTE(Giovanni): Allow font size changing
        L"en-us",
        &window->text_format
    );
    ASSERT(SUCCEEDED(hr));
}
HEADER_IMPLEMENTATION void renderer_draw_begin(Window *window, Color clear_color)
{
    ID2D1HwndRenderTarget_BeginDraw(window->render_target);
    D2D1_COLOR_F bg = { clear_color.r, clear_color.g, clear_color.b, clear_color.a };
    ID2D1HwndRenderTarget_Clear(window->render_target, &bg);
}

HEADER_IMPLEMENTATION void renderer_draw_end(Window *window)
{
    HRESULT hr = ID2D1HwndRenderTarget_EndDraw(window->render_target, NULL, NULL);
    if (hr == D2DERR_RECREATE_TARGET) {
        ID2D1SolidColorBrush_Release(window->brush);
        ID2D1HwndRenderTarget_Release(window->render_target);

        D2D1_RENDER_TARGET_PROPERTIES rt_props = {
            .type        = D2D1_RENDER_TARGET_TYPE_DEFAULT,
            .pixelFormat = { DXGI_FORMAT_UNKNOWN, D2D1_ALPHA_MODE_UNKNOWN },
            .minLevel    = D2D1_FEATURE_LEVEL_DEFAULT
        };
        D2D1_HWND_RENDER_TARGET_PROPERTIES hwnd_props = {
            .hwnd           = window->handle,
            .pixelSize      = { (UINT32)window->size_x, (UINT32)window->size_y },
            .presentOptions = D2D1_PRESENT_OPTIONS_NONE
        };
        ID2D1Factory_CreateHwndRenderTarget(window->d2d_factory, &rt_props, &hwnd_props, &window->render_target);

        D2D1_COLOR_F white = { 1.0f, 1.0f, 1.0f, 1.0f };
        ID2D1HwndRenderTarget_CreateSolidColorBrush(window->render_target, &white, NULL, &window->brush);
    }
}

HEADER_IMPLEMENTATION void renderer_draw_rectangle(Window *window, f32 x, f32 y, f32 width, f32 height, f32 radius, Color color)
{
    D2D1_COLOR_F d2d_color = { color.r, color.g, color.b, color.a };
    ID2D1SolidColorBrush_SetColor(window->brush, &d2d_color);

    D2D1_RECT_F rect = { x, y, x + width, y + height };
    if (radius > 0.0f) {
        D2D1_ROUNDED_RECT rounded = { rect, radius, radius };
        ID2D1HwndRenderTarget_FillRoundedRectangle(window->render_target, &rounded, (ID2D1Brush *)window->brush);
    } else {
        ID2D1HwndRenderTarget_FillRectangle(window->render_target, &rect, (ID2D1Brush *)window->brush);
    }
}

HEADER_IMPLEMENTATION void renderer_draw_text(Window *window, const char *text, f32 x, f32 y, f32 max_width, f32 max_height, Color color)
{
    if (!text || !text[0]) return;

    wchar_t wide_buf[1024];
    i32 wide_len = MultiByteToWideChar(CP_UTF8, 0, text, -1, wide_buf, 1024);
    if (wide_len <= 1) return; // Nothing to draw (excludes null terminator)

    D2D1_COLOR_F d2d_color = { color.r, color.g, color.b, color.a };
    ID2D1SolidColorBrush_SetColor(window->brush, &d2d_color);

    D2D1_RECT_F layout_rect = { x, y, x + max_width, y + max_height };
    ID2D1HwndRenderTarget_DrawText(
        window->render_target,
        wide_buf,
        (UINT32)(wide_len - 1),
        window->text_format,
        &layout_rect,
        (ID2D1Brush *)window->brush,
        D2D1_DRAW_TEXT_OPTIONS_CLIP,
        DWRITE_MEASURING_MODE_NATURAL
    );
}

HEADER_IMPLEMENTATION void renderer_draw_text_aligned(
    Window *window, const char *text, 
    f32 x, f32 y, f32 max_width, f32 max_height, 
    Color color, TextAlign align)
{
    if (!text || !text[0]) return;

    wchar_t wide_buf[1024];
    i32 wide_len = MultiByteToWideChar(CP_UTF8, 0, text, -1, wide_buf, 1024);
    if (wide_len <= 1) return;

    // Horizontal alignment
    DWRITE_TEXT_ALIGNMENT dwrite_align = DWRITE_TEXT_ALIGNMENT_LEADING;
    if (align == TEXT_ALIGN_CENTER) dwrite_align = DWRITE_TEXT_ALIGNMENT_CENTER;
    else if (align == TEXT_ALIGN_RIGHT) dwrite_align = DWRITE_TEXT_ALIGNMENT_TRAILING;

    IDWriteTextFormat_SetTextAlignment(window->text_format, dwrite_align);
    // Vertical centering inside layout_rect
    IDWriteTextFormat_SetParagraphAlignment(window->text_format, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    D2D1_COLOR_F d2d_color = { color.r, color.g, color.b, color.a };
    ID2D1SolidColorBrush_SetColor(window->brush, &d2d_color);

    D2D1_RECT_F layout_rect = { x, y, x + max_width, y + max_height };
    ID2D1HwndRenderTarget_DrawText(
        window->render_target,
        wide_buf,
        (UINT32)(wide_len - 1),
        window->text_format,
        &layout_rect,
        (ID2D1Brush *)window->brush,
        D2D1_DRAW_TEXT_OPTIONS_CLIP,
        DWRITE_MEASURING_MODE_NATURAL
    );
}


#endif // RENDERER_H