/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Signals, program arguments, child processes, fcntl and ioctl
*/

#include <inttypes.h>
#include <string.h>
#include "constants.h"
#include "decoders.h"
#include "format.h"
#include "printer.h"
#include "tracee.h"

    #define SIGSET_BYTES 8
    #define SA_RESTORER_FLAG 0x04000000
    #define CLONE_SETTLS 0x00080000
    #define CLONE_PARENT_SETTID 0x00100000
    #define CLONE_CHILD_CLEARTID 0x00200000
    #define CLONE_CHILD_SETTID 0x01000000
    #define FRAME_UC_SIGMASK_64 296
    #define FRAME_UC_SIGMASK_32 248

void decode_signal(call_t *call, size_t index, buffer_t *out)
{
    format_signal(out, (int)call->args[index]);
}

/* The size of the set is the fourth argument of rt_sigprocmask/rt_sigaction. */
static void format_sigset_at(call_t *call, uint64_t address, buffer_t *out)
{
    uint8_t mask[SIGSET_BYTES];
    uint64_t size = call->args[3];

    if (address == 0) {
        buffer_append(out, "NULL");
        return;
    }
    if (size < call_word_size(call) || size > SIGSET_BYTES
        || !tracee_read(call->pid, address, mask, (size_t)size)) {
        format_pointer(out, address);
        return;
    }
    format_sigmask(out, mask, (size_t)size);
}

void decode_sigset_in(call_t *call, size_t index, buffer_t *out)
{
    format_sigset_at(call, call->args[index], out);
}

void decode_sigset_out(call_t *call, size_t index, buffer_t *out)
{
    if (call_failed(call) || !call->returned)
        format_pointer(out, call->args[index]);
    else
        format_sigset_at(call, call->args[index], out);
}

static bool read_sigaction(call_t *call, uint64_t address, uint64_t fields[3],
    uint8_t mask[SIGSET_BYTES])
{
    uint32_t narrow[5];

    if (call->abi == ABI_X86_64) {
        uint64_t wide[4];

        if (!tracee_read(call->pid, address, wide, sizeof(wide)))
            return false;
        memcpy(fields, wide, 3 * sizeof(uint64_t));
        memcpy(mask, &wide[3], SIGSET_BYTES);
        return true;
    }
    if (!tracee_read(call->pid, address, narrow, sizeof(narrow)))
        return false;
    for (size_t i = 0; i < 3; i++)
        fields[i] = narrow[i];
    memcpy(mask, &narrow[3], SIGSET_BYTES);
    return true;
}

static void format_sigaction(call_t *call, uint64_t address, buffer_t *out)
{
    uint64_t fields[3];
    uint8_t mask[SIGSET_BYTES];

    if (address == 0) {
        buffer_append(out, "NULL");
        return;
    }
    if (!read_sigaction(call, address, fields, mask)) {
        format_pointer(out, address);
        return;
    }
    buffer_append(out, "{sa_handler=");
    format_sa_handler(out, fields[0]);
    buffer_append(out, ", sa_mask=");
    format_sigmask(out, mask, SIGSET_BYTES);
    buffer_append(out, ", sa_flags=");
    format_sa_flags(out, fields[1]);
    if (fields[1] & SA_RESTORER_FLAG) {
        buffer_append(out, ", sa_restorer=");
        format_pointer(out, fields[2]);
    }
    buffer_append_char(out, '}');
}

void decode_sigaction_in(call_t *call, size_t index, buffer_t *out)
{
    format_sigaction(call, call->args[index], out);
}

void decode_sigaction_out(call_t *call, size_t index, buffer_t *out)
{
    if (call_failed(call) || !call->returned)
        format_pointer(out, call->args[index]);
    else
        format_sigaction(call, call->args[index], out);
}

/*
** rt_sigreturn takes no argument: strace shows the mask it restores, read
** in the signal frame. The handler's ret popped the return address, so the
** stack pointer is at the ucontext (x86-64), or at the signal number before
** pinfo, puc, siginfo and the ucontext (i386).
*/
void decode_sigreturn_mask(call_t *call, size_t index, buffer_t *out)
{
    uint8_t mask[SIGSET_BYTES];
    uint64_t offset = call->abi == ABI_X86_64 ? FRAME_UC_SIGMASK_64
        : FRAME_UC_SIGMASK_32;

    (void)index;
    buffer_append(out, "{mask=");
    if (tracee_read(call->pid, call->sp + offset, mask, sizeof(mask)))
        format_sigmask(out, mask, sizeof(mask));
    else
        format_pointer(out, call->sp + offset);
    buffer_append_char(out, '}');
}

static bool read_word(call_t *call, uint64_t address, uint64_t *word)
{
    size_t size = call_word_size(call);

    *word = 0;
    return tracee_read(call->pid, address, word, size);
}

void decode_argv(call_t *call, size_t index, buffer_t *out)
{
    uint64_t address = call->args[index];
    uint64_t pointer = 0;
    size_t count = 0;

    if (address == 0 || !read_word(call, address, &pointer)) {
        format_pointer(out, address);
        return;
    }
    buffer_append_char(out, '[');
    for (; read_word(call, address + count * call_word_size(call), &pointer)
        && pointer != 0; count++) {
        if (count > 0)
            buffer_append(out, ", ");
        if (count >= STRING_LIMIT) {
            buffer_append(out, "...");
            break;
        }
        format_tracee_string(call, pointer, STRING_LIMIT, out);
    }
    buffer_append_char(out, ']');
}

/* The environment is only counted: envp /\* 12 vars *\/. */
void decode_envp(call_t *call, size_t index, buffer_t *out)
{
    uint64_t address = call->args[index];
    uint64_t pointer = 0;
    size_t count = 0;

    format_pointer(out, address);
    if (address == 0 || !read_word(call, address, &pointer))
        return;
    while (read_word(call, address + count * call_word_size(call), &pointer)
        && pointer != 0)
        count++;
    buffer_printf(out, " /* %zu var%s */", count, count == 1 ? "" : "s");
}

