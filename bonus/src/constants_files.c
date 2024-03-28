/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Names of the constants of files, memory, time and sockets (bonus)
*/

#include <inttypes.h>
#include "constants.h"
#include "format.h"
#include "xlat.h"

    #define O_ACCESS_MASK 3
    #define MAP_TYPE_MASK 0xf
    #define SOCK_TYPE_MASK 0xf
    #define STATX_SYNC_TYPE 0x6000U
    #define AT_FDCWD_VALUE -100

static const xlat_t open_access[] = {
    {0, "O_RDONLY"}, {1, "O_WRONLY"}, {2, "O_RDWR"}, {3, "O_ACCMODE"},
    XLAT_END
};

static const xlat_t open_flags[] = {
    {0100, "O_CREAT"}, {0200, "O_EXCL"}, {0400, "O_NOCTTY"},
    {01000, "O_TRUNC"}, {02000, "O_APPEND"}, {04000, "O_NONBLOCK"},
    {04010000, "O_SYNC"}, {04000000, "__O_SYNC"}, {010000, "O_DSYNC"},
    {040000, "O_DIRECT"}, {0100000, "O_LARGEFILE"}, {0400000, "O_NOFOLLOW"},
    {01000000, "O_NOATIME"}, {02000000, "O_CLOEXEC"}, {010000000, "O_PATH"},
    {020200000, "O_TMPFILE"}, {020000000, "__O_TMPFILE"},
    {0200000, "O_DIRECTORY"}, {020000, "FASYNC"}, XLAT_END
};

static const xlat_t access_modes[] = {
    {0, "F_OK"}, {4, "R_OK"}, {2, "W_OK"}, {1, "X_OK"}, XLAT_END
};

static const xlat_t at_flags[] = {
    {0x100, "AT_SYMLINK_NOFOLLOW"}, {0x200, "AT_REMOVEDIR"},
    {0x400, "AT_SYMLINK_FOLLOW"}, {0x800, "AT_NO_AUTOMOUNT"},
    {0x1000, "AT_EMPTY_PATH"}, {0x2000, "AT_STATX_FORCE_SYNC"},
    {0x4000, "AT_STATX_DONT_SYNC"}, {0x8000, "AT_RECURSIVE"}, XLAT_END
};

static const xlat_t mmap_prot[] = {
    {0, "PROT_NONE"}, {1, "PROT_READ"}, {2, "PROT_WRITE"}, {4, "PROT_EXEC"},
    {8, "PROT_SEM"}, {0x01000000, "PROT_GROWSDOWN"},
    {0x02000000, "PROT_GROWSUP"}, XLAT_END
};

static const xlat_t mmap_types[] = {
    {1, "MAP_SHARED"}, {2, "MAP_PRIVATE"}, {3, "MAP_SHARED_VALIDATE"},
    XLAT_END
};

static const xlat_t mmap_flags[] = {
    {0x10, "MAP_FIXED"}, {0x20, "MAP_ANONYMOUS"}, {0x40, "MAP_32BIT"},
    {0x4000, "MAP_NORESERVE"}, {0x8000, "MAP_POPULATE"},
    {0x10000, "MAP_NONBLOCK"}, {0x100, "MAP_GROWSDOWN"},
    {0x800, "MAP_DENYWRITE"}, {0x1000, "MAP_EXECUTABLE"},
    {0x2000, "MAP_LOCKED"}, {0x20000, "MAP_STACK"}, {0x40000, "MAP_HUGETLB"},
    {0x80000, "MAP_SYNC"}, {0x4000000, "MAP_UNINITIALIZED"},
    {0x100000, "MAP_FIXED_NOREPLACE"}, XLAT_END
};

static const xlat_t whence_names[] = {
    {0, "SEEK_SET"}, {1, "SEEK_CUR"}, {2, "SEEK_END"}, {3, "SEEK_DATA"},
    {4, "SEEK_HOLE"}, XLAT_END
};

static const xlat_t clocks[] = {
    {0, "CLOCK_REALTIME"}, {1, "CLOCK_MONOTONIC"},
    {2, "CLOCK_PROCESS_CPUTIME_ID"}, {3, "CLOCK_THREAD_CPUTIME_ID"},
    {4, "CLOCK_MONOTONIC_RAW"}, {5, "CLOCK_REALTIME_COARSE"},
    {6, "CLOCK_MONOTONIC_COARSE"}, {7, "CLOCK_BOOTTIME"},
    {8, "CLOCK_REALTIME_ALARM"}, {9, "CLOCK_BOOTTIME_ALARM"},
    {11, "CLOCK_TAI"}, XLAT_END
};

