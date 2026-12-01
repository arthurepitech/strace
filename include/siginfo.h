/*
** EPITECH PROJECT, 2024
** strace
** File description:
** The details of a delivered signal: {si_signo=SIGCHLD, si_code=...}
*/

#ifndef SIGINFO_H_
    #define SIGINFO_H_

    #include <signal.h>
    #include "buffer.h"

void format_siginfo(buffer_t *out, const siginfo_t *info);

#endif /* !SIGINFO_H_ */
