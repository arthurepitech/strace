/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Arguments that hold a named constant or a flag set (include/constants.h)
*/

#include "constants.h"
#include "decoders.h"
#include "format.h"

    #define O_CREAT_FLAG 0100
    #define O_TMPFILE_FLAG 020000000
    #define FUTEX_COMMAND_MASK 127
    #define FUTEX_WAIT 0
    #define FUTEX_WAIT_BITSET 9
    #define FUTEX_WAKE_BITSET 10

void decode_open_flags(call_t *call, size_t index, buffer_t *out)
{
    format_open_flags(out, (uint32_t)call->args[index]);
}

void decode_access_mode(call_t *call, size_t index, buffer_t *out)
{
    format_access_mode(out, (uint32_t)call->args[index]);
}

void decode_at_flags(call_t *call, size_t index, buffer_t *out)
{
    format_at_flags(out, (uint32_t)call->args[index]);
}

void decode_mmap_prot(call_t *call, size_t index, buffer_t *out)
{
    format_mmap_prot(out, (uint32_t)call->args[index]);
}

void decode_mmap_flags(call_t *call, size_t index, buffer_t *out)
{
    format_mmap_flags(out, (uint32_t)call->args[index]);
}

void decode_seek_whence(call_t *call, size_t index, buffer_t *out)
{
    format_seek_whence(out, (uint32_t)call->args[index]);
}

void decode_clockid(call_t *call, size_t index, buffer_t *out)
{
    format_clockid(out, (uint32_t)call->args[index]);
}

void decode_timer_flags(call_t *call, size_t index, buffer_t *out)
{
    format_timer_flags(out, (uint32_t)call->args[index]);
}

void decode_rlimit_resource(call_t *call, size_t index, buffer_t *out)
{
    format_rlimit_resource(out, (uint32_t)call->args[index]);
}

void decode_arch_prctl_code(call_t *call, size_t index, buffer_t *out)
{
    format_arch_prctl_code(out, (uint32_t)call->args[index]);
}

void decode_random_flags(call_t *call, size_t index, buffer_t *out)
{
    format_random_flags(out, (uint32_t)call->args[index]);
}

void decode_wait_options(call_t *call, size_t index, buffer_t *out)
{
    format_wait_options(out, (uint32_t)call->args[index]);
}

void decode_socket_family(call_t *call, size_t index, buffer_t *out)
{
    format_socket_family(out, (uint32_t)call->args[index]);
}

void decode_socket_type(call_t *call, size_t index, buffer_t *out)
{
    format_socket_type(out, (uint32_t)call->args[index]);
}

void decode_madvise_advice(call_t *call, size_t index, buffer_t *out)
{
    format_madvise_advice(out, (uint32_t)call->args[index]);
}

void decode_mremap_flags(call_t *call, size_t index, buffer_t *out)
{
    format_mremap_flags(out, (uint32_t)call->args[index]);
}

void decode_pipe_flags(call_t *call, size_t index, buffer_t *out)
{
    format_pipe_flags(out, (uint32_t)call->args[index]);
}

void decode_statx_mask(call_t *call, size_t index, buffer_t *out)
{
    format_statx_mask(out, (uint32_t)call->args[index]);
}

void decode_statx_flags(call_t *call, size_t index, buffer_t *out)
{
    format_statx_flags(out, (uint32_t)call->args[index]);
}

void decode_fadvise_advice(call_t *call, size_t index, buffer_t *out)
{
    format_fadvise_advice(out, (uint32_t)call->args[index]);
}

void decode_sigmask_how(call_t *call, size_t index, buffer_t *out)
{
    format_sigmask_how(out, (uint32_t)call->args[index]);
}

/* The mode only matters, and is only shown, when a file can be created. */
void decode_open_mode(call_t *call, size_t index, buffer_t *out)
{
    uint64_t flags = index > 0 ? call->args[index - 1] : 0;

    if (flags & (O_CREAT_FLAG | O_TMPFILE_FLAG))
        format_octal(out, (uint32_t)call->args[index]);
    else
        call->shown[index] = false;
}

/*
** futex(uaddr, op, val, ...): the arguments after the value depend on the
** operation; the common ones are shown, like strace does.
*/
void decode_futex_op(call_t *call, size_t index, buffer_t *out)
{
    uint32_t op = (uint32_t)call->args[index];
    uint32_t command = op & FUTEX_COMMAND_MASK;

    format_futex_command(out, op);
    buffer_printf(out, ", %d", (int)call->args[index + 1]);
    if (command == FUTEX_WAIT || command == FUTEX_WAIT_BITSET) {
        buffer_append(out, ", ");
        format_pointer(out, call->args[index + 2]);
    }
    if (command == FUTEX_WAIT_BITSET || command == FUTEX_WAKE_BITSET)
        buffer_printf(out, ", %#x", (unsigned)call->args[index + 4]);
}
