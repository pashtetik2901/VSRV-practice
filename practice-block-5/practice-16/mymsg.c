#include "mymsg.h"

#include <errno.h>
#include <string.h>

static void wait_sem(sem_t *sem) {
    while (sem_wait(sem) == -1 && errno == EINTR) {
    }
}

void mymsginit(queue *q) {
    q->head = 0;
    q->tail = 0;
    q->dropped = 0;
    q->waiting_put = 0;
    q->waiting_get = 0;
    sem_init(&q->lock, 0, 1);
    sem_init(&q->items, 0, 0);
    sem_init(&q->spaces, 0, QUEUE_SIZE);
}

int mymsgput(queue *q, char *msg) {
    wait_sem(&q->lock);
    if (q->dropped) {
        sem_post(&q->lock);
        return 0;
    }
    q->waiting_put++;
    sem_post(&q->lock);

    wait_sem(&q->spaces);
    wait_sem(&q->lock);
    q->waiting_put--;
    if (q->dropped) {
        sem_post(&q->lock);
        return 0;
    }

    size_t length = strlen(msg);
    if (length > MESSAGE_SIZE) {
        length = MESSAGE_SIZE;
    }
    memcpy(q->messages[q->tail], msg, length);
    q->messages[q->tail][length] = '\0';
    q->tail = (q->tail + 1) % QUEUE_SIZE;
    sem_post(&q->items);
    sem_post(&q->lock);
    return (int)length;
}

int mymsgget(queue *q, char *buf, size_t bufsize) {
    wait_sem(&q->lock);
    if (q->dropped) {
        sem_post(&q->lock);
        return 0;
    }
    q->waiting_get++;
    sem_post(&q->lock);

    wait_sem(&q->items);
    wait_sem(&q->lock);
    q->waiting_get--;
    if (q->dropped) {
        sem_post(&q->lock);
        return 0;
    }

    size_t length = strlen(q->messages[q->head]);
    if (bufsize == 0) {
        length = 0;
    } else {
        if (length >= bufsize) {
            length = bufsize - 1;
        }
        memcpy(buf, q->messages[q->head], length);
        buf[length] = '\0';
    }
    q->head = (q->head + 1) % QUEUE_SIZE;
    sem_post(&q->spaces);
    sem_post(&q->lock);
    return (int)length;
}

void mymsgdrop(queue *q) {
    wait_sem(&q->lock);
    if (!q->dropped) {
        q->dropped = 1;
        for (int i = 0; i < q->waiting_put; i++) {
            sem_post(&q->spaces);
        }
        for (int i = 0; i < q->waiting_get; i++) {
            sem_post(&q->items);
        }
    }
    sem_post(&q->lock);
}

void mymsqdrop(queue *q) {
    mymsgdrop(q);
}

void mymsgdestroy(queue *q) {
    sem_destroy(&q->lock);
    sem_destroy(&q->items);
    sem_destroy(&q->spaces);
}
