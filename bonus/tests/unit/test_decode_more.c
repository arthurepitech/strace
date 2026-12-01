/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Less common forms of the decoders: failures, faults, NULL, 32-bit layouts
*/

#include <criterion/criterion.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include "abi.h"
#include "call_helpers.h"
#include "decoders.h"
#include "kernel_types.h"
#include "printer.h"
#include <sys/mman.h>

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

TestSuite(more, .init = setup, .fini = teardown);

/* A decoder on its own, with the call as the tracer would have it. */
static const char *one(arg_kind_t kind, decoder_t decoder, const uint64_t args[6],
    bool returned, long result, size_t index)
{
    (void)kind;
    call_init(&call);
    call_start(&call, getpid(), ABI_X86_64, 0, args);
    call.returned = returned;
    call.result = result;
    buffer_clear(&line);
    decoder(&call, index, &line);
    return buffer_text(&line);
}

Test(more, outputs_of_failed_calls_are_addresses)
{
    uint64_t args[6] = {0x1000, 0x2000, 0x3000, 8};

    cr_assert_str_eq(one(ARG_STAT_OUT, decode_stat_out, args, true, -2, 0), "0x1000");
    cr_assert_str_eq(one(ARG_SIGSET_OUT, decode_sigset_out, args, true, -14, 2), "0x3000");
    cr_assert_str_eq(one(ARG_SIGACTION_OUT, decode_sigaction_out, args, false, 0, 2), "0x3000");
    cr_assert_str_eq(one(ARG_RLIMIT_OUT, decode_rlimit_out, args, true, -22, 0), "0x1000");
    cr_assert_str_eq(one(ARG_UTSNAME_OUT, decode_utsname_out, args, true, -14, 0), "0x1000");
    cr_assert_str_eq(one(ARG_PIPE_FDS_OUT, decode_pipe_fds_out, args, true, -24, 0), "0x1000");
    cr_assert_str_eq(one(ARG_RANDOM_OUT, decode_random_out, args, true, -11, 0), "0x1000");
    cr_assert_str_eq(one(ARG_CWD_OUT, decode_cwd_out, args, true, -34, 0), "0x1000");
    cr_assert_str_eq(one(ARG_DIRENTS_OUT, decode_dirents_out, args, true, -9, 0), "0x1000");
    cr_assert_str_eq(one(ARG_STATX_OUT, decode_statx_out, args, true, -2, 0), "0x1000");
    cr_assert_str_eq(one(ARG_WAIT_STATUS_OUT, decode_wait_status_out, args, true, 0, 1), "0x2000");
    cr_assert_str_eq(one(ARG_IOVEC_OUT, decode_iovec_out, args, true, -9, 1), "0x2000");
}

Test(more, unreadable_and_null_pointers)
{
    uint64_t faulty[6] = {16, 16, 16, 8};
    uint64_t null[6] = {0, 0, 0, 8};

    cr_assert_str_eq(one(ARG_SIGSET_IN, decode_sigset_in, faulty, false, 0, 0), "0x10");
    cr_assert_str_eq(one(ARG_SIGSET_IN, decode_sigset_in, null, false, 0, 0), "NULL");
    cr_assert_str_eq(one(ARG_SIGACTION_IN, decode_sigaction_in, faulty, false, 0, 0), "0x10");
    cr_assert_str_eq(one(ARG_SIGACTION_IN, decode_sigaction_in, null, false, 0, 0), "NULL");
    cr_assert_str_eq(one(ARG_TIMESPEC_IN, decode_timespec_in, faulty, false, 0, 0), "0x10");
    cr_assert_str_eq(one(ARG_ARGV, decode_argv, faulty, false, 0, 0), "0x10");
    cr_assert_str_eq(one(ARG_ENVP, decode_envp, null, false, 0, 0), "NULL");
    cr_assert_str_eq(one(ARG_STRING, decode_string, faulty, false, 0, 0), "0x10");
    cr_assert_str_eq(one(ARG_BUF_IN, decode_buf_in, null, false, 0, 0), "NULL");
    cr_assert_str_eq(one(ARG_IOVEC_IN, decode_iovec_in, faulty, false, 0, 0), "0x10");
    cr_assert_str_eq(one(ARG_SOCKADDR_IN, decode_sockaddr_in, null, false, 0, 0), "NULL");
    cr_assert_str_eq(one(ARG_USER_DESC, abi_decoder(ARG_USER_DESC)->decode, faulty, false, 0, 0), "0x10");
}

