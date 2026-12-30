#include "renderer.h"

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <math.h>

// NOTE(Giovanni): SDL reports USB HID scancodes (SDL_SCANCODE_ESCAPE = 41),
// while input.h uses PS/2 set-1 scancodes (including 0xE0xx and 0xE11D prefixes).
static const u16 linux_scancode_table[SDL_SCANCODE_COUNT] = {
	[SDL_SCANCODE_A]  = SCANCODE_A,  [SDL_SCANCODE_B]  = SCANCODE_B,
	[SDL_SCANCODE_C]  = SCANCODE_C,  [SDL_SCANCODE_D]  = SCANCODE_D,
	[SDL_SCANCODE_E]  = SCANCODE_E,  [SDL_SCANCODE_F]  = SCANCODE_F,
	[SDL_SCANCODE_G]  = SCANCODE_G,  [SDL_SCANCODE_H]  = SCANCODE_H,
	[SDL_SCANCODE_I]  = SCANCODE_I,  [SDL_SCANCODE_J]  = SCANCODE_J,
	[SDL_SCANCODE_K]  = SCANCODE_K,  [SDL_SCANCODE_L]  = SCANCODE_L,
	[SDL_SCANCODE_M]  = SCANCODE_M,  [SDL_SCANCODE_N]  = SCANCODE_N,
	[SDL_SCANCODE_O]  = SCANCODE_O,  [SDL_SCANCODE_P]  = SCANCODE_P,
	[SDL_SCANCODE_Q]  = SCANCODE_Q,  [SDL_SCANCODE_R]  = SCANCODE_R,
	[SDL_SCANCODE_S]  = SCANCODE_S,  [SDL_SCANCODE_T]  = SCANCODE_T,
	[SDL_SCANCODE_U]  = SCANCODE_U,  [SDL_SCANCODE_V]  = SCANCODE_V,
	[SDL_SCANCODE_W]  = SCANCODE_W,  [SDL_SCANCODE_X]  = SCANCODE_X,
	[SDL_SCANCODE_Y]  = SCANCODE_Y,  [SDL_SCANCODE_Z]  = SCANCODE_Z,

	[SDL_SCANCODE_1] = SCANCODE_1, [SDL_SCANCODE_2] = SCANCODE_2,
	[SDL_SCANCODE_3] = SCANCODE_3, [SDL_SCANCODE_4] = SCANCODE_4,
	[SDL_SCANCODE_5] = SCANCODE_5, [SDL_SCANCODE_6] = SCANCODE_6,
	[SDL_SCANCODE_7] = SCANCODE_7, [SDL_SCANCODE_8] = SCANCODE_8,
	[SDL_SCANCODE_9] = SCANCODE_9, [SDL_SCANCODE_0] = SCANCODE_0,

	[SDL_SCANCODE_RETURN]    = SCANCODE_ENTER,
	[SDL_SCANCODE_ESCAPE]    = SCANCODE_ESCAPE,
	[SDL_SCANCODE_BACKSPACE] = SCANCODE_BACKSPACE,
	[SDL_SCANCODE_TAB]       = SCANCODE_TAB,
	[SDL_SCANCODE_SPACE]     = SCANCODE_SPACE,

	[SDL_SCANCODE_MINUS]        = SCANCODE_MINUS,
	[SDL_SCANCODE_EQUALS]       = SCANCODE_EQUALS,
	[SDL_SCANCODE_LEFTBRACKET]  = SCANCODE_LEFTBRACKET,
	[SDL_SCANCODE_RIGHTBRACKET] = SCANCODE_RIGHTBRACKET,
	[SDL_SCANCODE_BACKSLASH]    = SCANCODE_BACKSLASH,
	[SDL_SCANCODE_SEMICOLON]    = SCANCODE_SEMICOLON,
	[SDL_SCANCODE_APOSTROPHE]   = SCANCODE_APOSTROPHE,
	[SDL_SCANCODE_GRAVE]        = SCANCODE_BACKQUOTE,
	[SDL_SCANCODE_COMMA]        = SCANCODE_COMMA,
	[SDL_SCANCODE_PERIOD]       = SCANCODE_PERIOD,
	[SDL_SCANCODE_SLASH]        = SCANCODE_SLASH,
	[SDL_SCANCODE_CAPSLOCK]     = SCANCODE_CAPSLOCK,

	[SDL_SCANCODE_F1]  = SCANCODE_F1,  [SDL_SCANCODE_F2]  = SCANCODE_F2,
	[SDL_SCANCODE_F3]  = SCANCODE_F3,  [SDL_SCANCODE_F4]  = SCANCODE_F4,
	[SDL_SCANCODE_F5]  = SCANCODE_F5,  [SDL_SCANCODE_F6]  = SCANCODE_F6,
	[SDL_SCANCODE_F7]  = SCANCODE_F7,  [SDL_SCANCODE_F8]  = SCANCODE_F8,
	[SDL_SCANCODE_F9]  = SCANCODE_F9,  [SDL_SCANCODE_F10] = SCANCODE_F10,
	[SDL_SCANCODE_F11] = SCANCODE_F11, [SDL_SCANCODE_F12] = SCANCODE_F12,

	[SDL_SCANCODE_PRINTSCREEN]  = SCANCODE_PRINTSCREEN,
	[SDL_SCANCODE_SYSREQ]       = SCANCODE_SYSRQ,
	[SDL_SCANCODE_SCROLLLOCK]   = SCANCODE_SCROLLLOCK,
	[SDL_SCANCODE_PAUSE]        = SCANCODE_PAUSE,
	[SDL_SCANCODE_INSERT]       = SCANCODE_INSERT,
	[SDL_SCANCODE_HOME]         = SCANCODE_HOME,
	[SDL_SCANCODE_PAGEUP]       = SCANCODE_PAGEUP,
	[SDL_SCANCODE_DELETE]       = SCANCODE_DELETE,
	[SDL_SCANCODE_END]          = SCANCODE_END,
	[SDL_SCANCODE_PAGEDOWN]     = SCANCODE_PAGEDOWN,
	[SDL_SCANCODE_RIGHT]        = SCANCODE_RIGHT,
	[SDL_SCANCODE_LEFT]         = SCANCODE_LEFT,
	[SDL_SCANCODE_DOWN]         = SCANCODE_DOWN,
	[SDL_SCANCODE_UP]           = SCANCODE_UP,
	[SDL_SCANCODE_NUMLOCKCLEAR] = SCANCODE_NUMLOCK,

	[SDL_SCANCODE_KP_DIVIDE]   = SCANCODE_KP_DIVIDE,
	[SDL_SCANCODE_KP_MULTIPLY] = SCANCODE_KP_MULTIPLY,
	[SDL_SCANCODE_KP_MINUS]    = SCANCODE_KP_MINUS,
	[SDL_SCANCODE_KP_PLUS]     = SCANCODE_KP_PLUS,
	[SDL_SCANCODE_KP_ENTER]    = SCANCODE_KP_ENTER,
	[SDL_SCANCODE_KP_1]        = SCANCODE_KP_1,
	[SDL_SCANCODE_KP_2]        = SCANCODE_KP_2,
	[SDL_SCANCODE_KP_3]        = SCANCODE_KP_3,
	[SDL_SCANCODE_KP_4]        = SCANCODE_KP_4,
	[SDL_SCANCODE_KP_5]        = SCANCODE_KP_5,
	[SDL_SCANCODE_KP_6]        = SCANCODE_KP_6,
	[SDL_SCANCODE_KP_7]        = SCANCODE_KP_7,
	[SDL_SCANCODE_KP_8]        = SCANCODE_KP_8,
	[SDL_SCANCODE_KP_9]        = SCANCODE_KP_9,
	[SDL_SCANCODE_KP_0]        = SCANCODE_KP_0,
	[SDL_SCANCODE_KP_PERIOD]   = SCANCODE_KP_DECIMAL,

	[SDL_SCANCODE_LCTRL]     = SCANCODE_LCTRL,
	[SDL_SCANCODE_RCTRL]     = SCANCODE_RCTRL,
	[SDL_SCANCODE_LSHIFT]    = SCANCODE_LSHIFT,
	[SDL_SCANCODE_RSHIFT]    = SCANCODE_RSHIFT,
	[SDL_SCANCODE_LALT]      = SCANCODE_LALT,
	[SDL_SCANCODE_RALT]      = SCANCODE_RALT,
	[SDL_SCANCODE_LGUI]      = SCANCODE_LWIN,
	[SDL_SCANCODE_RGUI]      = SCANCODE_RWIN,
	[SDL_SCANCODE_APPLICATION] = SCANCODE_APPS,
	[SDL_SCANCODE_MENU]      = SCANCODE_APPS,

	[SDL_SCANCODE_POWER]         = SCANCODE_POWER,
	[SDL_SCANCODE_SLEEP]         = SCANCODE_SLEEP,
	[SDL_SCANCODE_WAKE]          = SCANCODE_WAKE,
	[SDL_SCANCODE_MEDIA_PREVIOUS_TRACK]     = SCANCODE_PREV_TRACK,
	[SDL_SCANCODE_MEDIA_NEXT_TRACK]     = SCANCODE_NEXT_TRACK,
	[SDL_SCANCODE_MUTE]     = SCANCODE_MUTE,
	[SDL_SCANCODE_MEDIA_PLAY]     = SCANCODE_PLAY_PAUSE,
	[SDL_SCANCODE_MEDIA_STOP]     = SCANCODE_STOP,
	[SDL_SCANCODE_VOLUMEDOWN]    = SCANCODE_VOL_DOWN,
	[SDL_SCANCODE_VOLUMEUP]      = SCANCODE_VOL_UP,
	[SDL_SCANCODE_AC_HOME]       = SCANCODE_WWW_HOME,
	[SDL_SCANCODE_MEDIA_SELECT]   = SCANCODE_MEDIA_SELECT,
};

