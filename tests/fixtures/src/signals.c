#include <signal.h>
#include <string.h>
#include <unistd.h>
static void on_usr1(int sig) { (void)sig; write(1, "caught\n", 7); }
int main(void)
{
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_usr1;
    sigaction(SIGUSR1, &sa, NULL);
    kill(getpid(), SIGUSR1);
    signal(SIGUSR2, SIG_IGN);
    kill(getpid(), SIGUSR2);
    return 0;
}
