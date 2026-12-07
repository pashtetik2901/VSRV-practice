#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <time.h>

#define CLIENTS 12
#define CHAIRS 3

void pause_ms(int milliseconds) {
    struct timespec delay = {milliseconds / 1000, (milliseconds % 1000) * 1000000L};
    nanosleep(&delay, NULL);
}

struct client {
    int id;
    int invited;
    int finished;
};

struct client *queue[CHAIRS];
int head = 0, tail = 0, waiting = 0;
int closed = 0;
int served = 0, left = 0;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t changed = PTHREAD_COND_INITIALIZER;

void *barber(void *data) {
    (void)data;
    while (1) {
        pthread_mutex_lock(&mutex);
        while (waiting == 0 && !closed) {
            puts("Парикмахер спит");
            pthread_cond_wait(&changed, &mutex);
        }
        if (waiting == 0 && closed) {
            pthread_mutex_unlock(&mutex);
            break;
        }
        struct client *current = queue[head];
        head = (head + 1) % CHAIRS;
        waiting--;
        current->invited = 1;
        printf("Парикмахер стрижёт клиента %d\n", current->id);
        pthread_cond_broadcast(&changed);
        pthread_mutex_unlock(&mutex);

        pause_ms(120);

        pthread_mutex_lock(&mutex);
        current->finished = 1;
        served++;
        printf("Стрижка клиента %d завершена\n", current->id);
        pthread_cond_broadcast(&changed);
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

void *visit(void *data) {
    struct client *current = data;
    pthread_mutex_lock(&mutex);
    if (waiting == CHAIRS) {
        printf("Клиент %d ушёл: свободных стульев нет\n", current->id);
        left++;
        pthread_mutex_unlock(&mutex);
        return NULL;
    }
    queue[tail] = current;
    tail = (tail + 1) % CHAIRS;
    waiting++;
    printf("Клиент %d ждёт, занято стульев: %d из %d\n", current->id, waiting, CHAIRS);
    pthread_cond_broadcast(&changed);
    while (!current->invited) {
        pthread_cond_wait(&changed, &mutex);
    }
    while (!current->finished) {
        pthread_cond_wait(&changed, &mutex);
    }
    printf("Клиент %d уходит после стрижки\n", current->id);
    pthread_mutex_unlock(&mutex);
    return NULL;
}

int main(void) {
    pthread_t threads[CLIENTS];
    struct client clients[CLIENTS] = {0};
    pthread_t barber_thread;
    pthread_create(&barber_thread, NULL, barber, NULL);
    pause_ms(100);
    for (int i = 0; i < CLIENTS; i++) {
        clients[i].id = i + 1;
        pthread_create(&threads[i], NULL, visit, &clients[i]);
        pause_ms(20);
    }
    for (int i = 0; i < CLIENTS; i++) {
        pthread_join(threads[i], NULL);
    }
    pthread_mutex_lock(&mutex);
    closed = 1;
    pthread_cond_broadcast(&changed);
    pthread_mutex_unlock(&mutex);
    pthread_join(barber_thread, NULL);

    printf("Клиентов: %d, пострижено: %d, ушло без стрижки: %d\n", CLIENTS, served, left);
    pthread_cond_destroy(&changed);
    pthread_mutex_destroy(&mutex);
    return 0;
}
