/*
** EPITECH PROJECT, 2024
** strace
** File description:
** What depends on the system call conventions strace follows
*/

#ifndef ABI_H_
    #define ABI_H_

    #include <stdbool.h>
    #include <stdint.h>
    #include "buffer.h"
    #include "call.h"
    #include "decoders.h"
    #include "syscall_table.h"

/*
** The program follows the x86-64 conventions (src/abi.c). Tracing 32-bit
** programs is a bonus of the subject: bonus/src/abi.c adds the i386 table,
** the arguments only i386 has, and the result of set_thread_area.
*/
const syscall_table_t *abi_syscalls(abi_t abi);
const decoder_entry_t *abi_decoder(uint8_t kind);
bool abi_format_result(buffer_t *line, const call_t *call);

#endif /* !ABI_H_ */
