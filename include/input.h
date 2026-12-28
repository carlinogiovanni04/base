#ifndef INPUT_H
#define INPUT_H

#include "types.h"
#include "arena.h"

typedef struct {
    i32 vk;
    b32 is_down;
    b32 was_down;
} KeyState; 

typedef struct {
    i32 vk;
    b32 is_down;
    b32 was_down;
} ButtonState; 

typedef struct {
    KeyState keys[256];
} KeyboardInput;

typedef enum {
    MOUSE_LEFT,
    MOUSE_RIGHT,
    MOUSE_MIDDLE,
    MOUSE_X1,
    MOUSE_X2,
    MOUSE_BUTTON_COUNT
} MouseButton;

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
b32 input_key_down(KeyboardInput *input, i32 vk);
b32 input_key_pressed(KeyboardInput *input, i32 vk);
b32 input_key_released(KeyboardInput *input, i32 vk);
b32 input_mouse_down(MouseInput *mouse, MouseButton btn);
b32 input_mouse_pressed(MouseInput *mouse, MouseButton btn);
b32 input_mouse_released(MouseInput *mouse, MouseButton btn);

#endif