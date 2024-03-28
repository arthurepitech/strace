/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Constants and flags printed as numbers, as strace -X raw prints them
*/

#include <criterion/criterion.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include "call_helpers.h"
#include "constants.h"
#include "kernel_types.h"
#include "siginfo.h"

static call_t call;
static buffer_t line;

static void setup(void)
{
    buffer_init(&line);
}

static void teardown(void)
{
    call_free(&call);
    buffer_free(&line);
}

TestSuite(raw, .init = setup, .fini = teardown);

    #define FORMATTED(call_) (buffer_clear(&line), (call_), buffer_text(&line))

/* A short call is padded to column 40 before its result, like strace. */
static const char *padded(const char *call_text, const char *result)
{
    static char expected[128];

    snprintf(expected, sizeof(expected), "%-39s = %s", call_text, result);
    return expected;
}

Test(raw, flags_are_hexadecimal_with_0_for_none)
{
    cr_assert_str_eq(FORMATTED(format_open_flags(&line, 0)), "0");
    cr_assert_str_eq(FORMATTED(format_open_flags(&line, 0x80000)), "0x80000");
    cr_assert_str_eq(FORMATTED(format_access_mode(&line, 6)), "0x6");
    cr_assert_str_eq(FORMATTED(format_at_flags(&line, 0x1000)), "0x1000");
    cr_assert_str_eq(FORMATTED(format_mmap_prot(&line, 5)), "0x5");
    cr_assert_str_eq(FORMATTED(format_mmap_flags(&line, 0x812)), "0x812");
    cr_assert_str_eq(FORMATTED(format_pipe_flags(&line, 0)), "0");
    cr_assert_str_eq(FORMATTED(format_mremap_flags(&line, 1)), "0x1");
    cr_assert_str_eq(FORMATTED(format_timer_flags(&line, 1)), "0x1");
    cr_assert_str_eq(FORMATTED(format_random_flags(&line, 1)), "0x1");
    cr_assert_str_eq(FORMATTED(format_wait_options(&line, 0)), "0");
    cr_assert_str_eq(FORMATTED(format_fd_flags(&line, 1)), "0x1");
    cr_assert_str_eq(FORMATTED(format_poll_events(&line, 0x5)), "0x5");
    cr_assert_str_eq(FORMATTED(format_statx_mask(&line, 0x7ff)), "0x7ff");
    cr_assert_str_eq(FORMATTED(format_statx_attributes(&line, 0)), "0");
    cr_assert_str_eq(FORMATTED(format_sa_flags(&line, 0x14000000)),
        "0x14000000");
}

Test(raw, constants_are_hexadecimal)
{
    cr_assert_str_eq(FORMATTED(format_seek_whence(&line, 0)), "0");
    cr_assert_str_eq(FORMATTED(format_seek_whence(&line, 2)), "0x2");
    cr_assert_str_eq(FORMATTED(format_clockid(&line, 1)), "0x1");
    cr_assert_str_eq(FORMATTED(format_rlimit_resource(&line, 3)), "0x3");
    cr_assert_str_eq(FORMATTED(format_arch_prctl_code(&line, 0x1002)),
        "0x1002");
    cr_assert_str_eq(FORMATTED(format_fcntl_command(&line, 1)), "0x1");
    cr_assert_str_eq(FORMATTED(format_ioctl_request(&line, 0x5401)), "0x5401");
    cr_assert_str_eq(FORMATTED(format_fadvise_advice(&line, 2)), "0x2");
    cr_assert_str_eq(FORMATTED(format_madvise_advice(&line, 4)), "0x4");
    cr_assert_str_eq(FORMATTED(format_sigmask_how(&line, 1)), "0x1");
    cr_assert_str_eq(FORMATTED(format_futex_command(&line, 0x81)), "0x81");
    cr_assert_str_eq(FORMATTED(format_socket_family(&line, 1)), "0x1");
    cr_assert_str_eq(FORMATTED(format_sa_handler(&line, 0)), "0");
    cr_assert_str_eq(FORMATTED(format_sa_handler(&line, 1)), "0x1");
    cr_assert_str_eq(FORMATTED(format_sa_handler(&line, 0x401615)),
        "0x401615");
}

