#include "mymsg.h"

#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

#define PRODUCERS 2
#define CONSUMERS 2
#define MESSAGES 10

queue messages;
sem_t processed;

void *producer(void *arg) {
    int id = *(int *)arg;
    char text[MESSAGE_SIZE + 1];

    for (int i = 1; i <= MESSAGES; i++) {
        snprintf(text, sizeof(text), "Producer %d: message %d", id, i);
        int length = mymsgput(&messages, text);
        printf("Производитель %d отправил %d символов: %s\n", id, length, text);
    }
    return NULL;
}

void *consumer(void *arg) {
    int id = *(int *)arg;
    char text[MESSAGE_SIZE + 1];
    int length;

    while ((length = mymsgget(&messages, text, sizeof(text))) > 0) {
        printf("Потребитель %d получил %d символов: %s\n", id, length, text);
        sem_post(&processed);
        sleep(1);
    }
    printf("Потребитель %d: очередь остановлена\n", id);
    return NULL;
}

int main(void) {
    pthread_t producers[PRODUCERS];
    pthread_t consumers[CONSUMERS];
    int producer_ids[PRODUCERS] = {1, 2};
    int consumer_ids[CONSUMERS] = {1, 2};

    mymsginit(&messages);
    sem_init(&processed, 0, 0);
    for (int i = 0; i < PRODUCERS; i++) {
        pthread_create(&producers[i], NULL, producer, &producer_ids[i]);
    }
    for (int i = 0; i < CONSUMERS; i++) {
        pthread_create(&consumers[i], NULL, consumer, &consumer_ids[i]);
    }
    for (int i = 0; i < PRODUCERS; i++) {
        pthread_join(producers[i], NULL);
    }

    for (int i = 0; i < PRODUCERS * MESSAGES; i++) {
        sem_wait(&processed);
    }
    mymsgdrop(&messages);
    for (int i = 0; i < CONSUMERS; i++) {
        pthread_join(consumers[i], NULL);
    }

    mymsgdestroy(&messages);
    sem_destroy(&processed);
    puts("Переданы все 20 сообщений, очередь уничтожена");
    return 0;
}
