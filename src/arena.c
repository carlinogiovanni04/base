#include "arena.h"
#include "memory.h"

Arena *arena_create(u64 size)
{
    ASSERT(size > 0 && size < (SIZE_MAX - sizeof(Arena)));
    
    usize total_size = sizeof(Arena) + size;
    
    Arena* arena = memory_alloc(total_size);
    
    ASSERT(arena);
    
    arena->memory      = (u8 *)(arena + 1);
    arena->position    = 0;
    arena->capacity    = size;
    
    memory_zero(arena->memory, size);
    
    return arena;
}

void arena_destroy(Arena *arena)
{
    ASSERT(arena);
    arena->capacity = 0;
    arena->position = 0;
    memory_free(arena);
}


void *arena_push_aligned(Arena *arena, usize size, usize align)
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


void *arena_push(Arena *arena, usize size)
{
    return arena_push_aligned(arena, size, ARENA_DEFAULT_ALIGN);
}

void arena_pop(Arena *arena, usize size)
{
    ASSERT(arena);
    ASSERT(size <= arena->position);
    
    arena->position -= size;
}

void arena_pop_to(Arena *arena, usize pos)
{
    ASSERT(arena);
    ASSERT(pos <= arena->position);
    
    arena->position = pos;
}

void arena_clear(Arena *arena)
{
    ASSERT(arena);
    arena->position = 0;
}

void arena_debug_print_info(Arena *arena)
{
    ASSERT(arena);
    ASSERT(arena->memory);
    
    PRINTF("--- Arena Info for arena %p ---\n", &arena);
    PRINTF("POSITION = %lu\n", arena->position);
    PRINTF("CAPACITY = %lu\n", arena->capacity);
    PRINTF("-------------------------------\n");
}

ArenaTemp arena_temp_begin(Arena *arena)
{
    ASSERT(arena);
    ArenaTemp temp = { arena, arena->position };
    return temp;
}

void arena_temp_end(ArenaTemp temp)
{
    arena_pop_to(temp.arena, temp.position);
}