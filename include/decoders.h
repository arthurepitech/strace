/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Argument decoders, one per kind of include/syscall_table.h
*/

#ifndef DECODERS_H_
    #define DECODERS_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include "buffer.h"
    #include "call.h"

typedef void (*decoder_t)(call_t *call, size_t index, buffer_t *out);

/* An argument is decoded before the call runs, or after, from its result. */
typedef enum phase_e {
    BEFORE,
    AFTER
} phase_t;

typedef struct decoder_entry_s {
    decoder_t decode;
    phase_t phase;
} decoder_entry_t;

/* decode_basic.c */
void decode_hex(call_t *call, size_t index, buffer_t *out);
void decode_ptr(call_t *call, size_t index, buffer_t *out);
void decode_int(call_t *call, size_t index, buffer_t *out);
void decode_uint(call_t *call, size_t index, buffer_t *out);
void decode_long(call_t *call, size_t index, buffer_t *out);
void decode_ulong(call_t *call, size_t index, buffer_t *out);
void decode_octal(call_t *call, size_t index, buffer_t *out);
void decode_dirfd(call_t *call, size_t index, buffer_t *out);
void decode_path(call_t *call, size_t index, buffer_t *out);
void decode_string(call_t *call, size_t index, buffer_t *out);
void decode_buf_in(call_t *call, size_t index, buffer_t *out);
void decode_buf_out(call_t *call, size_t index, buffer_t *out);
void decode_string_out(call_t *call, size_t index, buffer_t *out);
void decode_cwd_out(call_t *call, size_t index, buffer_t *out);
void decode_random_out(call_t *call, size_t index, buffer_t *out);
void decode_skip(call_t *call, size_t index, buffer_t *out);
void format_tracee_string(call_t *call, uint64_t address, size_t limit,
    buffer_t *out);
void format_tracee_bytes(call_t *call, uint64_t address, uint64_t length,
    buffer_t *out);
bool read_or_address(call_t *call, uint64_t address, void *destination,
    size_t length, buffer_t *out);

/* decode_flags.c */
void decode_open_flags(call_t *call, size_t index, buffer_t *out);
void decode_open_mode(call_t *call, size_t index, buffer_t *out);
void decode_access_mode(call_t *call, size_t index, buffer_t *out);
void decode_at_flags(call_t *call, size_t index, buffer_t *out);
void decode_mmap_prot(call_t *call, size_t index, buffer_t *out);
void decode_mmap_flags(call_t *call, size_t index, buffer_t *out);
void decode_seek_whence(call_t *call, size_t index, buffer_t *out);
void decode_clockid(call_t *call, size_t index, buffer_t *out);
void decode_timer_flags(call_t *call, size_t index, buffer_t *out);
void decode_rlimit_resource(call_t *call, size_t index, buffer_t *out);
void decode_arch_prctl_code(call_t *call, size_t index, buffer_t *out);
void decode_random_flags(call_t *call, size_t index, buffer_t *out);
void decode_wait_options(call_t *call, size_t index, buffer_t *out);
void decode_socket_family(call_t *call, size_t index, buffer_t *out);
void decode_socket_type(call_t *call, size_t index, buffer_t *out);
void decode_madvise_advice(call_t *call, size_t index, buffer_t *out);
void decode_mremap_flags(call_t *call, size_t index, buffer_t *out);
void decode_pipe_flags(call_t *call, size_t index, buffer_t *out);
void decode_statx_mask(call_t *call, size_t index, buffer_t *out);
void decode_statx_flags(call_t *call, size_t index, buffer_t *out);
void decode_fadvise_advice(call_t *call, size_t index, buffer_t *out);
void decode_sigmask_how(call_t *call, size_t index, buffer_t *out);
void decode_futex_op(call_t *call, size_t index, buffer_t *out);

/* decode_structs.c */
void decode_stat_out(call_t *call, size_t index, buffer_t *out);
void decode_statx_out(call_t *call, size_t index, buffer_t *out);
void decode_timespec_in(call_t *call, size_t index, buffer_t *out);
void decode_timespec_out(call_t *call, size_t index, buffer_t *out);
void decode_timespec(call_t *call, size_t index, buffer_t *out, bool wide);
void decode_timespec_result(call_t *call, size_t index, buffer_t *out,
    bool wide);
void format_stat_fields(buffer_t *out, uint32_t mode, uint64_t rdev,
    int64_t size);
bool output_unavailable(call_t *call, size_t index, buffer_t *out);
void decode_rlimit_in(call_t *call, size_t index, buffer_t *out);
void decode_rlimit_out(call_t *call, size_t index, buffer_t *out);
void decode_utsname_out(call_t *call, size_t index, buffer_t *out);
void decode_rusage_out(call_t *call, size_t index, buffer_t *out);
void decode_pipe_fds_out(call_t *call, size_t index, buffer_t *out);
void decode_iovec_in(call_t *call, size_t index, buffer_t *out);
void decode_iovec_out(call_t *call, size_t index, buffer_t *out);
void decode_dirents_out(call_t *call, size_t index, buffer_t *out);
void decode_sockaddr_in(call_t *call, size_t index, buffer_t *out);
void decode_pollfds(call_t *call, size_t index, buffer_t *out);

/* decode_process.c */
void decode_signal(call_t *call, size_t index, buffer_t *out);
void decode_sigset_in(call_t *call, size_t index, buffer_t *out);
void decode_sigset_out(call_t *call, size_t index, buffer_t *out);
void decode_sigaction_in(call_t *call, size_t index, buffer_t *out);
void decode_sigaction_out(call_t *call, size_t index, buffer_t *out);
void decode_sigreturn_mask(call_t *call, size_t index, buffer_t *out);
void decode_argv(call_t *call, size_t index, buffer_t *out);
void decode_envp(call_t *call, size_t index, buffer_t *out);
void decode_wait_status_out(call_t *call, size_t index, buffer_t *out);
void decode_clone(call_t *call, size_t index, buffer_t *out);
void decode_restart(call_t *call, size_t index, buffer_t *out);
void decode_arch_prctl_addr(call_t *call, size_t index, buffer_t *out);
void decode_fcntl_cmd(call_t *call, size_t index, buffer_t *out);
void decode_fcntl_arg(call_t *call, size_t index, buffer_t *out);
void decode_ioctl_request(call_t *call, size_t index, buffer_t *out);
void decode_ioctl_arg(call_t *call, size_t index, buffer_t *out);

/* decode_termios.c */
void format_termios(call_t *call, uint64_t address, buffer_t *out);

#endif /* !DECODERS_H_ */
