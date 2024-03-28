/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Formatting helpers shared by the decoders, in the style of strace
*/

#ifndef FORMAT_H_
    #define FORMAT_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>
    #include "buffer.h"

/* strace's default -s: strings and buffers are cut after 32 bytes. */
    #define STRING_LIMIT 32
    #define PATH_LIMIT 4096

typedef void (*signal_printer_t)(buffer_t *out, int number);

/* quote.c */
void quote_bytes(buffer_t *out, const uint8_t *bytes, size_t size,
    bool force_hex);

/* format.c */
void format_pointer(buffer_t *out, uint64_t address);
void format_hex(buffer_t *out, uint64_t value);
void format_octal(buffer_t *out, uint64_t mode);

/* signals.c */
const char *signal_name(int number);
void format_signal_name(buffer_t *out, int number);
void format_signal_set(buffer_t *out, const uint8_t *mask, size_t bytes,
    signal_printer_t print);

/* errnos.c */
const char *errno_name(int number);
const char *errno_message(int number);

#endif /* !FORMAT_H_ */
