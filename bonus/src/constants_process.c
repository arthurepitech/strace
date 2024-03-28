/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Names of signals and of the constants of processes (bonus)
*/

#include <signal.h>
#include "constants.h"
#include "format.h"
#include "xlat.h"

    #define CLONE_SIGNAL_MASK 0xff

static const xlat_t sigmask_how[] = {
    {0, "SIG_BLOCK"}, {1, "SIG_UNBLOCK"}, {2, "SIG_SETMASK"}, XLAT_END
};

static const xlat_t wait_options[] = {
    {1, "WNOHANG"}, {2, "WUNTRACED"}, {4, "WEXITED"}, {8, "WCONTINUED"},
    {0x1000000, "WNOWAIT"}, {0x80000000, "__WCLONE"},
    {0x40000000, "__WALL"}, {0x20000000, "__WNOTHREAD"}, XLAT_END
};

static const xlat_t sigaction_flags[] = {
    {0x04000000, "SA_RESTORER"}, {0x08000000, "SA_ONSTACK"},
    {0x10000000, "SA_RESTART"}, {0x20000000, "SA_INTERRUPT"},
    {0x40000000, "SA_NODEFER"}, {0x80000000, "SA_RESETHAND"},
    {4, "SA_SIGINFO"}, {1, "SA_NOCLDSTOP"}, {2, "SA_NOCLDWAIT"}, XLAT_END
};

static const xlat_t clone_flags[] = {
    {0x100, "CLONE_VM"}, {0x200, "CLONE_FS"}, {0x400, "CLONE_FILES"},
    {0x800, "CLONE_SIGHAND"}, {0x1000, "CLONE_PIDFD"},
    {0x2000, "CLONE_PTRACE"}, {0x4000, "CLONE_VFORK"},
    {0x8000, "CLONE_PARENT"}, {0x10000, "CLONE_THREAD"},
    {0x20000, "CLONE_NEWNS"}, {0x40000, "CLONE_SYSVSEM"},
    {0x80000, "CLONE_SETTLS"}, {0x100000, "CLONE_PARENT_SETTID"},
    {0x200000, "CLONE_CHILD_CLEARTID"}, {0x400000, "CLONE_UNTRACED"},
    {0x1000000, "CLONE_CHILD_SETTID"}, {0x2000000, "CLONE_NEWCGROUP"},
    {0x4000000, "CLONE_NEWUTS"}, {0x8000000, "CLONE_NEWIPC"},
    {0x10000000, "CLONE_NEWUSER"}, {0x20000000, "CLONE_NEWPID"},
    {0x40000000, "CLONE_NEWNET"}, {0x80000000, "CLONE_IO"}, XLAT_END
};

static const xlat_t generic_codes[] = {
    {0, "SI_USER"}, {0x80, "SI_KERNEL"}, {(uint64_t)-1, "SI_QUEUE"},
    {(uint64_t)-2, "SI_TIMER"}, {(uint64_t)-3, "SI_MESGQ"},
    {(uint64_t)-4, "SI_ASYNCIO"}, {(uint64_t)-5, "SI_SIGIO"},
    {(uint64_t)-6, "SI_TKILL"}, {(uint64_t)-7, "SI_DETHREAD"},
    {(uint64_t)-60, "SI_ASYNCNL"}, XLAT_END
};

static const xlat_t segv_codes[] = {
    {1, "SEGV_MAPERR"}, {2, "SEGV_ACCERR"}, {3, "SEGV_BNDERR"},
    {4, "SEGV_PKUERR"}, XLAT_END
};

static const xlat_t bus_codes[] = {
    {1, "BUS_ADRALN"}, {2, "BUS_ADRERR"}, {3, "BUS_OBJERR"},
    {4, "BUS_MCEERR_AR"}, {5, "BUS_MCEERR_AO"}, XLAT_END
};

