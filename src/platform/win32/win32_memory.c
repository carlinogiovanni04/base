#include "memory.h"

#include <Windows.h>

static MemoryBlock *allocation_list = NULL;

void *__internal_memory_alloc(usize size, const char* file, int line)
{
    ASSERT(size > 0);
    void *ptr = VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (ptr) {
        MemoryBlock *block = (MemoryBlock *)VirtualAlloc(NULL, sizeof(MemoryBlock), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (block) {
            block->ptr = ptr;
            block->size = size;
            block->file = file;
            block->line = line;
            block->next = allocation_list;
            allocation_list = block;
        } else {
            VirtualFree(ptr, 0, MEM_RELEASE);
            ASSERT(0); // Failed to allocate memory for tracking
        }
    }
    return ptr;
}

void memory_free(void *ptr)
{
    ASSERT(ptr);
    MemoryBlock *current = allocation_list;
    MemoryBlock *previous = NULL;
    while (current) {
        if (current->ptr == ptr) {
            if (previous) {
                previous->next = current->next;
            } else {
                allocation_list = current->next;
            }
            VirtualFree(current->ptr, 0, MEM_RELEASE);
            VirtualFree(current, 0, MEM_RELEASE);
            return;
        }
        previous = current;
        current = current->next;
    }
    THROW_EXCEPTION("Memory block not found");
}


void memory_zero(void *ptr, usize size)
{
    ASSERT(ptr || size == 0);
    if (size > 0) {
        ZeroMemory(ptr, size);
    }
}

void memory_dump()
{
    MemoryBlock *current = allocation_list;
    while (current) {
        printf("Allocated at %s:%d, size: %zu, ptr: %p\n", current->file, current->line, current->size, current->ptr);
        current = current->next;
    }
}
