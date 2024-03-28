/*
** EPITECH PROJECT, 2024
** strace
** File description:
** The tracing loop. The process is single-stepped (PTRACE_SYSCALL is not
** allowed): before each instruction the tracer looks whether it is a system
** call; if it is, the arguments are read, the instruction is stepped over,
** and the result is read on the next stop.
*/

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/ptrace.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#include "call.h"
#include "format.h"
#include "process.h"
#include "siginfo.h"
#include "tracer.h"

    #define RESTART_RESTARTBLOCK 516
    #define SYSCALL_INSN_SIZE 2

typedef enum pending_e {
    PENDING_NONE,
    PENDING_NEXT,
    PENDING_RESTART
} pending_t;

typedef struct tracer_s {
    const options_t *options;
    pid_t pid;
    bool seized;
    call_t call;
    pending_t pending;
    uint64_t resume_pc;
    int inject;
    abi_t abi;
    const char *interrupted;
    bool prefix_open;
    bool resumed;
    size_t prefix_length;
    buffer_t line;
} tracer_t;

static volatile sig_atomic_t detach_requested = 0;

static void request_detach(int signal)
{
    (void)signal;
    detach_requested = 1;
}

/* A failed write has nowhere to be reported: the trace is the error output. */
static void write_text(const char *text, size_t length)
{
    ssize_t written = write(STDERR_FILENO, text, length);

    (void)written;
}

static void flush_line(tracer_t *tracer)
{
    write_text(tracer->line.data, tracer->line.length);
    buffer_clear(&tracer->line);
}

/*
** Another line while a call's line is still open: strace ends it with
** <unfinished ...> and continues it later with <... NAME resumed>.
*/
static void close_prefix(tracer_t *tracer)
{
    static const char unfinished[] = " <unfinished ...>\n";

    if (!tracer->prefix_open)
        return;
    write_text(unfinished, sizeof(unfinished) - 1);
    tracer->prefix_open = false;
    tracer->resumed = true;
}

static void emit(tracer_t *tracer)
{
    close_prefix(tracer);
    buffer_append_char(&tracer->line, '\n');
    flush_line(tracer);
}

/* Like strace, a 64-bit build says when the process switches to 32 bits. */
static void notice_abi(tracer_t *tracer)
{
    if (tracer->call.abi == tracer->abi)
        return;
    tracer->abi = tracer->call.abi;
    buffer_printf(&tracer->line, "[ Process PID=%d runs in %s mode. ]",
        (int)tracer->pid, tracer->abi == ABI_I386 ? "32 bit" : "64 bit");
    emit(tracer);
}

/* The part of the line known before the call runs, written at once. */
static void open_prefix(tracer_t *tracer)
{
    notice_abi(tracer);
    print_prefix(&tracer->call, tracer->options->detailed, &tracer->line);
    tracer->prefix_length = tracer->line.length;
    flush_line(tracer);
    tracer->prefix_open = true;
    tracer->resumed = false;
}

static void complete_call(tracer_t *tracer, bool returned, long result)
{
    size_t column = 0;
    buffer_t rest;

    tracer->call.returned = returned;
    tracer->call.result = result;
    if (tracer->options->detailed)
        decode_exit(&tracer->call);
    if (returned && result == -RESTART_RESTARTBLOCK
        && tracer->call.desc != NULL)
        tracer->interrupted = tracer->call.desc->name;
    if (tracer->prefix_open) {
        column = tracer->prefix_length;
    } else if (tracer->resumed) {
        buffer_printf(&tracer->line, "<... %s resumed>",
            tracer->call.desc != NULL ? tracer->call.desc->name : "syscall");
        column = tracer->line.length;
    } else {
        notice_abi(tracer);
        print_prefix(&tracer->call, tracer->options->detailed, &tracer->line);
        column = tracer->line.length;
    }
    tracer->prefix_open = false;
    tracer->resumed = false;
    buffer_init(&rest);
    print_rest(&tracer->call, tracer->options->detailed, &rest, column);
    buffer_append(&tracer->line, buffer_text(&rest));
    buffer_free(&rest);
    buffer_append_char(&tracer->line, '\n');
    flush_line(tracer);
    tracer->pending = PENDING_NONE;
}

