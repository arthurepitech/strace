/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Command line: ./strace [-s] [-p <pid>|<command>]
*/

#ifndef OPTIONS_H_
    #define OPTIONS_H_

    #include <stdbool.h>
    #include <sys/types.h>

typedef enum options_status_e {
    OPTIONS_RUN,
    OPTIONS_HELP,
    OPTIONS_ERROR
} options_status_t;

typedef struct options_s {
    const char *program;
    bool detailed;
    pid_t pid;
    char **command;
} options_t;

options_status_t options_parse(int argc, char **argv, options_t *options);
void options_usage(const char *program, int fd);

#endif /* !OPTIONS_H_ */
