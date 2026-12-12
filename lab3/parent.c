#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <time.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <stdio.h>

typedef struct
{
    char text[4096];
    int length;
    int eof;

} SharedData;

int main()
{
    srand(time(NULL));

    int pid = getpid();
    char shm_name1[64], shm_name2[64];
    char sem_empty1_name[64], sem_full1_name[64];
    char sem_empty2_name[64], sem_full2_name[64];

    sprintf(shm_name1, "/shm1_%d", pid);
    sprintf(shm_name2, "/shm2_%d", pid);
    sprintf(sem_empty1_name, "/sem_e1_%d", pid);
    sprintf(sem_full1_name, "/sem_f1_%d", pid);
    sprintf(sem_empty2_name, "/sem_e2_%d", pid);
    sprintf(sem_full2_name, "/sem_f2_%d", pid);

    int shm_fd1 = shm_open(shm_name1, O_CREAT | O_RDWR, 0666);
    if (shm_fd1 == -1)
    {
        write(2, "Error: shm_open 1 failed\n", 25);
        exit(1);
    }

    if (ftruncate(shm_fd1, sizeof(SharedData)) == -1)
    {
        write(2, "Error: ftruncate 1 failed\n", 26);
        exit(1);
    }

    SharedData *shm1 = mmap(NULL, sizeof(SharedData), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd1, 0);

    if (shm1 == MAP_FAILED)
    {
        write(2, "Error: mmap 1 failed\n", 21);
        exit(1);
    }

    shm1->eof = 0;

    int shm_fd2 = shm_open(shm_name2, O_CREAT | O_RDWR, 0666);
    if (shm_fd2 == -1)
    {
        write(2, "Error: shm_open 2 failed\n", 25);
        exit(1);
    }

    if (ftruncate(shm_fd2, sizeof(SharedData)) == -1)
    {
        write(2, "Error: ftruncate 2 failed\n", 26);
        exit(1);
    }

    SharedData *shm2 = mmap(NULL, sizeof(SharedData), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd2, 0);
    if (shm2 == MAP_FAILED)
    {
        write(2, "Error: mmap 2 failed\n", 21);
        exit(1);
    }

    shm2->eof = 0;

    sem_t *sem_empty1 = sem_open(sem_empty1_name, O_CREAT, 0666, 1);
    sem_t *sem_full1 = sem_open(sem_full1_name, O_CREAT, 0666, 0);
    sem_t *sem_empty2 = sem_open(sem_empty2_name, O_CREAT, 0666, 1);
    sem_t *sem_full2 = sem_open(sem_full2_name, O_CREAT, 0666, 0);

    if (sem_empty1 == SEM_FAILED || sem_empty2 == SEM_FAILED || sem_full1 == SEM_FAILED || sem_full2 == SEM_FAILED)
    {
        write(2, "Error: sem_open failed\n", 23);
        exit(1);
    }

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

    pid_t pid1 = fork();
    if (pid1 == -1)
    {
        const char msg[] = "error: fork failed\n";
        write(2, msg, sizeof(msg) - 1);
        exit(1);
    }
    if (pid1 == 0)
    {
        execl("./child1", "child1", file1, shm_name1, sem_empty1_name, sem_full1_name, NULL);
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
        execl("./child2", "child2", file2, shm_name2, sem_empty2_name, sem_full2_name, NULL);
        const char msg[] = "error: exec2 failed\n";
        write(2, msg, sizeof(msg) - 1);
        exit(1);
    }

    char buf[4096];
    ssize_t n;

    while ((n = read(0, buf, sizeof(buf))) > 0)
    {
        int r = rand() % 100;
        if (r < 80)
        {
            sem_wait(sem_empty1);
            for (int i = 0; i < n; i++)
            {
                shm1->text[i] = buf[i];
            }
            shm1->length = n;
            sem_post(sem_full1);
        }
        else
        {
            sem_wait(sem_empty2);
            for (int i = 0; i < n; i++)
            {
                shm2->text[i] = buf[i];
            }
            shm2->length = n;
            sem_post(sem_full2);
        }
    }

    sem_wait(sem_empty1);
    shm1->eof = 1;
    sem_post(sem_full1);

    sem_wait(sem_empty2);
    shm2->eof = 1;
    sem_post(sem_full2);

    wait(NULL);
    wait(NULL);

    munmap(shm1, sizeof(SharedData));
    munmap(shm2, sizeof(SharedData));

    close(shm_fd1);
    close(shm_fd2);

    shm_unlink(shm_name1);
    shm_unlink(shm_name2);

    sem_close(sem_empty1);
    sem_close(sem_full1);
    sem_close(sem_empty2);
    sem_close(sem_full2);

    sem_unlink(sem_empty1_name);
    sem_unlink(sem_full1_name);
    sem_unlink(sem_empty2_name);
    sem_unlink(sem_full2_name);

    return 0;
}