/*
** EPITECH PROJECT, 2024
** strace
** File description:
** The details of a delivered signal, with the fields strace shows
*/

#include <stdint.h>
#include "constants.h"
#include "format.h"
#include "siginfo.h"

static void format_source(buffer_t *out, const siginfo_t *info)
{
    buffer_printf(out, ", si_pid=%d, si_uid=%u", (int)info->si_pid,
        (unsigned)info->si_uid);
}

static void format_value(buffer_t *out, const siginfo_t *info)
{
    buffer_printf(out, ", si_int=%d, si_ptr=", info->si_value.sival_int);
    format_pointer(out, (uint64_t)(uintptr_t)info->si_value.sival_ptr);
}

static void format_from_user(buffer_t *out, const siginfo_t *info)
{
    if (info->si_code == SI_TIMER) {
        buffer_printf(out, ", si_timerid=%#x, si_overrun=%d",
            (unsigned)info->si_timerid, info->si_overrun);
        format_value(out, info);
        return;
    }
    format_source(out, info);
    if (info->si_code != SI_USER && info->si_code != SI_TKILL
        && info->si_value.sival_ptr != NULL)
        format_value(out, info);
}

static void format_child(buffer_t *out, const siginfo_t *info)
{
    format_source(out, info);
    buffer_append(out, ", si_status=");
    if (info->si_code == CLD_EXITED)
        buffer_printf(out, "%d", info->si_status);
    else
        format_signal(out, info->si_status);
    buffer_printf(out, ", si_utime=%ld, si_stime=%ld", (long)info->si_utime,
        (long)info->si_stime);
}

static void format_from_kernel(buffer_t *out, const siginfo_t *info)
{
    switch (info->si_signo) {
    case SIGCHLD:
        format_child(out, info);
        break;
    case SIGILL: case SIGFPE: case SIGBUS: case SIGSEGV: case SIGTRAP:
        buffer_append(out, ", si_addr=");
        format_pointer(out, (uint64_t)(uintptr_t)info->si_addr);
        break;
    default:
        if (info->si_pid != 0 || info->si_uid != 0)
            format_source(out, info);
        if (info->si_value.sival_ptr != NULL)
            format_value(out, info);
        break;
    }
}

void format_siginfo(buffer_t *out, const siginfo_t *info)
{
    buffer_append_char(out, '{');
    if (info->si_signo != 0) {
        buffer_append(out, "si_signo=");
        format_signal(out, info->si_signo);
        buffer_append(out, ", si_code=");
        format_si_code(out, info->si_signo, info->si_code);
        if (info->si_errno != 0)
            buffer_printf(out, ", si_errno=%d", info->si_errno);
        if (info->si_code <= 0)
            format_from_user(out, info);
        else
            format_from_kernel(out, info);
    }
    buffer_append_char(out, '}');
}