Test(raw, descriptors_signals_and_limits_are_decimal)
{
    cr_assert_str_eq(FORMATTED(format_dirfd(&line, -100)), "-100");
    cr_assert_str_eq(FORMATTED(format_dirfd(&line, 3)), "3");
    cr_assert_str_eq(FORMATTED(format_signal(&line, SIGUSR1)), "10");
    cr_assert_str_eq(FORMATTED(format_rlim(&line, 8192 * 1024, UINT64_MAX)),
        "8388608");
    cr_assert_str_eq(FORMATTED(format_rlim(&line, UINT64_MAX, UINT64_MAX)),
        "18446744073709551615");
}

Test(raw, clone_flags_end_with_the_signal_in_decimal)
{
    cr_assert_str_eq(FORMATTED(format_clone_flags(&line, 0x1200011)),
        "0x1200000|17");
    cr_assert_str_eq(FORMATTED(format_clone_flags(&line, 0x11)), "17");
    cr_assert_str_eq(FORMATTED(format_clone_flags(&line, 0x100)), "0x100");
    cr_assert_str_eq(FORMATTED(format_clone_flags(&line, 0)), "0");
}

Test(raw, modes_are_octal_and_devices_hexadecimal)
{
    cr_assert_str_eq(FORMATTED(format_file_mode(&line, 0100644)), "0100644");
    cr_assert_str_eq(FORMATTED(format_file_mode(&line, 020666)), "020666");
    cr_assert_str_eq(FORMATTED(format_file_mode(&line, 0)), "000");
    cr_assert_str_eq(FORMATTED(format_dev(&line, 0x103)), "0x103");
}

/* Sets strace prints without a name for zero show nothing when they are. */
Test(raw, sets_without_a_name_for_zero)
{
    cr_assert_str_eq(FORMATTED(format_statx_flags(&line, 0x1800)), "|0x1800");
    cr_assert_str_eq(FORMATTED(format_statx_flags(&line, 0x2000)), "0x2000");
    cr_assert_str_eq(FORMATTED(format_statx_flags(&line, 0x2100)),
        "0x2000|0x100");
    cr_assert_str_eq(FORMATTED(format_statx_flags(&line, 0)), "");
}

Test(raw, terminal_settings)
{
    const uint32_t none[4] = {0, 0, 0, 0};
    const uint32_t usual[4] = {0x500, 0x5, 0xbf, 0x8a3b};
    const uint32_t split_speed[4] = {0, 0, 0x100f00bf, 0};

    cr_assert_str_eq(FORMATTED(format_termios_flags(&line, none)),
        "c_iflag=, c_oflag=0|0|0|0|0|0|, c_cflag=0|0|, c_lflag=");
    cr_assert_str_eq(FORMATTED(format_termios_flags(&line, usual)),
        "c_iflag=0x500, c_oflag=0|0|0|0|0|0|0x5, c_cflag=0xf|0x30|0x80, "
        "c_lflag=0x8a3b");
    cr_assert_str_eq(FORMATTED(format_termios_flags(&line, split_speed)),
        "c_iflag=, c_oflag=0|0|0|0|0|0|, c_cflag=0xf|0x100f<<0x10|0x30|0x80, "
        "c_lflag=");
}

Test(raw, socket_types_keep_their_two_parts)
{
    cr_assert_str_eq(FORMATTED(format_socket_type(&line, 1)), "0x1");
    cr_assert_str_eq(FORMATTED(format_socket_type(&line, 0x80001)),
        "0x1|0x80000");
}

static const char *mask_text(uint64_t mask)
{
    buffer_clear(&line);
    format_sigmask(&line, (const uint8_t *)&mask, sizeof(mask));
    return buffer_text(&line);
}

