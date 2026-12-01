/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Decoders of structures, signals and processes, on the test process itself
*/

#include <criterion/criterion.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include "call_helpers.h"
#include "kernel_types.h"

static call_t call;
static buffer_t line;

static void setup(void)
{
    buffer_init(&line);
}

static void teardown(void)
{
    call_free(&call);
    buffer_free(&line);
}

TestSuite(structs, .init = setup, .fini = teardown);

Test(structs, mmap_flags_and_offset)
{
    uint64_t anonymous[6] = {0, 8192, 3, 0x22, (uint64_t)-1, 0};
    uint64_t file[6] = {0x7f0000001000, 1396736, 5, 0x812, 3, 0x26000};

    cr_assert_str_eq(run_call(&call, &line, "mmap", anonymous, true,
        0x7ffff7fc1000), "mmap(NULL, 8192, PROT_READ|PROT_WRITE, "
        "MAP_PRIVATE|MAP_ANONYMOUS, -1, 0) = 0x7ffff7fc1000");
    cr_assert_str_eq(run_call(&call, &line, "mmap", file, true, 0x7f0000001000),
        "mmap(0x7f0000001000, 1396736, PROT_READ|PROT_EXEC, "
        "MAP_PRIVATE|MAP_FIXED|MAP_DENYWRITE, 3, 0x26000) = 0x7f0000001000");
}

Test(structs, newfstatat)
{
    kernel_stat_t st;
    uint64_t args[6] = {3, PTR(""), PTR(&st), 0x1000};

    memset(&st, 0, sizeof(st));
    st.mode = 0100644;
    st.size = 19055;
    cr_assert_str_eq(run_call(&call, &line, "newfstatat", args, true, 0),
        "newfstatat(3, \"\", {st_mode=S_IFREG|0644, st_size=19055, ...}, "
        "AT_EMPTY_PATH) = 0");
    st.mode = 020620;
    st.rdev = (136 << 8) | 1;
    cr_assert_str_eq(run_call(&call, &line, "newfstatat", args, true, 0),
        "newfstatat(3, \"\", {st_mode=S_IFCHR|0620, st_rdev=makedev(0x88, 0x1), "
        "...}, AT_EMPTY_PATH) = 0");
    cr_assert(strstr(run_call(&call, &line, "newfstatat", args, true, -9),
        "{st_mode") == NULL);
}

Test(structs, signals_and_masks)
{
    uint64_t action[4] = {0x401136, 0x04000000, 0x401000, 0};
    uint64_t set = 1ULL << (SIGCHLD - 1);
    uint64_t old = 0;
    uint64_t sigaction_args[6] = {SIGUSR1, PTR(action), 0, 8};
    uint64_t mask_args[6] = {0, PTR(&set), PTR(&old), 8};
    uint64_t kill_args[6] = {42, SIGTERM};

    cr_assert_str_eq(run_call(&call, &line, "rt_sigaction", sigaction_args, true,
        0), "rt_sigaction(SIGUSR1, {sa_handler=0x401136, sa_mask=[], "
        "sa_flags=SA_RESTORER, sa_restorer=0x401000}, NULL, 8) = 0");
    cr_assert_str_eq(run_call(&call, &line, "rt_sigprocmask", mask_args, true,
        0), "rt_sigprocmask(SIG_BLOCK, [CHLD], [], 8) = 0");
    cr_assert_str_eq(run_call(&call, &line, "kill", kill_args, true, 0),
        "kill(42, SIGTERM)                       = 0");
}

Test(structs, execve_arguments)
{
    static char *argv[] = {"./prog", "a \"b\"", NULL};
    static char *envp[] = {"A=1", NULL};
    uint64_t args[6] = {PTR(argv[0]), PTR(argv), PTR(envp)};
    char expected[128];

    snprintf(expected, sizeof(expected), "execve(\"./prog\", [\"./prog\", "
        "\"a \\\"b\\\"\"], %p /* 1 var */) = 0", (void *)envp);
    cr_assert_str_eq(run_call(&call, &line, "execve", args, true, 0), expected);
}

Test(structs, wait_status)
{
    int exited = 7 << 8;
    int killed = SIGSEGV | 0x80;
    uint64_t exit_args[6] = {(uint64_t)-1, PTR(&exited), 0, 0};
    uint64_t kill_args[6] = {(uint64_t)-1, PTR(&killed), 0, 0};

    cr_assert_str_eq(run_call(&call, &line, "wait4", exit_args, true, 1234),
        "wait4(-1, [{WIFEXITED(s) && WEXITSTATUS(s) == 7}], 0, NULL) = 1234");
    cr_assert_str_eq(run_call(&call, &line, "wait4", kill_args, true, 1234),
        "wait4(-1, [{WIFSIGNALED(s) && WTERMSIG(s) == SIGSEGV && WCOREDUMP(s)}], "
        "0, NULL) = 1234");
}

