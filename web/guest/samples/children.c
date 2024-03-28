/* Starts a child process, waits for it and reads its exit status. */
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int status = 0;
    pid_t child = fork();

    if (child == 0)
        _exit(7);
    waitpid(child, &status, 0);
    printf("child %d ended with %d\n", (int)child, WEXITSTATUS(status));
    return 0;
}
