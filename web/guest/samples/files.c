/* Reads a file, copies it, and makes two mistakes on purpose. */
#include <fcntl.h>
#include <unistd.h>

int main(void)
{
    char buffer[128];
    int input = open("notes.txt", O_RDONLY);
    ssize_t size = read(input, buffer, sizeof(buffer));
    int output = open("/tmp/copy.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);

    write(output, buffer, (size_t)size);
    close(output);
    close(input);
    open("missing.txt", O_RDONLY);
    close(42);
    return 0;
}
