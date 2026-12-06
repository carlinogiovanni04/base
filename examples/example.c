#include "base_arena.h"
#include "base_string.h"

int main(void)
{
	Arena *arena = arena_create(1024 * 1024 * 10);
    arena_destroy(arena);
}
