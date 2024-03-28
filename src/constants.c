/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Named constants printed as numbers, the way strace -X raw prints them
*/

#include <inttypes.h>
#include "constants.h"
#include "format.h"

    #define STATX_SYNC_TYPE 0x6000U
    #define TERMIOS_CBAUD 0010017U
    #define TERMIOS_CIBAUD 002003600000U
    #define TERMIOS_IBSHIFT 16
    #define TERMIOS_CSIZE 0000060U
    #define SOCK_TYPE_MASK 0xfU
    #define CLONE_SIGNAL_MASK 0xffU

/*
** strace prints a flag set that has no name for zero (its termios and statx
** synchronization flags) as nothing at all when it is zero.
*/
static void format_hex_unless_zero(buffer_t *out, uint64_t value)
{
    if (value != 0)
        format_hex(out, value);
}

void format_open_flags(buffer_t *out, uint64_t flags)
{
    format_hex(out, flags);
}

void format_access_mode(buffer_t *out, uint64_t mode)
{
    format_hex(out, mode);
}

void format_at_flags(buffer_t *out, uint64_t flags)
{
    format_hex(out, flags);
}

void format_dirfd(buffer_t *out, int fd)
{
    buffer_printf(out, "%d", fd);
}

void format_seek_whence(buffer_t *out, uint64_t whence)
{
    format_hex(out, whence);
}

void format_fadvise_advice(buffer_t *out, uint64_t advice)
{
    format_hex(out, advice);
}

void format_pipe_flags(buffer_t *out, uint64_t flags)
{
    format_hex(out, flags);
}

void format_fcntl_command(buffer_t *out, uint64_t command)
{
    format_hex(out, command);
}

void format_fd_flags(buffer_t *out, uint64_t flags)
{
    format_hex(out, flags);
}

void format_ioctl_request(buffer_t *out, uint64_t request)
{
    format_hex(out, request);
}

void format_poll_events(buffer_t *out, uint64_t events)
{
    format_hex(out, events);
}

/* The six delay fields of c_oflag are printed one by one, then the flags. */
static void format_output_flags(buffer_t *out, uint32_t flags)
{
    static const uint32_t delays[] = {
        0400, 03000, 014000, 020000, 040000, 0100000
    };

    for (size_t i = 0; i < sizeof(delays) / sizeof(delays[0]); i++) {
        format_hex(out, flags & delays[i]);
        buffer_append_char(out, '|');
        flags &= ~delays[i];
    }
    format_hex_unless_zero(out, flags);
}

static void format_control_flags(buffer_t *out, uint32_t flags)
{
    format_hex(out, flags & TERMIOS_CBAUD);
    buffer_append_char(out, '|');
    if (flags & TERMIOS_CIBAUD) {
        format_hex(out, (flags & TERMIOS_CIBAUD) >> TERMIOS_IBSHIFT);
        buffer_printf(out, "<<%#x|", TERMIOS_IBSHIFT);
    }
    format_hex(out, flags & TERMIOS_CSIZE);
    buffer_append_char(out, '|');
    format_hex_unless_zero(out,
        flags & ~(TERMIOS_CBAUD | TERMIOS_CIBAUD | TERMIOS_CSIZE));
}

void format_termios_flags(buffer_t *out, const uint32_t flags[4])
{
    buffer_append(out, "c_iflag=");
    format_hex_unless_zero(out, flags[0]);
    buffer_append(out, ", c_oflag=");
    format_output_flags(out, flags[1]);
    buffer_append(out, ", c_cflag=");
    format_control_flags(out, flags[2]);
    buffer_append(out, ", c_lflag=");
    format_hex_unless_zero(out, flags[3]);
}

void format_file_mode(buffer_t *out, uint64_t mode)
{
    format_octal(out, mode);
}

void format_dev(buffer_t *out, uint64_t dev)
{
    format_hex(out, dev);
}

void format_statx_mask(buffer_t *out, uint64_t mask)
{
    format_hex(out, mask);
}

/* As strace prints them: the synchronization type, then the AT_ flags. */
void format_statx_flags(buffer_t *out, uint64_t flags)
{
    format_hex_unless_zero(out, flags & STATX_SYNC_TYPE);
    if (flags & ~(uint64_t)STATX_SYNC_TYPE) {
        buffer_append_char(out, '|');
        format_hex(out, flags & ~(uint64_t)STATX_SYNC_TYPE);
    }
}

void format_statx_attributes(buffer_t *out, uint64_t attributes)
{
    format_hex(out, attributes);
}

void format_mmap_prot(buffer_t *out, uint64_t prot)
{
    format_hex(out, prot);
}

void format_mmap_flags(buffer_t *out, uint64_t flags)
{
    format_hex(out, flags);
}

void format_madvise_advice(buffer_t *out, uint64_t advice)
{
    format_hex(out, advice);
}

void format_mremap_flags(buffer_t *out, uint64_t flags)
{
    format_hex(out, flags);
}

void format_clockid(buffer_t *out, uint64_t clock)
{
    format_hex(out, clock);
}

void format_timer_flags(buffer_t *out, uint64_t flags)
{
    format_hex(out, flags);
}

void format_rlimit_resource(buffer_t *out, uint64_t resource)
{
    format_hex(out, resource);
}

void format_rlim(buffer_t *out, uint64_t limit, uint64_t infinity)
{
    (void)infinity;
    buffer_printf(out, "%" PRIu64, limit);
}

void format_arch_prctl_code(buffer_t *out, uint64_t code)
{
    format_hex(out, code);
}

void format_random_flags(buffer_t *out, uint64_t flags)
{
    format_hex(out, flags);
}

void format_futex_command(buffer_t *out, uint64_t op)
{
    format_hex(out, op);
}

void format_socket_family(buffer_t *out, uint64_t family)
{
    format_hex(out, family);
}

void format_socket_type(buffer_t *out, uint64_t type)
{
    format_hex(out, type & SOCK_TYPE_MASK);
    if (type & ~(uint64_t)SOCK_TYPE_MASK) {
        buffer_append_char(out, '|');
        format_hex(out, type & ~(uint64_t)SOCK_TYPE_MASK);
    }
}

void format_signal(buffer_t *out, int number)
{
    buffer_printf(out, "%d", number);
}

void format_sigmask(buffer_t *out, const uint8_t *mask, size_t bytes)
{
    format_signal_set(out, mask, bytes, format_signal);
}

void format_sigmask_how(buffer_t *out, uint64_t how)
{
    format_hex(out, how);
}

void format_sa_handler(buffer_t *out, uint64_t handler)
{
    format_hex(out, handler);
}

void format_sa_flags(buffer_t *out, uint64_t flags)
{
    format_hex(out, flags);
}

void format_si_code(buffer_t *out, int signo, int code)
{
    (void)signo;
    format_hex(out, (uint32_t)code);
}

void format_clone_flags(buffer_t *out, uint64_t flags)
{
    uint64_t rest = flags & ~(uint64_t)CLONE_SIGNAL_MASK;
    int signal = (int)(flags & CLONE_SIGNAL_MASK);

    if (rest == 0) {
        format_signal(out, signal);
        return;
    }
    format_hex(out, rest);
    if (signal != 0) {
        buffer_append_char(out, '|');
        format_signal(out, signal);
    }
}

void format_wait_options(buffer_t *out, uint64_t options)
{
    format_hex(out, options);
}
