/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Terminal settings (struct termios), abbreviated like strace without -v
*/

#include "constants.h"
#include "decoders.h"

void format_termios(call_t *call, uint64_t address, buffer_t *out)
{
    uint32_t flags[4];

    if (!read_or_address(call, address, flags, sizeof(flags), out))
        return;
    buffer_append_char(out, '{');
    format_termios_flags(out, flags);
    buffer_append(out, ", ...}");
}
