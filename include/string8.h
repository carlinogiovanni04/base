#ifndef string8_H
#define string8_H

#include "types.h"
#include "arena.h"

typedef struct {
    u8 *data;
    u64 length;
} String8;

#define STR_LIT(s) ((String8){ .data = (u8 *)(s), .length = sizeof(s) - 1 })
#define STR_FMT(s) (int)(s).length, (char *)(s).data

HEADER_IMPLEMENTATION u64 c_string_length(const char *c_string)
{
    ASSERT(c_string);
    u64 i = 0;
    while (c_string[i] != '\0') ++i;
    return i;
}

HEADER_IMPLEMENTATION String8 string8_create(const char *c_string)
{
    ASSERT(c_string);
    return (String8){
        .data   = (u8 *)c_string,
        .length = c_string_length(c_string)
    };
}

HEADER_IMPLEMENTATION String8 string8_slice(String8 s, u64 start, u64 end)
{
    ASSERT(start <= end && end <= s.length);
    return (String8){
        .data   = s.data + start,
        .length = end - start
    };
}

HEADER_IMPLEMENTATION b32 string8_equals(String8 a, String8 b)
{
    if (a.length != b.length) return false;
    for (u64 i = 0; i < a.length; ++i) 
    {
        if (a.data[i] != b.data[i]) return false;
    }
    return true;
}

HEADER_IMPLEMENTATION String8 string8_copy(Arena *arena, String8 s)
{
    ASSERT(arena);
    if (s.length == 0) return (String8){0};
    u8 *buf = ARENA_PUSH_ARRAY(arena, u8, s.length);
    for (u64 i = 0; i < s.length; ++i) {
        buf[i] = s.data[i];
    }
    return (String8){ .data = buf, .length = s.length };
}

#endif // string8_H