Test(more, sigset_sizes_out_of_range_are_addresses)
{
    uint64_t mask = 0;
    uint64_t small[6] = {PTR(&mask), 0, 0, 2};
    uint64_t big[6] = {PTR(&mask), 0, 0, 128};

    cr_assert_str_eq(one(ARG_SIGSET_IN, decode_sigset_in, small, false, 0, 0) + 0, buffer_text(&line));
    cr_assert(strncmp(buffer_text(&line), "0x", 2) == 0);
    one(ARG_SIGSET_IN, decode_sigset_in, big, false, 0, 0);
    cr_assert(strncmp(buffer_text(&line), "0x", 2) == 0);
}

Test(more, sigaction_without_restorer_and_ignored)
{
    uint64_t ignore[4] = {1, 0x10000000, 0, 1ULL << (SIGINT - 1)};
    uint64_t args[6] = {PTR(ignore)};

    cr_assert_str_eq(one(ARG_SIGACTION_IN, decode_sigaction_in, args, false, 0, 0),
        "{sa_handler=SIG_IGN, sa_mask=[INT], sa_flags=SA_RESTART}");
    ignore[0] = 0;
    ignore[1] = 0;
    cr_assert_str_eq(one(ARG_SIGACTION_IN, decode_sigaction_in, args, false, 0, 0),
        "{sa_handler=SIG_DFL, sa_mask=[INT], sa_flags=0}");
}

Test(more, wait_statuses)
{
    int stopped = (SIGSTOP << 8) | 0x7f;
    uint64_t args[6] = {(uint64_t)-1, PTR(&stopped), 0, 0};

    cr_assert_str_eq(one(ARG_WAIT_STATUS_OUT, decode_wait_status_out, args, true, 9, 1),
        "[{WIFSTOPPED(s) && WSTOPSIG(s) == SIGSTOP}]");
    stopped = SIGKILL;
    cr_assert_str_eq(one(ARG_WAIT_STATUS_OUT, decode_wait_status_out, args, true, 9, 1),
        "[{WIFSIGNALED(s) && WTERMSIG(s) == SIGKILL}]");
}

Test(more, clone_with_every_field)
{
    uint64_t args[6] = {0x3d0f00, 0x7f00, 0x7f10, 0x7f20, 0x7f30};

    cr_assert_str_eq(one(ARG_CLONE, decode_clone, args, false, 0, 0),
        "child_stack=0x7f00, flags=CLONE_VM|CLONE_FS|CLONE_FILES|CLONE_SIGHAND|"
        "CLONE_THREAD|CLONE_SYSVSEM|CLONE_SETTLS|CLONE_PARENT_SETTID|"
        "CLONE_CHILD_CLEARTID, parent_tid=0x7f10, child_tidptr=0x7f20, tls=0x7f30");
    args[0] = 0;
    cr_assert_str_eq(one(ARG_CLONE, decode_clone, args, false, 0, 0),
        "child_stack=0x7f00, flags=0");
}

