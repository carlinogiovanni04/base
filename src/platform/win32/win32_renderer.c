#include "renderer.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <Windowsx.h>


// NOTE(Giovanni) THANKS Martins Mozeiko
// https://github.com/mmozeiko/c_d2d_dwrite
//
#include "cd2d.h"
#include "cdwrite.h"


static const GUID MY_IID_IDWriteFactory = {
    0xb859ee5a, 0xd838, 0x4b5b, { 0xa2, 0xe8, 0x1a, 0xdc, 0x7d, 0x93, 0xdb, 0x48 }
};

static i32 scancode_to_index(KeyboardScancode sc)
{
    u32 v = (u32)sc;
    if (v < 0x100) return (i32)v;
    if ((v & 0xFF00) == 0xE000) return 0x100 + (i32)(v & 0xFF); // 256..511
    if (sc == SCANCODE_PAUSE) return 512;
    return -1;
}

static KeyboardScancode win32_vk_to_scancode(WPARAM wParam, LPARAM lParam)
{
    b32 is_extended = (lParam & (1LL << 24)) != 0;
    u32 raw_scan = (u32)((lParam >> 16) & 0xFF);

    switch (wParam) {
        case VK_SHIFT:   return (raw_scan == 0x36) ? SCANCODE_RSHIFT : SCANCODE_LSHIFT;
        case VK_CONTROL: return is_extended ? SCANCODE_RCTRL : SCANCODE_LCTRL;
        case VK_MENU:    return is_extended ? SCANCODE_RALT : SCANCODE_LALT;

        case VK_LEFT:    return is_extended ? SCANCODE_LEFT : SCANCODE_KP_4;
        case VK_RIGHT:   return is_extended ? SCANCODE_RIGHT : SCANCODE_KP_6;
        case VK_UP:      return is_extended ? SCANCODE_UP : SCANCODE_KP_8;
        case VK_DOWN:    return is_extended ? SCANCODE_DOWN : SCANCODE_KP_2;
        case VK_HOME:    return is_extended ? SCANCODE_HOME : SCANCODE_KP_7;
        case VK_END:     return is_extended ? SCANCODE_END : SCANCODE_KP_1;
        case VK_PRIOR:   return is_extended ? SCANCODE_PAGEUP : SCANCODE_KP_9;
        case VK_NEXT:    return is_extended ? SCANCODE_PAGEDOWN : SCANCODE_KP_3;
        case VK_INSERT:  return is_extended ? SCANCODE_INSERT : SCANCODE_KP_0;
        case VK_DELETE:  return is_extended ? SCANCODE_DELETE : SCANCODE_KP_DECIMAL;
        case VK_RETURN:  return is_extended ? SCANCODE_KP_ENTER : SCANCODE_ENTER;
        case VK_DIVIDE:  return SCANCODE_KP_DIVIDE;
        case VK_MULTIPLY:return SCANCODE_KP_MULTIPLY;
        case VK_ADD:     return SCANCODE_KP_PLUS;
        case VK_SUBTRACT:return SCANCODE_KP_MINUS;
        case VK_NUMLOCK: return SCANCODE_NUMLOCK;

        case VK_OEM_PLUS:   return SCANCODE_EQUALS;
        case VK_OEM_MINUS:  return SCANCODE_MINUS;
        case VK_OEM_1:      return SCANCODE_SEMICOLON;
        case VK_OEM_2:      return SCANCODE_SLASH;
        case VK_OEM_3:      return SCANCODE_BACKQUOTE;
        case VK_OEM_4:      return SCANCODE_LEFTBRACKET;
        case VK_OEM_5:      return SCANCODE_BACKSLASH;
        case VK_OEM_6:      return SCANCODE_RIGHTBRACKET;
        case VK_OEM_7:      return SCANCODE_APOSTROPHE;
        case VK_OEM_COMMA:  return SCANCODE_COMMA;
        case VK_OEM_PERIOD: return SCANCODE_PERIOD;

        default: {
            UINT scan = MapVirtualKey((UINT)wParam, MAPVK_VK_TO_VSC);
            return is_extended ? (KeyboardScancode)(0xE000u | scan) : (KeyboardScancode)scan;
        }
    }
}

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
            i32 new_x = GET_X_LPARAM(lParam);
            i32 new_y = GET_Y_LPARAM(lParam);
            window->input->mouse->dx += new_x - window->input->mouse->x;
            window->input->mouse->dy += new_y - window->input->mouse->y;
            window->input->mouse->x = new_x;
            window->input->mouse->y = new_y;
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
            KeyboardScancode sc = win32_vk_to_scancode(wParam, lParam);
            b32 is_down = (uMsg == WM_KEYDOWN || uMsg == WM_SYSKEYDOWN);

            if ((u32)sc < 256) {
                window->input->keyboard->keys[sc].is_down = is_down;
            }
        } break;
        
        case WM_DESTROY: { PostQuitMessage(0); break; }   
        case WM_SIZE: {
            if (window) {
                window->size_x = GET_X_LPARAM(lParam);
                window->size_y = GET_Y_LPARAM(lParam);

                if (window->render_target && window->size_x > 0 && window->size_y > 0) {
                    D2D1_SIZE_U pixel_size = { (UINT32)window->size_x, (UINT32)window->size_y };
                    ID2D1HwndRenderTarget_Resize((ID2D1HwndRenderTarget *)window->render_target, &pixel_size);
                }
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

Window *renderer_window_create(Arena *arena, const char *title, i32 size_x, i32 size_y)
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

    window->message = arena_push(arena, sizeof(MSG));
    memory_zero(window->message, sizeof(MSG));
    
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


void renderer_window_poll_events(Window *window)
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
    LPMSG msg = (LPMSG)window->message;
    while (msg != NULL && PeekMessage(msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg->message == WM_QUIT) {
            window->should_quit = true;
        }
        TranslateMessage(msg);
        DispatchMessage(msg);
    }    
}

b32 renderer_window_should_quit(Window *window)
{
    return window->should_quit;
}

void renderer_window_resize(Window *window, i32 size_x, i32 size_y)
{
    SetWindowPos(window->handle, NULL, 0, 0, size_x, size_y, SWP_NOMOVE | SWP_NOZORDER);
}


void renderer_window_set_visibility(Window *window, WindowVisibility visibility)
{
    switch (visibility)
    {
    case WINDOW_VISIBILITY_SHOWN:
        ShowWindow(window->handle, SW_SHOW);
        SetWindowLong(window->handle, GWL_STYLE, GetWindowLong(window->handle, GWL_STYLE) | (WS_CAPTION | WS_THICKFRAME));
        break;
    case WINDOW_VISIBILITY_HIDDEN:
        ShowWindow(window->handle, SW_HIDE);
        SetWindowLong(window->handle, GWL_STYLE, GetWindowLong(window->handle, GWL_STYLE) | (WS_CAPTION | WS_THICKFRAME));
        break;
    case WINDOW_VISIBILITY_MINIMIZED:
        ShowWindow(window->handle, SW_MINIMIZE);
        SetWindowLong(window->handle, GWL_STYLE, GetWindowLong(window->handle, GWL_STYLE) | (WS_CAPTION | WS_THICKFRAME));
        break;
    case WINDOW_VISIBILITY_MAXIMIZED:
        ShowWindow(window->handle, SW_MAXIMIZE);
        SetWindowLong(window->handle, GWL_STYLE, GetWindowLong(window->handle, GWL_STYLE) | (WS_CAPTION | WS_THICKFRAME));
        break;
    case WINDOW_VISIBILITY_FULLSCREEN:
        ShowWindow(window->handle, SW_SHOWMAXIMIZED);
        SetWindowLong(window->handle, GWL_STYLE, GetWindowLong(window->handle, GWL_STYLE) & ~(WS_CAPTION | WS_THICKFRAME));
        SetWindowPos(window->handle, HWND_TOPMOST, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), SWP_FRAMECHANGED);
        break;
    }
}

    
void renderer_init(Window *window)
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

    ID2D1HwndRenderTarget *render_target = NULL;
    hr = ID2D1Factory_CreateHwndRenderTarget(
        (ID2D1Factory *)window->d2d_factory,
        &rt_props,
        &hwnd_props,
        &render_target
    );
    ASSERT(SUCCEEDED(hr));
    window->render_target = render_target;

    ID2D1SolidColorBrush *brush = NULL;
    D2D1_COLOR_F white = { 1.0f, 1.0f, 1.0f, 1.0f };
    hr = ID2D1HwndRenderTarget_CreateSolidColorBrush(
        render_target,
        &white,
        NULL,
        &brush
    );
    ASSERT(SUCCEEDED(hr));
    window->brush = brush;

    IDWriteFactory *dwrite_factory = NULL;
    hr = DWriteCreateFactory(
        DWRITE_FACTORY_TYPE_SHARED,
        &MY_IID_IDWriteFactory,
        (IUnknown **)&dwrite_factory
    );
    ASSERT(SUCCEEDED(hr));
    window->dwrite_factory = dwrite_factory;

    IDWriteTextFormat *text_format = NULL;
    hr = IDWriteFactory_CreateTextFormat(
        dwrite_factory,
        L"Segoe UI",
        NULL,
        DWRITE_FONT_WEIGHT_NORMAL,
        DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL,
        18.0f,     
        L"en-us",
        &text_format
    );
    ASSERT(SUCCEEDED(hr));
    window->text_format = text_format;
}

