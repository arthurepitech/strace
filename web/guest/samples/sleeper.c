/* Prints a dot every half second, for a minute: something to attach to. */
#include <time.h>
#include <unistd.h>

int main(void)
{
    struct timespec half = {0, 500000000};

    for (int i = 0; i < 120; i++) {
        write(1, ".", 1);
        nanosleep(&half, NULL);
    }
    return 0;
}
