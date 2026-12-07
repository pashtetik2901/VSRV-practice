#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <time.h>

#define DAYS 3
#define CATS 5
#define MIN_FOOD 100
#define MAX_FOOD 1000
#define PORTION 100

void pause_ms(int milliseconds) {
    struct timespec delay = {milliseconds / 1000, (milliseconds % 1000) * 1000000L};
    nanosleep(&delay, NULL);
}

int food = MAX_FOOD;
int day = 0;
int cats_finished = 0;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t changed = PTHREAD_COND_INITIALIZER;

void *cat(void *data) {
    int id = *(int *)data;
    for (int current_day = 1; current_day <= DAYS; current_day++) {
        pthread_mutex_lock(&mutex);
        while (day != current_day || food - PORTION < MIN_FOOD) {
            pthread_cond_wait(&changed, &mutex);
        }
        food -= PORTION;
        printf("День %d: кот %d взял %d г, осталось %d г\n", current_day, id, PORTION, food);
        pthread_cond_broadcast(&changed);
        pthread_mutex_unlock(&mutex);

        pause_ms(100);
        pthread_mutex_lock(&mutex);
        printf("День %d: кот %d поел\n", current_day, id);
        cats_finished++;
        pthread_cond_broadcast(&changed);
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

void *owner(void *data) {
    (void)data;
    for (int current_day = 1; current_day <= DAYS; current_day++) {
        pthread_mutex_lock(&mutex);
        day = current_day;
        cats_finished = 0;
        printf("Начался день %d\n", day);
        pthread_cond_broadcast(&changed);
        while (cats_finished < CATS) {
            if (food - PORTION < MIN_FOOD) {
                printf("Хозяин добавил %d г, в кормушке %d г\n", MAX_FOOD - food, MAX_FOOD);
                food = MAX_FOOD;
                pthread_cond_broadcast(&changed);
            }
            pthread_cond_wait(&changed, &mutex);
        }
        pthread_mutex_unlock(&mutex);

        pause_ms(100);
    }
    return NULL;
}

int main(void) {
    pthread_t cats[CATS], owner_thread;
    int ids[CATS];
    for (int i = 0; i < CATS; i++) {
        ids[i] = i + 1;
        pthread_create(&cats[i], NULL, cat, &ids[i]);
    }
    pthread_create(&owner_thread, NULL, owner, NULL);
    for (int i = 0; i < CATS; i++) {
        pthread_join(cats[i], NULL);
    }
    pthread_join(owner_thread, NULL);
    printf("Все %d котов ели по %d г в день в течение %d дней\n", CATS, PORTION, DAYS);
    pthread_cond_destroy(&changed);
    pthread_mutex_destroy(&mutex);
    return 0;
}