Window *renderer_window_create(Arena *arena, const char *title, i32 size_x, i32 size_y) {
	Window *window = (Window *)arena_push(arena, sizeof(Window));
	memory_zero(window, sizeof(Window));

	window->input = input_create(arena);
	window->size_x = size_x;
	window->size_y = size_y;
	window->pos_x = 0;
	window->pos_y = 0;
	window->handle = (Window *)SDL_CreateWindow(title, window->size_x, window->size_y, SDL_WINDOW_RESIZABLE);
	window->renderer = (SDL_Renderer *)SDL_CreateRenderer(window->handle, "");

	ASSERT(window->handle);
	return window;
}

void renderer_window_poll_events(Window *window)
{
	Input *input = window->input;

	// NOTE(Giovanni): Frame boundary, mirrors what the win32 poll does before
	// pumping messages. Must run once per frame for pressed/released edges.
	input_begin_frame(input);

	SDL_Event event;
	while(SDL_PollEvent(&event))
	{
		switch(event.type)
		{
			case SDL_EVENT_QUIT:
			case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
				window->should_quit = true;
				break;
			case SDL_EVENT_WINDOW_RESIZED:
				window->size_x = event.window.data1;
				window->size_y = event.window.data2;
				break;
			case SDL_EVENT_WINDOW_FOCUS_LOST: {
				// NOTE(Giovanni): Clear held inputs if window loses focus (e.g. Alt-Tab)
				for (i32 i = 0; i < MOUSE_BUTTON_COUNT; ++i) {
					input->mouse->buttons[i].is_down = false;
				}
				for (i32 i = 0; i < 256; ++i) {
					input->keyboard->keys[i].is_down = false;
				}
			} break;
			case SDL_EVENT_KEY_DOWN:
			case SDL_EVENT_KEY_UP: {
				u32 sdl_sc = event.key.scancode;
				if (sdl_sc < SDL_SCANCODE_COUNT) {
					u32 ks = linux_scancode_table[sdl_sc];
					if (ks != 0 && ks < ARRAY_COUNT(input->keyboard->keys)) {
						input->keyboard->keys[ks].is_down = (event.type == SDL_EVENT_KEY_DOWN);
					}
				}
			} break;
			case SDL_EVENT_MOUSE_MOTION: {
				input->mouse->x  = (i32)event.motion.x;
				input->mouse->y  = (i32)event.motion.y;
				input->mouse->dx += (i32)event.motion.xrel;
				input->mouse->dy += (i32)event.motion.yrel;
			} break;
			case SDL_EVENT_MOUSE_BUTTON_DOWN:
			case SDL_EVENT_MOUSE_BUTTON_UP: {
				i32 btn = -1;
				switch (event.button.button) {
					case SDL_BUTTON_LEFT:   btn = MOUSE_LEFT;   break;
					case SDL_BUTTON_RIGHT:  btn = MOUSE_RIGHT;  break;
					case SDL_BUTTON_MIDDLE: btn = MOUSE_MIDDLE; break;
					case SDL_BUTTON_X1:     btn = MOUSE_X1;     break;
					case SDL_BUTTON_X2:     btn = MOUSE_X2;     break;
					default: break;
				}
				if (btn >= 0) {
					input->mouse->buttons[btn].is_down = (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
				}
			} break;
			case SDL_EVENT_MOUSE_WHEEL: {
				// NOTE(Giovanni): Accumulate like win32 and scale to Windows
				// WHEEL_DELTA units (one notch ~= 120).
				input->mouse->wheel_delta += (i32)(event.wheel.y * 120.0f);
			} break;
			default:
				break;
		}
	}
}

b32  renderer_window_should_quit(Window *window)
{
	return window->should_quit;
}

void renderer_window_resize(Window *window, i32 size_x, i32 size_y)
{
	SDL_SetWindowSize(window->handle, size_x, size_y);
	window->size_x = size_x;
	window->size_y = size_y;
}

// NOTE(Giovanni): SDL3_ttf needs a font file, trying this approach
static const char *default_font_paths[] = {
	"/usr/share/fonts/liberation-sans-fonts/LiberationSans-Regular.ttf", // Fedora/RHEL
	"/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",   // Debian/Ubuntu
	"/usr/share/fonts/TTF/LiberationSans-Regular.ttf",                  // Arch
	"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
	"/usr/share/fonts/dejavu/DejaVuSans.ttf",
};

void renderer_init(Window *window)
{
	if (!SDL_Init(SDL_INIT_VIDEO)) {
		FPRINTF(stderr, "renderer: SDL_Init failed: %s\n", SDL_GetError());
		FFLUSH(stderr);
		return;
	}
	if (!TTF_Init()) {
		FPRINTF(stderr, "renderer: TTF_Init failed: %s\n", SDL_GetError());
		FFLUSH(stderr);
		return;
	}

	// NOTE(Giovanni): Allow font changing, setting default font 
	TTF_Font *font = NULL;
	for (i32 i = 0; i < (i32)ARRAY_COUNT(default_font_paths) && !font; ++i) {
		font = TTF_OpenFont(default_font_paths[i], 18.0f);
	}
	window->font = font;
	if (!font) {
		FPRINTF(stderr, "renderer: no system font found, text drawing disabled\n");
		FFLUSH(stderr);
	}
}
void renderer_draw_begin(Window *window, Color clear_color)
{
	// TODO(Giovanni): Color helper
	SDL_SetRenderDrawColor(window->renderer, (Uint8)(clear_color.r * 255.0f), (Uint8)(clear_color.g * 255.0f), (Uint8)(clear_color.b * 255.0f), (Uint8)(clear_color.a * 255.0f));
	SDL_RenderClear(window->renderer);
}
void renderer_draw_end(Window *window)
{
	SDL_RenderPresent(window->renderer);
}

static void renderer_draw_arc_outline(SDL_Renderer *renderer, f32 cx, f32 cy, f32 radius,
                                      f32 start_deg, f32 end_deg, int segments)
{
    if (radius <= 0.0f || segments <= 0) return;

    const f32 deg_to_rad = M_PI / 180.0f;
    f32 prev_x = cx + cosf(start_deg * deg_to_rad) * radius;
    f32 prev_y = cy + sinf(start_deg * deg_to_rad) * radius;

    for (int i = 1; i <= segments; ++i) {
        f32 t = (f32)i / (f32)segments;
        f32 angle = (start_deg + (end_deg - start_deg) * t) * deg_to_rad;
        f32 next_x = cx + cosf(angle) * radius;
        f32 next_y = cy + sinf(angle) * radius;
        SDL_RenderLine(renderer, prev_x, prev_y, next_x, next_y);
        prev_x = next_x;
        prev_y = next_y;
    }
}

static void renderer_fill_rounded_rect(SDL_Renderer *renderer, f32 x, f32 y,
                                       f32 width, f32 height, f32 radius, SDL_FColor col)
{
    const int segs = 8;
    const f32 deg_to_rad = M_PI / 180.0f;

    SDL_FRect center = { x + radius, y + radius, width - 2.0f * radius, height - 2.0f * radius };
    SDL_FRect top    = { x + radius, y, width - 2.0f * radius, radius };
    SDL_FRect bottom = { x + radius, y + height - radius, width - 2.0f * radius, radius };
    SDL_FRect left   = { x, y + radius, radius, height - 2.0f * radius };
    SDL_FRect right  = { x + width - radius, y + radius, radius, height - 2.0f * radius };

    if (center.w > 0.0f && center.h > 0.0f) SDL_RenderFillRect(renderer, &center);
    if (top.w > 0.0f && top.h > 0.0f)       SDL_RenderFillRect(renderer, &top);
    if (bottom.w > 0.0f && bottom.h > 0.0f) SDL_RenderFillRect(renderer, &bottom);
    if (left.w > 0.0f && left.h > 0.0f)     SDL_RenderFillRect(renderer, &left);
    if (right.w > 0.0f && right.h > 0.0f)   SDL_RenderFillRect(renderer, &right);

    struct { f32 cx, cy, start_deg, end_deg; } corners[4] = {
        { x + width - radius, y + radius,          -90.0f, 0.0f },
        { x + width - radius, y + height - radius,   0.0f,  90.0f },
        { x + radius,         y + height - radius,  90.0f, 180.0f },
        { x + radius,         y + radius,          180.0f, 270.0f },
    };

    SDL_Vertex verts[16];
    int indices[48];

    for (int c = 0; c < 4; ++c) {
        int v_count = 0;
        int i_count = 0;

        verts[v_count++] = (SDL_Vertex){ { corners[c].cx, corners[c].cy }, col, { 0, 0 } };
        for (int i = 0; i <= segs; ++i) {
            f32 t = (f32)i / (f32)segs;
            f32 ang = (corners[c].start_deg + (corners[c].end_deg - corners[c].start_deg) * t) * deg_to_rad;
            verts[v_count++] = (SDL_Vertex){
                { corners[c].cx + cosf(ang) * radius, corners[c].cy + sinf(ang) * radius },
                col,
                { 0, 0 }
            };
        }
        for (int i = 1; i <= segs; ++i) {
            indices[i_count++] = 0;
            indices[i_count++] = i;
            indices[i_count++] = i + 1;
        }
        SDL_RenderGeometry(renderer, NULL, verts, v_count, indices, i_count);
    }
}

void renderer_draw_rectangle(Window *window, f32 x, f32 y, f32 width, f32 height,
                             f32 radius, Color color, b32 filled)
{
    SDL_Renderer *renderer = window->renderer;
    Uint8 r = (Uint8)(color.r * 255.0f);
    Uint8 g = (Uint8)(color.g * 255.0f);
    Uint8 b = (Uint8)(color.b * 255.0f);
    Uint8 a = (Uint8)(color.a * 255.0f);

    SDL_SetRenderDrawColor(renderer, r, g, b, a);

    f32 max_radius = 0.5f * (width < height ? width : height);
    if (radius < 0.0f) radius = 0.0f;
    if (radius > max_radius) radius = max_radius;

    if (radius == 0.0f) {
        SDL_FRect rect = { x, y, width, height };
        if (filled) {
            SDL_RenderFillRect(renderer, &rect);
        } else {
            SDL_RenderRect(renderer, &rect);
        }
        return;
    }

    if (filled) {
        SDL_FColor fcol = { color.r, color.g, color.b, color.a };
        renderer_fill_rounded_rect(renderer, x, y, width, height, radius, fcol);
        return;
    }

    const int segs = 8;
    SDL_RenderLine(renderer, x + radius, y,          x + width - radius, y);
    SDL_RenderLine(renderer, x + radius, y + height, x + width - radius, y + height);
    SDL_RenderLine(renderer, x,          y + radius, x,          y + height - radius);
    SDL_RenderLine(renderer, x + width,  y + radius, x + width,  y + height - radius);

    renderer_draw_arc_outline(renderer, x + width - radius, y + radius,          radius, -90.0f,   0.0f, segs);
    renderer_draw_arc_outline(renderer, x + width - radius, y + height - radius, radius,   0.0f,  90.0f, segs);
    renderer_draw_arc_outline(renderer, x + radius,         y + height - radius, radius,  90.0f, 180.0f, segs);
    renderer_draw_arc_outline(renderer, x + radius,         y + radius,          radius, 180.0f, 270.0f, segs);
}

// NOTE(Giovanni): Text is laid out inside the (x, y, max_width, max_height) box; max_width also acts as the wrap width.
// Re-renders to a texture every call

// TODO(Giovanni): Text caching!
static void internal_draw_text(Window *window, const char *text, f32 x, f32 y, f32 max_width, f32 max_height, Color color, TextAlign align, b32 vcenter)
{
	if (!text || !text[0]) return;
	if (!window->font || !window->renderer) return;

	// TODO(Giovanni): Color helper
	SDL_Color fg = {
		(Uint8)(color.r * 255.0f),
		(Uint8)(color.g * 255.0f),
		(Uint8)(color.b * 255.0f),
		(Uint8)(color.a * 255.0f),
	};

	int wrap_width = (max_width > 0.0f) ? (int)max_width : 0;
	SDL_Surface *surface = TTF_RenderText_Blended_Wrapped((TTF_Font *)window->font, text, strlen(text), fg, wrap_width);
	if (!surface) {
		return;
	}

	SDL_Texture *texture = SDL_CreateTextureFromSurface(window->renderer, surface);
	if (texture) {
		SDL_FRect dst = {0};
		dst.w = (f32)surface->w;
		dst.h = (f32)surface->h;

		if (max_width > 0.0f) {
			if (align == TEXT_ALIGN_CENTER)      dst.x = x + (max_width - dst.w) * 0.5f;
			else if (align == TEXT_ALIGN_RIGHT)  dst.x = x + max_width - dst.w;
			else                                 dst.x = x;
		} else {
			dst.x = x;
		}

		dst.y = vcenter ? y + (max_height - dst.h) * 0.5f : y;

		SDL_RenderTexture(window->renderer, texture, NULL, &dst);
		SDL_DestroyTexture(texture);
	}

	SDL_DestroySurface(surface);
}

void renderer_draw_text(Window *window, const char *text, f32 x, f32 y, f32 max_width, f32 max_height, Color color)
{
	internal_draw_text(window, text, x, y, max_width, max_height, color, TEXT_ALIGN_LEFT, false);
}
void renderer_draw_text_aligned(Window *window, const char *text, f32 x, f32 y, f32 max_width, f32 max_height, Color color, TextAlign align)
{
	internal_draw_text(window, text, x, y, max_width, max_height, color, align, true);
}


void renderer_font_switch(Window *window, const wchar_t* font_family, f32 font_size)
{
    // TODO(Giovanni): Implement
    return;
}

void renderer_window_set_visibility(Window *window, WindowVisibility visibility)
{
    // TODO(Giovanni): Implement
    return;
}

void renderer_draw_line(Window *window, f32 x1, f32 y1, f32 x2, f32 y2, Color color)
{
    SDL_SetRenderDrawColor(window->renderer, (Uint8)(color.r * 255.0f), (Uint8)(color.g * 255.0f), (Uint8)(color.b * 255.0f), (Uint8)(color.a * 255.0f));
    SDL_RenderLine(window->renderer, x1, y1, x2, y2);
    return;
}

void renderer_draw_circle(Window *window, f32 x, f32 y, f32 radius, Color color, b32 filled)
{
    // TODO(Giovanni): Implement
    return;
}
