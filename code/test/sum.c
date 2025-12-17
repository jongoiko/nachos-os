#include "syscall.h"

int main() {
    PutString("Give me a number:\n");
    int num1;
    GetInt(&num1);
    PutString("Give me another number:\n");
    int num2;
    GetInt(&num2);
    int sum = num1 + num2;
    PutString("The sum is ");
    PutInt(sum);
    PutChar('\n');
    Halt();
}
