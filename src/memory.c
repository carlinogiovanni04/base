#include "memory.h"
#include <Windows.h>

void *memory_alloc(usize size)
{
    ASSERT(size > 0);
    return VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
}

void memory_free(void *ptr)
{
    ASSERT(ptr);
    BOOL result = VirtualFree(ptr, 0, MEM_RELEASE);
    ASSERT(result != 0);
    (void)result;
}

void memory_zero(void *ptr, usize size)
{
    ASSERT(ptr || size == 0);
    if (size > 0) {
        ZeroMemory(ptr, size);
    }
}