#ifndef __khrplatform_h_
#define __khrplatform_h_

/*
** Minimal KHR platform header — provides the types needed by glad/OpenGL
** when glad was generated with --omit-khrplatform
*/

#include <stdint.h>

typedef int8_t             khronos_int8_t;
typedef uint8_t            khronos_uint8_t;
typedef int16_t            khronos_int16_t;
typedef uint16_t           khronos_uint16_t;
typedef int32_t            khronos_int32_t;
typedef uint32_t           khronos_uint32_t;
typedef int64_t            khronos_int64_t;
typedef uint64_t           khronos_uint64_t;
typedef float              khronos_float_t;

typedef intptr_t           khronos_intptr_t;
typedef uintptr_t          khronos_uintptr_t;
typedef intptr_t           khronos_ssize_t;
typedef uintptr_t          khronos_usize_t;

typedef khronos_uintptr_t  khronos_utime_nanoseconds_t;
typedef khronos_uint64_t   khronos_stime_nanoseconds_t;
typedef khronos_uint64_t   khronos_utime_microseconds_t;

#define KHRONOS_SUPPORT_INT64   1
#define KHRONOS_SUPPORT_FLOAT   1
#define KHRONOS_MAX_ENUM        0x7FFFFFFF

#endif /* __khrplatform_h_ */
