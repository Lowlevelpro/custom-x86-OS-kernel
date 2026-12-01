#ifndef KERNEL_H
#define KERNEL_H

/* We have no libc, so we define our own fixed-width integer types instead
   of relying on <stdint.h> (which technically we could still use since
   it's freestanding-safe, but this keeps the whole build self-contained
   and is common in from-scratch kernels). */
typedef unsigned char      uint8_t;
typedef unsigned short      uint16_t;
typedef unsigned int       uint32_t;
typedef unsigned long long uint64_t;

typedef signed char        int8_t;
typedef signed short       int16_t;
typedef signed int         int32_t;
typedef signed long long   int64_t;

typedef uint32_t size_t;

#define NULL ((void*)0)

#endif
