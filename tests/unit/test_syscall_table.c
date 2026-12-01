/*
** EPITECH PROJECT, 2024
** strace
** File description:
** The generated system call table of x86-64
*/

#include <criterion/criterion.h>
#include <string.h>
#include "syscall_table.h"

static void assert_call(abi_t abi, long number, const char *name, int nargs)
{
    const syscall_desc_t *desc = syscall_lookup(abi, number);

    cr_assert_not_null(desc, "%s", name);
    cr_assert_str_eq(desc->name, name);
    cr_assert_eq(desc->nargs, nargs, "%s", name);
}

Test(syscall_table, x86_64)
{
    assert_call(ABI_X86_64, 0, "read", 3);
    assert_call(ABI_X86_64, 1, "write", 3);
    assert_call(ABI_X86_64, 9, "mmap", 6);
    assert_call(ABI_X86_64, 59, "execve", 3);
    assert_call(ABI_X86_64, 231, "exit_group", 1);
    assert_call(ABI_X86_64, 257, "openat", 4);
    assert_call(ABI_X86_64, 334, "rseq", 4);
    assert_call(ABI_X86_64, 435, "clone3", 2);
    cr_assert_eq(syscall_lookup(ABI_X86_64, 0)->ret, RET_INT);
    cr_assert_eq(syscall_lookup(ABI_X86_64, 12)->ret, RET_HEX);
    cr_assert_eq(syscall_lookup(ABI_X86_64, 60)->ret, RET_NONE);
}

Test(syscall_table, unknown_numbers)
{
    cr_assert_null(syscall_lookup(ABI_X86_64, -1));
    cr_assert_null(syscall_lookup(ABI_X86_64, 400));
    cr_assert_null(syscall_lookup(ABI_X86_64, 100000));
}

Test(syscall_table, names)
{
    cr_assert_eq(syscall_number(ABI_X86_64, "restart_syscall"), 219);
    cr_assert_eq(syscall_number(ABI_X86_64, "no_such_call"), -1);
}

Test(syscall_table, every_entry_is_consistent)
{
    for (long n = 0; n < 1024; n++) {
        const syscall_desc_t *desc = syscall_lookup(ABI_X86_64, n);

        if (desc == NULL)
            continue;
        cr_assert_leq(desc->nargs, SYSCALL_MAX_ARGS, "%s", desc->name);
        cr_assert_gt(strlen(desc->name), 0);
        for (int i = 0; i < desc->nargs; i++)
            cr_assert_lt(desc->args[i], ARG_KIND_COUNT, "%s", desc->name);
    }
}
