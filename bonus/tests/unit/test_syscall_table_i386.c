/*
** EPITECH PROJECT, 2024
** strace
** File description:
** The generated system call table of i386 (bonus: 32-bit programs)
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

Test(syscall_table_i386, known_calls)
{
    assert_call(ABI_I386, 1, "exit", 1);
    assert_call(ABI_I386, 3, "read", 3);
    assert_call(ABI_I386, 4, "write", 3);
    assert_call(ABI_I386, 192, "mmap2", 6);
    assert_call(ABI_I386, 243, "set_thread_area", 1);
    assert_call(ABI_I386, 252, "exit_group", 1);
}

Test(syscall_table_i386, unknown_numbers_and_names)
{
    cr_assert_null(syscall_lookup(ABI_I386, 1000));
    cr_assert_null(syscall_lookup(ABI_I386, -1));
    cr_assert_eq(syscall_number(ABI_I386, "restart_syscall"), 0);
    cr_assert_eq(syscall_number(ABI_I386, "mmap2"), 192);
    cr_assert_eq(syscall_number(ABI_I386, "no_such_call"), -1);
}

Test(syscall_table_i386, every_entry_is_consistent)
{
    for (long n = 0; n < 1024; n++) {
        const syscall_desc_t *desc = syscall_lookup(ABI_I386, n);

        if (desc == NULL)
            continue;
        cr_assert_leq(desc->nargs, SYSCALL_MAX_ARGS, "%s", desc->name);
        cr_assert_gt(strlen(desc->name), 0);
        for (int i = 0; i < desc->nargs; i++)
            cr_assert_lt(desc->args[i], ARG_KIND_COUNT, "%s", desc->name);
    }
}
