/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Named constants and flag sets of the arguments and structures
*/

#ifndef CONSTANTS_H_
    #define CONSTANTS_H_

    #include <stddef.h>
    #include <stdint.h>
    #include "buffer.h"

/*
** The program prints these values as numbers, the way strace -X raw does
** (src/constants.c). Printing their names is a bonus of the subject,
** "Handle the flags", built from bonus/src/.
*/

/* Files and descriptors */
void format_open_flags(buffer_t *out, uint64_t flags);
void format_access_mode(buffer_t *out, uint64_t mode);
void format_at_flags(buffer_t *out, uint64_t flags);
void format_dirfd(buffer_t *out, int fd);
void format_seek_whence(buffer_t *out, uint64_t whence);
void format_fadvise_advice(buffer_t *out, uint64_t advice);
void format_pipe_flags(buffer_t *out, uint64_t flags);
void format_fcntl_command(buffer_t *out, uint64_t command);
void format_fd_flags(buffer_t *out, uint64_t flags);
void format_ioctl_request(buffer_t *out, uint64_t request);
void format_poll_events(buffer_t *out, uint64_t events);
void format_termios_flags(buffer_t *out, const uint32_t flags[4]);

/* File status */
void format_file_mode(buffer_t *out, uint64_t mode);
void format_dev(buffer_t *out, uint64_t dev);
void format_statx_mask(buffer_t *out, uint64_t mask);
void format_statx_flags(buffer_t *out, uint64_t flags);
void format_statx_attributes(buffer_t *out, uint64_t attributes);

/* Memory, time, resources, sockets */
void format_mmap_prot(buffer_t *out, uint64_t prot);
void format_mmap_flags(buffer_t *out, uint64_t flags);
void format_madvise_advice(buffer_t *out, uint64_t advice);
void format_mremap_flags(buffer_t *out, uint64_t flags);
void format_clockid(buffer_t *out, uint64_t clock);
void format_timer_flags(buffer_t *out, uint64_t flags);
void format_rlimit_resource(buffer_t *out, uint64_t resource);
void format_rlim(buffer_t *out, uint64_t limit, uint64_t infinity);
void format_arch_prctl_code(buffer_t *out, uint64_t code);
void format_random_flags(buffer_t *out, uint64_t flags);
void format_futex_command(buffer_t *out, uint64_t op);
void format_socket_family(buffer_t *out, uint64_t family);
void format_socket_type(buffer_t *out, uint64_t type);

/* Signals and processes */
void format_signal(buffer_t *out, int number);
void format_sigmask(buffer_t *out, const uint8_t *mask, size_t bytes);
void format_sigmask_how(buffer_t *out, uint64_t how);
void format_sa_handler(buffer_t *out, uint64_t handler);
void format_sa_flags(buffer_t *out, uint64_t flags);
void format_si_code(buffer_t *out, int signo, int code);
void format_clone_flags(buffer_t *out, uint64_t flags);
void format_wait_options(buffer_t *out, uint64_t options);

#endif /* !CONSTANTS_H_ */
