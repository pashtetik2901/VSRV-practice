#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define NUMBER_COUNT 10

void pause_ms(int milliseconds) {
    struct timespec delay = {milliseconds / 1000, (milliseconds % 1000) * 1000000L};
    nanosleep(&delay, NULL);
}

int number = 0;
int ready = 0;
int finished = 0;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t changed = PTHREAD_COND_INITIALIZER;

void *generate(void *data) {
    (void)data;
    for (int i = 0; i < NUMBER_COUNT; i++) {
        pause_ms(1000);
        pthread_mutex_lock(&mutex);
        while (ready) {
            pthread_cond_wait(&changed, &mutex);
        }
        number = rand() % 100;
        ready = 1;
        printf("Сгенерировано: %d\n", number);

        pthread_cond_broadcast(&changed);
        pthread_mutex_unlock(&mutex);
    }
    pthread_mutex_lock(&mutex);
    while (ready) {
        pthread_cond_wait(&changed, &mutex);
    }
    finished = 1;
    pthread_cond_broadcast(&changed);
    pthread_mutex_unlock(&mutex);
    return NULL;
}

void *calculate(void *data) {
    int parity = *(int *)data;
    while (1) {
        pthread_mutex_lock(&mutex);
        while (!finished && (!ready || number % 2 != parity)) {
            pthread_cond_wait(&changed, &mutex);
        }
        if (finished) {
            pthread_mutex_unlock(&mutex);
            break;
        }
        if (parity == 0) {
            printf("Квадрат %d = %d\n", number, number * number);
        } else {
            printf("Куб %d = %d\n", number, number * number * number);
        }
        ready = 0;
        pthread_cond_broadcast(&changed);
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

int main(void) {
    srand((unsigned int)time(NULL));
    pthread_t generator, even_thread, odd_thread;
    int even = 0, odd = 1;
    pthread_create(&generator, NULL, generate, NULL);
    pthread_create(&even_thread, NULL, calculate, &even);
    pthread_create(&odd_thread, NULL, calculate, &odd);
    pthread_join(generator, NULL);
    pthread_join(even_thread, NULL);
    pthread_join(odd_thread, NULL);
    pthread_cond_destroy(&changed);
    pthread_mutex_destroy(&mutex);
    return 0;
}
