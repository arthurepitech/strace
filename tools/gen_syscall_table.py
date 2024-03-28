#!/usr/bin/env python3
"""Generates the system call tables from the Linux ones.

src/syscall_table.c holds the x86-64 table; bonus/src/syscall_table_i386.c the
i386 one, since tracing 32-bit programs is a bonus of the subject.

Inputs (Linux v6.1, see tools/README.md for the download commands):
  arch/x86/entry/syscalls/syscall_64.tbl, arch/x86/entry/syscalls/syscall_32.tbl
  include/linux/syscalls.h
and tools/syscall_signatures.txt, which says how strace shows the arguments
of the system calls it decodes. Every other call gets kinds derived from its
kernel prototype: integers in decimal, pointers in hexadecimal.
"""

from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass
from pathlib import Path

PATH_NAMES = {
    "filename",
    "pathname",
    "path",
    "oldname",
    "newname",
    "specialfile",
    "library",
    "oldpath",
    "newpath",
    "dir_name",
}
FD_NAMES = {
    "fd",
    "oldfd",
    "newfd",
    "fd_in",
    "fd_out",
    "epfd",
    "out_fd",
    "in_fd",
    "pidfd",
}
DIRFD_NAMES = {"dfd", "olddfd", "newdfd", "dirfd"}
SIGNED_INT = {"int", "pid_t", "key_serial_t", "clockid_t", "timer_t", "mqd_t", "key_t"}
UNSIGNED_INT = {
    "unsigned int",
    "unsigned",
    "uid_t",
    "gid_t",
    "u32",
    "__u32",
    "qid_t",
    "rwf_t",
    "old_uid_t",
    "old_gid_t",
    "unsigned short",
    "u16",
}
SIGNED_LONG = {"long", "off_t", "loff_t", "ssize_t", "__kernel_long_t", "old_time32_t"}
UNSIGNED_LONG = {
    "unsigned long",
    "size_t",
    "u64",
    "__u64",
    "aio_context_t",
    "unsigned long long",
}
MODE_TYPES = {"umode_t", "mode_t"}

# Entry points that include/linux/syscalls.h does not declare (arch/x86 code).
EXTRA_PROTOTYPES = {
    "sys_mmap": "unsigned long addr, unsigned long len, unsigned long prot, "
    "unsigned long flags, unsigned long fd, unsigned long off",
    "sys_rt_sigreturn": "void",
    "sys_sigreturn": "void",
    "sys_modify_ldt": "int func, void __user *ptr, unsigned long bytecount",
    "sys_arch_prctl": "int option, unsigned long arg2",
    "sys_iopl": "unsigned int level",
    "sys_vm86old": "struct vm86_struct __user *user_vm86",
    "sys_vm86": "unsigned long cmd, unsigned long arg",
    "sys_set_thread_area": "struct user_desc __user *u_info",
    "sys_get_thread_area": "struct user_desc __user *u_info",
    "sys_ia32_pread64": "unsigned int fd, char __user *ubuf, u32 count, u32 poslo, u32 poshi",
    "sys_ia32_pwrite64": "unsigned int fd, const char __user *ubuf, u32 count, u32 poslo, u32 poshi",
    "sys_ia32_truncate64": "const char __user *filename, u32 offset_low, u32 offset_high",
    "sys_ia32_ftruncate64": "unsigned int fd, u32 offset_low, u32 offset_high",
    "sys_ia32_readahead": "int fd, unsigned int off_lo, unsigned int off_hi, size_t count",
    "sys_ia32_fadvise64": "int fd, unsigned int offset_lo, unsigned int offset_hi, "
    "size_t len, int advice",
    "sys_ia32_fadvise64_64": "int fd, __u32 offset_low, __u32 offset_high, "
    "__u32 len_low, __u32 len_high, int advice",
    "sys_ia32_sync_file_range": "int fd, unsigned int off_low, unsigned int off_hi, "
    "unsigned int n_low, unsigned int n_hi, int flags",
    "sys_ia32_fallocate": "int fd, int mode, unsigned int offset_lo, unsigned int offset_hi, "
    "unsigned int len_lo, unsigned int len_hi",
}

RET_KINDS = {
    "int": "RET_INT",
    "hex": "RET_HEX",
    "octal": "RET_OCTAL",
    "fcntl": "RET_FCNTL",
    "thread_area": "RET_THREAD_AREA",
    "none": "RET_NONE",
}
ABIS = {
    "x86_64": ("syscall_64.tbl", {"common", "64"}),
    "i386": ("syscall_32.tbl", {"i386"}),
}


@dataclass
class Syscall:
    number: int
    name: str
    ret: str
    args: list[str]


@dataclass
class Signature:
    ret: str
    args: list[str]


def parse_prototypes(header: str) -> dict[str, str]:
    text = re.sub(r"/\*.*?\*/", "", header, flags=re.DOTALL)
    found = {}
    for match in re.finditer(
        r"asmlinkage\s+long\s+(\w+)\s*\(([^)]*)\)\s*;", text, re.DOTALL
    ):
        found[match.group(1)] = " ".join(match.group(2).split())
    found.update(EXTRA_PROTOTYPES)
    return found


