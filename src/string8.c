#include "string8.h"

u64 c_string_length(const char *c_string)
{
    ASSERT(c_string);
    u64 i = 0;
    while (c_string[i] != '\0') ++i;
    return i;
}

String8 string8_create(const char *c_string)
{
    ASSERT(c_string);
    return (String8){
        .data   = (u8 *)c_string,
        .length = c_string_length(c_string)
    };
}

String8 string8_slice(String8 s, u64 start, u64 end)
{
    ASSERT(start <= end && end <= s.length);
    return (String8){
        .data   = s.data + start,
        .length = end - start
    };
}

b32 string8_equals(String8 a, String8 b)
{
    if (a.length != b.length) return false;
    for (u64 i = 0; i < a.length; ++i) 
    {
        if (a.data[i] != b.data[i]) return false;
    }
    return true;
}

String8 string8_copy(Arena *arena, String8 s)
{
    ASSERT(arena);
    if (s.length == 0) return (String8){0};
    u8 *buf = ARENA_PUSH_ARRAY(arena, u8, s.length);
    for (u64 i = 0; i < s.length; ++i) {
        buf[i] = s.data[i];
    }
    return (String8){ .data = buf, .length = s.length };
}