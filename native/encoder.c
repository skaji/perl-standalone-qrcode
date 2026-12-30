#include <string.h>
#include "qrcodegen.h"

// Keep the native result independent of the requested rendering scale.
__attribute__((visibility("default")))
size_t qr_encode(const unsigned char *level, size_t level_len,
                 const unsigned char *data, size_t len,
                 unsigned char *out, size_t capacity)
{
    unsigned char tmp[qrcodegen_BUFFER_LEN_MAX];
    if (level_len != 1 || level[0] > qrcodegen_Ecc_HIGH ||
        len > sizeof tmp || capacity < sizeof tmp)
        return SIZE_MAX;

    memcpy(tmp, data, len);
    if (!qrcodegen_encodeBinary(tmp, len, out, (enum qrcodegen_Ecc)level[0],
            qrcodegen_VERSION_MIN, qrcodegen_VERSION_MAX, qrcodegen_Mask_AUTO, false))
        return SIZE_MAX;

    size_t size = qrcodegen_getSize(out);
    return 1 + (size * size + 7) / 8;
}
