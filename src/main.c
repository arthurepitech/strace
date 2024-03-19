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
    if (info.option_p)
        printf("Tracing PID: %d\n", info.pid);
    if (info.option_s)
        printf("Detailed arguments enabled.\n");
    if (info.command)
        printf("Executing command: %s\n", info.command);
    detect_architecture(&info);
    return 0;
}
