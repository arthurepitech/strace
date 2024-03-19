/*
** EPITECH PROJECT, 2024
** strace
** File description:
** check_arguments
*/

#include "../include/strace.h"

static void init_info(t_strace_info *info, int argc, char **argv)
{
    info->option_p = false;
    info->option_s = false;
    info->pid = -1;
    info->command = NULL;
    info->argc = argc;
    info->argv = argv;
    info->arch = ARCH_UNKNOWN;
}

static void validate_pid(int pid)
{
    if (pid <= 0) {
        fprintf(stderr, "Invalid PID.\n");
        exit(EXIT_FAILURE);
    }
}

static int parse_argument(t_strace_info *info, int i)
{
    char *arg = info->argv[i];

    if (strcmp(arg, "-p") == 0) {
        info->option_p = true;
        if (i + 1 < info->argc) {
            i++;
            info->pid = atoi(info->argv[i]);
            validate_pid(info->pid);
        } else {
            fprintf(stderr, "Option -p requires a PID.\n");
            exit(EXIT_FAILURE);
        }
    } else if (strcmp(arg, "-s") == 0) {
        info->option_s = true;
    } else {
        info->command = arg;
    }
    return i;
}

void check_arguments(int argc, char **argv, t_strace_info *info)
{
    init_info(info, argc, argv);
    for (int i = 1; i < argc; i++)
        i = parse_argument(info, i);
    if (!info->option_p && info->command == NULL) {
        fprintf(stderr, "Either a PID with -p or a command is required.\n");
        exit(EXIT_FAILURE);
    }
}
