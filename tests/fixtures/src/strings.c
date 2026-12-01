#include <unistd.h>
int main(void)
{
    static const char binary[] = "\177ELF\2\1\1\0\0\0\0\0\0\0\0\0\3\0>\0\1\0\0\0\x50\x10\0\0";
    write(1, "short\n", 6);
    write(1, "a line longer than thirty two characters, to see truncation\n", 61);
    write(1, binary, sizeof binary - 1);
    write(1, "tab\there\r\v\f\x01\x1b[0m utf8 \xc3\xa9\n", 25);
    write(1, "\0001234", 5);
    return 0;
}
