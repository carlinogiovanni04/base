#ifndef MEMORY_H
#define MEMORY_H

#include "types.h"

typedef struct MemoryBlock {
    void *ptr;
    usize size;
    const char *file;
    int line;
    struct MemoryBlock *next;
} MemoryBlock;

void *memory_alloc(usize size);
void memory_free(void *ptr);
void memory_zero(void *ptr, usize size);
void memory_dump();

#endif
