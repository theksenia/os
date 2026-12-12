#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <semaphore.h>

typedef struct
{
    char text[4096];
    int length;
    int eof;

} SharedData;

int main(int argc, char *argv[])
{
    if (argc < 5)
    {
        const char msg[] = "usage: ./child2 filename\n";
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

    int shm_fd = shm_open(argv[2], O_RDWR, 0666);
    if (shm_fd == -1)
    {
        write(2, "error: shm_open failed\n", 23);
        exit(1);
    }

    SharedData *shm = mmap(NULL, sizeof(SharedData), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (shm == MAP_FAILED)
    {
        write(2, "error: mmap failed\n", 19);
        exit(1);
    }

    sem_t *sem_empty = sem_open(argv[3], 0);
    sem_t *sem_full = sem_open(argv[4], 0);
    if (sem_empty == SEM_FAILED || sem_full == SEM_FAILED)
    {
        write(2, "error: sem_open failed\n", 23);
        exit(1);
    }

    while (1)
    {
        sem_wait(sem_full);

        if (shm->eof == 1)
        {
            sem_post(sem_empty);
            break;
        }

        int n = shm->length;
        char buf[4096];
        for (int i = 0; i < n; i++)
        {
            buf[i] = shm->text[i];
        }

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
        sem_post(sem_empty);
    }
    close(fd);
    munmap(shm, sizeof(SharedData));
    close(shm_fd);
    sem_close(sem_empty);
    sem_close(sem_full);
    return 0;
}