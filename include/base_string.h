#ifndef BASE_STRING_H
#define BASE_STRING_H

#include "base_types.h"
#include "base_arena.h"

typedef struct {
    u8 *data;
    u64 length;
} String;

#define STR_LIT(s) ((String){ .data = (u8 *)(s), .length = sizeof(s) - 1 })
#define STR_FMT(s) (int)(s).length, (char *)(s).data

HEADER_IMPLEMENTATION u64 c_string_length(const char *c_string)
{
    ASSERT(c_string);
    u64 i = 0;
    while (c_string[i] != '\0') ++i;
    return i;
}

HEADER_IMPLEMENTATION String string_create(const char *c_string)
{
    ASSERT(c_string);
    return (String){
        .data   = (u8 *)c_string,
        .length = c_string_length(c_string)
    };
}

HEADER_IMPLEMENTATION String string_slice(String s, u64 start, u64 end)
{
    ASSERT(start <= end && end <= s.length);
    return (String){
        .data   = s.data + start,
        .length = end - start
    };
}

HEADER_IMPLEMENTATION b32 string_equals(String a, String b)
{
    if (a.length != b.length) return false;
    for (u64 i = 0; i < a.length; ++i) {
        if (a.data[i] != b.data[i]) return false;
    }
    return true;
}

HEADER_IMPLEMENTATION String string_copy(Arena *arena, String s)
{
    ASSERT(arena);
    if (s.length == 0) return (String){0};
    u8 *buf = ARENA_PUSH_ARRAY(arena, u8, s.length);
    for (u64 i = 0; i < s.length; ++i) {
        buf[i] = s.data[i];
    }
    return (String){ .data = buf, .length = s.length };
}

#endif // BASE_STRING_H
