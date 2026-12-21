#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <unistd.h>

#define PRODUCTS 5

sem_t parts_a;
sem_t parts_b;
sem_t parts_c;
sem_t modules;

void *make_a(void *arg) {
    (void)arg;
    for (int i = 1; i <= PRODUCTS; i++) {
        sleep(1);
        printf("Изготовлена деталь A №%d\n", i);
        sem_post(&parts_a);
    }
    return NULL;
}

void *make_b(void *arg) {
    (void)arg;
    for (int i = 1; i <= PRODUCTS; i++) {
        sleep(2);
        printf("Изготовлена деталь B №%d\n", i);
        sem_post(&parts_b);
    }
    return NULL;
}

void *make_c(void *arg) {
    (void)arg;
    for (int i = 1; i <= PRODUCTS; i++) {
        sleep(3);
        printf("Изготовлена деталь C №%d\n", i);
        sem_post(&parts_c);
    }
    return NULL;
}

void *make_module(void *arg) {
    (void)arg;
    for (int i = 1; i <= PRODUCTS; i++) {
        sem_wait(&parts_a);
        sem_wait(&parts_b);
        printf("Собран модуль №%d из A и B\n", i);
        sem_post(&modules);
    }
    return NULL;
}

void *make_product(void *arg) {
    (void)arg;
    for (int i = 1; i <= PRODUCTS; i++) {
        sem_wait(&modules);
        sem_wait(&parts_c);
        printf("Собрано изделие №%d из модуля и C\n", i);
    }
    return NULL;
}

int main(void) {
    pthread_t workers[5];

    sem_init(&parts_a, 0, 0);
    sem_init(&parts_b, 0, 0);
    sem_init(&parts_c, 0, 0);
    sem_init(&modules, 0, 0);

    pthread_create(&workers[0], NULL, make_a, NULL);
    pthread_create(&workers[1], NULL, make_b, NULL);
    pthread_create(&workers[2], NULL, make_c, NULL);
    pthread_create(&workers[3], NULL, make_module, NULL);
    pthread_create(&workers[4], NULL, make_product, NULL);

    for (int i = 0; i < 5; i++) {
        pthread_join(workers[i], NULL);
    }

    sem_destroy(&parts_a);
    sem_destroy(&parts_b);
    sem_destroy(&parts_c);
    sem_destroy(&modules);
    printf("Производственная линия завершила работу: %d изделий\n", PRODUCTS);
    return 0;
}
