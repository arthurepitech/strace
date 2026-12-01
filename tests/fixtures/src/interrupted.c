#include <signal.h>
#include <unistd.h>
static void on_alarm(int sig) { (void)sig; }
int main(void)
{
    char c;
    int fds[2];
    struct sigaction sa = {0};
    sa.sa_handler = on_alarm;
    sigaction(SIGALRM, &sa, NULL);
    pipe(fds);
    alarm(1);
    read(fds[0], &c, 1);
    return 0;
}
