#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
int main(void)
{
    char buf[64];
    int fd = open("/nonexistent/file", O_RDONLY);
    fd = open("/tmp/strace_fixture.txt", O_WRONLY | O_CREAT | O_TRUNC, 0640);
    write(fd, "first line\n\tsecond \"quoted\" line\\ end\n", 39);
    lseek(fd, 0, SEEK_SET);
    close(fd);
    fd = openat(AT_FDCWD, "/tmp/strace_fixture.txt", O_RDONLY | O_CLOEXEC);
    struct stat st;
    fstat(fd, &st);
    read(fd, buf, sizeof buf);
    close(fd);
    access("/tmp/strace_fixture.txt", R_OK | W_OK);
    unlink("/tmp/strace_fixture.txt");
    mkdir("/tmp/strace_dir", 0755);
    rmdir("/tmp/strace_dir");
    close(42);
    return 0;
}
