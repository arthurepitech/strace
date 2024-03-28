/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Kernel structure layouts, fixed so that both builds read them the same way
*/

#ifndef KERNEL_TYPES_H_
    #define KERNEL_TYPES_H_

    #include <stdint.h>

/* struct stat of x86-64 (asm/stat.h). */
typedef struct kernel_stat_s {
    uint64_t dev;
    uint64_t ino;
    uint64_t nlink;
    uint32_t mode;
    uint32_t uid;
    uint32_t gid;
    uint32_t pad0;
    uint64_t rdev;
    int64_t size;
    int64_t blksize;
    int64_t blocks;
    uint64_t times[6];
    int64_t unused[3];
} kernel_stat_t;

/* struct stat64 of i386: 64-bit fields are only 4 byte aligned there. */
typedef struct __attribute__((packed)) kernel_stat64_s {
    uint64_t dev;
    uint32_t pad0;
    uint32_t short_ino;
    uint32_t mode;
    uint32_t nlink;
    uint32_t uid;
    uint32_t gid;
    uint64_t rdev;
    uint32_t pad3;
    int64_t size;
    uint32_t blksize;
    uint64_t blocks;
    uint32_t times[6];
    uint64_t ino;
} kernel_stat64_t;

typedef struct statx_time_s {
    int64_t sec;
    uint32_t nsec;
    int32_t reserved;
} statx_time_t;

typedef struct kernel_statx_s {
    uint32_t mask;
    uint32_t blksize;
    uint64_t attributes;
    uint32_t nlink;
    uint32_t uid;
    uint32_t gid;
    uint16_t mode;
    uint16_t spare0;
    uint64_t ino;
    uint64_t size;
    uint64_t blocks;
    uint64_t attributes_mask;
    statx_time_t atime;
    statx_time_t btime;
    statx_time_t ctime;
    statx_time_t mtime;
    uint32_t rdev_major;
    uint32_t rdev_minor;
    uint32_t dev_major;
    uint32_t dev_minor;
    uint64_t spare[14];
} kernel_statx_t;

typedef struct __attribute__((packed)) kernel_timespec64_s {
    int64_t sec;
    int64_t nsec;
} kernel_timespec64_t;

typedef struct kernel_timespec32_s {
    int32_t sec;
    int32_t nsec;
} kernel_timespec32_t;

typedef struct kernel_utsname_s {
    char sysname[65];
    char nodename[65];
    char release[65];
    char version[65];
    char machine[65];
    char domainname[65];
} kernel_utsname_t;

typedef struct __attribute__((packed)) kernel_dirent64_s {
    uint64_t ino;
    int64_t off;
    uint16_t reclen;
    uint8_t type;
} kernel_dirent64_t;

typedef struct kernel_user_desc_s {
    uint32_t entry_number;
    uint32_t base_addr;
    uint32_t limit;
    uint32_t flags;
} kernel_user_desc_t;

#endif /* !KERNEL_TYPES_H_ */