void renderer_font_switch(Window *window, const wchar_t* font_family, f32 font_size)
{
    if (window->text_format) {
        IDWriteTextFormat_Release((IDWriteTextFormat *)window->text_format);
        window->text_format = NULL;
    }
    
    IDWriteTextFormat *text_format = NULL;
    HRESULT hr = IDWriteFactory_CreateTextFormat(
        window->dwrite_factory,
        font_family, 
        NULL,
        DWRITE_FONT_WEIGHT_NORMAL,
        DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL,
        font_size,
        L"en-us",
        &text_format
    );
    ASSERT(SUCCEEDED(hr));
    window->text_format = text_format;
}

void renderer_draw_begin(Window *window, Color clear_color)
{
    ID2D1HwndRenderTarget *rt = (ID2D1HwndRenderTarget *)window->render_target;
    ID2D1HwndRenderTarget_BeginDraw(rt);
    D2D1_COLOR_F bg = { clear_color.r, clear_color.g, clear_color.b, clear_color.a };
    ID2D1HwndRenderTarget_Clear(rt, &bg);
}


void renderer_draw_end(Window *window)
{
    HRESULT hr = ID2D1HwndRenderTarget_EndDraw((ID2D1HwndRenderTarget *)window->render_target, NULL, NULL);

    if (hr == D2DERR_RECREATE_TARGET) {
        ID2D1SolidColorBrush_Release((ID2D1SolidColorBrush *)window->brush);
        ID2D1HwndRenderTarget_Release((ID2D1HwndRenderTarget *)window->render_target);
        window->brush = NULL;
        window->render_target = NULL;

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

        ID2D1HwndRenderTarget *render_target = NULL;
        hr = ID2D1Factory_CreateHwndRenderTarget(
            (ID2D1Factory *)window->d2d_factory,
            &rt_props,
            &hwnd_props,
            &render_target
        );
        ASSERT(SUCCEEDED(hr));
        window->render_target = render_target;

        ID2D1SolidColorBrush *brush = NULL;
        D2D1_COLOR_F white = { 1.0f, 1.0f, 1.0f, 1.0f };
        hr = ID2D1HwndRenderTarget_CreateSolidColorBrush(
            render_target,
            &white,
            NULL,
            &brush
        );
        ASSERT(SUCCEEDED(hr));
        window->brush = brush;
    }
}