/* strace names the signal of a wait status whatever the style of constants. */
static void format_wait_status(buffer_t *out, int status)
{
    if ((status & 0xff) == 0x7f) {
        buffer_append(out, "[{WIFSTOPPED(s) && WSTOPSIG(s) == ");
        format_signal_name(out, (status >> 8) & 0x7f);
        buffer_append(out, "}]");
    } else if ((status & 0x7f) != 0) {
        buffer_append(out, "[{WIFSIGNALED(s) && WTERMSIG(s) == ");
        format_signal_name(out, status & 0x7f);
        buffer_append(out, status & 0x80 ? " && WCOREDUMP(s)}]" : "}]");
    } else {
        buffer_printf(out, "[{WIFEXITED(s) && WEXITSTATUS(s) == %d}]",
            (status >> 8) & 0xff);
    }
}

void decode_wait_status_out(call_t *call, size_t index, buffer_t *out)
{
    int status = 0;

    if (!call->returned || call_failed(call) || call->result == 0) {
        format_pointer(out, call->args[index]);
        return;
    }
    if (read_or_address(call, call->args[index], &status, sizeof(status), out))
        format_wait_status(out, status);
}

/*
** clone(flags, stack, parent_tid, child_tid, tls) on x86. strace names the
** fields and leaves out the ones the flags do not use.
*/
void decode_clone(call_t *call, size_t index, buffer_t *out)
{
    uint64_t flags = call->args[0];

    (void)index;
    buffer_append(out, "child_stack=");
    format_pointer(out, call->args[1]);
    buffer_append(out, ", flags=");
    format_clone_flags(out, flags);
    if (flags & CLONE_PARENT_SETTID) {
        buffer_append(out, ", parent_tid=");
        format_pointer(out, call->args[2]);
    }
    if (flags & (CLONE_CHILD_SETTID | CLONE_CHILD_CLEARTID)) {
        buffer_append(out, ", child_tidptr=");
        format_pointer(out, call->args[3]);
    }
    if (flags & CLONE_SETTLS) {
        buffer_append(out, ", tls=");
        format_pointer(out, call->args[4]);
    }
}

/* Names the interrupted call when the tracer saw it, like strace. */
void decode_restart(call_t *call, size_t index, buffer_t *out)
{
    (void)index;
    buffer_printf(out, "<... resuming interrupted %s ...>",
        call->interrupted != NULL ? call->interrupted : "call");
}

/* ARCH_GET_FS and ARCH_GET_GS store the base at the address given. */
void decode_arch_prctl_addr(call_t *call, size_t index, buffer_t *out)
{
    uint64_t code = call->args[0];
    uint64_t base = 0;

    if ((code == 0x1003 || code == 0x1004) && call->returned
        && !call_failed(call)
        && tracee_read(call->pid, call->args[index], &base, sizeof(base))) {
        buffer_append_char(out, '[');
        format_pointer(out, base);
        buffer_append_char(out, ']');
        return;
    }
    format_pointer(out, call->args[index]);
}

void decode_fcntl_cmd(call_t *call, size_t index, buffer_t *out)
{
    format_fcntl_command(out, (uint32_t)call->args[index]);
}

/* The third argument exists only for some commands. */
void decode_fcntl_arg(call_t *call, size_t index, buffer_t *out)
{
    uint32_t command = (uint32_t)call->args[1];

    switch (command) {
    case 0: case 1030: case 8: case 10: case 1031:
        decode_int(call, index, out);
        break;
    case 2:
        format_fd_flags(out, (uint32_t)call->args[index]);
        break;
    case 4:
        format_open_flags(out, (uint32_t)call->args[index]);
        break;
    case 1: case 3: case 9: case 11: case 1025: case 1032: case 1034:
        call->shown[index] = false;
        break;
    default:
        format_pointer(out, call->args[index]);
        break;
    }
}

void format_fcntl_result(buffer_t *out, const call_t *call)
{
    uint32_t command = (uint32_t)call->args[1];
    uint64_t value = call_word(call, (uint64_t)call->result);

    if (command == 1 && value != 0) {
        buffer_printf(out, "%#" PRIx64 " (flags ", value);
        format_fd_flags(out, value);
        buffer_append_char(out, ')');
    } else if (command == 3) {
        buffer_printf(out, "%#" PRIx64 " (flags ", value);
        format_open_flags(out, value);
        buffer_append_char(out, ')');
    } else {
        buffer_printf(out, "%ld", call->result);
    }
}

void decode_ioctl_request(call_t *call, size_t index, buffer_t *out)
{
    format_ioctl_request(out, (uint32_t)call->args[index]);
}

/* struct winsize: rows, columns, then pixel sizes. */
static void format_winsize(call_t *call, size_t index, buffer_t *out)
{
    uint16_t size[4];

    if (read_or_address(call, call->args[index], size, sizeof(size), out))
        buffer_printf(out, "{ws_row=%u, ws_col=%u, ws_xpixel=%u, ws_ypixel=%u}",
            size[0], size[1], size[2], size[3]);
}

void decode_ioctl_arg(call_t *call, size_t index, buffer_t *out)
{
    uint32_t request = (uint32_t)call->args[1];

    bool done = call->returned && !call_failed(call);

    if (request == 0x5413 && done) {
        format_winsize(call, index, out);
        return;
    }
    if ((request == 0x5401 && done)
        || (request >= 0x5402 && request <= 0x5404)) {
        format_termios(call, call->args[index], out);
        return;
    }
    format_pointer(out, call->args[index]);
}
