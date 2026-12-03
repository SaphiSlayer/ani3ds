#ifndef ANI3DS_HTTP_RANGE_H
#define ANI3DS_HTTP_RANGE_H
#include <stdint.h>
#include <stddef.h>

static inline int range_decimal(const char **p, const char *end, int64_t *value)
{
    const char *s = *p;
    int64_t n = 0;
    if (s == end || *s < '0' || *s > '9') return 0;
    do {
        int d = *s++ - '0';
        if (n > (INT64_MAX - d) / 10) return 0;
        n = n * 10 + d;
    } while (s < end && *s >= '0' && *s <= '9');
    *p = s;
    *value = n;
    return 1;
}
static inline int range_space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

/* Value only, not the header name. Curl header callbacks are not NUL terminated.
 * A resumed byte stream must begin exactly where the demuxer requested. */
static inline int http_range_parse(const char *p, size_t len, int64_t expected, int64_t *total)
{
    const char *end = p + len;
    while (p < end && (*p == ' ' || *p == '\t')) p++;
    if (end - p < 6 || p[0] != 'b' || p[1] != 'y' || p[2] != 't' ||
        p[3] != 'e' || p[4] != 's' || p[5] != ' ') return 0;
    p += 6;
    int64_t first, last, size = -1;
    if (!range_decimal(&p, end, &first) || p == end || *p++ != '-' ||
        !range_decimal(&p, end, &last) || p == end || *p++ != '/') return 0;
    if (p < end && *p == '*') p++;
    else if (!range_decimal(&p, end, &size)) return 0;
    while (p < end && range_space(*p)) p++;
    if (p != end || first != expected || last < first || (size >= 0 && last >= size)) return 0;
    *total = size;
    return 1;
}
static inline int http_length_parse(const char *p, size_t len, int64_t *size)
{
    const char *end = p + len;
    while (p < end && (*p == ' ' || *p == '\t')) p++;
    if (!range_decimal(&p, end, size)) return 0;
    while (p < end && range_space(*p)) p++;
    return p == end;
}
#endif
