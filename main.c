#define _GNU_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <semaphore.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define KEYBOARD_CAP 10
#define MIN_STUDENTS KEYBOARD_CAP
#define MAX_STUDENTS 20

#define MIN_KEYBOARDS 1
#define MAX_KEYBOARDS 5

#define MIN_KEYS 5
#define MAX_KEYS KEYBOARD_CAP

#define SHARED_MEM_NAME "/memory"

#define ERR(source)                                                                                        \
    (fprintf(stderr, "%s:%d\n", __FILE__, __LINE__), perror(source), kill(0, SIGKILL), exit(EXIT_FAILURE))

typedef struct shared {
    pthread_barrier_t barrier;
    pthread_mutex_t keyboards[MAX_KEYBOARDS * MAX_KEYS];
    int dead;
    pthread_mutex_t dead_mutex;
} shared_t;

void usage(char* program_name)
{
    fprintf(stderr, "Usage: \n");
    fprintf(stderr, "\t%s n m k\n", program_name);
    fprintf(stderr, "\t  n - number of students, %d <= n <= %d\n", MIN_STUDENTS, MAX_STUDENTS);
    fprintf(stderr, "\t  m - number of keyboards, %d <= m <= %d\n", MIN_KEYBOARDS, MAX_KEYBOARDS);
    fprintf(stderr, "\t  k - number of keys in a keyboard, %d <= k <= %d\n", MIN_KEYS, MAX_KEYS);
    exit(EXIT_FAILURE);
}

void ms_sleep(unsigned int milli)
{
    time_t sec = (int)(milli / 1000);
    milli = milli - (sec * 1000);
    struct timespec ts = { 0 };
    ts.tv_sec = sec;
    ts.tv_nsec = milli * 1000000L;
    if (nanosleep(&ts, &ts))
        ERR("nanosleep");
}

void print_keyboards_state(double* keyboards, int m, int k)
{
    for (int i = 0; i < m; ++i) {
        printf("Klawiatura nr %d:\n", i + 1);
        for (int j = 0; j < k; ++j)
            printf("  %e", keyboards[i * k + j]);
        printf("\n\n");
    }
}

void child_work(int keyboard_count, int key_count, shared_t* data)
{
    pthread_barrier_wait(&data->barrier);

    int shm_fd;
    int shm_size = keyboard_count * key_count * sizeof(double);
    if ((shm_fd = shm_open(SHARED_MEM_NAME, O_RDWR, 0666)) == -1) {
        ERR("shm_open");
    }

    double* shm_ptr;
    if ((shm_ptr = mmap(NULL, shm_size, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0)) == MAP_FAILED) {
        ERR("mmap");
    }

    char sem_name[20];
    srand(getpid());
    sem_t* sem_arr[MAX_KEYBOARDS];
    for (int i = 0; i < keyboard_count; i++) {
        snprintf(sem_name, sizeof(sem_name), "/sop-sem-%d", i + 1);
        sem_t* sem = sem_open(sem_name, O_CREAT, 0666, KEYBOARD_CAP);
        if (sem == SEM_FAILED) {
            ERR("sem_open");
        }
        sem_arr[i] = sem;
    }

    for (;;) {
        pthread_mutex_lock(&data->dead_mutex);
        if (data->dead == 1) {
            pthread_mutex_unlock(&data->dead_mutex);
            break;
        }
        pthread_mutex_unlock(&data->dead_mutex);
        int keyboard = rand() % keyboard_count;
        int key = rand() % key_count;
        int index = key_count * keyboard + key;
        sem_wait(sem_arr[keyboard]);
        if (pthread_mutex_lock(&data->keyboards[index]) == EOWNERDEAD) {
            pthread_mutex_lock(&data->dead_mutex);
            data->dead = 1;
            printf("Student <%d>: someone is lying here, help!!!\n", getpid());
            pthread_mutex_unlock(&data->dead_mutex);
            pthread_mutex_consistent(&data->keyboards[index]);
        }
        if (rand() % 100 == 67) {
            printf("Student <%d>: I have no more strength!\n", getpid());
            sem_post(sem_arr[keyboard]);
            abort();
        }
        shm_ptr[index] /= 3.0;
        pthread_mutex_unlock(&data->keyboards[index]);
        printf("Student %d: cleaning keyboard %d, key %d\n", getpid(), keyboard + 1, key + 1);
        ms_sleep(300);
        sem_post(sem_arr[keyboard]);
    }

    for (int i = 0; i < keyboard_count; i++) {
        if (sem_close(sem_arr[i]) == -1) {
            ERR("sem_close");
        }
    }

    munmap(data, sizeof(*data));
    munmap(shm_ptr, shm_size);
    close(shm_fd);
}

