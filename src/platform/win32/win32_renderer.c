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

static KeyboardScancode win32_vk_to_scancode(WPARAM wParam, LPARAM lParam)
{
    UINT scan = MapVirtualKey((UINT)wParam, MAPVK_VK_TO_VSC);
    b32 is_extended = (lParam & (1 << 24)) != 0;

    switch (wParam) {
        case VK_LEFT:   return SCANCODE_LEFT;
        case VK_RIGHT:  return SCANCODE_RIGHT;
        case VK_UP:     return SCANCODE_UP;
        case VK_DOWN:   return SCANCODE_DOWN;
        case VK_DELETE: return SCANCODE_DELETE;
        case VK_INSERT: return SCANCODE_INSERT;
        case VK_HOME:   return SCANCODE_HOME;
        case VK_END:    return SCANCODE_END;
        case VK_PRIOR:  return SCANCODE_PAGEUP;
        case VK_NEXT:   return SCANCODE_PAGEDOWN;
        case VK_RETURN: return is_extended ? SCANCODE_KP_ENTER : SCANCODE_ENTER;
        case VK_DIVIDE: return SCANCODE_KP_DIVIDE;
        case VK_NUMLOCK:return SCANCODE_KP_NUMLOCK;
        default:        return (KeyboardScancode)scan;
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
        L"Segoe UI", // NOTE(Giovanni): Allow font changing, setting default font???
        NULL,
        DWRITE_FONT_WEIGHT_NORMAL,
        DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL,
        18.0f,     // NOTE(Giovanni): Allow font size changing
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

void renderer_draw_rectangle(Window *window, f32 x, f32 y, f32 width, f32 height, f32 radius, Color color)
{
    ID2D1HwndRenderTarget *rt = (ID2D1HwndRenderTarget *)window->render_target;
    ID2D1SolidColorBrush *brush = (ID2D1SolidColorBrush *)window->brush;

    D2D1_COLOR_F d2d_color = { color.r, color.g, color.b, color.a };
    ID2D1SolidColorBrush_SetColor(brush, &d2d_color);

    D2D1_RECT_F rect = { x, y, x + width, y + height };
    if (radius > 0.0f) {
        D2D1_ROUNDED_RECT rounded = { rect, radius, radius };
        ID2D1HwndRenderTarget_FillRoundedRectangle(rt, &rounded, (ID2D1Brush *)brush);
    } else {
        ID2D1HwndRenderTarget_FillRectangle(rt, &rect, (ID2D1Brush *)brush);
    }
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
