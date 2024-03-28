# strace

A reimplementation of strace in C11, for Linux on x86-64 (and i386, as a bonus). It runs a program, or
attaches to one, and prints every system call the program makes, with its arguments and its
result, every signal it receives, and how it ends. The same code also runs in the browser,
on a Linux kernel inside an emulated PC:
**[strace.adsdevelopment.site](https://strace.adsdevelopment.site)**.

## What it does

- `./strace <command>`: one line per system call, arguments and result in hexadecimal, as the
  subject asks (`write(0x1, 0x402020, 0x22) = 0x22`), `?` for a call that never returns.
- `./strace -s <command>`: the detailed form, as close as possible to strace: integers in
  decimal, strings quoted and cut after 32 bytes, structures field by field, errors by name,
  constants and flags as numbers like `strace -X raw`
  (`openat(-100, "/does/not/exist", 0) = -1 ENOENT (No such file or directory)`); by name in
  the bonus build (`openat(AT_FDCWD, "/does/not/exist", O_RDONLY)`).
- `./strace -p <pid>`: attaches to a running process, and detaches cleanly on Ctrl-C.
- Signals (`--- SIGUSR1 {si_signo=10, si_code=0, si_pid=42, si_uid=0} ---`), the end
  of the program (`+++ exited with 3 +++`, `+++ killed by SIGSEGV +++`), and the same exit
  status as the program.

`PTRACE_SYSCALL` is not allowed by the subject: the program is single-stepped, one instruction
at a time ([docs/adr/0001-single-step-tracing.md](docs/adr/0001-single-step-tracing.md)).

## Build and run

Requirements: a C11 compiler and `make`, on Linux x86-64.

```bash
make                # strace: the subject's program, for x86-64 programs
make -C bonus       # bonus/strace: flags by name, and 32-bit programs too
./strace -s /bin/true
./bonus/strace -s /bin/true
./strace -p "$(pidof some_program)"
```

The program prints constants and flags as numbers, exactly as `strace -X raw` prints them:
`openat(-100, "/etc/ld.so.cache", 0x80000) = 3`. Naming them, "Handle the flags", is a bonus
of the subject, like 32-bit programs: both are in `bonus/`, with its own Makefile, which builds
`bonus/strace` (`openat(AT_FDCWD, "/etc/ld.so.cache", O_RDONLY|O_CLOEXEC) = 3`). The bonus build
follows 32-bit programs as strace does (`[ Process PID=4242 runs in 32 bit mode. ]`), and
builds for i386 too (`make -C bonus CC="gcc -m32"`), as on the web page.

## The subject's rules

The Epitech subject (B-PSU-400 strace, edition 3.1) allows the libraries libc, libelf and
libm, forbids the ptrace requests PTRACE_SYSCALL and PTRACE_SYSEMU, and forbids calling the
system's strace by any means. Errors end with exit status 84. The public copy in
[Studio-17/Epitech-Subjects](https://github.com/Studio-17/Epitech-Subjects/blob/main/Semester-4/B-PSU-402/Strace/Strace/strace.pdf)
is edition 2.3, which does not have the last rule yet.

`make subject` checks both delivered binaries, `strace` and `bonus/strace`
(`ci/check_subject.py`, lists in `subject/`):

- each Makefile: `all` builds the binary, `clean` keeps it, `fclean` removes it, `re` rebuilds it;
- `readelf -d`: libc is the only library linked (`allowed-libraries.txt`);
- `nm -u`: the functions imported all come from libc, and none matches
  `forbidden-functions.txt` (`system`, `popen`, `posix_spawn*`, the `exec*` family but for
  `execve`, which starts the traced program, `syscall`, `dlopen`...);
- each binary runs under the real strace, which records its ptrace requests, the programs it
  executes and the processes it creates: attached to a program with `-p`, under `strace -f`,
  then starting one, without `-f` (a process has only one tracer: under `-f` the real strace
  would take the child before its PTRACE_TRACEME). None of the requests is in
  `forbidden-ptrace-requests.txt`, strace creates one process, and the only program it runs
  is the traced one.

CI writes the result to `functions.json`; the site embeds it and shows it for that commit only.

Where this strace differs from the real one because of the subject: the default output is
hexadecimal, an error exits with 84 rather than 1, and `--help` prints the usage line of the
subject. The tests expect these. Flag names and 32-bit programs, two of the bonuses the
subject lists, are in `bonus/`, which has its own Makefile.

## Architecture

```
src/    tracer          the loop: single-step, find the system call instructions, signals, end
        process         start the program (stopped before execve) or attach with PTRACE_SEIZE
        arch, regs_*    registers and the instruction about to run
        syscall_table   generated from Linux 6.1 (tools/): 362 x86-64 calls
        decode*         one decoder per argument kind, for the 119 calls strace decodes most
        printer         the line: hexadecimal mode, or the -s form aligned like strace
        tracee          reads the traced process's memory (process_vm_readv, PTRACE_PEEKDATA)
        constants, abi  the program's side of two interfaces: constants as numbers, x86-64
bonus/src/              the bonus side of the same interfaces: the names of the constants
                        (constants_*, xlat), and i386 (abi, regs_i386, its 440-call table)
web/    the browser demo (see web/README.md)
```

The two builds share every other file (`sources.mk`) and differ only by which files implement
`include/constants.h` and `include/abi.h`: see
[docs/adr/0003-bonus-build.md](docs/adr/0003-bonus-build.md).

## Tests

```bash
make tests_run          # all of them, both builds, then the subject check
make unit               # Criterion unit tests of the program, and of what both builds share
make golden             # 9 cases: golden traces, command line errors, -p attach and detach
make compare            # 28 cases traced by strace 6.1 -X raw and by the program
make sanitized          # golden and comparison again, under AddressSanitizer and UBSan
make -C bonus tests_run # the same for the bonus build: compared with strace's default output
make coverage           # lines and branches run by the suites of both builds, 80% at least
make subject            # the subject's rules, checked on both binaries
```

- **Comparison with strace 6.1** (`tests/compare_strace.py`): static and dynamic programs,
  failing calls, signals, a crash, abort, a child process, an interrupted read, `ls -l /`
  (without its times and /proc), `cat`, both output forms. Address space randomization is
  turned off, so both tracers see the same addresses; process ids and random bytes are masked.
  The program is compared with `strace -X raw` (`tests/cases.txt`, 28 cases), the bonus build
  with strace's default output and a 32-bit program too (`bonus/tests/cases.txt`, 29 cases).
  All are identical.
- **Golden traces** (`tests/golden/`, `bonus/tests/golden/`): a program without libc, the same on
  every x86-64 Linux, with numbers in one, names in the other.
- **Coverage** of the suites of both builds together: 95% of the lines,
  82% of the branches; the CI fails under 80% of either.
- The tests run in Debian bookworm (strace 6.1, glibc 2.36), on a real kernel: `ptrace` needs
  `--cap-add SYS_PTRACE --security-opt seccomp=unconfined` in a container.

## Third-party software

The web demo ships software by others: the emulated PC (v86, SeaBIOS), Linux, BusyBox, musl,
strace 6.1, fonts and some JavaScript. [THIRD-PARTY.md](THIRD-PARTY.md), generated by the build,
lists them with their licences; the site's "Third-party software" page adds the licence texts.
The GPL and LGPL parts have their corresponding sources in the release of each published
commit: CI downloads every archive of `web/guest/sources.txt`, checks its SHA-256 sum, and
publishes it with the scripts that build the guest.

## Deployment

Each push to `main` that passes every check publishes the web demo as a signed image holding
only its files (`web/site.Dockerfile`), with a build provenance attestation. The server installs
it after checking that the signature comes from this repository's workflow on `main`.

## About

Epitech project (Unix system programming module, 2024), written alone: the tool, its bonus build, the tests
against strace 6.1, and the web demo.
