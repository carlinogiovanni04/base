#ifndef INPUT_H
#define INPUT_H

#include "types.h"
#include "arena.h"

typedef struct {
    i32 vk;
    b32 is_down;
    b32 was_down;
} InputKey; 

typedef struct{
    InputKey keys[256];
} Input;

HEADER_IMPLEMENTATION Input *input_create(Arena *arena)
{
    Input *input = arena_push(arena, sizeof(Input));
    for (i32 i = 0; i < 256; ++i) {
        input->keys[i].vk = i;
        input->keys[i].is_down = 0;
        input->keys[i].was_down = 0;
    }
    return input;
}

HEADER_IMPLEMENTATION b32 input_key_down(Input *input, i32 vk) {
    return input->keys[vk].is_down;
}

HEADER_IMPLEMENTATION b32 input_key_pressed(Input *input, i32 vk) {
    return input->keys[vk].is_down && !input->keys[vk].was_down;
}

HEADER_IMPLEMENTATION b32 input_key_released(Input *input, i32 vk) {
    return !input->keys[vk].is_down && input->keys[vk].was_down;
}


#endif