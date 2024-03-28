#include <time.h>
#include <unistd.h>
int main(void)
{
    struct timespec ts = {0, 200000000};
    for (int i = 0; i < 25; i++) {
        nanosleep(&ts, NULL);
        write(1, ".", 1);
    }
    return 0;
}
