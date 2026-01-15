// // source : https://www.tutorialspoint.com/producer-consumer-problem-in-c

#include "copyright.h"
#include "system.h"
#include "synch.h"

#define BUFFER_SIZE 5
#define MAX_ITEMS 20

int buffer[BUFFER_SIZE];
int in = 0;
int out = 0;
int count = 0; // buffer[count] is how many items are in the buffer
int produced_count = 0;
int consumed_count = 0;

Lock *mutex;
Condition *notFull;
Condition *notEmpty;

void Producer(int) {
int item = 1;
while (1) {
   mutex->Acquire();

   if (produced_count >= MAX_ITEMS) {
        notEmpty->Broadcast(mutex);
        mutex->Release();
        printf("Producer done\n");
        return;
   }

    // wait if the buffer is full
   while (count == BUFFER_SIZE) {
        notFull->Wait(mutex);
   }

    // just to recheck after waking up (more attention)
   if (produced_count >= MAX_ITEMS) {
        notEmpty->Broadcast(mutex);
        mutex->Release();
        printf("Producer done\n");
        return;
   }

    buffer[in] = item;
    in = (in + 1) % BUFFER_SIZE;
    count++;
    produced_count++;

    printf("Produced: %d\n", item);
    item++;

    notEmpty->Signal(mutex);

    mutex->Release();
}



}

void Consumer(int) {
while (1) {
mutex->Acquire();


    //wait on notEmpty if the buffer is not empty
    while (count == 0) {
        // check if production and consumption are done
        if (produced_count >= MAX_ITEMS && consumed_count >= MAX_ITEMS) {
            mutex->Release();
            printf("Consumer done\n");
            return;
        }
        notEmpty->Wait(mutex);
    }

    // consomation 
    int item = buffer[out];
    out = (out + 1) % BUFFER_SIZE;
    count--;
    consumed_count++;

    printf("Consumed: %d\n", item);

    // signal on a single producer
    notFull->Signal(mutex);

    // broadcast all prods so no one blocks ( essential for halting !!!)
    if (consumed_count >= MAX_ITEMS) {
        notFull->Broadcast(mutex);
        notEmpty->Broadcast(mutex);
    }

    mutex->Release();

   // check consumption so that we can exit
   if (consumed_count >= MAX_ITEMS) {
        printf("Consumer reached MAX_ITEMS\\n");
        return;
   }
}



}

void ProducerConsumerTest() {
mutex = new Lock("mutex");
notFull = new Condition("notFull");
notEmpty = new Condition("notEmpty");


in = out = count = 0;
produced_count = consumed_count = 0;

Thread *p = new Thread("Producer");
Thread *c = new Thread("Consumer");

p->Fork(Producer, 0);
c->Fork(Consumer, 0);


}