void renderer_draw_rectangle(Window *window, f32 x, f32 y, f32 width, f32 height, f32 radius, Color color, b32 filled)
{
    ID2D1HwndRenderTarget *rt = (ID2D1HwndRenderTarget *)window->render_target;
    ID2D1SolidColorBrush *brush = (ID2D1SolidColorBrush *)window->brush;

    D2D1_COLOR_F d2d_color = { color.r, color.g, color.b, color.a };
    ID2D1SolidColorBrush_SetColor(brush, &d2d_color);
    D2D1_RECT_F rect = { x, y, x + width, y + height };
    D2D1_ROUNDED_RECT rounded = { rect, radius, radius };
            
    
    if(filled)
    {
        if (radius > 0.0f) {
            ID2D1HwndRenderTarget_FillRoundedRectangle(rt, &rounded, (ID2D1Brush *)brush);
        } else {
            ID2D1HwndRenderTarget_FillRectangle(rt, &rect, (ID2D1Brush *)brush);
        }
    }
    else
    {
        if (radius > 0.0f) {
            ID2D1HwndRenderTarget_DrawRoundedRectangle(rt, &rounded, (ID2D1Brush *)brush, 1.0f, 0);
        } else {
            ID2D1HwndRenderTarget_DrawRectangle(rt, &rect, (ID2D1Brush *)brush, 1.0f, 0);
        }

    }
}

void renderer_draw_square(Window *window, f32 x, f32 y, f32 size, f32 radius, Color color, b32 filled)
{
    renderer_draw_rectangle(window, x, y, size, size, radius, color, filled);
}