static const xlat_t timer_flags[] = {{1, "TIMER_ABSTIME"}, XLAT_END};

static const xlat_t resources[] = {
    {0, "RLIMIT_CPU"}, {1, "RLIMIT_FSIZE"}, {2, "RLIMIT_DATA"},
    {3, "RLIMIT_STACK"}, {4, "RLIMIT_CORE"}, {5, "RLIMIT_RSS"},
    {6, "RLIMIT_NPROC"}, {7, "RLIMIT_NOFILE"}, {8, "RLIMIT_MEMLOCK"},
    {9, "RLIMIT_AS"}, {10, "RLIMIT_LOCKS"}, {11, "RLIMIT_SIGPENDING"},
    {12, "RLIMIT_MSGQUEUE"}, {13, "RLIMIT_NICE"}, {14, "RLIMIT_RTPRIO"},
    {15, "RLIMIT_RTTIME"}, XLAT_END
};

static const xlat_t arch_prctl_codes[] = {
    {0x1001, "ARCH_SET_GS"}, {0x1002, "ARCH_SET_FS"}, {0x1003, "ARCH_GET_FS"},
    {0x1004, "ARCH_GET_GS"}, {0x1011, "ARCH_GET_CPUID"},
    {0x1012, "ARCH_SET_CPUID"}, {0x1021, "ARCH_GET_XCOMP_SUPP"},
    {0x1022, "ARCH_GET_XCOMP_PERM"}, {0x1023, "ARCH_REQ_XCOMP_PERM"},
    {0x1024, "ARCH_GET_XCOMP_GUEST_PERM"},
    {0x1025, "ARCH_REQ_XCOMP_GUEST_PERM"}, {0x2001, "ARCH_MAP_VDSO_X32"},
    {0x2002, "ARCH_MAP_VDSO_32"}, {0x2003, "ARCH_MAP_VDSO_64"}, XLAT_END
};

static const xlat_t random_flags[] = {
    {1, "GRND_NONBLOCK"}, {2, "GRND_RANDOM"}, {4, "GRND_INSECURE"}, XLAT_END
};

static const xlat_t families[] = {
    {0, "AF_UNSPEC"}, {1, "AF_UNIX"}, {2, "AF_INET"}, {10, "AF_INET6"},
    {16, "AF_NETLINK"}, {17, "AF_PACKET"}, XLAT_END
};

static const xlat_t socket_types[] = {
    {1, "SOCK_STREAM"}, {2, "SOCK_DGRAM"}, {3, "SOCK_RAW"}, {4, "SOCK_RDM"},
    {5, "SOCK_SEQPACKET"}, {6, "SOCK_DCCP"}, {10, "SOCK_PACKET"}, XLAT_END
};

static const xlat_t socket_flags[] = {
    {02000000, "SOCK_CLOEXEC"}, {04000, "SOCK_NONBLOCK"}, XLAT_END
};

static const xlat_t madvise_advice[] = {
    {0, "MADV_NORMAL"}, {1, "MADV_RANDOM"}, {2, "MADV_SEQUENTIAL"},
    {3, "MADV_WILLNEED"}, {4, "MADV_DONTNEED"}, {8, "MADV_FREE"},
    {9, "MADV_REMOVE"}, {10, "MADV_DONTFORK"}, {11, "MADV_DOFORK"},
    {12, "MADV_MERGEABLE"}, {13, "MADV_UNMERGEABLE"}, {14, "MADV_HUGEPAGE"},
    {15, "MADV_NOHUGEPAGE"}, {16, "MADV_DONTDUMP"}, {17, "MADV_DODUMP"},
    {18, "MADV_WIPEONFORK"}, {19, "MADV_KEEPONFORK"}, {20, "MADV_COLD"},
    {21, "MADV_PAGEOUT"}, {22, "MADV_POPULATE_READ"},
    {23, "MADV_POPULATE_WRITE"}, {24, "MADV_DONTNEED_LOCKED"},
    {25, "MADV_COLLAPSE"}, {100, "MADV_HWPOISON"}, {101, "MADV_SOFT_OFFLINE"},
    XLAT_END
};

