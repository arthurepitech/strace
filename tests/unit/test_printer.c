/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Whole lines: hexadecimal mode, detailed mode, results and errors
*/

#include <criterion/criterion.h>
#include "call_helpers.h"

static call_t call;
static buffer_t line;

static void setup(void)
{
    buffer_init(&line);
    call_init(&call);
}

static void teardown(void)
{
    call_free(&call);
    buffer_free(&line);
}

TestSuite(printer, .init = setup, .fini = teardown);

static const char *raw(const char *name, const uint64_t args[6],
    bool returned, long result)
{
    call_start(&call, 1, ABI_X86_64, syscall_number(ABI_X86_64, name), args);
    call.returned = returned;
    call.result = result;
    buffer_clear(&line);
    print_call(&call, false, &line);
    return buffer_text(&line);
}

Test(printer, hexadecimal_mode_like_the_subject)
{
    uint64_t write_args[6] = {1, 0x7ef23a43, 4, 0, 0, 0};
    uint64_t exit_args[6] = {0, 0, 0, 0, 0, 0};
    uint64_t open_args[6] = {(uint64_t)-100, 0x1000, 0, 0, 0, 0};

    cr_assert_str_eq(raw("write", write_args, true, 4),
        "write(0x1, 0x7ef23a43, 0x4) = 0x4");
    cr_assert_str_eq(raw("exit_group", exit_args, false, 0),
        "exit_group(0) = ?");
    cr_assert_str_eq(raw("openat", open_args, true, -2),
        "openat(0xffffffffffffff9c, 0x1000, 0, 0) = 0xfffffffffffffffe");
    cr_assert_str_eq(raw("getpid", exit_args, true, 42), "getpid() = 0x2a");
    cr_assert_str_eq(raw("rt_sigreturn", exit_args, true, 0),
        "rt_sigreturn() = 0");
}

/* Zero has no 0x prefix, as in strace -e raw=all (printf's %#x). */
Test(printer, hexadecimal_zero)
{
    uint64_t args[6] = {0, 0, 0, 0, 0, 0};

    cr_assert_str_eq(raw("close", args, true, 0), "close(0) = 0");
}

Test(printer, unknown_number)
{
    uint64_t args[6] = {1, 2, 3, 4, 5, 6};

    call_start(&call, 1, ABI_X86_64, 999, args);
    call.returned = true;
    call.result = -38;
    print_call(&call, false, &line);
    cr_assert_str_eq(buffer_text(&line), "syscall_0x3e7(0x1, 0x2, 0x3, 0x4, "
        "0x5, 0x6) = 0xffffffffffffffda");
    buffer_clear(&line);
    decode_entry(&call);
    print_call(&call, true, &line);
    cr_assert_str_eq(buffer_text(&line), "syscall_0x3e7(0x1, 0x2, 0x3, 0x4, "
        "0x5, 0x6) = -1 ENOSYS (Function not implemented)");
}

Test(printer, detailed_alignment_and_errors)
{
    uint64_t close_args[6] = {3, 0, 0, 0, 0, 0};
    uint64_t bad_args[6] = {42, 0, 0, 0, 0, 0};

    cr_assert_str_eq(run_call(&call, &line, "close", close_args, true, 0),
        "close(3)                                = 0");
    cr_assert_str_eq(run_call(&call, &line, "close", bad_args, true, -9),
        "close(42)                               = -1 EBADF (Bad file "
        "descriptor)");
}

Test(printer, interrupted_and_never_returning)
{
    uint64_t args[6] = {0, 0, 0, 0, 0, 0};

    cr_assert_str_eq(run_call(&call, &line, "pause", args, true, -514),
        "pause()                                 = ? ERESTARTNOHAND (To be "
        "restarted if no handler)");
    cr_assert_str_eq(run_call(&call, &line, "exit_group", args, false, 0),
        "exit_group(0)                           = ?");
    cr_assert_str_eq(run_call(&call, &line, "exit_group", args, true, 0),
        "exit_group(0)                           = ?");
}

Test(printer, hexadecimal_results)
{
    uint64_t args[6] = {0, 0, 0, 0, 0, 0};

    cr_assert_str_eq(run_call(&call, &line, "brk", args, true, 0x555555559000),
        "brk(NULL)                               = 0x555555559000");
}
