#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        const char msg[] = "usage: ./child1 filename\n";
        write(2, msg, sizeof(msg) - 1);

        exit(1);
    }

    int fd = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd == -1)
    {
        const char msg[] = "error: cannot open file\n";
        write(2, msg, sizeof(msg) - 1);
        exit(1);
    }

    char buf[4096];
    ssize_t n;

    while ((n = read(0, buf, sizeof(buf))) > 0)
    {

        ssize_t len_to_rev = n;
        if (buf[n - 1] == '\n')
        {
            len_to_rev = n - 1;
        }
        for (ssize_t i = 0; i < len_to_rev / 2; i++)
        {
            char t = buf[i];
            buf[i] = buf[len_to_rev - 1 - i];
            buf[len_to_rev - 1 - i] = t;
        }
        if (write(fd, buf, n) != n)
        {

            const char msg[] = "error: write failed\n";
            write(2, msg, sizeof(msg) - 1);
            exit(1);
        }
    }
    close(fd);
    return 0;
}