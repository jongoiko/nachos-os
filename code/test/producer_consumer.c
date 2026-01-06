#include "syscall.h"

#define N_PRODUCERS 2
#define N_CONSUMERS 2
#define BUF_SIZE 128
#define EMPTY_VAL (-1)

int buffer[BUF_SIZE];
int in, out;
sem_t mutex, emptyCount, fullCount;

int produce(void) {
    int n = 0;
    for (int i = 0; i < 1000; i++) {
        n++;
    }
    return n;
}

void consume(int n) {
    for (int i = 0; i < 1000; i++) {
        n--;
    }
}

void producer(void *arg) {
    for (;;) {
        int nextProduced = produce();
        SemaphoreP(&emptyCount);
        SemaphoreP(&mutex);
        PutString("PRODUCER: Storing at index ");
        PutInt(in);
        PutChar('\n');
        if (buffer[in] != EMPTY_VAL) {
            PutString("PRODUCER ERROR: Overwriting value\n");
        }
        buffer[in] = nextProduced;
        in = (in + 1) % BUF_SIZE;
        SemaphoreV(&mutex);
        SemaphoreV(&fullCount);
    }
    UserThreadExit();
}

void consumer(void *arg) {
    for (;;) {
        SemaphoreP(&fullCount);
        SemaphoreP(&mutex);
        PutString("CONSUMER: Reading from index ");
        PutInt(out);
        PutChar('\n');
        int nextConsumed = buffer[out];
        if (nextConsumed == EMPTY_VAL) {
            PutString("CONSUMER ERROR: Read empty value\n");
        }
        buffer[out] = EMPTY_VAL;
        out = (out + 1) % BUF_SIZE;
        SemaphoreV(&mutex);
        SemaphoreV(&emptyCount);
        consume(nextConsumed);
    }
    UserThreadExit();
}

int main() {
    SemaphoreCreate(&mutex, 1);
    SemaphoreCreate(&emptyCount, BUF_SIZE);
    SemaphoreCreate(&fullCount, 0);
    for (int i = 0; i < BUF_SIZE; i++) {
        buffer[i] = EMPTY_VAL;
    }
    for (int i = 0; i < N_PRODUCERS; i++) {
        UserThreadCreate(producer, 0);
    }
    for (int i = 0; i < N_CONSUMERS; i++) {
        UserThreadCreate(consumer, 0);
    }
    while (1);
}
