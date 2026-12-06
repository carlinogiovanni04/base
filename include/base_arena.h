#ifndef BASE_ARENA_H
#define BASE_ARENA_H

#include "base_types.h"
#include "base_platform.h"

#define ARENA_DEFAULT_ALIGN (2 * sizeof(void *)) 

typedef struct{
    u8 *memory;
    uptr position;
    uptr capacity; 
} Arena;

HEADER_IMPLEMENTATION Arena *arena_create(u64 size)
{
    ASSERT(size > 0 && size < (SIZE_MAX - sizeof(Arena)));
    
    usize total_size = sizeof(Arena) + size;
    
    Arena* arena = platform_memory_alloc(total_size);
    
    ASSERT(arena);
    
    arena->memory      = (u8 *)(arena + 1);
    arena->position    = 0;
    arena->capacity    = size;
    
    platform_memory_zero(arena->memory, size);
    
    return arena;
}

HEADER_IMPLEMENTATION void arena_destroy(Arena *arena)
{
    ASSERT(arena);
    arena->capacity = 0;
    arena->position = 0;
    platform_memory_free(arena);
}


HEADER_IMPLEMENTATION void *arena_push_aligned(Arena *arena, usize size, usize align)
{
    ASSERT(arena);
    ASSERT(size > 0);
    ASSERT(align > 0 && (align & (align - 1)) == 0);
    
    usize aligned_pos = ALIGN_UP_POW2(arena->position, align);
    ASSERT(aligned_pos + size <= arena->capacity);
    
    void *result = (u8 *)arena->memory + aligned_pos;
    arena->position = aligned_pos + size;
    
    return result;
}


HEADER_IMPLEMENTATION void *arena_push(Arena *arena, usize size)
{
    return arena_push_aligned(arena, size, ARENA_DEFAULT_ALIGN);
}

HEADER_IMPLEMENTATION void arena_pop(Arena *arena, usize size)
{
    ASSERT(arena);
    ASSERT(size <= arena->position);
    
    arena->position -= size;
}

HEADER_IMPLEMENTATION void arena_pop_to(Arena *arena, usize pos)
{
    ASSERT(arena);
    ASSERT(pos <= arena->position);
    
    arena->position = pos;
}

HEADER_IMPLEMENTATION void arena_clear(Arena *arena)
{
    ASSERT(arena);
    arena->position = 0;
}

HEADER_IMPLEMENTATION void arena_debug_print_info(Arena *arena)
{
    ASSERT(arena);
    ASSERT(arena->memory);
    
    PRINTF("--- Arena Info for arena %p ---\n", &arena);
    PRINTF("POSITION = %lld\n", arena->position);
    PRINTF("CAPACITY = %lld\n", arena->capacity);
    PRINTF("-------------------------------\n");
}

#define ARENA_PUSH_STRUCT(arena, T)       ((T *)arena_push_aligned((arena), sizeof(T), _Alignof(T)))
#define ARENA_PUSH_ARRAY(arena, T, count) ((T *)arena_push_aligned((arena), sizeof(T) * (count), _Alignof(T)))


typedef struct {
    Arena *arena;
    usize position;
} ArenaTemp;

HEADER_IMPLEMENTATION ArenaTemp arena_temp_begin(Arena *arena)
{
    ASSERT(arena);
    ArenaTemp temp = { arena, arena->position };
    return temp;
}

HEADER_IMPLEMENTATION void arena_temp_end(ArenaTemp temp)
{
    arena_pop_to(temp.arena, temp.position);
}

#endif //BASE_ARENA_H
