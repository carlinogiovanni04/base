#include "input.h"

#include <Windows.h>

Input *input_create(Arena *arena)
{
    Input *input = arena_push(arena, sizeof(Input));
    input->keyboard = arena_push(arena, sizeof(KeyboardInput));
    input->mouse = arena_push(arena, sizeof(MouseInput));

    for (i32 i = 0; i < 256; ++i) {
        input->keyboard->keys[i].vk = i;
        input->keyboard->keys[i].is_down = 0;
        input->keyboard->keys[i].was_down = 0;
    }

    static const i32 mouse_vks[MOUSE_BUTTON_COUNT] = {
        VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2
    };

    input->mouse->x = 0;
    input->mouse->y = 0;
    input->mouse->dx = 0;
    input->mouse->dy = 0;
    input->mouse->wheel_delta = 0;

    for (i32 i = 0; i < MOUSE_BUTTON_COUNT; ++i) {
        input->mouse->buttons[i].vk = mouse_vks[i];
        input->mouse->buttons[i].is_down = 0;
        input->mouse->buttons[i].was_down = 0;
    }

    return input;
}

void input_begin_frame(Input *input) {
    for (i32 i = 0; i < 256; ++i) {
        input->keyboard->keys[i].was_down = input->keyboard->keys[i].is_down;
    }
    for (i32 i = 0; i < MOUSE_BUTTON_COUNT; ++i) {
        input->mouse->buttons[i].was_down = input->mouse->buttons[i].is_down;
    }
    input->mouse->dx = 0;
    input->mouse->dy = 0;
    input->mouse->wheel_delta = 0;
}

b32 input_key_down(KeyboardInput *input, i32 vk) {
    return input->keys[vk].is_down;
}

b32 input_key_pressed(KeyboardInput *input, i32 vk) {
    return input->keys[vk].is_down && !input->keys[vk].was_down;
}

b32 input_key_released(KeyboardInput *input, i32 vk) {
    return !input->keys[vk].is_down && input->keys[vk].was_down;
}

b32 input_mouse_down(MouseInput *mouse, MouseButton btn) {
    return mouse->buttons[btn].is_down;
}

b32 input_mouse_pressed(MouseInput *mouse, MouseButton btn) {
    return mouse->buttons[btn].is_down && !mouse->buttons[btn].was_down;
}

b32 input_mouse_released(MouseInput *mouse, MouseButton btn) {
    return !mouse->buttons[btn].is_down && mouse->buttons[btn].was_down;
}