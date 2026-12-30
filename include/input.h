#ifndef INPUT_H
#define INPUT_H

#include "types.h"
#include "arena.h"
#include <stdint.h>

typedef enum {
    // Letters
    SCANCODE_A = 0x1E,
    SCANCODE_B = 0x30,
    SCANCODE_C = 0x2E,
    SCANCODE_D = 0x20,
    SCANCODE_E = 0x12,
    SCANCODE_F = 0x21,
    SCANCODE_G = 0x22,
    SCANCODE_H = 0x23,
    SCANCODE_I = 0x17,
    SCANCODE_J = 0x24,
    SCANCODE_K = 0x25,
    SCANCODE_L = 0x26,
    SCANCODE_M = 0x32,
    SCANCODE_N = 0x31,
    SCANCODE_O = 0x18,
    SCANCODE_P = 0x19,
    SCANCODE_Q = 0x10,
    SCANCODE_R = 0x13,
    SCANCODE_S = 0x1F,
    SCANCODE_T = 0x14,
    SCANCODE_U = 0x16,
    SCANCODE_V = 0x2F,
    SCANCODE_W = 0x11,
    SCANCODE_X = 0x2D,
    SCANCODE_Y = 0x15,
    SCANCODE_Z = 0x2C,

    // Number row 
    SCANCODE_1 = 0x02,
    SCANCODE_2 = 0x03,
    SCANCODE_3 = 0x04,
    SCANCODE_4 = 0x05,
    SCANCODE_5 = 0x06,
    SCANCODE_6 = 0x07,
    SCANCODE_7 = 0x08,
    SCANCODE_8 = 0x09,
    SCANCODE_9 = 0x0A,
    SCANCODE_0 = 0x0B,

    // Control & modifiers
    SCANCODE_ESCAPE     = 0x01,
    SCANCODE_BACKSPACE  = 0x0E,
    SCANCODE_TAB        = 0x0F,
    SCANCODE_ENTER      = 0x1C,
    SCANCODE_LCTRL      = 0x1D,
    SCANCODE_CTRL       = 0x1D, // Alias for LCTRL
    SCANCODE_LSHIFT     = 0x2A,
    SCANCODE_SHIFT      = 0x2A, // Alias for LSHIFT 
    SCANCODE_RSHIFT     = 0x36,
    SCANCODE_LALT       = 0x38,
    SCANCODE_ALT        = 0x38, //Alias for LALT 
    SCANCODE_SPACE      = 0x39,
    SCANCODE_CAPSLOCK   = 0x3A,
    SCANCODE_NUMLOCK    = 0x45,
    SCANCODE_SCROLLLOCK = 0x46,
    SCANCODE_SYSRQ      = 0x54, // Alt + PrintScreen in Set 1 

    // Function keys
    SCANCODE_F1  = 0x3B,
    SCANCODE_F2  = 0x3C,
    SCANCODE_F3  = 0x3D,
    SCANCODE_F4  = 0x3E,
    SCANCODE_F5  = 0x3F,
    SCANCODE_F6  = 0x40,
    SCANCODE_F7  = 0x41,
    SCANCODE_F8  = 0x42,
    SCANCODE_F9  = 0x43,
    SCANCODE_F10 = 0x44,
    SCANCODE_F11 = 0x57,
    SCANCODE_F12 = 0x58,

    // Punctuation 
    SCANCODE_MINUS        = 0x0C,
    SCANCODE_EQUALS       = 0x0D,
    SCANCODE_LEFTBRACKET  = 0x1A,
    SCANCODE_RIGHTBRACKET = 0x1B,
    SCANCODE_SEMICOLON    = 0x27,
    SCANCODE_APOSTROPHE   = 0x28,
    SCANCODE_BACKQUOTE    = 0x29,
    SCANCODE_BACKSLASH    = 0x2B,
    SCANCODE_COMMA        = 0x33,
    SCANCODE_PERIOD       = 0x34,
    SCANCODE_SLASH        = 0x35,

    // Keypad (non organized)
    SCANCODE_KP_MULTIPLY = 0x37,
    SCANCODE_KP_ASTERISK = 0x37, // Alias 
    SCANCODE_KP_7        = 0x47,
    SCANCODE_KP_8        = 0x48,
    SCANCODE_KP_9        = 0x49,
    SCANCODE_KP_MINUS    = 0x4A,
    SCANCODE_KP_4        = 0x4B,
    SCANCODE_KP_5        = 0x4C,
    SCANCODE_KP_6        = 0x4D,
    SCANCODE_KP_PLUS     = 0x4E,
    SCANCODE_KP_1        = 0x4F,
    SCANCODE_KP_2        = 0x50,
    SCANCODE_KP_3        = 0x51,
    SCANCODE_KP_0        = 0x52,
    SCANCODE_KP_DECIMAL  = 0x53,

    // Extended (E0-prefixed) keys
    SCANCODE_KP_ENTER     = 0xE01C,
    SCANCODE_RCTRL        = 0xE01D,
    SCANCODE_KP_DIVIDE    = 0xE035,
    SCANCODE_KP_SLASH     = 0xE035, // Alias 
    SCANCODE_PRINTSCREEN  = 0xE037, // Primary E0 37 scancode (often paired with E0 2A)
    SCANCODE_RALT         = 0xE038, // AltGr / Right Alt 
    SCANCODE_HOME         = 0xE047,
    SCANCODE_UP           = 0xE048,
    SCANCODE_PAGEUP       = 0xE049,
    SCANCODE_LEFT         = 0xE04B,
    SCANCODE_RIGHT        = 0xE04D,
    SCANCODE_END          = 0xE04F,
    SCANCODE_DOWN         = 0xE050,
    SCANCODE_PAGEDOWN     = 0xE051,
    SCANCODE_INSERT       = 0xE052,
    SCANCODE_DELETE       = 0xE053,
    SCANCODE_LWIN         = 0xE05B,
    SCANCODE_RWIN         = 0xE05C,
    SCANCODE_APPS         = 0xE05D,

    // ACPI & multimedia (E0-prefixed)
    SCANCODE_POWER        = 0xE05E,
    SCANCODE_SLEEP        = 0xE05F,
    SCANCODE_WAKE         = 0xE063,
    SCANCODE_PREV_TRACK   = 0xE010,
    SCANCODE_NEXT_TRACK   = 0xE019,
    SCANCODE_MUTE         = 0xE020,
    SCANCODE_CALC         = 0xE021,
    SCANCODE_PLAY_PAUSE   = 0xE022,
    SCANCODE_STOP         = 0xE024,
    SCANCODE_VOL_DOWN     = 0xE02E,
    SCANCODE_VOL_UP       = 0xE030,
    SCANCODE_WWW_HOME     = 0xE032,
    SCANCODE_MY_COMPUTER  = 0xE06B,
    SCANCODE_EMAIL        = 0xE06C,
    SCANCODE_MEDIA_SELECT = 0xE06D,

    // Multi-byte E1 sequence sentinel 
    SCANCODE_PAUSE        = 0xE11D
} KeyboardScancode;