Test(more, fcntl_commands_and_results)
{
    uint64_t setfd[6] = {3, 2, 1};
    uint64_t setfl[6] = {3, 4, 04000};
    uint64_t dupfd[6] = {3, 1030, 10};
    uint64_t getfd[6] = {3, 1};
    uint64_t lock[6] = {3, 5, 0x1000};

    cr_assert_str_eq(one(ARG_FCNTL_ARG, decode_fcntl_arg, setfd, false, 0, 2), "FD_CLOEXEC");
    cr_assert_str_eq(one(ARG_FCNTL_ARG, decode_fcntl_arg, setfl, false, 0, 2), "O_RDONLY|O_NONBLOCK");
    cr_assert_str_eq(one(ARG_FCNTL_ARG, decode_fcntl_arg, dupfd, false, 0, 2), "10");
    cr_assert_str_eq(one(ARG_FCNTL_ARG, decode_fcntl_arg, lock, false, 0, 2), "0x1000");
    one(ARG_FCNTL_ARG, decode_fcntl_arg, getfd, false, 0, 2);
    cr_assert_not(call.shown[2]);
    call.returned = true;
    call.result = 1;
    buffer_clear(&line);
    format_fcntl_result(&line, &call);
    cr_assert_str_eq(buffer_text(&line), "0x1 (flags FD_CLOEXEC)");
    call.result = 0;
    buffer_clear(&line);
    format_fcntl_result(&line, &call);
    cr_assert_str_eq(buffer_text(&line), "0");
}

Test(more, ioctl_requests_and_arch_prctl)
{
    uint64_t unknown[6] = {3, 0x1234, 0x10};
    uint64_t base = 0x7f0000;
    uint64_t get_fs[6] = {0x1003, PTR(&base)};
    uint64_t set_fs[6] = {0x1002, 0x7f0000};

    cr_assert_str_eq(one(ARG_IOCTL_REQUEST, decode_ioctl_request, unknown, false, 0, 1), "0x1234");
    cr_assert_str_eq(one(ARG_IOCTL_ARG, decode_ioctl_arg, unknown, true, -25, 2), "0x10");
    cr_assert_str_eq(one(ARG_ARCH_PRCTL_ADDR, decode_arch_prctl_addr, get_fs, true, 0, 1), "[0x7f0000]");
    cr_assert_str_eq(one(ARG_ARCH_PRCTL_ADDR, decode_arch_prctl_addr, set_fs, true, 0, 1), "0x7f0000");
    cr_assert_str_eq(one(ARG_ARCH_PRCTL_CODE, decode_arch_prctl_code, set_fs, false, 0, 0), "ARCH_SET_FS");
    cr_assert_str_eq(one(ARG_ARCH_PRCTL_CODE, decode_arch_prctl_code, unknown, false, 0, 1), "0x1234 /* ARCH_??? */");
}

Test(more, sockets_and_polls)
{
    struct {
        uint16_t family;
        char path[14];
    } unix_address = {1, "/run/sock"};
    uint8_t inet_address[16] = {2, 0, 0, 80, 127, 0, 0, 1};
    struct {
        int32_t fd;
        int16_t events;
        int16_t revents;
    } polls[2] = {{3, 1, 0}, {4, 4, 0}};
    uint64_t unix_args[6] = {3, PTR(&unix_address), sizeof(unix_address)};
    uint64_t inet_args[6] = {3, PTR(inet_address), sizeof(inet_address)};
    uint64_t poll_args[6] = {PTR(polls), 2, 0};
    uint64_t family[6] = {10, 0x80802};

    cr_assert_str_eq(one(ARG_SOCKADDR_IN, decode_sockaddr_in, unix_args, false, 0, 1),
        "{sa_family=AF_UNIX, sun_path=\"/run/sock\"}");
    cr_assert_str_eq(one(ARG_SOCKADDR_IN, decode_sockaddr_in, inet_args, false, 0, 1),
        "{sa_family=AF_INET, sin_port=htons(80), sin_addr=inet_addr(\"127.0.0.1\")}");
    cr_assert_str_eq(one(ARG_POLLFDS, decode_pollfds, poll_args, true, 1, 0),
        "[{fd=3, events=POLLIN}, {fd=4, events=POLLOUT}]");
    cr_assert_str_eq(one(ARG_SOCKET_FAMILY, decode_socket_family, family, false, 0, 0), "AF_INET6");
    cr_assert_str_eq(one(ARG_SOCKET_TYPE, decode_socket_type, family, false, 0, 1), "SOCK_DGRAM|SOCK_CLOEXEC|SOCK_NONBLOCK");
}

