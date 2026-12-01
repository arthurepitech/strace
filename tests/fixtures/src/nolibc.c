/* No libc: every system call is visible and the trace is the same on any machine. */
static long sys3(long n, long a, long b, long c)
{
    long ret;
    __asm__ volatile ("syscall" : "=a"(ret) : "a"(n), "D"(a), "S"(b), "d"(c) : "rcx", "r11", "memory");
    return ret;
}
static const char message[] = "hello from a program without libc\n";
static const char missing[] = "/does/not/exist";
void _start(void)
{
    sys3(1, 1, (long)message, sizeof message - 1);
    sys3(257, -100, (long)missing, 0);
    sys3(3, 99, 0, 0);
    sys3(39, 0, 0, 0);
    sys3(231, 5, 0, 0);
    for (;;) {}
}
