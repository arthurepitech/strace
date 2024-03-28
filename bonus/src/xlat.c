/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Names of constants and flag sets, printed like strace does
*/

#include <inttypes.h>
#include "format.h"
#include "xlat.h"

const char *xlat_name(const xlat_t *table, uint64_t value)
{
    for (size_t i = 0; table[i].name != NULL; i++) {
        if (table[i].value == value)
            return table[i].name;
    }
    return NULL;
}

void format_enum(buffer_t *out, const xlat_t *table, uint64_t value,
    const char *unknown)
{
    const char *name = xlat_name(table, value);

    if (name != NULL) {
        buffer_append(out, name);
        return;
    }
    format_hex(out, value);
    buffer_printf(out, " /* %s */", unknown);
}

/*
** Known flags joined with |, then the unknown bits in hexadecimal.
** A table entry of value 0 names the empty set (O_RDONLY, PROT_NONE).
*/
void format_flags(buffer_t *out, const xlat_t *table, uint64_t value,
    const char *unknown)
{
    size_t start = out->length;
    uint64_t left = value;

    for (size_t i = 0; table[i].name != NULL; i++) {
        if (table[i].value != 0 && (left & table[i].value) == table[i].value) {
            buffer_printf(out, "%s%s", out->length > start ? "|" : "",
                table[i].name);
            left &= ~table[i].value;
        }
    }
    if (left != 0 && out->length > start) {
        buffer_printf(out, "|%#" PRIx64, left);
    } else if (left != 0) {
        buffer_printf(out, "%#" PRIx64 " /* %s */", left, unknown);
    } else if (out->length == start) {
        buffer_append(out, value == 0 && xlat_name(table, 0) != NULL
            ? xlat_name(table, 0) : "0");
    }
}
