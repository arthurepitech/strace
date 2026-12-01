/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Quoted strings: printable ASCII as is, C escapes, octal for other bytes
*/

#include "format.h"

static void append_octal(buffer_t *out, uint8_t byte, bool three_digits)
{
    buffer_append_char(out, '\\');
    if (three_digits || byte >> 6)
        buffer_append_char(out, (char)('0' + (byte >> 6)));
    if (three_digits || byte >> 3)
        buffer_append_char(out, (char)('0' + ((byte >> 3) & 7)));
    buffer_append_char(out, (char)('0' + (byte & 7)));
}

static const char *escape_of(uint8_t byte)
{
    switch (byte) {
    case '"':
        return "\\\"";
    case '\\':
        return "\\\\";
    case '\f':
        return "\\f";
    case '\n':
        return "\\n";
    case '\r':
        return "\\r";
    case '\t':
        return "\\t";
    case '\v':
        return "\\v";
    default:
        return NULL;
    }
}

/*
** An octal escape takes three digits when the next byte is an octal digit,
** so that "\0" followed by "1" is not read back as "\01".
*/
static void append_byte(buffer_t *out, const uint8_t *bytes, size_t size,
    size_t index)
{
    uint8_t byte = bytes[index];
    const char *escape = escape_of(byte);
    bool next_is_digit = index + 1 < size && bytes[index + 1] >= '0'
        && bytes[index + 1] <= '7';

    if (escape != NULL)
        buffer_append(out, escape);
    else if (byte >= ' ' && byte < 0x7f)
        buffer_append_char(out, (char)byte);
    else
        append_octal(out, byte, next_is_digit);
}

void quote_bytes(buffer_t *out, const uint8_t *bytes, size_t size,
    bool force_hex)
{
    static const char digits[] = "0123456789abcdef";

    buffer_append_char(out, '"');
    for (size_t i = 0; i < size; i++) {
        if (force_hex) {
            buffer_append(out, "\\x");
            buffer_append_char(out, digits[bytes[i] >> 4]);
            buffer_append_char(out, digits[bytes[i] & 15]);
        } else {
            append_byte(out, bytes, size, i);
        }
    }
    buffer_append_char(out, '"');
}
