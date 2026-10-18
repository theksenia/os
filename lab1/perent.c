#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <time.h>

int main()
{
    srand(time(NULL));

    char file1[256];
    char file2[256];
    ssize_t len;

    len = read(0, file1, sizeof(file1) - 1);

    if (len <= 0)
    {
        const char msg[] = "error: no filename for child1\n";
        write(2, msg, sizeof(msg) - 1);
        exit(1);
    }
    if (file1[len - 1] == '\n')
        len--;
    file1[len] = '\0';

    len = read(0, file2, sizeof(file2) - 1);
    if (len <= 0)
    {
        const char msg[] = "error: no filename for child2\n";
        write(2, msg, sizeof(msg) - 1);
        exit(1);
    }
    if (file2[len - 1] == '\n')
        len--;
    file2[len] = '\0';

    int pipe1[2];
    if (pipe(pipe1) == -1)
    {
        const char msg[] = "error: pipe1 failed\n";
        write(2, msg, sizeof(msg) - 1);
        exit(1);
    }
    int pipe2[2];
    if (pipe(pipe2) == -1)
    {
        const char msg[] = "error: pipe2 failed\n";
        write(2, msg, sizeof(msg) - 1);
        exit(1);
    }

    pid_t pid1 = fork();
    if (pid1 == -1)
    {
        const char msg[] = "error: fork failed\n";
        write(2, msg, sizeof(msg) - 1);
        exit(1);
    }
    if (pid1 == 0)
    {
        close(pipe1[1]);

        dup2(pipe1[0], 0);

        close(pipe1[0]);
        close(pipe2[0]);
        close(pipe2[1]);
        execl("./child1", "child1", file1, NULL);

        const char msg[] = "error: exec1 failed\n";
        write(2, msg, sizeof(msg) - 1);
        exit(1);
    }

    pid_t pid2 = fork();
    if (pid2 == -1)
    {

        const char msg[] = "error: fork2 failed\n";
        write(2, msg, sizeof(msg) - 1);
        exit(1);
    }
    if (pid2 == 0)
    {
        close(pipe2[1]);
        dup2(pipe2[0], 0);
        close(pipe2[0]);
        close(pipe1[0]);
        close(pipe1[1]);

        execl("./child2", "child2", file2, NULL);
        const char msg[] = "error: exec2 failed\n";
        write(2, msg, sizeof(msg) - 1);
        exit(1);
    }

    close(pipe1[0]);
    close(pipe2[0]);
    char buf[4096];
    ssize_t n;

    while ((n = read(0, buf, sizeof(buf))) > 0)
    {
        int r = rand() % 100;
        if (r < 80)
        {
            if (write(pipe1[1], buf, n) != n)
            {
                const char msg[] = "error: write to pipe1 failed\n";
                write(2, msg, sizeof(msg) - 1);
                exit(1);
            }
        }
        else
        {
            if (write(pipe2[1], buf, n) != n)
            {
                const char msg[] = "error: write to pipe2 failed\n";
                write(2, msg, sizeof(msg) - 1);
                exit(1);
            }
        }
    }
    close(pipe1[1]);
    close(pipe2[1]);
    wait(NULL);
    wait(NULL);
    return 0;
}
