#ifndef MYMSG_H
#define MYMSG_H

#include <semaphore.h>
#include <stddef.h>

#define QUEUE_SIZE 10
#define MESSAGE_SIZE 80

typedef struct {
    char messages[QUEUE_SIZE][MESSAGE_SIZE + 1];
    int head;
    int tail;
    int dropped;
    int waiting_put;
    int waiting_get;
    sem_t lock;
    sem_t items;
    sem_t spaces;
} queue;

void mymsginit(queue *q);
void mymsgdrop(queue *q);
void mymsqdrop(queue *q);
void mymsgdestroy(queue *q);
int mymsgput(queue *q, char *msg);
int mymsgget(queue *q, char *buf, size_t bufsize);

#endif
