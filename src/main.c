/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Entry point
*/

#include <unistd.h>
#include "options.h"
#include "tracer.h"

int main(int argc, char **argv)
{
    options_t options;

    switch (options_parse(argc, argv, &options)) {
    case OPTIONS_HELP:
        options_usage(options.program, STDOUT_FILENO);
        return 0;
    case OPTIONS_ERROR:
        return 84;
    default:
        return tracer_run(&options);
    }
}
