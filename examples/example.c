#include "base_arena.h"
#include "base_string.h"

int main(void)
{
	Arena *arena = arena_create(KB(100000));
    arena_debug_print_info(arena);
    
    // NOTE(Giovanni): Assert failure test...
    //arena_push(arena, GB(2));
    //
    
    // NOTE(Giovanni): Random ass test...
    //for(usize i = 0; i < 100000; ++i){
    //arena_push(arena, KB(1));
    //}
    //
    //arena_debug_print_info(arena);
    
    arena_destroy(arena);
    
}
