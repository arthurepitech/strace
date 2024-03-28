/* Reads memory at address 0: the kernel stops it with SIGSEGV. */
int main(void)
{
    volatile int *nowhere = 0;

    return *nowhere;
}
