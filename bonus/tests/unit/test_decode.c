/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Decoders of the detailed mode, on structures of the test process itself
*/

#include <criterion/criterion.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <sys/utsname.h>
#include <time.h>
#include "call_helpers.h"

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

TestSuite(decode, .init = setup, .fini = teardown);

Test(decode, openat_flags_and_mode)
{
    static const char path[] = "/etc/ld.so.cache";
    uint64_t plain[6] = {(uint64_t)AT_FDCWD, PTR(path), O_RDONLY | O_CLOEXEC};
    uint64_t create[6] = {5, PTR(path), O_WRONLY | O_CREAT | O_TRUNC, 0640};

    cr_assert_str_eq(run_call(&call, &line, "openat", plain, true, 3),
        "openat(AT_FDCWD, \"/etc/ld.so.cache\", O_RDONLY|O_CLOEXEC) = 3");
    cr_assert_str_eq(run_call(&call, &line, "openat", create, true, -13),
        "openat(5, \"/etc/ld.so.cache\", O_WRONLY|O_CREAT|O_TRUNC, 0640) = -1 "
        "EACCES (Permission denied)");
}

Test(decode, null_and_unreadable_paths)
{
    uint64_t null_path[6] = {0, 0, 0};
    uint64_t bad_path[6] = {16, 0, 0};

    cr_assert_str_eq(run_call(&call, &line, "access", null_path, true, -14),
        "access(NULL, F_OK)                      = -1 EFAULT (Bad address)");
    cr_assert_str_eq(run_call(&call, &line, "access", bad_path, true, -14),
        "access(0x10, F_OK)                      = -1 EFAULT (Bad address)");
}

Test(decode, write_buffer_is_cut_after_32_bytes)
{
    static const char text[] = "a line longer than thirty two characters\n";
    uint64_t args[6] = {1, PTR(text), sizeof(text) - 1};

    cr_assert_str_eq(run_call(&call, &line, "write", args, true, 41),
        "write(1, \"a line longer than thirty two ch\"..., 41) = 41");
}

Test(decode, read_shows_what_was_read)
{
    static const char data[] = "\177ELF\2\1\1\0\0\0";
    uint64_t args[6] = {3, PTR(data), 832};

    cr_assert_str_eq(run_call(&call, &line, "read", args, true, 10),
        "read(3, \"\\177ELF\\2\\1\\1\\0\\0\\0\", 832)     = 10");
    run_call(&call, &line, "read", args, true, -11);
    cr_assert(strncmp(buffer_text(&line), "read(3, 0x", 10) == 0);
    cr_assert(strstr(buffer_text(&line), ", 832) ") != NULL);
    cr_assert(strstr(buffer_text(&line), "= -1 EAGAIN (Resource temporarily "
        "unavailable)") != NULL);
}
