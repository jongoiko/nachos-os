#include "copyright.h"
#include "system.h"
#include "synchconsole.h"
#include "synch.h"
#include <cstdio>

static Semaphore *readAvail;
static Semaphore *writeDone;
static Semaphore *stringReadDone;
static Semaphore *stringWriteDone;
// static Semaphore *charReadDone;
// static Semaphore *charWriteDone;

static void ReadAvail(int arg) { readAvail->V(); }
static void WriteDone(int arg) { writeDone->V(); }

SynchConsole::SynchConsole(char *readFile, char *writeFile)
{
    readAvail = new Semaphore("read avail", 0);
    writeDone = new Semaphore("write done", 0);
    stringReadDone = new Semaphore("string read done", 1);
    stringWriteDone = new Semaphore("string write done", 1);
    // charReadDone = new Semaphore("character read done", 1); // Semaphore for putchar 
    // charWriteDone = new Semaphore("character write done", 1); // Semaphore for getchar
    console = new Console(readFile, writeFile, ReadAvail, WriteDone, 0);
}

SynchConsole::~SynchConsole()
{
    delete console;
    delete writeDone;
    delete readAvail;
}

void SynchConsole::SynchPutChar(const char ch)
{
    stringWriteDone->P();
    // charWriteDone->P(); // Projected character write IO
    console->PutChar(ch);
    writeDone->P();
    // charWriteDone->V(); // Projected character write IO
    stringWriteDone->V();
}

int SynchConsole::SynchGetChar()
{
    stringReadDone->P();
    // charReadDone->P(); // Projected character read IO
    // readAvail->P(); // wait for character to arrive
    // charReadDone->V(); // Projected character read IO
    char tmp = console->GetChar();
    stringReadDone->V();
    return tmp;
}

////

void SynchConsole::SynchPutString(const char *s)
{
    stringWriteDone->P();
    int i;
    for (i = 0; s[i] != '\0'; i++) {
        // SynchPutChar(s[i]);
        console->PutChar(s[i]);
        writeDone->P();
    }
    stringWriteDone->V();
}

void SynchConsole::SynchGetString(char *s, int n)
{
    // We execute the entire string reading operation between the P/V calls of
    // the associated semaphore.
    // Thus, if multiple threads call SynchGetString concurrently, we know that
    // each one will get a contiguous sequence of characters, instead of
    // "interleaving" the console's incoming characters between multiple
    // concurrent threads.
    stringReadDone->P();
    int i;
    for (i = 0; i < n - 1; i++) {
        // int ch = SynchGetChar();
        int ch = SynchGetChar();
        if (ch == EOF) {
            break;
        }
        s[i] = ch;
        if (ch == '\n') {
            i++;
            break;
        }
    }
    s[i] = '\0';
    stringReadDone->V();
}

int SynchConsole::SynchCheckEOF(void) {
    return console->CheckEOF();
}

int SynchConsole::SynchGetInt(int *n) {
    char buffer[MAX_STRING_SIZE];
    SynchGetString(buffer, MAX_STRING_SIZE);
    return sscanf(buffer, "%d", n);
}

void SynchConsole::SynchPutInt(int n) {
    char buffer[MAX_STRING_SIZE];
    snprintf(buffer, MAX_STRING_SIZE, "%d", n);
    SynchPutString(buffer);
}