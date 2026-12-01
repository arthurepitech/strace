/*
** EPITECH PROJECT, 2024
** strace
** File description:
** One system call of the traced process, from its entry to its return
*/

#include <string.h>
#include "call.h"

void call_init(call_t *call)
{
    memset(call, 0, sizeof(*call));
    for (size_t i = 0; i < SYSCALL_MAX_ARGS; i++)
        buffer_init(&call->text[i]);
}

void call_free(call_t *call)
{
    for (size_t i = 0; i < SYSCALL_MAX_ARGS; i++)
        buffer_free(&call->text[i]);
}

void call_start(call_t *call, pid_t pid, abi_t abi, long number,
    const uint64_t args[SYSCALL_MAX_ARGS])
{
    call->pid = pid;
    call->abi = abi;
    call->number = number;
    call->desc = syscall_lookup(abi, number);
    call->result = 0;
    call->returned = false;
    for (size_t i = 0; i < SYSCALL_MAX_ARGS; i++) {
        call->args[i] = call_word(call, args[i]);
        buffer_clear(&call->text[i]);
        call->shown[i] = true;
    }
}

size_t call_word_size(const call_t *call)
{
    return call->abi == ABI_I386 ? 4 : 8;
}

/* Registers of a 32-bit call only hold 32 significant bits. */
uint64_t call_word(const call_t *call, uint64_t value)
{
    return call->abi == ABI_I386 ? (uint32_t)value : value;
}

bool call_failed(const call_t *call)
{
    return call->returned && call->result < 0 && call->result >= -ERRNO_MAX;
}

int call_errno(const call_t *call)
{
    return call_failed(call) ? (int)-call->result : 0;
}