static const xlat_t ill_codes[] = {
    {1, "ILL_ILLOPC"}, {2, "ILL_ILLOPN"}, {3, "ILL_ILLADR"},
    {4, "ILL_ILLTRP"}, {5, "ILL_PRVOPC"}, {6, "ILL_PRVREG"},
    {7, "ILL_COPROC"}, {8, "ILL_BADSTK"}, XLAT_END
};

static const xlat_t fpe_codes[] = {
    {1, "FPE_INTDIV"}, {2, "FPE_INTOVF"}, {3, "FPE_FLTDIV"},
    {4, "FPE_FLTOVF"}, {5, "FPE_FLTUND"}, {6, "FPE_FLTRES"},
    {7, "FPE_FLTINV"}, {8, "FPE_FLTSUB"}, {14, "FPE_FLTUNK"},
    {15, "FPE_CONDTRAP"}, XLAT_END
};

static const xlat_t trap_codes[] = {
    {1, "TRAP_BRKPT"}, {2, "TRAP_TRACE"}, {3, "TRAP_BRANCH"},
    {4, "TRAP_HWBKPT"}, {5, "TRAP_UNK"}, {6, "TRAP_PERF"}, XLAT_END
};

static const xlat_t chld_codes[] = {
    {1, "CLD_EXITED"}, {2, "CLD_KILLED"}, {3, "CLD_DUMPED"},
    {4, "CLD_TRAPPED"}, {5, "CLD_STOPPED"}, {6, "CLD_CONTINUED"}, XLAT_END
};

void format_signal(buffer_t *out, int number)
{
    format_signal_name(out, number);
}

/* Members of a set print without "SIG": [INT TERM]. */
static void format_short_name(buffer_t *out, int number)
{
    const char *name = signal_name(number);

    if (name != NULL)
        buffer_append(out, name + 3);
    else
        buffer_printf(out, "%d", number);
}

void format_sigmask(buffer_t *out, const uint8_t *mask, size_t bytes)
{
    format_signal_set(out, mask, bytes, format_short_name);
}

void format_sigmask_how(buffer_t *out, uint64_t how)
{
    format_enum(out, sigmask_how, how, "SIG_???");
}

void format_sa_handler(buffer_t *out, uint64_t handler)
{
    if (handler == 0)
        buffer_append(out, "SIG_DFL");
    else if (handler == 1)
        buffer_append(out, "SIG_IGN");
    else
        format_pointer(out, handler);
}

void format_sa_flags(buffer_t *out, uint64_t flags)
{
    format_flags(out, sigaction_flags, flags, "SA_???");
}

static const xlat_t *codes_of(int signal)
{
    switch (signal) {
    case SIGSEGV:
        return segv_codes;
    case SIGBUS:
        return bus_codes;
    case SIGILL:
        return ill_codes;
    case SIGFPE:
        return fpe_codes;
    case SIGTRAP:
        return trap_codes;
    case SIGCHLD:
        return chld_codes;
    default:
        return NULL;
    }
}

void format_si_code(buffer_t *out, int signo, int code)
{
    uint64_t value = (uint64_t)(int64_t)code;
    const char *name = xlat_name(generic_codes, value);
    const xlat_t *specific = codes_of(signo);

    if (name == NULL && specific != NULL)
        name = xlat_name(specific, value);
    if (name != NULL)
        buffer_append(out, name);
    else
        buffer_printf(out, "%d", code);
}

void format_clone_flags(buffer_t *out, uint64_t flags)
{
    uint64_t rest = flags & ~(uint64_t)CLONE_SIGNAL_MASK;
    int signal = (int)(flags & CLONE_SIGNAL_MASK);

    if (rest == 0) {
        format_signal(out, signal);
        return;
    }
    format_flags(out, clone_flags, rest, "CLONE_???");
    if (signal != 0) {
        buffer_append_char(out, '|');
        format_signal(out, signal);
    }
}

void format_wait_options(buffer_t *out, uint64_t options)
{
    format_flags(out, wait_options, options, "W???");
}
