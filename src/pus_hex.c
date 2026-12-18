#include <ctype.h>
#include <string.h>

#include "pus.h"

static int hex_value(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int is_space(char c)
{
    return isspace((unsigned char)c);
}

int pus_line_is_blank(const char *line)
{
    for (; *line; line++) {
        if (!is_space(*line)) return 0;
    }
    return 1;
}

/* Upper-case hex, space separated, NUL terminated. Returns string length or 0. */
size_t pus_bytes_to_hex(const uint8_t *data, size_t len, char *out, size_t cap)
{
    static const char digits[] = "0123456789ABCDEF";

    if (len == 0 || cap < len * 3) return 0;
    for (size_t i = 0; i < len; i++) {
        out[i * 3] = digits[data[i] >> 4];
        out[i * 3 + 1] = digits[data[i] & 0x0F];
        out[i * 3 + 2] = ' ';
    }
    out[len * 3 - 1] = '\0';
    return len * 3 - 1;
}

/*
 * Parses whitespace separated hex tokens (even number of digits each).
 * Returns 0 on success, -1 on non-hex, odd-digit input or overflow of `cap`.
 */
int pus_hex_parse(const char *line, uint8_t *out, size_t cap, size_t *out_len)
{
    size_t n = 0;
    const char *p = line;

    while (*p) {
        if (is_space(*p)) { p++; continue; }

        const char *start = p;
        while (*p && !is_space(*p)) {
            if (hex_value(*p) < 0) return -1;
            p++;
        }
        size_t digits = (size_t)(p - start);
        if (digits % 2 != 0) return -1;
        if (n + digits / 2 > cap) return -1;

        for (const char *q = start; q < p; q += 2) {
            out[n++] = (uint8_t)((hex_value(q[0]) << 4) | hex_value(q[1]));
        }
    }
    *out_len = n;
    return 0;
}
