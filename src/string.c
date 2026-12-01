/* string.c -- hand-rolled replacements for the handful of libc string
 * functions we need. We can't link against glibc here: it assumes an OS
 * underneath it (syscalls, a heap, etc.) that doesn't exist yet -- we
 * *are* the thing that would provide those someday. */
#include "string.h"

size_t k_strlen(const char *s) {
    size_t len = 0;
    while (s[len] != '\0') len++;
    return len;
}

int k_strcmp(const char *a, const char *b) {
    while (*a && (*a == *b)) { a++; b++; }
    return (unsigned char)*a - (unsigned char)*b;
}

int k_strncmp(const char *a, const char *b, size_t n) {
    while (n && *a && (*a == *b)) { a++; b++; n--; }
    if (n == 0) return 0;
    return (unsigned char)*a - (unsigned char)*b;
}

void *k_memset(void *dst, int val, size_t n) {
    unsigned char *d = (unsigned char*)dst;
    for (size_t i = 0; i < n; i++) d[i] = (unsigned char)val;
    return dst;
}

void *k_memcpy(void *dst, const void *src, size_t n) {
    unsigned char *d = (unsigned char*)dst;
    const unsigned char *s = (const unsigned char*)src;
    for (size_t i = 0; i < n; i++) d[i] = s[i];
    return dst;
}
