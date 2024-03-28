/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Builds calls on the test process itself, whose memory the decoders read
*/

#ifndef CALL_HELPERS_H_
    #define CALL_HELPERS_H_

    #include <stdint.h>
    #include <string.h>
    #include <unistd.h>
    #include "call.h"

static inline const char *run_call(call_t *call, buffer_t *line,
    const char *name, const uint64_t args[6], bool returned, long result)
{
    call_init(call);
    call_start(call, getpid(), ABI_X86_64, syscall_number(ABI_X86_64, name),
        args);
    decode_entry(call);
    call->returned = returned;
    call->result = result;
    decode_exit(call);
    buffer_clear(line);
    print_call(call, true, line);
    return buffer_text(line);
}

    #define PTR(p) ((uint64_t)(uintptr_t)(p))

#endif /* !CALL_HELPERS_H_ */
