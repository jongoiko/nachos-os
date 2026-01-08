#include "syscall.h"

#define N_PROCS 20
#define WAIT_ITERS 1000

int main() {
    for (int i = 0; i < N_PROCS; i++) {
        ForkExec("./more_threads");
        for (int j = 0; j < WAIT_ITERS; j++) {
            // do nothing
        }
    }
}
