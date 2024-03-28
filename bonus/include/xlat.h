/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Tables of names for the constants and flags (bonus: handle the flags)
*/

#ifndef XLAT_H_
    #define XLAT_H_

    #include <stdint.h>
    #include "buffer.h"

typedef struct xlat_s {
    uint64_t value;
    const char *name;
} xlat_t;

    #define XLAT_END {0, NULL}

const char *xlat_name(const xlat_t *table, uint64_t value);
void format_enum(buffer_t *out, const xlat_t *table, uint64_t value,
    const char *unknown);
void format_flags(buffer_t *out, const xlat_t *table, uint64_t value,
    const char *unknown);

#endif /* !XLAT_H_ */
