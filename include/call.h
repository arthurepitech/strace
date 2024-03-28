/*
** EPITECH PROJECT, 2024
** strace
** File description:
** One system call of the traced process, from its entry to its return
*/

#ifndef CALL_H_
    #define CALL_H_

    #include <stdbool.h>
    #include <stdint.h>
    #include <sys/types.h>
    #include "arch.h"
    #include "buffer.h"
    #include "syscall_table.h"

    #define ERRNO_MAX 4095

typedef struct call_s {
    pid_t pid;
    abi_t abi;
    long number;
    const syscall_desc_t *desc;
    uint64_t args[SYSCALL_MAX_ARGS];
    uint64_t pc;
    uint64_t sp;
    const char *interrupted;
    long result;
    bool returned;
    buffer_t text[SYSCALL_MAX_ARGS];
    bool shown[SYSCALL_MAX_ARGS];
} call_t;

void call_init(call_t *call);
void call_free(call_t *call);
void call_start(call_t *call, pid_t pid, abi_t abi, long number,
    const uint64_t args[SYSCALL_MAX_ARGS]);
bool call_failed(const call_t *call);
int call_errno(const call_t *call);
uint64_t call_word(const call_t *call, uint64_t value);
size_t call_word_size(const call_t *call);

/* decode.c: the -s representation of each argument */
void decode_entry(call_t *call);
void decode_exit(call_t *call);
bool decoded_after(const call_t *call, size_t index);

/*
** printer.c: the line of a call, in two parts like strace writes it: what is
** known before the call runs, then the rest once it returned. column is
** the length of the line before the rest.
*/
void print_prefix(const call_t *call, bool detailed, buffer_t *line);
void print_rest(const call_t *call, bool detailed, buffer_t *line,
    size_t column);
void print_call(const call_t *call, bool detailed, buffer_t *line);

#endif /* !CALL_H_ */
