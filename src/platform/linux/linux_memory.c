#include "memory.h"
#include <stdlib.h>

void *memory_alloc(usize size) {
    ASSERT(size > 0);
    return malloc(size);
}

void memory_free(void *ptr) {
    ASSERT(ptr);
    free(ptr);
}

void memory_zero(void *ptr, usize size) {
    ASSERT(ptr || size == 0);
    if (size > 0) {
        memset(ptr, 0, size);
    }
}
