/*
** EPITECH PROJECT, 2024
** strace
** File description:
** System call descriptions: name, argument count, how to show each argument
*/

#ifndef SYSCALL_TABLE_H_
    #define SYSCALL_TABLE_H_

    #include <stddef.h>
    #include <stdint.h>
    #include "arch.h"

/*
** How an argument is shown with -s. Kinds marked "out" are read once the
** call has returned; the others are read before it runs.
*/
typedef enum arg_kind_e {
    ARG_HEX,
    ARG_PTR,
    ARG_INT,
    ARG_UINT,
    ARG_LONG,
    ARG_ULONG,
    ARG_OCTAL,
    ARG_FD,
    ARG_DIRFD,
    ARG_PATH,
    ARG_STRING,
    ARG_BUF_IN,
    ARG_BUF_OUT,
    ARG_OPEN_FLAGS,
    ARG_OPEN_MODE,
    ARG_ACCESS_MODE,
    ARG_AT_FLAGS,
    ARG_MMAP_PROT,
    ARG_MMAP_FLAGS,
    ARG_SEEK_WHENCE,
    ARG_SIGNAL,
    ARG_SIGMASK_HOW,
    ARG_SIGSET_IN,
    ARG_SIGSET_OUT,
    ARG_SIGACTION_IN,
    ARG_SIGACTION_OUT,
    ARG_STAT_OUT,
    ARG_STAT64_OUT,
    ARG_STATX_OUT,
    ARG_STATX_MASK,
    ARG_STATX_FLAGS,
    ARG_FADVISE_ADVICE,
    ARG_TIMESPEC_IN,
    ARG_TIMESPEC_OUT,
    ARG_TIMESPEC32_IN,
    ARG_TIMESPEC32_OUT,
    ARG_CLOCKID,
    ARG_TIMER_FLAGS,
    ARG_RLIMIT_RESOURCE,
    ARG_RLIMIT_IN,
    ARG_RLIMIT_OUT,
    ARG_ARCH_PRCTL_CODE,
    ARG_ARCH_PRCTL_ADDR,
    ARG_RANDOM_OUT,
    ARG_RANDOM_FLAGS,
    ARG_UTSNAME_OUT,
    ARG_ARGV,
    ARG_ENVP,
    ARG_WAIT_STATUS_OUT,
    ARG_WAIT_OPTIONS,
    ARG_RUSAGE_OUT,
    ARG_CLONE_FLAGS,
    ARG_FCNTL_CMD,
    ARG_FCNTL_ARG,
    ARG_IOCTL_REQUEST,
    ARG_IOCTL_ARG,
    ARG_IOVEC_IN,
    ARG_IOVEC_OUT,
    ARG_PIPE_FDS_OUT,
    ARG_DIRENTS_OUT,
    ARG_STRING_OUT,
    ARG_CWD_OUT,
    ARG_SOCKET_FAMILY,
    ARG_SOCKET_TYPE,
    ARG_SOCKADDR_IN,
    ARG_FUTEX_OP,
    ARG_PIPE_FLAGS,
    ARG_USER_DESC,
    ARG_MADVISE_ADVICE,
    ARG_MREMAP_FLAGS,
    ARG_DUP3_FLAGS,
    ARG_POLLFDS,
    ARG_SIGRETURN_MASK,
    ARG_CLONE,
    ARG_RESTART,
    ARG_SKIP,
    ARG_KIND_COUNT
} arg_kind_t;

typedef enum ret_kind_e {
    RET_INT,
    RET_HEX,
    RET_OCTAL,
    RET_FCNTL,
    RET_THREAD_AREA,
    RET_NONE
} ret_kind_t;

typedef struct syscall_desc_s {
    const char *name;
    uint8_t nargs;
    uint8_t ret;
    uint8_t args[SYSCALL_MAX_ARGS];
} syscall_desc_t;

typedef struct syscall_table_s {
    const syscall_desc_t *entries;
    size_t count;
} syscall_table_t;

/* src/syscall_table.c, generated */
extern const syscall_table_t SYSCALLS_X86_64;

/* syscall_lookup.c: in the table of the ABI (abi.c) */
const syscall_desc_t *syscall_lookup(abi_t abi, long number);
long syscall_number(abi_t abi, const char *name);

#endif /* !SYSCALL_TABLE_H_ */
