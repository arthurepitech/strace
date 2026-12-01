/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Helpers of the line printer shared with the decoders
*/

#ifndef PRINTER_H_
    #define PRINTER_H_

    #include <stddef.h>
    #include "buffer.h"
    #include "call.h"

size_t raw_argument_count(const call_t *call);
void format_fcntl_result(buffer_t *out, const call_t *call);

#endif /* !PRINTER_H_ */