void renderer_draw_text(Window *window, const char *text, f32 x, f32 y, f32 max_width, f32 max_height, Color color)
{
    if (!text || !text[0]) return;

    wchar_t wide_buf[1024];
    i32 wide_len = MultiByteToWideChar(CP_UTF8, 0, text, -1, wide_buf, 1024);
    if (wide_len <= 1) return;

    ID2D1HwndRenderTarget *rt = (ID2D1HwndRenderTarget *)window->render_target;
    ID2D1SolidColorBrush *brush = (ID2D1SolidColorBrush *)window->brush;
    IDWriteTextFormat *fmt = (IDWriteTextFormat *)window->text_format;

    D2D1_COLOR_F d2d_color = { color.r, color.g, color.b, color.a };
    ID2D1SolidColorBrush_SetColor(brush, &d2d_color);

    D2D1_RECT_F layout_rect = { x, y, x + max_width, y + max_height };
    ID2D1HwndRenderTarget_DrawText(
        rt,
        wide_buf,
        (UINT32)(wide_len - 1),
        fmt,
        &layout_rect,
        (ID2D1Brush *)brush,
        D2D1_DRAW_TEXT_OPTIONS_CLIP,
        DWRITE_MEASURING_MODE_NATURAL
    );
}

void renderer_draw_line(Window *window, f32 x1, f32 y1, f32 x2, f32 y2, Color color) {
    ID2D1RenderTarget *rt = (ID2D1RenderTarget *)window->render_target;

    ID2D1SolidColorBrush *brush =  (ID2D1SolidColorBrush *)window->brush;
    D2D1_COLOR_F d2d_color = {color.r, color.g, color.b, color.a};
        
    ID2D1SolidColorBrush_SetColor(brush, &d2d_color);

    
    ID2D1RenderTarget_DrawLine(
        rt,
        (D2D_POINT_2F) {
            x1, y1
        },    
        (D2D_POINT_2F) {
            x2, y2
        },
        (ID2D1Brush *)brush,
        1.0f, // NOTE(Giovanni): Stroke width
        0
    );    
}

void renderer_draw_circle(Window *window, f32 x, f32 y, f32 radius, Color color, b32 filled) {
    ID2D1RenderTarget *rt = (ID2D1RenderTarget *)window->render_target;

    ID2D1SolidColorBrush *brush = (ID2D1SolidColorBrush *)window->brush;
    D2D1_COLOR_F d2d_color = { color.r, color.g, color.b, color.a };
    ID2D1SolidColorBrush_SetColor(brush, &d2d_color);

    D2D1_ELLIPSE ellipse = {
        (D2D_POINT_2F) {x, y},
        radius,
        radius
    };

    if(filled)
    {   
        ID2D1RenderTarget_FillEllipse(
            rt,
            &ellipse,
            (ID2D1Brush *)brush
            );
   
    }
    else
    {
       ID2D1RenderTarget_DrawEllipse(
           rt,
           &ellipse,
           (ID2D1Brush *)brush,
           1.0f, 
           0
           );
   
    }
}

void renderer_draw_text_aligned(Window *window, const char *text, f32 x, f32 y, f32 max_width, f32 max_height, Color color, TextAlign align)
{
    if (!text || !text[0]) return;

    wchar_t wide_buf[1024];
    i32 wide_len = MultiByteToWideChar(CP_UTF8, 0, text, -1, wide_buf, 1024);
    if (wide_len <= 1) return;

    ID2D1HwndRenderTarget *rt = (ID2D1HwndRenderTarget *)window->render_target;
    ID2D1SolidColorBrush *brush = (ID2D1SolidColorBrush *)window->brush;
    IDWriteTextFormat *fmt = (IDWriteTextFormat *)window->text_format;

    DWRITE_TEXT_ALIGNMENT dwrite_align = DWRITE_TEXT_ALIGNMENT_LEADING;
    if (align == TEXT_ALIGN_CENTER) dwrite_align = DWRITE_TEXT_ALIGNMENT_CENTER;
    else if (align == TEXT_ALIGN_RIGHT) dwrite_align = DWRITE_TEXT_ALIGNMENT_TRAILING;

    IDWriteTextFormat_SetTextAlignment(fmt, dwrite_align);
    IDWriteTextFormat_SetParagraphAlignment(fmt, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    D2D1_COLOR_F d2d_color = { color.r, color.g, color.b, color.a };
    ID2D1SolidColorBrush_SetColor(brush, &d2d_color);

    D2D1_RECT_F layout_rect = { x, y, x + max_width, y + max_height };
    ID2D1HwndRenderTarget_DrawText(
        rt,
        wide_buf,
        (UINT32)(wide_len - 1),
        fmt,
        &layout_rect,
        (ID2D1Brush *)brush,
        D2D1_DRAW_TEXT_OPTIONS_CLIP,
        DWRITE_MEASURING_MODE_NATURAL
    );
}

