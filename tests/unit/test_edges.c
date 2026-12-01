/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Edges of the decoders: failed calls, unreadable memory, empty and long
** lists, as strace shows them (no named constant: both builds agree)
*/

#include <criterion/criterion.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include "call.h"
#include "decoders.h"
#include "kernel_types.h"

    #define PTR(p) ((uint64_t)(uintptr_t)(p))
    #define UNMAPPED 0x10

static call_t call;
static buffer_t out;

static void setup(void)
{
    call_init(&call);
    buffer_init(&out);
}

static void teardown(void)
{
    call_free(&call);
    buffer_free(&out);
}

TestSuite(edges, .init = setup, .fini = teardown);

/* One decoder on a call of this process, whose memory it reads. */
static const char *decoded(decoder_t decoder, const char *name,
    const uint64_t args[6], long result, size_t index)
{
    call_start(&call, getpid(), ABI_X86_64, syscall_number(ABI_X86_64, name),
        args);
    call.returned = true;
    call.result = result;
    buffer_clear(&out);
    decoder(&call, index, &out);
    return buffer_text(&out);
}

static const char *address_of(const void *pointer)
{
    static char text[32];

    snprintf(text, sizeof(text), "%#" PRIx64, PTR(pointer));
    return text;
}

/* Two pages, the second one unreadable: the first item fits, the next not. */
static uint8_t *before_unreadable(size_t readable)
{
    uint8_t *pages = mmap(NULL, 8192, PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    cr_assert_neq(pages, MAP_FAILED);
    cr_assert_eq(mprotect(pages + 4096, 4096, PROT_NONE), 0);
    return pages + 4096 - readable;
}

Test(edges, outputs_of_failed_calls_are_addresses)
{
    kernel_stat_t st;
    int fds[2];
    uint64_t stat_args[6] = {3, PTR(&st)};
    uint64_t pipe_args[6] = {PTR(fds)};
    uint64_t read_args[6] = {3, PTR(fds), 8};
    uint64_t uname_args[6] = {0};

    cr_assert_str_eq(decoded(decode_stat_out, "fstat", stat_args, -9, 1),
        address_of(&st));
    cr_assert_str_eq(decoded(decode_pipe_fds_out, "pipe", pipe_args, -24, 0),
        address_of(fds));
    cr_assert_str_eq(decoded(decode_buf_out, "read", read_args, -11, 1),
        address_of(fds));
    cr_assert_str_eq(decoded(decode_dirents_out, "getdents64", read_args, -9,
        1), address_of(fds));
    cr_assert_str_eq(decoded(decode_utsname_out, "uname", uname_args, -14, 0),
        "NULL");
}

Test(edges, unreadable_memory_is_an_address)
{
    uint64_t stat_args[6] = {3, UNMAPPED};
    uint64_t statx_args[6] = {3, PTR(""), 0, 0, UNMAPPED};
    uint64_t uname_args[6] = {UNMAPPED};
    uint64_t write_args[6] = {1, UNMAPPED, 4};
    uint64_t getcwd_args[6] = {UNMAPPED, 64};

    cr_assert_str_eq(decoded(decode_stat_out, "fstat", stat_args, 0, 1), "0x10");
    cr_assert_str_eq(decoded(decode_statx_out, "statx", statx_args, 0, 4),
        "0x10");
    cr_assert_str_eq(decoded(decode_utsname_out, "uname", uname_args, 0, 0),
        "0x10");
    cr_assert_str_eq(decoded(decode_buf_in, "write", write_args, 4, 1), "0x10");
    cr_assert_str_eq(decoded(decode_cwd_out, "getcwd", getcwd_args, 2, 0),
        "0x10");
    cr_assert_str_eq(decoded(decode_cwd_out, "getcwd", getcwd_args, 0, 0),
        "0x10");
}

/* statx shows only the fields its mask says the kernel filled. */
Test(edges, statx_without_type_and_size)
{
    kernel_statx_t stx;
    uint64_t args[6] = {3, PTR(""), 0, 0, PTR(&stx)};

    memset(&stx, 0, sizeof(stx));
    stx.mode = 0100644;
    stx.size = 12;
    cr_assert_str_eq(decoded(decode_statx_out, "statx", args, 0, 4),
        "{stx_mask=0, stx_attributes=0, ...}");
}

Test(edges, sleeps_show_what_was_left_only_when_interrupted)
{
    kernel_timespec64_t left = {1, 2};
    kernel_timespec64_t now = {3, 4};
    uint64_t sleep_args[6] = {0, PTR(&left)};
    uint64_t clock_args[6] = {0, PTR(&now)};
    uint64_t no_left[6] = {0, 0};

    cr_assert_str_eq(decoded(decode_timespec_out, "nanosleep", sleep_args, -4,
        1), "{tv_sec=1, tv_nsec=2}");
    cr_assert_str_eq(decoded(decode_timespec_out, "nanosleep", sleep_args, 0, 1),
        address_of(&left));
    cr_assert_str_eq(decoded(decode_timespec_out, "nanosleep", no_left, -4, 1),
        "NULL");
    cr_assert_str_eq(decoded(decode_timespec_out, "clock_gettime", clock_args,
        0, 1), "{tv_sec=3, tv_nsec=4}");
    cr_assert_str_eq(decoded(decode_timespec_out, "clock_gettime", clock_args,
        -22, 1), address_of(&now));
}

/* wait4 with WNOHANG returns 0 without filling the usage: strace prints NULL. */
Test(edges, usage_of_a_child_not_yet_finished)
{
    uint64_t times[4] = {1, 2, 3, 4};
    uint64_t with_usage[6] = {(uint64_t)-1, 0, 1, PTR(times)};
    uint64_t without[6] = {(uint64_t)-1, 0, 1, 0};

    cr_assert_str_eq(decoded(decode_rusage_out, "wait4", without, 0, 3), "NULL");
    cr_assert_str_eq(decoded(decode_rusage_out, "wait4", with_usage, 0, 3),
        address_of(times));
    cr_assert_str_eq(decoded(decode_rusage_out, "wait4", with_usage, 42, 3),
        "{ru_utime={tv_sec=1, tv_usec=2}, ru_stime={tv_sec=3, tv_usec=4}, ...}");
}

Test(edges, iovecs_null_long_and_cut)
{
    uint64_t many[17][2];
    uint64_t two[2][2] = {{PTR("ab"), 2}, {PTR("cd"), 2}};
    uint8_t *edge = before_unreadable(sizeof(uint64_t[2]));
    uint64_t null_args[6] = {1, 0, 1};
    uint64_t many_args[6] = {1, PTR(many), 17};
    uint64_t two_args[6] = {3, PTR(two), 2};
    uint64_t edge_args[6] = {1, PTR(edge), 2};
    const char *text = NULL;

    for (size_t i = 0; i < 17; i++) {
        many[i][0] = PTR("x");
        many[i][1] = 1;
    }
    memcpy(edge, two[0], sizeof(two[0]));
    cr_assert_str_eq(decoded(decode_iovec_in, "writev", null_args, 0, 1), "NULL");
    text = decoded(decode_iovec_in, "writev", many_args, 17, 1);
    cr_assert(strstr(text, "{iov_base=\"x\", iov_len=1}, ...]") != NULL, "%s", text);
    cr_assert_str_eq(decoded(decode_iovec_out, "readv", two_args, 3, 1),
        "[{iov_base=\"ab\", iov_len=2}, {iov_base=\"c\", iov_len=2}]");
    cr_assert_str_eq(decoded(decode_iovec_out, "readv", two_args, -14, 1),
        address_of(two));
    cr_assert_str_eq(decoded(decode_iovec_in, "writev", edge_args, 2, 1),
        "[{iov_base=\"ab\", iov_len=2}]");
    munmap(edge + sizeof(uint64_t[2]) - 4096, 8192);
}

Test(edges, directory_entries_are_counted)
{
    uint8_t entries[96];
    kernel_dirent64_t entry;
    uint64_t args[6] = {3, PTR(entries), sizeof(entries)};
    char expected[64];

    memset(entries, 0, sizeof(entries));
    memset(&entry, 0, sizeof(entry));
    entry.reclen = 24;
    memcpy(entries, &entry, sizeof(entry));
    memcpy(entries + 24, &entry, sizeof(entry));
    snprintf(expected, sizeof(expected), "%s /* 2 entries */", address_of(entries));
    cr_assert_str_eq(decoded(decode_dirents_out, "getdents64", args, 64, 1),
        expected);
}

Test(edges, addresses_too_short_and_polls_empty_long_and_cut)
{
    struct {
        int32_t fd;
        int16_t events;
        int16_t revents;
    } polls[17];
    uint8_t *edge = before_unreadable(sizeof(polls[0]));
    uint64_t short_address[6] = {3, PTR(polls), 1};
    uint64_t none[6] = {PTR(polls), 0, 0};
    uint64_t many[6] = {PTR(polls), 17, 0};
    uint64_t cut[6] = {PTR(edge), 2, 0};
    const char *text = NULL;

    memset(polls, 0, sizeof(polls));
    polls[0].fd = 3;
    memcpy(edge, &polls[0], sizeof(polls[0]));
    cr_assert_str_eq(decoded(decode_sockaddr_in, "connect", short_address, 0, 1),
        address_of(polls));
    cr_assert_str_eq(decoded(decode_pollfds, "poll", none, 0, 0), "[]");
    text = decoded(decode_pollfds, "poll", many, 0, 0);
    cr_assert(strstr(text, "{fd=0, events=0}, ...]") != NULL, "%s", text);
    cr_assert_str_eq(decoded(decode_pollfds, "poll", cut, 0, 0),
        "[{fd=3, events=0}]");
    munmap(edge + sizeof(polls[0]) - 4096, 8192);
}

Test(edges, failed_calls_and_their_error_number)
{
    call.returned = false;
    call.result = -2;
    cr_assert_not(call_failed(&call));
    cr_assert_eq(call_errno(&call), 0);
    call.returned = true;
    cr_assert(call_failed(&call));
    cr_assert_eq(call_errno(&call), 2);
    call.result = -5000;
    cr_assert_not(call_failed(&call));
}
