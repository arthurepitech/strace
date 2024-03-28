/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Structures the kernel reads or fills, abbreviated like strace without -v
*/

#include <inttypes.h>
#include <string.h>
#include "constants.h"
#include "decoders.h"
#include "format.h"
#include "kernel_types.h"
#include "tracee.h"

    #define IOVEC_LIMIT 16
    #define POLLFD_LIMIT 16

bool output_unavailable(call_t *call, size_t index, buffer_t *out)
{
    if (call_failed(call) || !call->returned) {
        format_pointer(out, call->args[index]);
        return true;
    }
    return false;
}

void format_stat_fields(buffer_t *out, uint32_t mode, uint64_t rdev,
    int64_t size)
{
    buffer_append(out, "{st_mode=");
    format_file_mode(out, mode);
    if ((mode & 0170000) == 020000 || (mode & 0170000) == 060000) {
        buffer_append(out, ", st_rdev=");
        format_dev(out, rdev);
    } else {
        buffer_printf(out, ", st_size=%" PRId64, size);
    }
    buffer_append(out, ", ...}");
}

void decode_stat_out(call_t *call, size_t index, buffer_t *out)
{
    kernel_stat_t st;

    if (output_unavailable(call, index, out)
        || !read_or_address(call, call->args[index], &st, sizeof(st), out))
        return;
    format_stat_fields(out, st.mode, st.rdev, st.size);
}

void decode_statx_out(call_t *call, size_t index, buffer_t *out)
{
    kernel_statx_t st;

    if (output_unavailable(call, index, out)
        || !read_or_address(call, call->args[index], &st, sizeof(st), out))
        return;
    buffer_append(out, "{stx_mask=");
    format_statx_mask(out, st.mask);
    buffer_append(out, ", stx_attributes=");
    format_statx_attributes(out, st.attributes);
    if (st.mask & 0x3) {
        buffer_append(out, ", stx_mode=");
        format_file_mode(out, st.mode);
    }
    if (st.mask & 0x200)
        buffer_printf(out, ", stx_size=%" PRIu64, st.size);
    buffer_append(out, ", ...}");
}

static void format_timespec(buffer_t *out, int64_t sec, int64_t nsec)
{
    buffer_printf(out, "{tv_sec=%" PRId64 ", tv_nsec=%" PRId64 "}", sec, nsec);
}

void decode_timespec(call_t *call, size_t index, buffer_t *out, bool wide)
{
    kernel_timespec64_t wide_ts;
    kernel_timespec32_t narrow_ts;

    if (wide && read_or_address(call, call->args[index], &wide_ts,
        sizeof(wide_ts), out))
        format_timespec(out, wide_ts.sec, wide_ts.nsec);
    if (!wide && read_or_address(call, call->args[index], &narrow_ts,
        sizeof(narrow_ts), out))
        format_timespec(out, narrow_ts.sec, narrow_ts.nsec);
}

void decode_timespec_in(call_t *call, size_t index, buffer_t *out)
{
    decode_timespec(call, index, out, true);
}

/* A remaining time is only written when the sleep was interrupted. */
void decode_timespec_result(call_t *call, size_t index, buffer_t *out,
    bool wide)
{
    if (!call->returned || (call->result != -4 && call->result != -516)
        || call->args[index] == 0)
        format_pointer(out, call->args[index]);
    else
        decode_timespec(call, index, out, wide);
}

void decode_timespec_out(call_t *call, size_t index, buffer_t *out)
{
    if (call->desc != NULL && strstr(call->desc->name, "sleep") != NULL) {
        decode_timespec_result(call, index, out, true);
        return;
    }
    if (!output_unavailable(call, index, out))
        decode_timespec(call, index, out, true);
}

/* prlimit64 uses 64-bit limits; getrlimit uses longs. */
static void format_rlimit(call_t *call, size_t index, buffer_t *out)
{
    bool wide = call->desc != NULL
        && strcmp(call->desc->name, "prlimit64") == 0;
    uint64_t limits[2] = {0, 0};
    uint32_t narrow[2] = {0, 0};
    uint64_t infinity = 0;

    if (wide || call->abi == ABI_X86_64) {
        if (!read_or_address(call, call->args[index], limits, sizeof(limits),
            out))
            return;
    } else {
        if (!read_or_address(call, call->args[index], narrow, sizeof(narrow),
            out))
            return;
        limits[0] = narrow[0];
        limits[1] = narrow[1];
    }
    infinity = wide || call->abi == ABI_X86_64 ? UINT64_MAX : UINT32_MAX;
    buffer_append(out, "{rlim_cur=");
    format_rlim(out, limits[0], infinity);
    buffer_append(out, ", rlim_max=");
    format_rlim(out, limits[1], infinity);
    buffer_append_char(out, '}');
}

void decode_rlimit_in(call_t *call, size_t index, buffer_t *out)
{
    format_rlimit(call, index, out);
}

void decode_rlimit_out(call_t *call, size_t index, buffer_t *out)
{
    if (!output_unavailable(call, index, out))
        format_rlimit(call, index, out);
}

static void format_field(buffer_t *out, const char *name, const char *value,
    size_t size)
{
    buffer_printf(out, "%s=", name);
    quote_bytes(out, (const uint8_t *)value, strnlen(value, size), false);
}

void decode_utsname_out(call_t *call, size_t index, buffer_t *out)
{
    kernel_utsname_t uts;

    if (output_unavailable(call, index, out)
        || !read_or_address(call, call->args[index], &uts, sizeof(uts), out))
        return;
    buffer_append_char(out, '{');
    format_field(out, "sysname", uts.sysname, sizeof(uts.sysname));
    buffer_append(out, ", ");
    format_field(out, "nodename", uts.nodename, sizeof(uts.nodename));
    buffer_append(out, ", ...}");
}