static const xlat_t mremap_flags[] = {
    {1, "MREMAP_MAYMOVE"}, {2, "MREMAP_FIXED"}, {4, "MREMAP_DONTUNMAP"},
    XLAT_END
};

static const xlat_t pipe_flags[] = {
    {02000000, "O_CLOEXEC"}, {040000, "O_DIRECT"}, {04000, "O_NONBLOCK"},
    {0200000, "O_NOTIFICATION_PIPE"}, XLAT_END
};

static const xlat_t statx_mask[] = {
    {0xfff, "STATX_ALL"}, {0x7ff, "STATX_BASIC_STATS"}, {0x1, "STATX_TYPE"}, {0x2, "STATX_MODE"}, {0x4, "STATX_NLINK"},
    {0x8, "STATX_UID"}, {0x10, "STATX_GID"}, {0x20, "STATX_ATIME"},
    {0x40, "STATX_MTIME"}, {0x80, "STATX_CTIME"}, {0x100, "STATX_INO"},
    {0x200, "STATX_SIZE"}, {0x400, "STATX_BLOCKS"}, {0x800, "STATX_BTIME"},
    {0x1000, "STATX_MNT_ID"}, {0x2000, "STATX_DIOALIGN"}, XLAT_END
};

static const xlat_t futex_commands[] = {
    {0, "FUTEX_WAIT"}, {1, "FUTEX_WAKE"}, {2, "FUTEX_FD"},
    {3, "FUTEX_REQUEUE"}, {4, "FUTEX_CMP_REQUEUE"}, {5, "FUTEX_WAKE_OP"},
    {6, "FUTEX_LOCK_PI"}, {7, "FUTEX_UNLOCK_PI"}, {8, "FUTEX_TRYLOCK_PI"},
    {9, "FUTEX_WAIT_BITSET"}, {10, "FUTEX_WAKE_BITSET"},
    {11, "FUTEX_WAIT_REQUEUE_PI"}, {12, "FUTEX_CMP_REQUEUE_PI"},
    {13, "FUTEX_LOCK_PI2"}, XLAT_END
};

static const xlat_t statx_sync_types[] = {
    {0, "AT_STATX_SYNC_AS_STAT"}, {0x2000, "AT_STATX_FORCE_SYNC"},
    {0x4000, "AT_STATX_DONT_SYNC"}, XLAT_END
};

static const xlat_t fadvise_advice[] = {
    {0, "POSIX_FADV_NORMAL"}, {1, "POSIX_FADV_RANDOM"},
    {2, "POSIX_FADV_SEQUENTIAL"}, {3, "POSIX_FADV_WILLNEED"},
    {4, "POSIX_FADV_DONTNEED"}, {5, "POSIX_FADV_NOREUSE"}, XLAT_END
};

static const xlat_t fcntl_commands[] = {
    {0, "F_DUPFD"}, {1, "F_GETFD"}, {2, "F_SETFD"}, {3, "F_GETFL"},
    {4, "F_SETFL"}, {5, "F_GETLK"}, {6, "F_SETLK"}, {7, "F_SETLKW"},
    {8, "F_SETOWN"}, {9, "F_GETOWN"}, {10, "F_SETSIG"}, {11, "F_GETSIG"},
    {12, "F_GETLK64"}, {13, "F_SETLK64"}, {14, "F_SETLKW64"},
    {15, "F_SETOWN_EX"}, {16, "F_GETOWN_EX"}, {1024, "F_SETLEASE"},
    {1025, "F_GETLEASE"}, {1026, "F_NOTIFY"}, {1030, "F_DUPFD_CLOEXEC"},
    {1031, "F_SETPIPE_SZ"}, {1032, "F_GETPIPE_SZ"}, {1033, "F_ADD_SEALS"},
    {1034, "F_GET_SEALS"}, XLAT_END
};

static const xlat_t fd_flags[] = {{1, "FD_CLOEXEC"}, XLAT_END};

