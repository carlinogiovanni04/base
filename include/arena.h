#ifndef ARENA_H
#define ARENA_H

#include "types.h"
#include "memory.h"

#define ARENA_DEFAULT_ALIGN (2 * sizeof(void *)) 

typedef struct Arena{
    u8 *memory;
    uptr position;
    uptr capacity; 
} Arena;

typedef struct {
    Arena *arena;
    usize position;
} ArenaTemp;

Arena *arena_create(u64 size);
void arena_destroy(Arena *arena);
void *arena_push_aligned(Arena *arena, usize size, usize align);
void *arena_push(Arena *arena, usize size);
void arena_pop(Arena *arena, usize size);
void arena_pop_to(Arena *arena, usize pos);
void arena_clear(Arena *arena);
void arena_debug_print_info(Arena *arena);

#define ARENA_PUSH_STRUCT(arena, T)       ((T *)arena_push_aligned((arena), sizeof(T), _Alignof(T)))
#define ARENA_PUSH_ARRAY(arena, T, count) ((T *)arena_push_aligned((arena), sizeof(T) * (count), _Alignof(T)))

ArenaTemp arena_temp_begin(Arena *arena);
void arena_temp_end(ArenaTemp temp);

#endif //ARENA_H