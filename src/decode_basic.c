/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Numbers, pointers, strings and buffers
*/

#include <inttypes.h>
#include <stdlib.h>
#include "constants.h"
#include "decoders.h"
#include "format.h"
#include "tracee.h"


void decode_hex(call_t *call, size_t index, buffer_t *out)
{
    format_hex(out, call->args[index]);
}

void decode_ptr(call_t *call, size_t index, buffer_t *out)
{
    format_pointer(out, call->args[index]);
}

void decode_int(call_t *call, size_t index, buffer_t *out)
{
    buffer_printf(out, "%d", (int)call->args[index]);
}

void decode_uint(call_t *call, size_t index, buffer_t *out)
{
    buffer_printf(out, "%u", (unsigned)call->args[index]);
}

void decode_long(call_t *call, size_t index, buffer_t *out)
{
    if (call->abi == ABI_I386)
        buffer_printf(out, "%" PRId32, (int32_t)call->args[index]);
    else
        buffer_printf(out, "%" PRId64, (int64_t)call->args[index]);
}

void decode_ulong(call_t *call, size_t index, buffer_t *out)
{
    buffer_printf(out, "%" PRIu64, call->args[index]);
}

void decode_octal(call_t *call, size_t index, buffer_t *out)
{
    format_octal(out, (uint32_t)call->args[index]);
}

void decode_dirfd(call_t *call, size_t index, buffer_t *out)
{
    format_dirfd(out, (int)call->args[index]);
}

void decode_skip(call_t *call, size_t index, buffer_t *out)
{
    (void)out;
    call->shown[index] = false;
}

/* Reads a structure, or prints its address when it is not readable. */
bool read_or_address(call_t *call, uint64_t address, void *destination,
    size_t length, buffer_t *out)
{
    if (address == 0) {
        buffer_append(out, "NULL");
        return false;
    }
    if (!tracee_read(call->pid, address, destination, length)) {
        format_pointer(out, address);
        return false;
    }
    return true;
}

/*
** A NUL terminated string, cut after limit bytes with "..." after the
** closing quote. One more byte is read to tell a string of exactly limit
** bytes from a longer one.
*/
void format_tracee_string(call_t *call, uint64_t address, size_t limit,
    buffer_t *out)
{
    char *text = NULL;
    size_t length = 0;
    cstring_status_t status;

    if (address == 0) {
        buffer_append(out, "NULL");
        return;
    }
    text = malloc(limit + 2);
    if (text == NULL) {
        format_pointer(out, address);
        return;
    }
    status = tracee_read_cstring(call->pid, address, text, limit + 2, &length);
    if (status == CSTRING_FAULT) {
        format_pointer(out, address);
    } else {
        quote_bytes(out, (const uint8_t *)text, length > limit ? limit : length,
            false);
        if (length > limit)
            buffer_append(out, "...");
    }
    free(text);
}

static void format_bytes(call_t *call, uint64_t address, uint64_t length,
    bool force_hex, buffer_t *out)
{
    uint8_t bytes[STRING_LIMIT];
    size_t shown = length > STRING_LIMIT ? STRING_LIMIT : (size_t)length;

    if (address == 0) {
        buffer_append(out, "NULL");
        return;
    }
    if (!tracee_read(call->pid, address, bytes, shown)) {
        format_pointer(out, address);
        return;
    }
    quote_bytes(out, bytes, shown, force_hex);
    if (length > STRING_LIMIT)
        buffer_append(out, "...");
}

void format_tracee_bytes(call_t *call, uint64_t address, uint64_t length,
    buffer_t *out)
{
    format_bytes(call, address, length, false, out);
}

void decode_path(call_t *call, size_t index, buffer_t *out)
{
    format_tracee_string(call, call->args[index], PATH_LIMIT - 1, out);
}

void decode_string(call_t *call, size_t index, buffer_t *out)
{
    format_tracee_string(call, call->args[index], STRING_LIMIT, out);
}

/* The length is the next argument: write(fd, buf, count). */
void decode_buf_in(call_t *call, size_t index, buffer_t *out)
{
    uint64_t length = index + 1 < SYSCALL_MAX_ARGS ? call->args[index + 1] : 0;

    format_tracee_bytes(call, call->args[index], length, out);
}

/* What the kernel wrote: as many bytes as the call returned. */
void decode_buf_out(call_t *call, size_t index, buffer_t *out)
{
    if (call_failed(call) || !call->returned)
        format_pointer(out, call->args[index]);
    else
        format_tracee_bytes(call, call->args[index], (uint64_t)call->result,
            out);
}

void decode_string_out(call_t *call, size_t index, buffer_t *out)
{
    decode_buf_out(call, index, out);
}

/* getcwd returns the length of the path including its terminating NUL. */
void decode_cwd_out(call_t *call, size_t index, buffer_t *out)
{
    if (call_failed(call) || !call->returned || call->result <= 0)
        format_pointer(out, call->args[index]);
    else
        format_tracee_string(call, call->args[index],
            (size_t)call->result - 1, out);
}

void decode_random_out(call_t *call, size_t index, buffer_t *out)
{
    if (call_failed(call) || !call->returned)
        format_pointer(out, call->args[index]);
    else
        format_bytes(call, call->args[index], (uint64_t)call->result, true,
            out);
}