void create_children(int student_count, int keyboard_count, int key_count, shared_t* data)
{
    for (int i = 0; i < student_count; i++) {
        switch (fork()) {
        case 0:
            child_work(keyboard_count, key_count, data);
            exit(EXIT_SUCCESS);
        case -1:
            perror("Fork:");
            exit(EXIT_FAILURE);
        }
    }
}

int main(int argc, char** argv)
{
    if (argc != 4) {
        usage(argv[0]);
    }

    const int student_count = atoi(argv[1]);
    const int keyboard_count = atoi(argv[2]);
    const int key_count = atoi(argv[3]);

    if (MIN_STUDENTS > student_count || student_count > MAX_STUDENTS || MIN_KEYBOARDS > keyboard_count || keyboard_count > MAX_KEYBOARDS || MIN_KEYS > key_count || key_count > MAX_KEYS) {
        usage(argv[0]);
    }

    char sem_name[20];
    for (int i = 0; i < keyboard_count; i++) {
        snprintf(sem_name, sizeof(sem_name), "/sop-sem-%d", i + 1);
        sem_unlink(sem_name);
    }

    shared_t* data;
    if ((data = mmap(NULL, sizeof(*data), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0)) == MAP_FAILED) {
        ERR("mmap");
    }

    pthread_mutexattr_t attr_mutex;
    pthread_mutexattr_init(&attr_mutex);
    pthread_mutexattr_setpshared(&attr_mutex, PTHREAD_PROCESS_SHARED);
    pthread_mutexattr_setrobust(&attr_mutex, PTHREAD_MUTEX_ROBUST);
    for (int i = 0; i < keyboard_count * key_count; i++) {
        pthread_mutex_init(&data->keyboards[i], &attr_mutex);
    }
    pthread_mutex_init(&data->dead_mutex, &attr_mutex);
    pthread_mutexattr_destroy(&attr_mutex);
    data->dead = 0;

    pthread_barrierattr_t barrier_attr;
    pthread_barrierattr_init(&barrier_attr);
    pthread_barrierattr_setpshared(&barrier_attr, PTHREAD_PROCESS_SHARED);
    pthread_barrier_init(&data->barrier, &barrier_attr, student_count + 1);

    create_children(student_count, keyboard_count, key_count, data);

    int shm_fd;
    int shm_size = keyboard_count * key_count * sizeof(double);
    if ((shm_fd = shm_open(SHARED_MEM_NAME, O_CREAT | O_EXCL | O_RDWR, 0666)) == -1) {
        ERR("shm_open");
    }
    if (ftruncate(shm_fd, shm_size) == -1) {
        ERR("ftruncate");
    }

    double* shm_ptr;
    if ((shm_ptr = mmap(NULL, shm_size, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0)) == MAP_FAILED) {
        ERR("mmap");
    }

    for (int i = 0; i < keyboard_count * key_count; i++) {
        shm_ptr[i] = 1.0;
    }

    ms_sleep(500);

    pthread_barrier_wait(&data->barrier);

    pid_t pid;
    for (;;) {
        pid = wait(NULL);
        if (pid <= 0) {
            if (errno == ECHILD)
                break;
            ERR("waitpid");
        }
    }

    for (int i = 0; i < keyboard_count; i++) {
        snprintf(sem_name, sizeof(sem_name), "/sop-sem-%d", i + 1);
        sem_unlink(sem_name);
    }

    print_keyboards_state(shm_ptr, keyboard_count, key_count);

    printf("Cleaning finished!\n");

    for (int i = 0; i < keyboard_count * key_count; i++) {
        pthread_mutex_destroy(&data->keyboards[i]);
    }

    pthread_mutex_destroy(&data->dead_mutex);
    pthread_barrierattr_destroy(&barrier_attr);
    pthread_barrier_destroy(&data->barrier);
    munmap(data, sizeof(*data));
    munmap(shm_ptr, shm_size);
    shm_unlink(SHARED_MEM_NAME);
    close(shm_fd);

    return EXIT_SUCCESS;
}