void decode_rusage_out(call_t *call, size_t index, buffer_t *out)
{
    uint64_t times[4] = {0, 0, 0, 0};

    if (output_unavailable(call, index, out) || call->result <= 0
        || !read_or_address(call, call->args[index], times, sizeof(times),
            out)) {
        if (call->returned && !call_failed(call) && call->result <= 0)
            format_pointer(out, call->args[index]);
        return;
    }
    buffer_printf(out, "{ru_utime={tv_sec=%" PRId64 ", tv_usec=%" PRId64
        "}, ru_stime={tv_sec=%" PRId64 ", tv_usec=%" PRId64 "}, ...}",
        (int64_t)times[0], (int64_t)times[1], (int64_t)times[2],
        (int64_t)times[3]);
}

void decode_pipe_fds_out(call_t *call, size_t index, buffer_t *out)
{
    int fds[2] = {0, 0};

    if (output_unavailable(call, index, out)
        || !read_or_address(call, call->args[index], fds, sizeof(fds), out))
        return;
    buffer_printf(out, "[%d, %d]", fds[0], fds[1]);
}

/* struct iovec: two words, whose size depends on the process. */
static bool read_iovec(call_t *call, uint64_t address, size_t item,
    uint64_t *base, uint64_t *length)
{
    size_t word = call_word_size(call);
    uint8_t raw[16];

    if (!tracee_read(call->pid, address + item * 2 * word, raw, 2 * word))
        return false;
    *base = 0;
    *length = 0;
    memcpy(base, raw, word);
    memcpy(length, raw + word, word);
    return true;
}

static void format_iovecs(call_t *call, size_t index, uint64_t budget,
    buffer_t *out)
{
    uint64_t address = call->args[index];
    uint64_t count = call->args[index + 1];
    uint64_t base = 0;
    uint64_t length = 0;

    if (address == 0 || !read_iovec(call, address, 0, &base, &length)) {
        format_pointer(out, address);
        return;
    }
    buffer_append_char(out, '[');
    for (uint64_t i = 0; i < count && i < IOVEC_LIMIT; i++) {
        if (!read_iovec(call, address, i, &base, &length))
            break;
        buffer_append(out, i > 0 ? ", {iov_base=" : "{iov_base=");
        format_tracee_bytes(call, base, length < budget ? length : budget, out);
        budget -= length < budget ? length : budget;
        buffer_printf(out, ", iov_len=%" PRIu64 "}", length);
    }
    if (count > IOVEC_LIMIT)
        buffer_append(out, ", ...");
    buffer_append_char(out, ']');
}

void decode_iovec_in(call_t *call, size_t index, buffer_t *out)
{
    format_iovecs(call, index, UINT64_MAX, out);
}

void decode_iovec_out(call_t *call, size_t index, buffer_t *out)
{
    if (!output_unavailable(call, index, out))
        format_iovecs(call, index, (uint64_t)call->result, out);
}

/* The entries are counted, not listed, like strace without -v. */
void decode_dirents_out(call_t *call, size_t index, buffer_t *out)
{
    kernel_dirent64_t entry;
    uint64_t offset = 0;
    size_t count = 0;

    if (output_unavailable(call, index, out))
        return;
    while (offset < (uint64_t)call->result
        && tracee_read(call->pid, call->args[index] + offset, &entry,
            sizeof(entry)) && entry.reclen > 0) {
        offset += entry.reclen;
        count++;
    }
    format_pointer(out, call->args[index]);
    buffer_printf(out, " /* %zu entries */", count);
}

static void format_inet(buffer_t *out, const uint8_t *raw)
{
    buffer_printf(out,
        "sin_port=htons(%u), sin_addr=inet_addr(\"%u.%u.%u.%u\")",
        (unsigned)(raw[2] << 8 | raw[3]), raw[4], raw[5], raw[6], raw[7]);
}

void decode_sockaddr_in(call_t *call, size_t index, buffer_t *out)
{
    uint8_t raw[110];
    uint64_t length = call->args[index + 1];
    size_t size = length < sizeof(raw) ? (size_t)length : sizeof(raw);
    uint16_t family = 0;

    if (size < 2 || !read_or_address(call, call->args[index], raw, size, out)) {
        if (size < 2)
            format_pointer(out, call->args[index]);
        return;
    }
    memcpy(&family, raw, sizeof(family));
    buffer_append(out, "{sa_family=");
    format_socket_family(out, family);
    if (family == 1) {
        buffer_append(out, ", sun_path=");
        quote_bytes(out, raw + 2, strnlen((const char *)raw + 2, size - 2),
            false);
    } else if (family == 2 && size >= 8) {
        buffer_append(out, ", ");
        format_inet(out, raw);
    }
    buffer_append_char(out, '}');
}

void decode_pollfds(call_t *call, size_t index, buffer_t *out)
{
    struct {
        int32_t fd;
        int16_t events;
        int16_t revents;
    } item;
    uint64_t count = call->args[index + 1];

    if (count == 0 || !read_or_address(call, call->args[index], &item,
        sizeof(item), out)) {
        if (count == 0)
            buffer_append(out, "[]");
        return;
    }
    buffer_append_char(out, '[');
    for (uint64_t i = 0; i < count && i < POLLFD_LIMIT; i++) {
        if (!tracee_read(call->pid, call->args[index] + i * sizeof(item),
            &item, sizeof(item)))
            break;
        buffer_printf(out, "%s{fd=%d, events=", i > 0 ? ", " : "", item.fd);
        format_poll_events(out, (uint16_t)item.events);
        buffer_append_char(out, '}');
    }
    if (count > POLLFD_LIMIT)
        buffer_append(out, ", ...");
    buffer_append_char(out, ']');
}
