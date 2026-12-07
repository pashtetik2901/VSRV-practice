#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

void pause_ms(int milliseconds) {
    struct timespec delay = {milliseconds / 1000, (milliseconds % 1000) * 1000000L};
    nanosleep(&delay, NULL);
}

#define PRODUCERS 3
#define TASKS_PER_PRODUCER 5
#define CAPACITY 4

int queue[CAPACITY];
int head = 0, tail = 0, count = 0;
int producers_left = PRODUCERS;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;
pthread_cond_t not_full = PTHREAD_COND_INITIALIZER;

void *produce(void *data) {
    int id = *(int *)data;
    unsigned int seed = (unsigned int)time(NULL) + (unsigned int)id;

    for (int i = 1; i <= TASKS_PER_PRODUCER; i++) {
        pause_ms(20 + (int)(rand_r(&seed) % 100));
        int task = (id - 1) * TASKS_PER_PRODUCER + i;
        pthread_mutex_lock(&mutex);
        while (count == CAPACITY) {
            pthread_cond_wait(&not_full, &mutex);
        }
        queue[tail] = task;
        tail = (tail + 1) % CAPACITY;
        count++;
        printf("Производитель %d добавил задачу %d\n", id, task);
        pthread_cond_signal(&not_empty);
        pthread_mutex_unlock(&mutex);
    }

    pthread_mutex_lock(&mutex);
    producers_left--;
    pthread_cond_signal(&not_empty);
    pthread_mutex_unlock(&mutex);
    return NULL;
}

void *consume(void *data) {
    (void)data;
    int processed = 0;
    while (1) {
        pthread_mutex_lock(&mutex);
        while (count == 0 && producers_left > 0) {
            pthread_cond_wait(&not_empty, &mutex);
        }
        if (count == 0 && producers_left == 0) {
            pthread_mutex_unlock(&mutex);
            break;
        }
        int task = queue[head];
        head = (head + 1) % CAPACITY;
        count--;
        pthread_cond_signal(&not_full);
        pthread_mutex_unlock(&mutex);

        pause_ms(80);
        printf("Обработана задача %d\n", task);
        processed++;
    }
    printf("Всего обработано: %d\n", processed);
    return NULL;
}

int main(void) {
    pthread_t producers[PRODUCERS], consumer;
    int ids[PRODUCERS];
    pthread_create(&consumer, NULL, consume, NULL);
    for (int i = 0; i < PRODUCERS; i++) {
        ids[i] = i + 1;
        pthread_create(&producers[i], NULL, produce, &ids[i]);
    }
    for (int i = 0; i < PRODUCERS; i++) {
        pthread_join(producers[i], NULL);
    }
    pthread_join(consumer, NULL);

    pthread_cond_destroy(&not_empty);
    pthread_cond_destroy(&not_full);
    pthread_mutex_destroy(&mutex);
    return 0;
}
