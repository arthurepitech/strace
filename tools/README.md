# Generated tables

`src/syscall_table.c` (x86-64), `bonus/src/syscall_table_i386.c` (i386, a bonus) and
`src/errnos.c` are generated, then committed.

```bash
# System call numbers, names and argument kinds, from Linux 6.1
mkdir -p /tmp/linux && cd /tmp/linux
for f in arch/x86/entry/syscalls/syscall_64.tbl arch/x86/entry/syscalls/syscall_32.tbl \
         include/linux/syscalls.h; do
  curl -fsSLO "https://raw.githubusercontent.com/torvalds/linux/v6.1/$f"
done
cd - && python3 tools/gen_syscall_table.py /tmp/linux src/syscall_table.c \
    bonus/src/syscall_table_i386.c

# errno names and messages, from glibc 2.36 (run on Debian bookworm)
python3 tools/gen_errno_table.py src/errnos.c
```

`syscall_signatures.txt` says how each decoded call shows its arguments; every other call
gets kinds derived from its kernel prototype (integers in decimal, pointers in hexadecimal).
