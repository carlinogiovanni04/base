#ifndef MEMORY_H
#define MEMORY_H

#include "types.h"

typedef struct MemoryBlock {
    void *ptr;                // Where the memory block starts
    usize size;               // How big the memory block is
    const char *file;         // Where the memory block was allocated from
    int line;                 // ==
    struct MemoryBlock *next; // Pointer to the next memory block in the list
} MemoryBlock;

void *__internal_memory_alloc(usize size, const char *file, int line);
#define memory_alloc(size) __internal_memory_alloc((size), __FILE__, __LINE__)

void memory_free(void *ptr);
void memory_dump();
void memory_zero(void *ptr, usize size);

#endif
