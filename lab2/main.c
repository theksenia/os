#include <unistd.h> 
#include <stdlib.h> 
#include <time.h>
#include <pthread.h>

typedef struct
{
    int *arr;
    int left;
    int right;
    int depth; 
} ThreadArgs;

void swap(int *a, int *b)
{ 
    int tmp = *a;
    *a = *b;
    *b = tmp;
}

void quick_sort(ThreadArgs uns)
{
    if (uns.left >= uns.right) 
        return;
    int middle = uns.left + (uns.right - uns.left) / 2; 
    int pivot = uns.arr[middle];
    int i = uns.left, j = uns.right;
    while (i <= j)
    {
        while (uns.arr[i] < pivot)
            i++;
        while (uns.arr[j] > pivot)
            j--;
        if (i <= j) 
        {
            swap(&uns.arr[i], &uns.arr[j]);
            i++;
            j--;
        }
    }
    if (uns.left < j) 
    {
        ThreadArgs left_args = {uns.arr, uns.left, j, uns.depth};
        quick_sort(left_args);
    }
    if (uns.right > i)
    {
        ThreadArgs right_args = {uns.arr, i, uns.right, uns.depth};
        quick_sort(right_args);
    }
}

void *quick_sort_thread(void *args)
{
    ThreadArgs *uns = (ThreadArgs *)args;
    if (uns->left >= uns->right) 
        return NULL;
    int middle = uns->left + (uns->right - uns->left) / 2; 
    int pivot = uns->arr[middle];
    int i = uns->left, j = uns->right;
    while (i <= j)
    {
        while (uns->arr[i] < pivot)
            i++;
        while (uns->arr[j] > pivot)
            j--;
        if (i <= j)
        {
            swap(&uns->arr[i], &uns->arr[j]);
            i++;
            j--;
        }
    }
    if (uns->depth > 0)
    {
        pthread_t thread_id;
        ThreadArgs left_args;
        if (uns->left < j)
        {
            left_args = (ThreadArgs){uns->arr, uns->left, j, uns->depth - 1};
            pthread_create(&thread_id, NULL, quick_sort_thread, &left_args);
        }
        if (uns->right > i)
        {
            ThreadArgs right_args = {uns->arr, i, uns->right, uns->depth - 1};
            quick_sort_thread(&right_args); 
        }
        if (uns->left < j)
        {
            pthread_join(thread_id, NULL);
        }
    }
    else
    {
        if (uns->left < j)
        {
            ThreadArgs left_args = {uns->arr, uns->left, j, uns->depth};
            quick_sort(left_args);
        }
        if (uns->right > i)
        {
            ThreadArgs right_args = {uns->arr, i, uns->right, uns->depth};
            quick_sort(right_args);
        }
    }
    return NULL;
}

double get_time_ms()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_nsec / 1000000.0 + ts.tv_sec * 1000.0;
}

void print_str(const char *str)
{
    int len = 0;
    while (str[len] != '\0')
        len++;
    write(1, str, len);
}

void print_int(int num)
{
    char buf[20];
    int i = 0;
    if (num == 0)
    {
        write(1, "0", 1);
        return;
    }
    while (num > 0)
    {
        buf[i++] = (num % 10) + '0';
        num /= 10;
    }

    for (int j = i - 1; j >= 0; j--)
    {
        write(1, &buf[j], 1);
    }
}

void print_float(double num)
{
    int int_part = (int)num;
    print_int(int_part);

    write(1, ".", 1);

    int frac_part = (int)((num - int_part) * 100.0 + 0.5);

    if (frac_part < 10)
        write(1, "0", 1);

    print_int(frac_part);
}
int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        print_str("Использование: ");
        print_str(argv[0]);
        print_str(" <размер_массива> <глубина>\n");
        return 1;
    }

    int N = atoi(argv[1]);
    int depth = atoi(argv[2]);

    print_str("Размер массива: ");
    print_int(N);
    print_str(", Глубина потоков: ");
    print_int(depth);
    print_str("\n");

    int *arr_seq = malloc(N * sizeof(int));
    int *arr_par = malloc(N * sizeof(int));

    srand(time(NULL));
    for (int i = 0; i < N; i++)
    {
        arr_seq[i] = rand() % 100000; // Случайное число от 0 до 99999
        arr_par[i] = arr_seq[i];
    }

    ThreadArgs seq_args = {arr_seq, 0, N - 1, 0};
    double start_seq = get_time_ms();
    quick_sort(seq_args);
    double end_seq = get_time_ms();
    double time_seq = end_seq - start_seq;
    print_str("Последовательная: ");
    print_float(time_seq);
    print_str(" мс\n");

    ThreadArgs par_args = {arr_par, 0, N - 1, depth};
    double start_par = get_time_ms();
    quick_sort_thread(&par_args);
    double end_par = get_time_ms();
    double time_par = end_par - start_par;
    print_str("Параллельная:     ");
    print_float(time_par);
    print_str(" мс\n");

    int ok = 1;
    for (int i = 1; i < N; i++)
    {
        if (arr_seq[i - 1] > arr_seq[i] || arr_par[i - 1] > arr_par[i])
        {
            ok = 0;
            break;
        }
    }
    if (ok)
        print_str("Проверка: массивы отсортированы верно!\n");
    else
        print_str("ОШИБКА: массив не отсортирован!\n");
    if (time_par > 0)
    {
        double speedup = time_seq / time_par;
        int num_threads = 1 << depth;
        double efficiency = speedup / num_threads;
        print_str("Ускорение (S):     ");
        print_float(speedup);
        print_str("\n");

        print_str("Эффективность (X): ");
        print_float(efficiency);
        print_str(" (при ~");
        print_int(num_threads);
        print_str(" потоках)\n");
    }

    free(arr_seq);
    free(arr_par);

    return 0;
}
