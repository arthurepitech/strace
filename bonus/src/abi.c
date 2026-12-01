/*
** EPITECH PROJECT, 2024
** strace
** File description:
** The i386 conventions next to the x86-64 ones (bonus: 32-bit programs)
*/

#include <stdbool.h>
#include "abi.h"
#include "arch.h"
#include "kernel_types.h"
#include "tracee.h"

    #define USER32_CS 0x23

/* bonus/src/syscall_table_i386.c, generated */
extern const syscall_table_t SYSCALLS_I386;

static void decode_stat64_out(call_t *call, size_t index, buffer_t *out)
{
    kernel_stat64_t st;

    if (output_unavailable(call, index, out)
        || !read_or_address(call, call->args[index], &st, sizeof(st), out))
        return;
    format_stat_fields(out, st.mode, st.rdev, st.size);
}

/* The native timespec of the call: wide on x86-64, 32-bit on i386. */
static void decode_native_timespec_in(call_t *call, size_t index,
    buffer_t *out)
{
    decode_timespec(call, index, out, call->abi == ABI_X86_64);
}

static void decode_native_timespec_out(call_t *call, size_t index,
    buffer_t *out)
{
    decode_timespec_result(call, index, out, call->abi == ABI_X86_64);
}

static void format_id(buffer_t *out, uint32_t value)
{
    if (value == UINT32_MAX)
        buffer_append(out, "-1");
    else
        buffer_printf(out, "%u", value);
}

/*
** set_thread_area: the descriptor as the program passed it (entry_number -1
** asks the kernel to choose one), then the number chosen after the result.
*/
static void decode_user_desc(call_t *call, size_t index, buffer_t *out)
{
    kernel_user_desc_t desc;

    if (!read_or_address(call, call->args[index], &desc, sizeof(desc), out))
        return;
    buffer_append(out, "{entry_number=");
    format_id(out, desc.entry_number);
    buffer_printf(out, ", base_addr=%#08x, limit=%#08x, seg_32bit=%u, "
        "contents=%u, read_exec_only=%u, limit_in_pages=%u, "
        "seg_not_present=%u, useable=%u}", desc.base_addr, desc.limit,
        desc.flags & 1, (desc.flags >> 1) & 3, (desc.flags >> 3) & 1,
        (desc.flags >> 4) & 1, (desc.flags >> 5) & 1, (desc.flags >> 6) & 1);
}

static void format_thread_area_result(buffer_t *out, const call_t *call)
{
    uint32_t entry = 0;

    buffer_printf(out, "%ld", call->result);
    if (tracee_read(call->pid, call->args[0], &entry, sizeof(entry)))
        buffer_printf(out, " (entry_number=%u)", entry);
}

static const decoder_entry_t compat_decoders[] = {
    [ARG_STAT64_OUT] = {decode_stat64_out, AFTER},
    [ARG_TIMESPEC32_IN] = {decode_native_timespec_in, BEFORE},
    [ARG_TIMESPEC32_OUT] = {decode_native_timespec_out, AFTER},
    [ARG_USER_DESC] = {decode_user_desc, BEFORE},
};

static void i386_args(uint64_t args[SYSCALL_MAX_ARGS], uint32_t ebx,
    uint32_t ecx, uint32_t edx, uint32_t esi, uint32_t edi)
{
    args[0] = ebx;
    args[1] = ecx;
    args[2] = edx;
    args[3] = esi;
    args[4] = edi;
}

/*
** int $0x80 takes the sixth argument in ebp. sysenter and syscall are only
** used from the vDSO (__kernel_vsyscall), which pushed ebp on the stack
** before reusing the register.
*/
static uint64_t i386_sixth_arg(pid_t pid, insn_kind_t kind, uint32_t ebp,
    uint32_t esp)
{
    uint32_t saved = 0;

    if (kind == INSN_INT80 || !tracee_read(pid, esp, &saved, sizeof(saved)))
        return ebp;
    return saved;
}

#if defined(__x86_64__)

/* A 32-bit process runs with the compatibility code segment selector. */
abi_t regs_abi(const regs_t *regs, insn_kind_t kind)
{
    return kind == INSN_INT80 || regs->raw.cs == USER32_CS ? ABI_I386
        : ABI_X86_64;
}

void regs_syscall_args(pid_t pid, const regs_t *regs, insn_kind_t kind,
    uint64_t args[SYSCALL_MAX_ARGS])
{
    if (regs_abi(regs, kind) != ABI_I386) {
        regs_args_64(regs, args);
        return;
    }
    i386_args(args, (uint32_t)regs->raw.rbx, (uint32_t)regs->raw.rcx,
        (uint32_t)regs->raw.rdx, (uint32_t)regs->raw.rsi,
        (uint32_t)regs->raw.rdi);
    args[5] = i386_sixth_arg(pid, kind, (uint32_t)regs->raw.rbp,
        (uint32_t)regs->raw.rsp);
}

#else

abi_t regs_abi(const regs_t *regs, insn_kind_t kind)
{
    (void)regs;
    (void)kind;
    return ABI_I386;
}

void regs_syscall_args(pid_t pid, const regs_t *regs, insn_kind_t kind,
    uint64_t args[SYSCALL_MAX_ARGS])
{
    i386_args(args, (uint32_t)regs->raw.ebx, (uint32_t)regs->raw.ecx,
        (uint32_t)regs->raw.edx, (uint32_t)regs->raw.esi,
        (uint32_t)regs->raw.edi);
    args[5] = i386_sixth_arg(pid, kind, (uint32_t)regs->raw.ebp,
        (uint32_t)regs->raw.esp);
}

#endif

/* The i386 instructions that enter the kernel: int $0x80 and sysenter. */
insn_kind_t abi_kernel_entry(const uint8_t *code, size_t size)
{
    if (size < 2)
        return INSN_OTHER;
    if (code[0] == 0xcd && code[1] == 0x80)
        return INSN_INT80;
    if (code[0] == 0x0f && code[1] == 0x34)
        return INSN_SYSENTER;
    return INSN_OTHER;
}

const syscall_table_t *abi_syscalls(abi_t abi)
{
    return abi == ABI_I386 ? &SYSCALLS_I386 : &SYSCALLS_X86_64;
}

const decoder_entry_t *abi_decoder(uint8_t kind)
{
    if (kind >= sizeof(compat_decoders) / sizeof(compat_decoders[0])
        || compat_decoders[kind].decode == NULL)
        return NULL;
    return &compat_decoders[kind];
}

bool abi_format_result(buffer_t *line, const call_t *call)
{
    if (call->desc == NULL || call->desc->ret != RET_THREAD_AREA)
        return false;
    format_thread_area_result(line, call);
    return true;
}
