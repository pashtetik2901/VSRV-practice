#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <time.h>

#define PORTIONS 20
#define PHILOSOPHERS 5

void pause_ms(int milliseconds) {
    struct timespec delay = {milliseconds / 1000, (milliseconds % 1000) * 1000000L};
    nanosleep(&delay, NULL);
}

pthread_mutex_t forks[PHILOSOPHERS];
pthread_mutex_t table = PTHREAD_MUTEX_INITIALIZER;
int portions = PORTIONS;

void take_forks(int id) {
    int left = id;
    int right = (id + 1) % PHILOSOPHERS;

    int first = left < right ? left : right;
    int second = left < right ? right : left;
    pthread_mutex_lock(&forks[first]);
    pthread_mutex_lock(&forks[second]);
}

void put_forks(int id) {
    pthread_mutex_unlock(&forks[id]);
    pthread_mutex_unlock(&forks[(id + 1) % PHILOSOPHERS]);
}

void *philosopher(void *data) {
    int id = *(int *)data;
    int eaten = 0;
    while (1) {
        pause_ms(20 + id * 3);
        take_forks(id);
        pthread_mutex_lock(&table);
        if (portions == 0) {
            pthread_mutex_unlock(&table);
            put_forks(id);
            break;
        }
        portions--;
        printf("Философ %d ест, вилки %d и %d, осталось порций: %d\n", id + 1, id + 1,
               (id + 1) % PHILOSOPHERS + 1, portions);
        pthread_mutex_unlock(&table);

        pause_ms(40);
        eaten++;
        printf("Философ %d закончил есть\n", id + 1);
        put_forks(id);
    }
    printf("Философ %d съел порций: %d\n", id + 1, eaten);
    return NULL;
}

int main(void) {
    pthread_t threads[PHILOSOPHERS];
    int ids[PHILOSOPHERS];
    for (int i = 0; i < PHILOSOPHERS; i++) {
        pthread_mutex_init(&forks[i], NULL);
    }
    for (int i = 0; i < PHILOSOPHERS; i++) {
        ids[i] = i;
        pthread_create(&threads[i], NULL, philosopher, &ids[i]);
    }
    for (int i = 0; i < PHILOSOPHERS; i++) {
        pthread_join(threads[i], NULL);
    }
    for (int i = 0; i < PHILOSOPHERS; i++) {
        pthread_mutex_destroy(&forks[i]);
    }
    pthread_mutex_destroy(&table);
    puts("Спагетти закончились, все философы завершили работу");
    return 0;
}
