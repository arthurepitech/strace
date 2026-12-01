/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Runs or attaches to a process and single-steps it, reporting each call
*/

#ifndef TRACER_H_
    #define TRACER_H_

    #include "options.h"

/* Returns the exit status strace should end with. */
int tracer_run(const options_t *options);

#endif /* !TRACER_H_ */
