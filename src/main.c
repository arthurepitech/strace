/*
** EPITECH PROJECT, 2024
** strace
** File description:
** main
*/

#include "../include/strace.h"

int main(int argc, char **argv)
{
    t_strace_info info;

    if (argc < 2) {
        fprintf(stderr, "Usage: ./strace [-s] [-p <pid>|<command>]\n");
        return 84;
    }
    check_arguments(argc, argv, &info);
    detect_architecture(&info);
    if (info.arch == ARCH_UNKNOWN) {
        fprintf(stderr, "Unknown architecture\n");
        return 84;
    } else if (info.arch == ARCH_X86_64) {
        my_trace(&info);
    } else {
        fprintf(stderr, "Architecture not supported\n");
        return 84;
    }
    return 0;
}
