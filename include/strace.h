/*
** EPITECH PROJECT, 2024
** strace
** File description:
** strace
*/

#pragma once

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "syscall.h"

typedef enum e_architecture {
    ARCH_X86_64,
    ARCH_X86,
    ARCH_ARM,
    ARCH_ARM64,
    ARCH_UNKNOWN
} t_architecture;

typedef struct s_strace_info {
    bool option_p;
    bool option_s;
    int pid;
    char *command;
    int argc;
    char **argv;
    t_architecture arch;
} t_strace_info;

void check_arguments(int argc, char **argv, t_strace_info *info);
void detect_architecture(t_strace_info *info);
void my_trace(t_strace_info *info);