static void start_call(tracer_t *tracer, const regs_t *regs, insn_kind_t kind,
    long number, uint64_t pc)
{
    uint64_t args[SYSCALL_MAX_ARGS];

    regs_syscall_args(tracer->pid, regs, kind, args);
    call_start(&tracer->call, tracer->pid, regs_abi(regs, kind), number, args);
    tracer->call.pc = pc;
    tracer->call.sp = regs_sp(regs);
    tracer->call.interrupted = tracer->interrupted;
    if (tracer->options->detailed)
        decode_entry(&tracer->call);
}

static bool is_restart_code(long value)
{
    return value == -512 || value == -513 || value == -514
        || value == -RESTART_RESTARTBLOCK;
}

/*
** After an interrupted call the kernel may execute it again on resume, by
** moving the instruction pointer back onto the system call instruction.
** Such a restart is noticed when the step ends where it started.
*/
static void expect_restart(tracer_t *tracer, const regs_t *regs, uint64_t pc)
{
    uint8_t code[INSN_PEEK_SIZE];
    long number = regs_orig_number(regs);
    insn_kind_t kind;

    if (pc < SYSCALL_INSN_SIZE || number < 0
        || !is_restart_code(regs_result(regs))
        || insn_fetch(tracer->pid, pc - SYSCALL_INSN_SIZE, code)
            < SYSCALL_INSN_SIZE)
        return;
    kind = insn_classify(code, SYSCALL_INSN_SIZE);
    if (kind != INSN_SYSCALL && kind != INSN_INT80)
        return;
    if (regs_result(regs) == -RESTART_RESTARTBLOCK)
        number = syscall_number(regs_abi(regs, kind), "restart_syscall");
    start_call(tracer, regs, kind, number, pc - SYSCALL_INSN_SIZE);
    tracer->pending = PENDING_RESTART;
}

/* Looks at the instruction the process is about to execute. */
static void inspect_next(tracer_t *tracer, const regs_t *regs)
{
    uint8_t code[INSN_PEEK_SIZE];
    uint64_t pc = regs_pc(regs);
    size_t size = insn_fetch(tracer->pid, pc, code);
    insn_kind_t kind = insn_classify(code, size);

    tracer->resume_pc = pc;
    if (kind == INSN_SYSCALL || kind == INSN_INT80 || kind == INSN_SYSENTER) {
        start_call(tracer, regs, kind, regs_entry_number(regs), pc);
        tracer->pending = PENDING_NEXT;
        open_prefix(tracer);
        return;
    }
    expect_restart(tracer, regs, pc);
}

static void on_step(tracer_t *tracer, const regs_t *regs)
{
    uint64_t pc = regs_pc(regs);

    if (tracer->pending == PENDING_NEXT)
        complete_call(tracer, true, regs_result(regs));
    else if (tracer->pending == PENDING_RESTART && pc == tracer->resume_pc
        && !is_restart_code(regs_result(regs)))
        complete_call(tracer, true, regs_result(regs));
    tracer->pending = PENDING_NONE;
    inspect_next(tracer, regs);
}

static void print_signal(tracer_t *tracer, const siginfo_t *info)
{
    buffer_append(&tracer->line, "--- ");
    format_signal_name(&tracer->line, info->si_signo);
    buffer_append_char(&tracer->line, ' ');
    format_siginfo(&tracer->line, info);
    buffer_append(&tracer->line, " ---");
    emit(tracer);
}

