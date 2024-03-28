# 3. The bonuses build from bonus/, by swapping a few files at link time

## Context

The subject lists bonuses, "Handle the flags" and "32-bit (x86) compatibility" among them, and
asks for every bonus file, with its own Makefile, in a `bonus/` directory. The mandatory
program is then strace for x86-64 programs, whose `-s` shows integers in decimal, strings and
structures. The bonus build adds flag and constant names and 32-bit programs. Both must share
everything else: one tracer, one set of decoders, one test suite where they agree.

## Decision

The two builds differ only by which files implement a few interfaces, chosen by their
Makefiles; no `#ifdef` selects a feature.

| Interface | `src/` (the program) | `bonus/src/` (the bonus build) |
|---|---|---|
| `include/constants.h`: every named constant and flag set of an argument or a structure | `constants.c`: numbers, as `strace -X raw` prints them | `constants_*.c` and `xlat.c`: the names, in strace's order |
| `include/abi.h`, `include/arch.h`: the process conventions | `abi.c`: x86-64 only | `abi.c`: i386 too (its table, arguments, `int $0x80` and `sysenter`, the structures only i386 has) |
| Registers of the build itself | `regs_x86_64.c` | `regs_x86_64.c` from `src/`, or `regs_i386.c` when strace is built for i386 |

`sources.mk` lists the shared files; `Makefile` adds the program's, `bonus/Makefile` the bonus
ones. The system call table is generated in two files, x86-64 in `src/`, i386 in `bonus/src/`.

The mandatory output follows strace 6.1 with `-X raw` exactly, which gives the program a
reference to be tested against: flags in hexadecimal, signals and descriptors in decimal,
modes in octal, a flag set without a name for zero printed as nothing when it is zero. Like
strace, it keeps the names of errors and of the signals in its own lines (`--- SIGSEGV`).

## Consequences

- `tests/` holds the program's tests and those that hold for both builds; `bonus/tests/` the
  others. The program is compared with `strace -X raw` on 28 x86-64 cases, the bonus build
  with strace's default output on 29, a 32-bit program included.
- The web demo runs the bonus build: its emulated PC is 32-bit.
- A few ABI-aware lines stay shared (the word size of a call, the layout of a signal frame),
  since they describe data rather than add a feature.
