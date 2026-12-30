#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef int8_t  i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef float  f32;
typedef double f64;

typedef i32   b32;

typedef size_t usize;

typedef uintptr_t uptr;

#ifndef true
#define true  1
#define false 0
#endif

#define HEADER_IMPLEMENTATION static inline
#define ALIGN_UP_POW2(val, align) (((val) + ((usize)(align) - 1)) & ~((usize)(align) - 1))
#define ARRAY_COUNT(arr) (sizeof(arr) / sizeof((arr)[0]))
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define CLAMP(val, lo, hi) MIN(MAX((val), (lo)), (hi))

#define KB(n) ((u64)(n) << 10)
#define MB(n) ((u64)(n) << 20)
#define GB(n) ((u64)(n) << 30)

// NOTE(Giovanni):
// These are temporary macros, they are necessary due to the lack of a good
// and safe printf system in C, instead of renaming every printf/fprintf call to
// my_printf/my_fprintf when I implement it, I will just create a macro and use it.
// the macro just calls the C's stdlib versions  for now...
#define PRINTF  printf
#define FPRINTF fprintf
#define FFLUSH  fflush

#ifdef DEBUG
#define DEBUG_BREAK() __debugbreak()
#define ASSERT(expr) \
do { \
    if (!(expr)) { \
        FPRINTF(stderr, "Assertion failed: (%s), function %s, file %s, line %d.\n", \
#expr, __func__, __FILE__, __LINE__); \
        FFLUSH(stderr); \
        DEBUG_BREAK(); \
        abort(); \
    } \
} while (0)
#else
#define DEBUG_BREAK() ((void)0)
#define ASSERT(expr) ((void)sizeof(expr))
#endif

#ifdef _WIN32
#include <Windows.h>
#define THROW_EXCEPTION(msg)\
    do {                                                                \
    MessageBox(NULL, (msg), "Fatal Error", MB_OK | MB_ICONERROR);       \
    DEBUG_BREAK();                                                      \
    PostQuitMessage(0xFF);                                              \
    }while(0)
#else
#include <unistd.h>
#define THROW_EXCEPTION(msg) perror(msg)
#endif


#endif