/*
** A signal is about to be delivered. If the process handles it, the handler
** runs before the pending call, which is seen again when the handler returns.
*/
static void on_signal(tracer_t *tracer, const regs_t *regs,
    const siginfo_t *info)
{
    if (tracer->pending == PENDING_NEXT && regs_pc(regs) != tracer->call.pc)
        complete_call(tracer, true, regs_result(regs));
    print_signal(tracer, info);
    tracer->inject = info->si_signo;
    if (tracer->pending != PENDING_NONE
        && caught_signal(tracer->pid, info->si_signo)) {
        tracer->pending = PENDING_NONE;
        tracer->resumed = false;
    }
}

static void on_group_stop(tracer_t *tracer, int signal)
{
    buffer_append(&tracer->line, "--- stopped by ");
    format_signal_name(&tracer->line, signal);
    buffer_append(&tracer->line, " ---");
    emit(tracer);
}

static bool is_kernel_trap(const siginfo_t *info)
{
    return info->si_signo == SIGTRAP && info->si_code > 0
        && info->si_code != SI_KERNEL;
}

static void on_stop(tracer_t *tracer, int status)
{
    int signal = WSTOPSIG(status);
    int event = (unsigned)status >> 16;
    siginfo_t info;
    regs_t regs;

    if (!regs_fetch(tracer->pid, &regs))
        return;
    if (event == PTRACE_EVENT_EXEC) {
        if (tracer->pending == PENDING_NEXT)
            complete_call(tracer, true, 0);
        inspect_next(tracer, &regs);
        return;
    }
    if (event == PTRACE_EVENT_STOP) {
        if (signal != SIGTRAP)
            on_group_stop(tracer, signal);
        inspect_next(tracer, &regs);
        return;
    }
    if (ptrace(PTRACE_GETSIGINFO, tracer->pid, NULL, &info) < 0) {
        on_group_stop(tracer, signal);
        return;
    }
    if (is_kernel_trap(&info))
        on_step(tracer, &regs);
    else
        on_signal(tracer, &regs, &info);
}

static void print_end(tracer_t *tracer, int status)
{
    if (WIFEXITED(status)) {
        buffer_printf(&tracer->line, "+++ exited with %d +++",
            WEXITSTATUS(status));
    } else {
        buffer_append(&tracer->line, "+++ killed by ");
        format_signal_name(&tracer->line, WTERMSIG(status));
        buffer_append(&tracer->line, WCOREDUMP(status) ? " (core dumped) +++"
            : " +++");
    }
    emit(tracer);
}

static void finish_pending(tracer_t *tracer)
{
    if (tracer->pending == PENDING_NEXT)
        complete_call(tracer, false, 0);
    tracer->pending = PENDING_NONE;
}

/*
** The signal to pass on when detaching from a stop: none for the traps of
** single-stepping, the stopped signal otherwise.
*/
static int signal_to_pass(tracer_t *tracer, int status)
{
    siginfo_t info;

    if (!WIFSTOPPED(status) || (unsigned)status >> 16 != 0
        || ptrace(PTRACE_GETSIGINFO, tracer->pid, NULL, &info) < 0
        || is_kernel_trap(&info))
        return 0;
    return info.si_signo;
}

/*
** A call interrupted while it was stepped over leaves the single-step trap
** of its return queued: it is let through and dropped, or the process would
** get a SIGTRAP once untraced.
*/
static void drop_step_trap(tracer_t *tracer)
{
    int status = 0;

    if (pending_signal(tracer->pid, SIGTRAP)
        && ptrace(PTRACE_CONT, tracer->pid, NULL, NULL) == 0)
        waitpid(tracer->pid, &status, __WALL);
}

/* Stops the process if it runs, then lets it go on untraced. */
static int detach(tracer_t *tracer, bool stopped, int status)
{
    int signal = 0;

    if (tracer->prefix_open) {
        buffer_append(&tracer->line, " <detached ...>\n");
        flush_line(tracer);
        tracer->prefix_open = false;
    }
    if (!stopped && (ptrace(PTRACE_INTERRUPT, tracer->pid, NULL, NULL) < 0
        || waitpid(tracer->pid, &status, __WALL) != tracer->pid))
        status = 0;
    signal = signal_to_pass(tracer, status);
    if (signal == 0)
        drop_step_trap(tracer);
    ptrace(PTRACE_DETACH, tracer->pid, NULL, (void *)(long)signal);
    fprintf(stderr, "%s: Process %d detached\n", tracer->options->program,
        (int)tracer->pid);
    return 0;
}