Test(raw, signal_sets_list_numbers)
{
    cr_assert_str_eq(mask_text(0), "[]");
    cr_assert_str_eq(mask_text(1ULL << (SIGCHLD - 1)), "[17]");
    cr_assert_str_eq(mask_text((1ULL << (SIGINT - 1)) | (1ULL << (SIGTERM - 1))),
        "[2 15]");
    cr_assert_str_eq(mask_text(~((1ULL << (SIGKILL - 1))
        | (1ULL << (SIGSTOP - 1)))), "~[9 19]");
}

static const char *info_text(siginfo_t *info)
{
    buffer_clear(&line);
    format_siginfo(&line, info);
    return buffer_text(&line);
}

Test(raw, signal_details)
{
    siginfo_t info;

    memset(&info, 0, sizeof(info));
    info.si_signo = SIGUSR1;
    info.si_pid = 42;
    info.si_uid = 1000;
    cr_assert_str_eq(info_text(&info),
        "{si_signo=10, si_code=0, si_pid=42, si_uid=1000}");
    info.si_code = SI_TKILL;
    cr_assert_str_eq(info_text(&info),
        "{si_signo=10, si_code=0xfffffffa, si_pid=42, si_uid=1000}");
    memset(&info, 0, sizeof(info));
    info.si_signo = SIGSEGV;
    info.si_code = SEGV_MAPERR;
    cr_assert_str_eq(info_text(&info),
        "{si_signo=11, si_code=0x1, si_addr=NULL}");
    memset(&info, 0, sizeof(info));
    info.si_signo = SIGCHLD;
    info.si_code = CLD_KILLED;
    info.si_status = SIGKILL;
    cr_assert(strstr(info_text(&info), "si_code=0x2, si_pid=0, si_uid=0, "
        "si_status=9,") != NULL);
}

Test(raw, files)
{
    kernel_stat_t st;
    kernel_statx_t stx;
    uint64_t open_args[6] = {(uint64_t)-100, PTR("/etc/ld.so.cache"), 0x80000};
    uint64_t stat_args[6] = {1, PTR(""), PTR(&st), 0x1000};
    uint64_t statx_args[6] = {1, PTR(""), 0x1800, 0x7ff, PTR(&stx)};
    uint64_t lseek_args[6] = {3, 0, 0};

    memset(&st, 0, sizeof(st));
    st.mode = 020666;
    st.rdev = 0x103;
    memset(&stx, 0, sizeof(stx));
    stx.mask = 0x17ff;
    stx.mode = 020666;
    cr_assert_str_eq(run_call(&call, &line, "openat", open_args, true, 3),
        "openat(-100, \"/etc/ld.so.cache\", 0x80000) = 3");
    cr_assert_str_eq(run_call(&call, &line, "newfstatat", stat_args, true, 0),
        "newfstatat(1, \"\", {st_mode=020666, st_rdev=0x103, ...}, 0x1000) = 0");
    cr_assert_str_eq(run_call(&call, &line, "statx", statx_args, true, 0),
        "statx(1, \"\", |0x1800, 0x7ff, {stx_mask=0x17ff, stx_attributes=0, "
        "stx_mode=020666, stx_size=0, ...}) = 0");
    cr_assert_str_eq(run_call(&call, &line, "lseek", lseek_args, true, 0),
        padded("lseek(3, 0, 0)", "0"));
}

Test(raw, memory_and_limits)
{
    uint64_t mmap_args[6] = {0, 8192, 3, 0x22, (uint64_t)-1, 0};
    uint64_t limits[2] = {8192 * 1024, UINT64_MAX};
    uint64_t prlimit_args[6] = {0, 3, 0, PTR(limits)};
    uint64_t prctl_args[6] = {0x1002, 0x4ac380};

    cr_assert_str_eq(run_call(&call, &line, "mmap", mmap_args, true,
        0x7ffff7fc2000), padded("mmap(NULL, 8192, 0x3, 0x22, -1, 0)",
        "0x7ffff7fc2000"));
    cr_assert_str_eq(run_call(&call, &line, "prlimit64", prlimit_args, true, 0),
        "prlimit64(0, 0x3, NULL, {rlim_cur=8388608, "
        "rlim_max=18446744073709551615}) = 0");
    cr_assert_str_eq(run_call(&call, &line, "arch_prctl", prctl_args, true, 0),
        padded("arch_prctl(0x1002, 0x4ac380)", "0"));
}

