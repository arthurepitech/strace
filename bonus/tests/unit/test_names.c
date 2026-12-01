/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Names of flags, constants, signal sets and signal details (bonus)
*/

#include <criterion/criterion.h>
#include <signal.h>
#include <string.h>
#include "constants.h"
#include "format.h"
#include "siginfo.h"
#include "xlat.h"

static buffer_t out;

static void setup(void)
{
    buffer_init(&out);
}

static void teardown(void)
{
    buffer_free(&out);
}

TestSuite(names, .init = setup, .fini = teardown);

static const xlat_t flags[] = {
    {0, "NONE"}, {1, "ONE"}, {2, "TWO"}, {4, "FOUR"}, XLAT_END
};
static const xlat_t no_zero[] = {{1, "ONE"}, XLAT_END};

Test(names, flags)
{
    format_flags(&out, flags, 5, "X_???");
    cr_assert_str_eq(buffer_text(&out), "ONE|FOUR");
    buffer_clear(&out);
    format_flags(&out, flags, 0x13, "X_???");
    cr_assert_str_eq(buffer_text(&out), "ONE|TWO|0x10");
    buffer_clear(&out);
    format_flags(&out, flags, 0x30, "X_???");
    cr_assert_str_eq(buffer_text(&out), "0x30 /* X_??? */");
    buffer_clear(&out);
    format_flags(&out, flags, 0, "X_???");
    cr_assert_str_eq(buffer_text(&out), "NONE");
    buffer_clear(&out);
    format_flags(&out, no_zero, 0, "X_???");
    cr_assert_str_eq(buffer_text(&out), "0");
}

Test(names, enum_and_numbers)
{
    format_enum(&out, flags, 2, "X_???");
    buffer_append(&out, " ");
    format_enum(&out, flags, 9, "X_???");
    buffer_append(&out, " ");
    format_octal(&out, 0644);
    buffer_append(&out, " ");
    format_octal(&out, 0);
    buffer_append(&out, " ");
    format_pointer(&out, 0);
    buffer_append(&out, " ");
    format_pointer(&out, 0x7ffd1234);
    buffer_append(&out, " ");
    format_hex(&out, 0);
    cr_assert_str_eq(buffer_text(&out),
        "TWO 0x9 /* X_??? */ 0644 000 NULL 0x7ffd1234 0");
}

Test(names, signals_in_arguments)
{
    format_signal(&out, SIGUSR1);
    buffer_append(&out, " ");
    format_signal(&out, 99);
    cr_assert_str_eq(buffer_text(&out), "SIGUSR1 99");
}

static const char *mask_text(uint64_t mask)
{
    buffer_clear(&out);
    format_sigmask(&out, (const uint8_t *)&mask, sizeof(mask));
    return buffer_text(&out);
}

Test(names, signal_masks)
{
    cr_assert_str_eq(mask_text(0), "[]");
    cr_assert_str_eq(mask_text(1ULL << (SIGCHLD - 1)), "[CHLD]");
    cr_assert_str_eq(mask_text((1ULL << (SIGINT - 1)) | (1ULL << (SIGTERM - 1))),
        "[INT TERM]");
    cr_assert_str_eq(mask_text(1ULL << 32), "[RT_1]");
    cr_assert_str_eq(mask_text(~0ULL), "~[]");
    cr_assert_str_eq(mask_text(~((1ULL << (SIGKILL - 1))
        | (1ULL << (SIGSTOP - 1)))), "~[KILL STOP]");
}

Test(names, siginfo_from_user)
{
    siginfo_t info;

    memset(&info, 0, sizeof(info));
    info.si_signo = SIGUSR1;
    info.si_code = SI_USER;
    info.si_pid = 42;
    info.si_uid = 1000;
    format_siginfo(&out, &info);
    cr_assert_str_eq(buffer_text(&out),
        "{si_signo=SIGUSR1, si_code=SI_USER, si_pid=42, si_uid=1000}");
}

Test(names, siginfo_from_kernel)
{
    siginfo_t info;

    memset(&info, 0, sizeof(info));
    info.si_signo = SIGSEGV;
    info.si_code = SEGV_MAPERR;
    format_siginfo(&out, &info);
    cr_assert_str_eq(buffer_text(&out),
        "{si_signo=SIGSEGV, si_code=SEGV_MAPERR, si_addr=NULL}");
    memset(&info, 0, sizeof(info));
    buffer_clear(&out);
    info.si_signo = SIGCHLD;
    info.si_code = CLD_EXITED;
    info.si_pid = 7;
    info.si_status = 3;
    format_siginfo(&out, &info);
    cr_assert_str_eq(buffer_text(&out), "{si_signo=SIGCHLD, si_code=CLD_EXITED, "
        "si_pid=7, si_uid=0, si_status=3, si_utime=0, si_stime=0}");
    buffer_clear(&out);
    info.si_code = CLD_KILLED;
    info.si_status = SIGKILL;
    format_siginfo(&out, &info);
    cr_assert(strstr(buffer_text(&out), "si_status=SIGKILL") != NULL);
}

static const char *info_text(siginfo_t *info)
{
    buffer_clear(&out);
    format_siginfo(&out, info);
    return buffer_text(&out);
}

Test(names, other_sources)
{
    siginfo_t info;

    memset(&info, 0, sizeof(info));
    info.si_signo = SIGRTMIN;
    info.si_code = SI_QUEUE;
    info.si_pid = 3;
    info.si_value.sival_ptr = (void *)0x10;
    cr_assert(strstr(info_text(&info), "si_code=SI_QUEUE, si_pid=3, si_uid=0, "
        "si_int=16, si_ptr=0x10}") != NULL);
    memset(&info, 0, sizeof(info));
    info.si_signo = SIGALRM;
    info.si_code = SI_TIMER;
    cr_assert(strstr(info_text(&info), "si_code=SI_TIMER, si_timerid=0, si_overrun=0")
        != NULL);
    memset(&info, 0, sizeof(info));
    info.si_signo = SIGWINCH;
    info.si_code = SI_KERNEL;
    cr_assert_str_eq(info_text(&info), "{si_signo=SIGWINCH, si_code=SI_KERNEL}");
    info.si_code = 77;
    info.si_errno = 2;
    cr_assert_str_eq(info_text(&info), "{si_signo=SIGWINCH, si_code=77, si_errno=2}");
    memset(&info, 0, sizeof(info));
    cr_assert_str_eq(info_text(&info), "{}");
}