Test(structs, clone_fields)
{
    uint64_t args[6] = {0x01200011, 0, 0, 0x7ffff7d8aa10, 0};

    cr_assert_str_eq(run_call(&call, &line, "clone", args, true, 1234),
        "clone(child_stack=NULL, flags=CLONE_CHILD_CLEARTID|CLONE_CHILD_SETTID|"
        "SIGCHLD, child_tidptr=0x7ffff7d8aa10) = 1234");
}

Test(structs, limits_names_and_random_bytes)
{
    uint64_t limits[2] = {8192 * 1024, UINT64_MAX};
    kernel_utsname_t uts;
    uint8_t random_bytes[3] = {0x12, 0xab, 0x00};
    uint64_t prlimit_args[6] = {0, 3, 0, PTR(limits)};
    uint64_t uname_args[6] = {PTR(&uts)};
    uint64_t random_args[6] = {PTR(random_bytes), 3, 1};

    memset(&uts, 0, sizeof(uts));
    strcpy(uts.sysname, "Linux");
    strcpy(uts.nodename, "vm");
    cr_assert_str_eq(run_call(&call, &line, "prlimit64", prlimit_args, true, 0),
        "prlimit64(0, RLIMIT_STACK, NULL, {rlim_cur=8192*1024, "
        "rlim_max=RLIM64_INFINITY}) = 0");
    cr_assert_str_eq(run_call(&call, &line, "uname", uname_args, true, 0),
        "uname({sysname=\"Linux\", nodename=\"vm\", ...}) = 0");
    cr_assert_str_eq(run_call(&call, &line, "getrandom", random_args, true, 3),
        "getrandom(\"\\x12\\xab\\x00\", 3, GRND_NONBLOCK) = 3");
}

Test(structs, pipes_fcntl_and_terminals)
{
    int fds[2] = {3, 4};
    uint16_t size[4] = {24, 80, 0, 0};
    uint32_t termios[4] = {0x500, 0x5, 0xbf, 0x8a3b};
    uint64_t pipe_args[6] = {PTR(fds), 02000000};
    uint64_t fcntl_args[6] = {3, 3};
    uint64_t winsize_args[6] = {1, 0x5413, PTR(size)};
    uint64_t termios_args[6] = {1, 0x5401, PTR(termios)};

    cr_assert_str_eq(run_call(&call, &line, "pipe2", pipe_args, true, 0),
        "pipe2([3, 4], O_CLOEXEC)                = 0");
    cr_assert_str_eq(run_call(&call, &line, "fcntl", fcntl_args, true, 0x8002),
        "fcntl(3, F_GETFL)                       = 0x8002 (flags "
        "O_RDWR|O_LARGEFILE)");
    cr_assert_str_eq(run_call(&call, &line, "ioctl", winsize_args, true, 0),
        "ioctl(1, TIOCGWINSZ, {ws_row=24, ws_col=80, ws_xpixel=0, "
        "ws_ypixel=0}) = 0");
    cr_assert_str_eq(run_call(&call, &line, "ioctl", termios_args, true, 0),
        "ioctl(1, TCGETS, {c_iflag=ICRNL|IXON, c_oflag=NL0|CR0|TAB0|BS0|VT0|FF0|"
        "OPOST|ONLCR, c_cflag=B38400|CS8|CREAD, c_lflag=ISIG|ICANON|ECHO|ECHOE|"
        "ECHOK|IEXTEN|ECHOCTL|ECHOKE, ...}) = 0");
}

Test(structs, sleeps)
{
    kernel_timespec64_t request = {1, 500};
    uint64_t args[6] = {0, 0, PTR(&request), 0};

    cr_assert_str_eq(run_call(&call, &line, "clock_nanosleep", args, true, 0),
        "clock_nanosleep(CLOCK_REALTIME, 0, {tv_sec=1, tv_nsec=500}, NULL) = 0");
}

Test(structs, getcwd_and_iovec)
{
    static const char cwd[] = "/root";
    static const char hello[] = "hello";
    struct {
        const void *base;
        size_t length;
    } iov[2] = {{hello, 5}, {"\n", 1}};
    uint64_t cwd_args[6] = {PTR(cwd), 4096};
    uint64_t writev_args[6] = {1, PTR(iov), 2};

    cr_assert_str_eq(run_call(&call, &line, "getcwd", cwd_args, true, 6),
        "getcwd(\"/root\", 4096)                   = 6");
    cr_assert_str_eq(run_call(&call, &line, "writev", writev_args, true, 6),
        "writev(1, [{iov_base=\"hello\", iov_len=5}, {iov_base=\"\\n\", "
        "iov_len=1}], 2) = 6");
}