static const xlat_t ioctl_requests[] = {
    {0x5401, "TCGETS"}, {0x5402, "TCSETS"}, {0x5403, "TCSETSW"},
    {0x5404, "TCSETSF"}, {0x540f, "TIOCGPGRP"}, {0x5410, "TIOCSPGRP"},
    {0x5413, "TIOCGWINSZ"}, {0x5414, "TIOCSWINSZ"}, {0x541b, "FIONREAD"},
    {0x5421, "FIONBIO"}, {0x5451, "FIOCLEX"}, {0x5450, "FIONCLEX"},
    XLAT_END
};

static const xlat_t statx_attributes[] = {
    {0x4, "STATX_ATTR_COMPRESSED"}, {0x10, "STATX_ATTR_IMMUTABLE"},
    {0x20, "STATX_ATTR_APPEND"}, {0x40, "STATX_ATTR_NODUMP"},
    {0x800, "STATX_ATTR_ENCRYPTED"}, {0x1000, "STATX_ATTR_AUTOMOUNT"},
    {0x2000, "STATX_ATTR_MOUNT_ROOT"}, {0x100000, "STATX_ATTR_VERITY"},
    {0x200000, "STATX_ATTR_DAX"}, XLAT_END
};

static const xlat_t poll_events[] = {
    {0x1, "POLLIN"}, {0x2, "POLLPRI"}, {0x4, "POLLOUT"}, {0x8, "POLLERR"},
    {0x10, "POLLHUP"}, {0x20, "POLLNVAL"}, {0x40, "POLLRDNORM"},
    {0x80, "POLLRDBAND"}, {0x100, "POLLWRNORM"}, {0x200, "POLLWRBAND"},
    {0x400, "POLLMSG"}, {0x2000, "POLLRDHUP"}, XLAT_END
};

static const xlat_t file_types[] = {
    {0140000, "S_IFSOCK"}, {0120000, "S_IFLNK"}, {0100000, "S_IFREG"},
    {060000, "S_IFBLK"}, {040000, "S_IFDIR"}, {020000, "S_IFCHR"},
    {010000, "S_IFIFO"}, XLAT_END
};

void format_open_flags(buffer_t *out, uint64_t flags)
{
    uint64_t rest = flags & ~(uint64_t)O_ACCESS_MASK;

    buffer_append(out, xlat_name(open_access, flags & O_ACCESS_MASK));
    if (rest != 0) {
        buffer_append_char(out, '|');
        format_flags(out, open_flags, rest, "O_???");
    }
}

void format_access_mode(buffer_t *out, uint64_t mode)
{
    format_flags(out, access_modes, mode, "?_OK");
}

void format_at_flags(buffer_t *out, uint64_t flags)
{
    format_flags(out, at_flags, flags, "AT_???");
}

void format_dirfd(buffer_t *out, int fd)
{
    if (fd == AT_FDCWD_VALUE)
        buffer_append(out, "AT_FDCWD");
    else
        buffer_printf(out, "%d", fd);
}

void format_seek_whence(buffer_t *out, uint64_t whence)
{
    format_enum(out, whence_names, whence, "SEEK_???");
}

void format_fadvise_advice(buffer_t *out, uint64_t advice)
{
    format_enum(out, fadvise_advice, advice, "POSIX_FADV_???");
}

void format_pipe_flags(buffer_t *out, uint64_t flags)
{
    format_flags(out, pipe_flags, flags, "O_???");
}

void format_fcntl_command(buffer_t *out, uint64_t command)
{
    format_enum(out, fcntl_commands, command, "F_???");
}

void format_fd_flags(buffer_t *out, uint64_t flags)
{
    format_flags(out, fd_flags, flags, "FD_???");
}

void format_ioctl_request(buffer_t *out, uint64_t request)
{
    const char *name = xlat_name(ioctl_requests, request);

    if (name != NULL)
        buffer_append(out, name);
    else
        format_hex(out, request);
}

void format_poll_events(buffer_t *out, uint64_t events)
{
    format_flags(out, poll_events, events, "POLL???");
}

/* st_mode: the file type, then the permission bits in octal. */
void format_file_mode(buffer_t *out, uint64_t mode)
{
    const char *type = xlat_name(file_types, mode & 0170000);

    if (type != NULL)
        buffer_printf(out, "%s|", type);
    if (mode & 04000)
        buffer_append(out, "S_ISUID|");
    if (mode & 02000)
        buffer_append(out, "S_ISGID|");
    if (mode & 01000)
        buffer_append(out, "S_ISVTX|");
    format_octal(out, mode & 0777);
}

