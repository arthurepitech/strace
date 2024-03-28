/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Dispatches each argument to its decoder, before or after the call runs
*/

#include "abi.h"
#include "decoders.h"

static const decoder_entry_t decoders[ARG_KIND_COUNT] = {
    [ARG_HEX] = {decode_hex, BEFORE},
    [ARG_PTR] = {decode_ptr, BEFORE},
    [ARG_INT] = {decode_int, BEFORE},
    [ARG_UINT] = {decode_uint, BEFORE},
    [ARG_LONG] = {decode_long, BEFORE},
    [ARG_ULONG] = {decode_ulong, BEFORE},
    [ARG_OCTAL] = {decode_octal, BEFORE},
    [ARG_FD] = {decode_int, BEFORE},
    [ARG_DIRFD] = {decode_dirfd, BEFORE},
    [ARG_PATH] = {decode_path, BEFORE},
    [ARG_STRING] = {decode_string, BEFORE},
    [ARG_BUF_IN] = {decode_buf_in, BEFORE},
    [ARG_BUF_OUT] = {decode_buf_out, AFTER},
    [ARG_OPEN_FLAGS] = {decode_open_flags, BEFORE},
    [ARG_OPEN_MODE] = {decode_open_mode, BEFORE},
    [ARG_ACCESS_MODE] = {decode_access_mode, BEFORE},
    [ARG_AT_FLAGS] = {decode_at_flags, BEFORE},
    [ARG_MMAP_PROT] = {decode_mmap_prot, BEFORE},
    [ARG_MMAP_FLAGS] = {decode_mmap_flags, BEFORE},
    [ARG_SEEK_WHENCE] = {decode_seek_whence, BEFORE},
    [ARG_SIGNAL] = {decode_signal, BEFORE},
    [ARG_SIGMASK_HOW] = {decode_sigmask_how, BEFORE},
    [ARG_SIGSET_IN] = {decode_sigset_in, BEFORE},
    [ARG_SIGSET_OUT] = {decode_sigset_out, AFTER},
    [ARG_SIGACTION_IN] = {decode_sigaction_in, BEFORE},
    [ARG_SIGACTION_OUT] = {decode_sigaction_out, AFTER},
    [ARG_STAT_OUT] = {decode_stat_out, AFTER},
    [ARG_STATX_OUT] = {decode_statx_out, AFTER},
    [ARG_STATX_MASK] = {decode_statx_mask, BEFORE},
    [ARG_STATX_FLAGS] = {decode_statx_flags, BEFORE},
    [ARG_FADVISE_ADVICE] = {decode_fadvise_advice, BEFORE},
    [ARG_TIMESPEC_IN] = {decode_timespec_in, BEFORE},
    [ARG_TIMESPEC_OUT] = {decode_timespec_out, AFTER},
    [ARG_CLOCKID] = {decode_clockid, BEFORE},
    [ARG_TIMER_FLAGS] = {decode_timer_flags, BEFORE},
    [ARG_RLIMIT_RESOURCE] = {decode_rlimit_resource, BEFORE},
    [ARG_RLIMIT_IN] = {decode_rlimit_in, BEFORE},
    [ARG_RLIMIT_OUT] = {decode_rlimit_out, AFTER},
    [ARG_ARCH_PRCTL_CODE] = {decode_arch_prctl_code, BEFORE},
    [ARG_ARCH_PRCTL_ADDR] = {decode_arch_prctl_addr, AFTER},
    [ARG_RANDOM_OUT] = {decode_random_out, AFTER},
    [ARG_RANDOM_FLAGS] = {decode_random_flags, BEFORE},
    [ARG_UTSNAME_OUT] = {decode_utsname_out, AFTER},
    [ARG_ARGV] = {decode_argv, BEFORE},
    [ARG_ENVP] = {decode_envp, BEFORE},
    [ARG_WAIT_STATUS_OUT] = {decode_wait_status_out, AFTER},
    [ARG_WAIT_OPTIONS] = {decode_wait_options, AFTER},
    [ARG_RUSAGE_OUT] = {decode_rusage_out, AFTER},
    [ARG_CLONE_FLAGS] = {decode_hex, BEFORE},
    [ARG_FCNTL_CMD] = {decode_fcntl_cmd, BEFORE},
    [ARG_FCNTL_ARG] = {decode_fcntl_arg, BEFORE},
    [ARG_IOCTL_REQUEST] = {decode_ioctl_request, BEFORE},
    [ARG_IOCTL_ARG] = {decode_ioctl_arg, AFTER},
    [ARG_IOVEC_IN] = {decode_iovec_in, BEFORE},
    [ARG_IOVEC_OUT] = {decode_iovec_out, AFTER},
    [ARG_PIPE_FDS_OUT] = {decode_pipe_fds_out, AFTER},
    [ARG_DIRENTS_OUT] = {decode_dirents_out, AFTER},
    [ARG_STRING_OUT] = {decode_string_out, AFTER},
    [ARG_CWD_OUT] = {decode_cwd_out, AFTER},
    [ARG_SOCKET_FAMILY] = {decode_socket_family, BEFORE},
    [ARG_SOCKET_TYPE] = {decode_socket_type, BEFORE},
    [ARG_SOCKADDR_IN] = {decode_sockaddr_in, BEFORE},
    [ARG_FUTEX_OP] = {decode_futex_op, BEFORE},
    [ARG_PIPE_FLAGS] = {decode_pipe_flags, BEFORE},
    [ARG_MADVISE_ADVICE] = {decode_madvise_advice, BEFORE},
    [ARG_MREMAP_FLAGS] = {decode_mremap_flags, BEFORE},
    [ARG_DUP3_FLAGS] = {decode_pipe_flags, BEFORE},
    [ARG_POLLFDS] = {decode_pollfds, AFTER},
    [ARG_SIGRETURN_MASK] = {decode_sigreturn_mask, BEFORE},
    [ARG_CLONE] = {decode_clone, BEFORE},
    [ARG_RESTART] = {decode_restart, BEFORE},
    [ARG_SKIP] = {decode_skip, BEFORE},
};

/* A kind decoded here, or one only the other ABI has (abi.c), or hex. */
static const decoder_entry_t *entry_of(const call_t *call, size_t index)
{
    uint8_t kind = call->desc != NULL ? call->desc->args[index] : ARG_HEX;
    const decoder_entry_t *entry = NULL;

    if (kind < ARG_KIND_COUNT && decoders[kind].decode != NULL)
        return &decoders[kind];
    entry = abi_decoder(kind);
    return entry != NULL ? entry : &decoders[ARG_HEX];
}

static void decode_phase(call_t *call, phase_t phase)
{
    size_t count = call->desc != NULL ? call->desc->nargs : SYSCALL_MAX_ARGS;
    const decoder_entry_t *entry = NULL;

    for (size_t i = 0; i < count; i++) {
        entry = entry_of(call, i);
        if (entry->phase == phase)
            entry->decode(call, i, &call->text[i]);
    }
}

bool decoded_after(const call_t *call, size_t index)
{
    return entry_of(call, index)->phase == AFTER;
}

void decode_entry(call_t *call)
{
    decode_phase(call, BEFORE);
}

void decode_exit(call_t *call)
{
    decode_phase(call, AFTER);
}
