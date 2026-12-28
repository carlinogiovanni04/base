#ifndef MEMORY_H
#define MEMORY_H

#include "types.h"

void *memory_alloc(usize size);
void memory_free(void *ptr);
void memory_zero(void *ptr, usize size);

#endif