def kind_of(parameter: str) -> str:
    words = parameter.replace("*", " * ").split()
    name = words[-1] if words and words[-1] != "*" else ""
    type_words = [w for w in words[:-1] if w not in ("const", "__user", "volatile")]
    base = " ".join(w for w in type_words if w != "*")
    if "*" in words:
        if base == "char" and "const" in words and name in PATH_NAMES:
            return "ARG_PATH"
        return "ARG_PTR"
    if name in DIRFD_NAMES:
        return "ARG_DIRFD"
    if name in FD_NAMES:
        return "ARG_FD"
    if base in MODE_TYPES:
        return "ARG_OCTAL"
    if base in SIGNED_INT:
        return "ARG_INT"
    if base in UNSIGNED_INT:
        return "ARG_UINT"
    if base in SIGNED_LONG:
        return "ARG_LONG"
    if base in UNSIGNED_LONG:
        return "ARG_ULONG"
    return "ARG_HEX"


def default_kinds(prototype: str) -> list[str]:
    if prototype.strip() in ("", "void"):
        return []
    return [kind_of(p.strip()) for p in prototype.split(",")]


def parse_signatures(text: str) -> dict[tuple[str, str], Signature]:
    signatures = {}
    for number, raw in enumerate(text.splitlines(), 1):
        line = raw.split("#", 1)[0].split()
        if not line:
            continue
        if len(line) < 3 or line[0] not in ("*", *ABIS) or line[2] not in RET_KINDS:
            sys.exit(f"syscall_signatures.txt:{number}: cannot parse: {raw}")
        kinds = [] if line[3:] == ["-"] else ["ARG_" + k.upper() for k in line[3:]]
        if len(kinds) > 6:
            sys.exit(f"syscall_signatures.txt:{number}: more than 6 arguments")
        abis = list(ABIS) if line[0] == "*" else [line[0]]
        for abi in abis:
            signatures[(abi, line[1])] = Signature(RET_KINDS[line[2]], kinds)
    return signatures


def read_table(
    path: Path,
    abis: set[str],
    prototypes: dict[str, str],
    signatures: dict[tuple[str, str], Signature],
    abi: str,
) -> list[Syscall]:
    calls = []
    for raw in path.read_text().splitlines():
        fields = raw.split("#", 1)[0].split()
        if len(fields) < 3 or fields[1] not in abis:
            continue
        number, name = int(fields[0]), fields[2]
        entry = fields[3] if len(fields) > 3 else ""
        entry = entry.replace("__x64_", "").replace("__ia32_", "")
        signature = signatures.pop((abi, name), None)
        if signature is not None:
            calls.append(Syscall(number, name, signature.ret, signature.args))
        elif not entry:
            calls.append(Syscall(number, name, "RET_INT", []))
        elif entry in prototypes:
            calls.append(
                Syscall(number, name, "RET_INT", default_kinds(prototypes[entry]))
            )
        else:
            sys.exit(f"{path.name}: no prototype for {entry}")
    return calls


def emit(abi: str, calls: list[Syscall]) -> str:
    name = f"SYSCALLS_{abi.upper()}"
    out = [
        "/*",
        "** EPITECH PROJECT, 2024",
        "** strace",
        "** File description:",
        "** Generated by tools/gen_syscall_table.py from Linux 6.1: do not edit",
        "*/",
        "",
        '#include "syscall_table.h"',
        "",
        f"static const syscall_desc_t table_{abi}[] = {{",
    ]
    for call in calls:
        args = ", ".join(call.args) if call.args else "0"
        out.append(
            f'    [{call.number}] = {{"{call.name}", {len(call.args)}, '
            f"{call.ret}, {{{args}}}}},"
        )
    out += [
        "};",
        "",
        f"const syscall_table_t {name} = {{",
        f"    table_{abi}, sizeof(table_{abi}) / sizeof(table_{abi}[0])",
        "};",
    ]
    return "\n".join(out) + "\n"


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument(
        "linux", type=Path, help="directory holding the three Linux files"
    )
    parser.add_argument("x86_64", type=Path, help="C file to write, x86-64")
    parser.add_argument("i386", type=Path, help="C file to write, i386")
    options = parser.parse_args()
    here = Path(__file__).resolve().parent
    prototypes = parse_prototypes((options.linux / "syscalls.h").read_text())
    signatures = parse_signatures((here / "syscall_signatures.txt").read_text())
    tables = {
        abi: read_table(options.linux / tbl, abis, prototypes, signatures, abi)
        for abi, (tbl, abis) in ABIS.items()
    }
    if signatures:
        sys.exit(f"syscall_signatures.txt: unknown system calls: {sorted(signatures)}")
    for abi, calls in tables.items():
        getattr(options, abi).write_text(emit(abi, calls))


if __name__ == "__main__":
    main()
