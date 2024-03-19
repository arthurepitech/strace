/*
** EPITECH PROJECT, 2024
** strace
** File description:
** detect_architecture
*/

#include "../include/strace.h"

void detect_architecture(t_strace_info *info)
{
    #ifdef __x86_64__
        info->arch = ARCH_X86_64;
    #elif defined(__i386__)
        info->arch = ARCH_X86;
    #elif defined(__arm__)
        info->arch = ARCH_ARM;
    #elif defined(__aarch64__)
        info->arch = ARCH_ARM64;
    #else
        info->arch = ARCH_UNKNOWN;
    #endif
}
