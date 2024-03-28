/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Recognition of system call instructions: x86-64 has only syscall
*/

#include <criterion/criterion.h>
#include "arch.h"

static insn_kind_t kind(const char *bytes, size_t size)
{
    return insn_classify((const uint8_t *)bytes, size);
}

Test(arch, system_calls)
{
    cr_assert_eq(kind("\x0f\x05", 2), INSN_SYSCALL);
    cr_assert_eq(kind("\xcd\x80", 2), INSN_OTHER);
    cr_assert_eq(kind("\x0f\x34", 2), INSN_OTHER);
    cr_assert_eq(kind("\xcd\x03", 2), INSN_OTHER);
    cr_assert_eq(kind("\x0f", 1), INSN_OTHER);
}

Test(arch, other_instructions)
{
    cr_assert_eq(kind("\xe8\x00\x00\x00\x00", 5), INSN_OTHER);
    cr_assert_eq(kind("\xc3", 1), INSN_OTHER);
    cr_assert_eq(kind("\x0f\x1f", 2), INSN_OTHER);
    cr_assert_eq(kind("", 0), INSN_OTHER);
}
