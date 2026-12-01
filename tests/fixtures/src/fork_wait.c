/* SIGCHLD stays blocked until the child is reaped, so that it arrives at the
 * same place whatever the speed of the parent. */
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int status = 0;
    sigset_t child;
    pid_t pid;

    sigemptyset(&child);
    sigaddset(&child, SIGCHLD);
    sigprocmask(SIG_BLOCK, &child, NULL);
    pid = fork();
    if (pid == 0)
        _exit(7);
    waitpid(pid, &status, 0);
    sigprocmask(SIG_UNBLOCK, &child, NULL);
    return WEXITSTATUS(status) == 7 ? 0 : 1;
}
