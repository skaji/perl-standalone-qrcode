// Keep the images independent of the host's versioned libc symbols.
#include <stddef.h>
#include <stdint.h>

void *memcpy(void *dst, const void *src, size_t len)
{
    unsigned char *d = dst;
    const unsigned char *s = src;
    while (len--)
        *d++ = *s++;
    return dst;
}

void *memmove(void *dst, const void *src, size_t len)
{
    unsigned char *d = dst;
    const unsigned char *s = src;
    if ((uintptr_t)d <= (uintptr_t)s)
        return memcpy(dst, src, len);
    while (len) {
        len--;
        d[len] = s[len];
    }
    return dst;
}

void *memset(void *dst, int value, size_t len)
{
    unsigned char *d = dst;
    while (len--)
        *d++ = (unsigned char)value;
    return dst;
}

void bzero(void *dst, size_t len)
{
    memset(dst, 0, len);
}
