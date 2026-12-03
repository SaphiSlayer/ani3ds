#ifndef ANI3DS_AVCC_H
#define ANI3DS_AVCC_H
#include <stddef.h>
#include <stdint.h>

/* Parse a single length-prefixed NAL without signed overflow or reading
 * beyond the caller's buffer. 1 = unit, 0 = exact end, -1 = malformed. */
static inline int avcc_next_nal(const uint8_t *data, size_t size, size_t *off,
                                unsigned width, const uint8_t **nal, size_t *len)
{
    if (!data || width < 1 || width > 4 || *off > size) return -1;
    if (*off == size) return 0;
    if (size - *off < width) return -1;
    size_t pos = *off;
    uint32_t n = 0;
    for (unsigned i = 0; i < width; i++) n = (n << 8) | data[pos++];
    if (!n || n > size - pos || (data[pos] & 0x80) || !(data[pos] & 31)) return -1;
    *nal = data + pos;
    *len = n;
    *off = pos + n;
    return 1;
}

/* Validate all declared SPS/PPS records before sending even the first one.
 * High-profile optional extension fields may follow the PPS list. */
static inline int avcc_config_valid(const uint8_t *data, size_t size)
{
    if (!data || size < 7 || data[0] != 1) return 0;
    unsigned count = data[5] & 31;
    size_t off = 6, len;
    const uint8_t *nal;
    for (unsigned group = 0; group < 2; group++) {
        if (group) {
            if (off >= size) return 0;
            count = data[off++];
        }
        for (unsigned i = 0; i < count; i++) {
            if (avcc_next_nal(data, size, &off, 2, &nal, &len) != 1 ||
                (nal[0] & 31) != (group ? 8 : 7)) return 0;
        }
    }
    return 1;
}
#endif
