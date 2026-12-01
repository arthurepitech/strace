/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Command line parsing: options stop at the command, like strace
*/

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "options.h"

void options_usage(const char *program, int fd)
{
    dprintf(fd, "USAGE: %s [-s] [-p <pid>|<command>]\n", program);
}

static bool parse_pid(const char *text, pid_t *pid)
{
    char *end = NULL;
    long value = 0;

    errno = 0;
    value = strtol(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' || value <= 0
        || value > INT_MAX)
        return false;
    *pid = (pid_t)value;
    return true;
}

static options_status_t option_error(const char *program, const char *message,
    const char *detail)
{
    if (detail != NULL)
        fprintf(stderr, "%s: %s '%s'\n", program, message, detail);
    else
        fprintf(stderr, "%s: %s\n", program, message);
    options_usage(program, STDERR_FILENO);
    return OPTIONS_ERROR;
}

static options_status_t parse_pid_option(int argc, char **argv, int *index,
    options_t *options)
{
    const char *value = argv[*index] + 2;

    if (*value == '\0') {
        if (*index + 1 >= argc)
            return option_error(argv[0], "option requires an argument:", "p");
        *index += 1;
        value = argv[*index];
    }
    if (options->pid != 0)
        return option_error(argv[0], "only one -p is supported", NULL);
    if (!parse_pid(value, &options->pid))
        return option_error(argv[0], "invalid process id", value);
    return OPTIONS_RUN;
}

static options_status_t parse_option(int argc, char **argv, int *index,
    options_t *options)
{
    const char *arg = argv[*index];

    if (strcmp(arg, "--help") == 0 || strcmp(arg, "-h") == 0)
        return OPTIONS_HELP;
    if (strcmp(arg, "-s") == 0) {
        options->detailed = true;
        return OPTIONS_RUN;
    }
    if (strncmp(arg, "-p", 2) == 0)
        return parse_pid_option(argc, argv, index, options);
    return option_error(argv[0], "invalid option", arg);
}

options_status_t options_parse(int argc, char **argv, options_t *options)
{
    options_status_t status = OPTIONS_RUN;
    int index = 1;

    options->program = argc > 0 ? argv[0] : "strace";
    options->detailed = false;
    options->pid = 0;
    options->command = NULL;
    for (; index < argc && argv[index][0] == '-'; index++) {
        if (strcmp(argv[index], "--") == 0) {
            index++;
            break;
        }
        status = parse_option(argc, argv, &index, options);
        if (status != OPTIONS_RUN)
            return status;
    }
    if (index < argc)
        options->command = argv + index;
    if (options->command == NULL && options->pid == 0)
        return option_error(argv[0], "must have a command or -p <pid>", NULL);
    if (options->command != NULL && options->pid != 0)
        return option_error(argv[0], "-p and a command are exclusive", NULL);
    return OPTIONS_RUN;
}