Test(more, rlimits_dirents_and_usage)
{
    uint32_t narrow[2] = {1024, UINT32_MAX};
    uint64_t small[2] = {512, 2048};
    uint8_t dirents[48];
    kernel_dirent64_t *entry = (kernel_dirent64_t *)dirents;
    uint64_t times[4] = {1, 2, 3, 4};
    uint64_t rlimit_args[6] = {0, 3, PTR(small), 0};
    uint64_t dirent_args[6] = {3, PTR(dirents), 48};
    uint64_t usage_args[6] = {1, 0, 0, PTR(times)};

    cr_assert_str_eq(one(ARG_RLIMIT_IN, decode_rlimit_in, rlimit_args, false, 0, 2), "{rlim_cur=512, rlim_max=2*1024}");
    call_init(&call);
    call_start(&call, getpid(), ABI_I386, 76, rlimit_args);
    call.args[1] = PTR(narrow);
    buffer_clear(&line);
    decode_rlimit_in(&call, 1, &line);
    cr_assert_str_eq(buffer_text(&line), "{rlim_cur=1024, rlim_max=RLIM_INFINITY}");
    memset(dirents, 0, sizeof(dirents));
    entry->reclen = 24;
    ((kernel_dirent64_t *)(dirents + 24))->reclen = 24;
    one(ARG_DIRENTS_OUT, decode_dirents_out, dirent_args, true, 48, 1);
    cr_assert(strstr(buffer_text(&line), " /* 2 entries */") != NULL);
    cr_assert_str_eq(one(ARG_RUSAGE_OUT, decode_rusage_out, usage_args, true, 1234, 3),
        "{ru_utime={tv_sec=1, tv_usec=2}, ru_stime={tv_sec=3, tv_usec=4}, ...}");
}

/* A 32-bit process only has 32-bit addresses: the structures go below 2 GiB. */
Test(more, thirty_two_bit_layouts)
{
    uint8_t *low = mmap(NULL, 4096, PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT, -1, 0);
    uint32_t action[5] = {0x8049000, 0x04000000, 0x8048000, 1U << (SIGUSR1 - 1), 0};
    kernel_timespec32_t sleep_for = {2, 7};
    uint32_t iov[2] = {0, 3};
    uint64_t args[6] = {SIGUSR1, 0, 0, 8};

    cr_assert_neq(low, MAP_FAILED);
    memcpy(low, action, sizeof(action));
    memcpy(low + 64, &sleep_for, sizeof(sleep_for));
    memcpy(low + 128, "abc", 4);
    iov[0] = (uint32_t)(uintptr_t)(low + 128);
    memcpy(low + 192, iov, sizeof(iov));
    call_init(&call);
    args[1] = PTR(low);
    call_start(&call, getpid(), ABI_I386, 174, args);
    buffer_clear(&line);
    decode_sigaction_in(&call, 1, &line);
    cr_assert_str_eq(buffer_text(&line), "{sa_handler=0x8049000, sa_mask=[USR1], "
        "sa_flags=SA_RESTORER, sa_restorer=0x8048000}");
    args[0] = PTR(low + 64);
    call_start(&call, getpid(), ABI_I386, 162, args);
    buffer_clear(&line);
    abi_decoder(ARG_TIMESPEC32_IN)->decode(&call, 0, &line);
    cr_assert_str_eq(buffer_text(&line), "{tv_sec=2, tv_nsec=7}");
    args[1] = PTR(low + 192);
    args[2] = 1;
    call_start(&call, getpid(), ABI_I386, 146, args);
    buffer_clear(&line);
    decode_iovec_in(&call, 1, &line);
    cr_assert_str_eq(buffer_text(&line), "[{iov_base=\"abc\", iov_len=3}]");
    munmap(low, 4096);
}

