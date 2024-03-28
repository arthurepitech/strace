/*
** EPITECH PROJECT, 2024
** strace
** File description:
** The registers of the traced process, and the instruction it runs next
*/

#include <sys/ptrace.h>
#include "abi.h"
#include "arch.h"
#include "tracee.h"

bool regs_fetch(pid_t pid, regs_t *regs)
{
    return ptrace(PTRACE_GETREGS, pid, NULL, &regs->raw) == 0;
}

/* syscall enters the kernel on x86-64; the ABI may know other instructions. */
insn_kind_t insn_classify(const uint8_t *code, size_t size)
{
    if (size >= 2 && code[0] == 0x0f && code[1] == 0x05)
        return INSN_SYSCALL;
    return abi_kernel_entry(code, size);
}

size_t insn_fetch(pid_t pid, uint64_t pc, uint8_t code[INSN_PEEK_SIZE])
{
    return tracee_read_partial(pid, pc, code, INSN_PEEK_SIZE);
}
