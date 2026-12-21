#define _DEFAULT_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define PHILO 5
#define DELAY 30000
#define FOOD 50

pthread_mutex_t forks[PHILO];
pthread_mutex_t foodlock;
pthread_mutex_t forks_mutex;
pthread_cond_t forks_available;
pthread_t phils[PHILO];
int sleep_seconds = 0;

int food_on_table(void) {
    static int food = FOOD;
    int myfood;

    pthread_mutex_lock(&foodlock);
    myfood = food;
    if (food > 0) {
        food--;
    }
    pthread_mutex_unlock(&foodlock);
    return myfood;
}

void get_forks(int phil, int left, int right) {
    pthread_mutex_lock(&forks_mutex);
    while (1) {
        if (pthread_mutex_trylock(&forks[left]) == 0) {
            if (pthread_mutex_trylock(&forks[right]) == 0) {
                break;
            }
            pthread_mutex_unlock(&forks[left]);
        }
        pthread_cond_wait(&forks_available, &forks_mutex);
    }
    printf("Philosopher %d: got forks %d and %d\n", phil, left, right);
    pthread_mutex_unlock(&forks_mutex);
}

void down_forks(int f1, int f2) {
    pthread_mutex_lock(&forks_mutex);
    pthread_mutex_unlock(&forks[f1]);
    pthread_mutex_unlock(&forks[f2]);
    pthread_cond_broadcast(&forks_available);
    pthread_mutex_unlock(&forks_mutex);
}

void *philosopher(void *num) {
    int id = *(int *)num;
    int right_fork = id;
    int left_fork = (id + 1) % PHILO;

    printf("Philosopher %d sitting down to dinner.\n", id);
    while (1) {
        usleep(DELAY);
        if (id == 1) {
            sleep(sleep_seconds);
        }

        get_forks(id, left_fork, right_fork);

        int f = food_on_table();
        if (f == 0) {
            down_forks(left_fork, right_fork);
            break;
        }

        printf("Philosopher %d: get dish %d.\n", id, f);
        printf("Philosopher %d: eating.\n", id);
        usleep(DELAY * (FOOD - f + 1));
        down_forks(left_fork, right_fork);
    }

    printf("Philosopher %d is done eating.\n", id);
    return NULL;
}

int main(int argc, char *argv[]) {
    int ids[PHILO];

    if (argc == 2) {
        sleep_seconds = atoi(argv[1]);
    }

    pthread_mutex_init(&foodlock, NULL);
    pthread_mutex_init(&forks_mutex, NULL);
    pthread_cond_init(&forks_available, NULL);
    for (int i = 0; i < PHILO; i++) {
        pthread_mutex_init(&forks[i], NULL);
    }
    for (int i = 0; i < PHILO; i++) {
        ids[i] = i;
        pthread_create(&phils[i], NULL, philosopher, &ids[i]);
    }
    for (int i = 0; i < PHILO; i++) {
        pthread_join(phils[i], NULL);
    }
    for (int i = 0; i < PHILO; i++) {
        pthread_mutex_destroy(&forks[i]);
    }
    pthread_mutex_destroy(&foodlock);
    pthread_mutex_destroy(&forks_mutex);
    pthread_cond_destroy(&forks_available);
    return 0;
}
