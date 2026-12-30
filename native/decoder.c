#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "quirc.h"

#define EXPORT __attribute__((visibility("default")))
#define MAX_BYTES (32u * 1024 * 1024)
#define MAX_SIDE 8192
#define MAX_PIXELS 16000000u

/* Limit individual allocations too. A PNG can expand beyond its declared
 * dimensions. Allow room for 16-bit RGBA pixels and scanline filters. */
#define MAX_ALLOCATION (128u * 1024 * 1024)

static void *image_malloc(size_t size)
{
    return size <= MAX_ALLOCATION ? malloc(size) : NULL;
}

static void *image_realloc(void *ptr, size_t size)
{
    return size <= MAX_ALLOCATION ? realloc(ptr, size) : NULL;
}

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_THREAD_LOCALS
#define STBI_NO_FAILURE_STRINGS
#define STBI_MAX_DIMENSIONS MAX_SIDE
#define STBI_MALLOC image_malloc
#define STBI_REALLOC image_realloc
#define STBI_FREE free
#include "stb_image.h"

static int valid_size(uint32_t width, uint32_t height)
{
    return width && height && width <= MAX_SIDE && height <= MAX_SIDE
        && width * height <= MAX_PIXELS;
}

static size_t read_payload(struct quirc *q, uint8_t *out, size_t capacity)
{
    quirc_end(q);
    for (int i = 0; i < quirc_count(q); i++) {
        struct quirc_code code;
        struct quirc_data data;
        quirc_extract(q, i, &code);
        /* quirc_flip expects a grid that fits in cell_bitmap. */
        if (code.size < 21 || code.size > QUIRC_MAX_GRID_SIZE)
            continue;
        if (quirc_decode(&code, &data) != QUIRC_SUCCESS) {
            quirc_flip(&code);
            if (quirc_decode(&code, &data) != QUIRC_SUCCESS)
                continue;
        }
        size_t len = data.payload_len;
        if (len > capacity)
            return SIZE_MAX;
        memcpy(out, data.payload, len);
        return len;
    }
    return SIZE_MAX;
}

static size_t scan(const uint8_t *pixels, int width, int height, int channels,
                   uint8_t *out, size_t capacity)
{
    struct quirc *q = quirc_new();
    if (!q)
        return SIZE_MAX;
    if (quirc_resize(q, width, height) < 0) {
        quirc_destroy(q);
        return SIZE_MAX;
    }

    uint8_t *gray = quirc_begin(q, NULL, NULL);
    if (channels == 1) {
        memcpy(gray, pixels, width * height);
    } else {
        /* Composite grayscale and alpha onto a white background. */
        for (int i = 0; i < width * height; i++) {
            int value = pixels[2 * i], alpha = pixels[2 * i + 1];
            gray[i] = 255 - ((255 - value) * alpha + 127) / 255;
        }
    }
    size_t len = read_payload(q, out, capacity);
    quirc_destroy(q);
    return len;
}

EXPORT size_t qr_decode(const uint8_t *image, size_t len, uint8_t *out, size_t capacity)
{
    int width, height, components;
    if (!len || len > MAX_BYTES ||
        !stbi_info_from_memory(image, (int)len, &width, &height, &components) ||
        !valid_size(width, height))
        return SIZE_MAX;

    int channels = components == 2 || components == 4 ? STBI_grey_alpha : STBI_grey;
    uint8_t *pixels = stbi_load_from_memory(image, (int)len, &width, &height, NULL, channels);
    if (!pixels)
        return SIZE_MAX;
    size_t result = valid_size(width, height)
        ? scan(pixels, width, height, channels, out, capacity)
        : SIZE_MAX;
    stbi_image_free(pixels);
    return result;
}

static uint32_t read_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16)
        | ((uint32_t)p[2] << 8) | p[3];
}

EXPORT size_t qr_decode_gray(const uint8_t *dimensions, size_t size,
                             const uint8_t *pixels, size_t len,
                             uint8_t *out, size_t capacity)
{
    if (size != 8)
        return SIZE_MAX;
    uint32_t width = read_be32(dimensions), height = read_be32(dimensions + 4);
    if (!valid_size(width, height) || width * height != len)
        return SIZE_MAX;
    return scan(pixels, width, height, 1, out, capacity);
}
