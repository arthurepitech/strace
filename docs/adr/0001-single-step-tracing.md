# 1. System calls found by single-stepping

## Context

The subject forbids `PTRACE_SYSCALL` and `PTRACE_SYSEMU`, the two requests that stop a
process at each system call. The tracer must still see each call with its arguments, before
it runs, and its result, after.

## Decision

The tracer single-steps the process (`PTRACE_SINGLESTEP`). Before each instruction it reads
the bytes at the instruction pointer: `syscall`, `int $0x80` or `sysenter` starts a call.
The arguments are read then, the instruction is stepped over, and the result is read at the
next stop. The kernel reports that stop as `SIGTRAP` with `si_code` `TRAP_BRKPT`, a handler
entry as `si_code` 5, and any other signal after it: these were checked on Linux 6.1.

Three cases need care:

- **A signal arrives before the call runs.** The stop shows the instruction pointer still on
  the call. If the process handles the signal (`SigCgt` in `/proc/PID/status`), the handler
  runs first and the call is seen again when it returns; otherwise the call runs next.
- **A call is restarted.** After `-ERESTARTSYS` and the like, the kernel may move the
  instruction pointer back onto the call. A step that ends where it started, after such a
  result, is that restarted call (`restart_syscall` for `-ERESTART_RESTARTBLOCK`).
- **execve.** With `PTRACE_O_TRACEEXEC`, a successful call ends with an exec event, before
  any instruction of the new program; its result is 0.

The child stops itself with `SIGSTOP` before `execve`, so that the first call shown is
`execve` itself, like strace.

## Consequences

- One ptrace round trip per instruction: a dynamically linked hello world runs about 95,000
  instructions (17,000 when statically linked), each one a stop of the process. Tracing is
  slow by design, and much slower than strace.
- Calls made without one of these instructions (the vDSO's `clock_gettime`) are not seen;
  strace does not show them either.
- The same loop serves `-p`, attached with `PTRACE_SEIZE` and `PTRACE_INTERRUPT`, which also
  allows a clean detach on Ctrl-C.