static int wait_for_stop(tracer_t *tracer, int *status)
{
    pid_t got = -1;

    do {
        got = waitpid(tracer->pid, status, __WALL);
    } while (got < 0 && errno == EINTR && !detach_requested);
    return got;
}

static int trace_loop(tracer_t *tracer)
{
    int status = 0;

    for (;;) {
        if (detach_requested && tracer->seized)
            return detach(tracer, true, status);
        ptrace(PTRACE_SINGLESTEP, tracer->pid, NULL,
            (void *)(long)tracer->inject);
        tracer->inject = 0;
        if (wait_for_stop(tracer, &status) < 0) {
            if (detach_requested && tracer->seized)
                return detach(tracer, false, 0);
            fprintf(stderr, "%s: waitpid: %s\n", tracer->options->program,
                strerror(errno));
            return 84;
        }
        if (WIFEXITED(status) || WIFSIGNALED(status)) {
            finish_pending(tracer);
            print_end(tracer, status);
            return status;
        }
        on_stop(tracer, status);
    }
}

static void install_handlers(bool seized)
{
    struct sigaction action;

    memset(&action, 0, sizeof(action));
    action.sa_handler = seized ? request_detach : SIG_IGN;
    sigaction(SIGINT, &action, NULL);
    sigaction(SIGQUIT, &action, NULL);
    if (seized) {
        sigaction(SIGTERM, &action, NULL);
        sigaction(SIGHUP, &action, NULL);
    }
}

static bool start(tracer_t *tracer)
{
    char path[PATH_LIMIT];
    int status = 0;

    if (tracer->seized)
        return attach_traced(tracer->options->program, tracer->pid);
    if (!resolve_command(tracer->options->command[0], path, sizeof(path))) {
        fprintf(stderr, "%s: Can't stat '%s': %s\n", tracer->options->program,
            tracer->options->command[0], strerror(ENOENT));
        return false;
    }
    tracer->pid = spawn_traced(tracer->options->program, path,
        tracer->options->command);
    if (tracer->pid < 0 || waitpid(tracer->pid, &status, 0) != tracer->pid
        || !WIFSTOPPED(status))
        return false;
    return ptrace(PTRACE_SETOPTIONS, tracer->pid, NULL,
        (void *)(long)(PTRACE_O_TRACEEXEC | PTRACE_O_EXITKILL)) == 0;
}

/* Ends like the traced program: its exit code, or killed by its signal. */
static int exit_code_of(int status)
{
    struct rlimit no_core = {0, 0};

    if (status == 0 || WIFEXITED(status))
        return WEXITSTATUS(status);
    setrlimit(RLIMIT_CORE, &no_core);
    signal(WTERMSIG(status), SIG_DFL);
    kill(getpid(), WTERMSIG(status));
    return 128 + WTERMSIG(status);
}

int tracer_run(const options_t *options)
{
    tracer_t tracer;
    int status = 0;

    memset(&tracer, 0, sizeof(tracer));
    tracer.options = options;
    tracer.pid = options->pid;
    tracer.seized = options->pid != 0;
    tracer.abi = ABI_NATIVE;
    call_init(&tracer.call);
    buffer_init(&tracer.line);
    if (!start(&tracer)) {
        call_free(&tracer.call);
        return 84;
    }
    install_handlers(tracer.seized);
    status = trace_loop(&tracer);
    call_free(&tracer.call);
    buffer_free(&tracer.line);
    if (status == 84)
        return 84;
    return tracer.seized ? 0 : exit_code_of(status);
}
