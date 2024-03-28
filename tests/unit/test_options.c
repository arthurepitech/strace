/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Command line parsing
*/

#include <criterion/criterion.h>
#include <criterion/redirect.h>
#include "options.h"

static options_status_t parse(int argc, char **argv, options_t *options)
{
    return options_parse(argc, argv, options);
}

Test(options, command_with_its_own_options)
{
    char *argv[] = {"./strace", "-s", "ls", "-l", "-p", NULL};
    options_t options;

    cr_assert_eq(parse(5, argv, &options), OPTIONS_RUN);
    cr_assert(options.detailed);
    cr_assert_eq(options.pid, 0);
    cr_assert_str_eq(options.command[0], "ls");
    cr_assert_str_eq(options.command[1], "-l");
    cr_assert_str_eq(options.command[2], "-p");
}

Test(options, default_mode_is_hexadecimal)
{
    char *argv[] = {"./strace", "true", NULL};
    options_t options;

    cr_assert_eq(parse(2, argv, &options), OPTIONS_RUN);
    cr_assert_not(options.detailed);
}

Test(options, pid_separate_or_joined)
{
    char *separate[] = {"./strace", "-p", "1234", NULL};
    char *joined[] = {"./strace", "-s", "-p42", NULL};
    options_t options;

    cr_assert_eq(parse(3, separate, &options), OPTIONS_RUN);
    cr_assert_eq(options.pid, 1234);
    cr_assert_null(options.command);
    cr_assert_eq(parse(3, joined, &options), OPTIONS_RUN);
    cr_assert_eq(options.pid, 42);
    cr_assert(options.detailed);
}

Test(options, help)
{
    char *argv[] = {"./strace", "--help", NULL};
    options_t options;

    cr_assert_eq(parse(2, argv, &options), OPTIONS_HELP);
}

Test(options, double_dash_ends_options)
{
    char *argv[] = {"./strace", "--", "-weird-name", NULL};
    options_t options;

    cr_assert_eq(parse(3, argv, &options), OPTIONS_RUN);
    cr_assert_str_eq(options.command[0], "-weird-name");
}

Test(options, errors, .init = cr_redirect_stderr)
{
    char *nothing[] = {"./strace", NULL};
    char *only_s[] = {"./strace", "-s", NULL};
    char *no_pid[] = {"./strace", "-p", NULL};
    char *bad_pid[] = {"./strace", "-p", "12ab", NULL};
    char *zero_pid[] = {"./strace", "-p", "0", NULL};
    char *negative[] = {"./strace", "-p", "-5", NULL};
    char *both[] = {"./strace", "-p", "1", "ls", NULL};
    char *unknown[] = {"./strace", "-x", "ls", NULL};
    char *twice[] = {"./strace", "-p", "1", "-p", "2", NULL};
    options_t options;

    cr_assert_eq(parse(1, nothing, &options), OPTIONS_ERROR);
    cr_assert_eq(parse(2, only_s, &options), OPTIONS_ERROR);
    cr_assert_eq(parse(2, no_pid, &options), OPTIONS_ERROR);
    cr_assert_eq(parse(3, bad_pid, &options), OPTIONS_ERROR);
    cr_assert_eq(parse(3, zero_pid, &options), OPTIONS_ERROR);
    cr_assert_eq(parse(3, negative, &options), OPTIONS_ERROR);
    cr_assert_eq(parse(4, both, &options), OPTIONS_ERROR);
    cr_assert_eq(parse(3, unknown, &options), OPTIONS_ERROR);
    cr_assert_eq(parse(5, twice, &options), OPTIONS_ERROR);
}

Test(options, usage_text, .init = cr_redirect_stdout)
{
    options_usage("./strace", 1);
    fflush(stdout);
    cr_assert_stdout_eq_str("USAGE: ./strace [-s] [-p <pid>|<command>]\n");
}