typedef enum {
    MOUSE_LEFT,
    MOUSE_RIGHT,
    MOUSE_MIDDLE,
    MOUSE_X1,
    MOUSE_X2,
    MOUSE_BUTTON_COUNT
} MouseButton;

typedef struct {
    KeyboardScancode ks;
    b32 is_down;
    b32 was_down;
} KeyState; 

typedef struct {
    MouseButton btn;
    b32 is_down;
    b32 was_down;
} ButtonState; 

typedef struct {
    KeyState keys[256];
} KeyboardInput;

typedef struct {
    i32 x;
    i32 y;
    i32 dx;
    i32 dy;
    i32 wheel_delta;
    ButtonState buttons[MOUSE_BUTTON_COUNT];
} MouseInput;

typedef struct {
    KeyboardInput *keyboard;
    MouseInput *mouse;
} Input;

Input *input_create(Arena *arena);
void input_begin_frame(Input *input);
b32 input_key_down(KeyboardInput *input, KeyboardScancode ks);
b32 input_key_pressed(KeyboardInput *input, KeyboardScancode ks);
b32 input_key_released(KeyboardInput *input, KeyboardScancode ks);
b32 input_mouse_down(MouseInput *mouse, MouseButton btn);
b32 input_mouse_pressed(MouseInput *mouse, MouseButton btn);
b32 input_mouse_released(MouseInput *mouse, MouseButton btn);

#endif