Test(more, numbers_and_paths)
{
    uint64_t args[6] = {(uint64_t)-100, (uint64_t)-1, 0x7fffffffffffffff, 0640, 5};

    cr_assert_str_eq(one(ARG_DIRFD, decode_dirfd, args, false, 0, 0), "AT_FDCWD");
    cr_assert_str_eq(one(ARG_DIRFD, decode_dirfd, args, false, 0, 4), "5");
    cr_assert_str_eq(one(ARG_INT, decode_int, args, false, 0, 1), "-1");
    cr_assert_str_eq(one(ARG_UINT, decode_uint, args, false, 0, 1), "4294967295");
    cr_assert_str_eq(one(ARG_LONG, decode_long, args, false, 0, 1), "-1");
    cr_assert_str_eq(one(ARG_ULONG, decode_ulong, args, false, 0, 2), "9223372036854775807");
    cr_assert_str_eq(one(ARG_OCTAL, decode_octal, args, false, 0, 3), "0640");
    cr_assert_str_eq(one(ARG_HEX, decode_hex, args, false, 0, 4), "0x5");
}

Test(more, strings_cut_at_the_limit)
{
    static const char exact[] = "0123456789abcdef0123456789abcdef";
    static const char longer[] = "0123456789abcdef0123456789abcdefX";
    uint64_t exact_args[6] = {PTR(exact)};
    uint64_t long_args[6] = {PTR(longer)};

    cr_assert_str_eq(one(ARG_STRING, decode_string, exact_args, false, 0, 0),
        "\"0123456789abcdef0123456789abcdef\"");
    cr_assert_str_eq(one(ARG_STRING, decode_string, long_args, false, 0, 0),
        "\"0123456789abcdef0123456789abcdef\"...");
}

Test(more, futex_operations)
{
    uint64_t wait[6] = {0x1000, 128, 2, 0, 0, 0};
    uint64_t bitset[6] = {0x1000, 9 | 256, 0, 0, 0, 0xffffffff};
    uint64_t unknown[6] = {0x1000, 99, 1};

    cr_assert_str_eq(one(ARG_FUTEX_OP, decode_futex_op, wait, false, 0, 1), "FUTEX_WAIT_PRIVATE, 2, NULL");
    cr_assert_str_eq(one(ARG_FUTEX_OP, decode_futex_op, bitset, false, 0, 1),
        "FUTEX_WAIT_BITSET|FUTEX_CLOCK_REALTIME, 0, NULL, 0xffffffff");
    cr_assert_str_eq(one(ARG_FUTEX_OP, decode_futex_op, unknown, false, 0, 1), "0x63, 1");
}

Test(more, flags_of_other_calls)
{
    uint64_t args[6] = {0x80, 3, 1, 0x4000, 2, 0x4100};

    cr_assert_str_eq(one(ARG_WAIT_OPTIONS, decode_wait_options, args, false, 0, 4), "WUNTRACED");
    cr_assert_str_eq(one(ARG_MREMAP_FLAGS, decode_mremap_flags, args, false, 0, 2), "MREMAP_MAYMOVE");
    cr_assert_str_eq(one(ARG_MADVISE_ADVICE, decode_madvise_advice, args, false, 0, 3), "0x4000 /* MADV_??? */");
    cr_assert_str_eq(one(ARG_STATX_FLAGS, decode_statx_flags, args, false, 0, 5),
        "AT_STATX_DONT_SYNC|AT_SYMLINK_NOFOLLOW");
    cr_assert_str_eq(one(ARG_FADVISE_ADVICE, decode_fadvise_advice, args, false, 0, 4), "POSIX_FADV_SEQUENTIAL");
    cr_assert_str_eq(one(ARG_CLOCKID, decode_clockid, args, false, 0, 2), "CLOCK_MONOTONIC");
    cr_assert_str_eq(one(ARG_TIMER_FLAGS, decode_timer_flags, args, false, 0, 2), "TIMER_ABSTIME");
    cr_assert_str_eq(one(ARG_SEEK_WHENCE, decode_seek_whence, args, false, 0, 4), "SEEK_END");
    cr_assert_str_eq(one(ARG_RANDOM_FLAGS, decode_random_flags, args, false, 0, 4), "GRND_RANDOM");
    cr_assert_str_eq(one(ARG_PIPE_FLAGS, decode_pipe_flags, args, false, 0, 3), "O_DIRECT");
    cr_assert_str_eq(one(ARG_SIGMASK_HOW, decode_sigmask_how, args, false, 0, 4), "SIG_SETMASK");
}
