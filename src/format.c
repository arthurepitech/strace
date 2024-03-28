/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Numbers in the notations strace uses: hexadecimal, pointers, octal modes
*/

#include <inttypes.h>
#include "format.h"

void format_hex(buffer_t *out, uint64_t value)
{
    if (value == 0)
        buffer_append_char(out, '0');
    else
        buffer_printf(out, "%#" PRIx64, value);
}

void format_pointer(buffer_t *out, uint64_t address)
{
    if (address == 0)
        buffer_append(out, "NULL");
    else
        buffer_printf(out, "%#" PRIx64, address);
}

/* Modes are octal with a leading 0, and 000 for zero. */
void format_octal(buffer_t *out, uint64_t mode)
{
    buffer_printf(out, "%#03" PRIo64, mode);
}