Test(raw, signals_and_processes)
{
    uint64_t action[4] = {1, 0x14000000, 0x4087e0, 1ULL << (SIGUSR2 - 1)};
    uint64_t set = 1ULL << (SIGCHLD - 1);
    int killed = SIGKILL;
    uint64_t sigaction_args[6] = {SIGUSR2, PTR(action), 0, 8};
    uint64_t mask_args[6] = {0, PTR(&set), 0, 8};
    uint64_t kill_args[6] = {83, SIGUSR1};
    uint64_t clone_args[6] = {0x1200011, 0, 0, 0x7ffff7dd9a10, 0};
    uint64_t wait_args[6] = {140, PTR(&killed), 0, 0};

    cr_assert_str_eq(run_call(&call, &line, "rt_sigaction", sigaction_args,
        true, 0), "rt_sigaction(12, {sa_handler=0x1, sa_mask=[12], "
        "sa_flags=0x14000000, sa_restorer=0x4087e0}, NULL, 8) = 0");
    cr_assert_str_eq(run_call(&call, &line, "rt_sigprocmask", mask_args, true,
        0), padded("rt_sigprocmask(0, [17], NULL, 8)", "0"));
    cr_assert_str_eq(run_call(&call, &line, "kill", kill_args, true, 0),
        padded("kill(83, 10)", "0"));
    cr_assert_str_eq(run_call(&call, &line, "clone", clone_args, true, 140),
        "clone(child_stack=NULL, flags=0x1200000|17, "
        "child_tidptr=0x7ffff7dd9a10) = 140");
    cr_assert_str_eq(run_call(&call, &line, "wait4", wait_args, true, 140),
        "wait4(140, [{WIFSIGNALED(s) && WTERMSIG(s) == SIGKILL}], 0, NULL) = 140");
}

Test(raw, descriptors_terminals_and_sockets)
{
    uint32_t termios[4] = {0x500, 0x5, 0xbf, 0x8a3b};
    uint8_t address[110] = {1, 0, '/', 't', 'm', 'p', '/', 's', 0};
    struct {
        int32_t fd;
        int16_t events;
        int16_t revents;
    } poll_item = {3, 1, 0};
    uint64_t fcntl_args[6] = {3, 1};
    uint64_t ioctl_args[6] = {1, 0x5401, PTR(termios)};
    uint64_t socket_args[6] = {1, 0x80001, 0};
    uint64_t connect_args[6] = {3, PTR(address), 110};
    uint64_t poll_args[6] = {PTR(&poll_item), 1, 0};

    cr_assert_str_eq(run_call(&call, &line, "fcntl", fcntl_args, true, 1),
        padded("fcntl(3, 0x1)", "0x1 (flags 0x1)"));
    cr_assert_str_eq(run_call(&call, &line, "ioctl", ioctl_args, true, 0),
        "ioctl(1, 0x5401, {c_iflag=0x500, c_oflag=0|0|0|0|0|0|0x5, "
        "c_cflag=0xf|0x30|0x80, c_lflag=0x8a3b, ...}) = 0");
    cr_assert_str_eq(run_call(&call, &line, "socket", socket_args, true, 3),
        padded("socket(0x1, 0x1|0x80000, 0)", "3"));
    cr_assert_str_eq(run_call(&call, &line, "connect", connect_args, true, 0),
        "connect(3, {sa_family=0x1, sun_path=\"/tmp/s\"}, 110) = 0");
    cr_assert_str_eq(run_call(&call, &line, "poll", poll_args, true, 0),
        padded("poll([{fd=3, events=0x1}], 1, 0)", "0"));
}