void format_dev(buffer_t *out, uint64_t dev)
{
    uint64_t major = ((dev >> 8) & 0xfff) | ((dev >> 32) & ~0xfffULL);
    uint64_t minor = (dev & 0xff) | ((dev >> 12) & ~0xffULL);

    buffer_append(out, "makedev(");
    format_hex(out, major);
    buffer_append(out, ", ");
    format_hex(out, minor);
    buffer_append_char(out, ')');
}

void format_statx_mask(buffer_t *out, uint64_t mask)
{
    format_flags(out, statx_mask, mask, "STATX_???");
}

/* The synchronization type first (its zero has a name), then the AT_ flags. */
void format_statx_flags(buffer_t *out, uint64_t flags)
{
    uint64_t rest = flags & ~(uint64_t)STATX_SYNC_TYPE;

    format_flags(out, statx_sync_types, flags & STATX_SYNC_TYPE,
        "AT_STATX_???");
    if (rest != 0) {
        buffer_append_char(out, '|');
        format_flags(out, at_flags, rest, "AT_???");
    }
}

void format_statx_attributes(buffer_t *out, uint64_t attributes)
{
    format_flags(out, statx_attributes, attributes, "STATX_ATTR_???");
}

void format_mmap_prot(buffer_t *out, uint64_t prot)
{
    format_flags(out, mmap_prot, prot, "PROT_???");
}

void format_mmap_flags(buffer_t *out, uint64_t flags)
{
    uint64_t rest = flags & ~(uint64_t)MAP_TYPE_MASK;

    format_enum(out, mmap_types, flags & MAP_TYPE_MASK, "MAP_???");
    if (rest != 0) {
        buffer_append_char(out, '|');
        format_flags(out, mmap_flags, rest, "MAP_???");
    }
}

void format_madvise_advice(buffer_t *out, uint64_t advice)
{
    format_enum(out, madvise_advice, advice, "MADV_???");
}

void format_mremap_flags(buffer_t *out, uint64_t flags)
{
    format_flags(out, mremap_flags, flags, "MREMAP_???");
}

void format_clockid(buffer_t *out, uint64_t clock)
{
    format_enum(out, clocks, clock, "CLOCK_???");
}

void format_timer_flags(buffer_t *out, uint64_t flags)
{
    format_flags(out, timer_flags, flags, "TIMER_???");
}

void format_rlimit_resource(buffer_t *out, uint64_t resource)
{
    format_enum(out, resources, resource, "RLIMIT_???");
}

void format_rlim(buffer_t *out, uint64_t limit, uint64_t infinity)
{
    if (limit == infinity)
        buffer_append(out, infinity == UINT64_MAX ? "RLIM64_INFINITY"
            : "RLIM_INFINITY");
    else if (limit > 1024 && limit % 1024 == 0)
        buffer_printf(out, "%" PRIu64 "*1024", limit / 1024);
    else
        buffer_printf(out, "%" PRIu64, limit);
}

void format_arch_prctl_code(buffer_t *out, uint64_t code)
{
    format_enum(out, arch_prctl_codes, code, "ARCH_???");
}

void format_random_flags(buffer_t *out, uint64_t flags)
{
    format_flags(out, random_flags, flags, "GRND_???");
}

/* The command, then the modifiers strace appends to its name. */
void format_futex_command(buffer_t *out, uint64_t op)
{
    const char *name = xlat_name(futex_commands, op & 127);

    if (name == NULL) {
        format_hex(out, op);
        return;
    }
    buffer_append(out, name);
    if (op & 128)
        buffer_append(out, "_PRIVATE");
    if (op & 256)
        buffer_append(out, "|FUTEX_CLOCK_REALTIME");
}

void format_socket_family(buffer_t *out, uint64_t family)
{
    format_enum(out, families, family, "AF_???");
}

void format_socket_type(buffer_t *out, uint64_t type)
{
    uint64_t rest = type & ~(uint64_t)SOCK_TYPE_MASK;

    format_enum(out, socket_types, type & SOCK_TYPE_MASK, "SOCK_???");
    if (rest != 0) {
        buffer_append_char(out, '|');
        format_flags(out, socket_flags, rest, "SOCK_???");
    }
}
