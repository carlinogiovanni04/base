#ifndef STRING8_H
#define STRING8_H

#include "types.h"
#include "arena.h"

typedef struct {
    u8 *data;
    u64 length;
} String8;

#define STR8_LIT(s) ((String8){ .data = (u8 *)(s), .length = sizeof(s) - 1 })
#define STR8_FMT(s) (int)(s).length, (char *)(s).data

String8 string8_create(const char *c_string);
String8 string8_slice(String8 s, u64 start, u64 end);
String8 string8_copy(Arena *arena, String8 s);
b32 string8_equals(String8 a, String8 b);

#endif // STRING8_H