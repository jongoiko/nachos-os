#include "copyright.h"
#include "system.h"
#include "synchconsole.h"
#include "synch.h"
#include <cstdio>

static Semaphore *readAvail;
static Semaphore *writeDone;
static Semaphore *IOReadDone;
static Semaphore *IOWriteDone;

static void ReadAvail(int arg) { readAvail->V(); }
static void WriteDone(int arg) { writeDone->V(); }

SynchConsole::SynchConsole(char *readFile, char *writeFile)
{
    readAvail = new Semaphore("read avail", 0);
    writeDone = new Semaphore("write done", 0);
    IOReadDone = new Semaphore("IO read done", 1); // Semaphore for IO Read requests (character & string)
    IOWriteDone = new Semaphore("IO write done", 1); // Semaphore for IO Write requests (character & string)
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
    IOWriteDone->P();
    console->PutChar(ch);
    writeDone->P();
    IOWriteDone->V();
}

int SynchConsole::AsynchGetChar()
{
    IOReadDone->P();
    int tmp = console->GetChar();
    if (tmp != EOF) {
        readAvail->P();
    }
    IOReadDone->V();
    return tmp;
}

int SynchConsole::SynchGetChar()
{
    IOReadDone->P();
    readAvail->P();
    int tmp = console->GetChar();
    IOReadDone->V();
    return tmp;
}

void SynchConsole::SynchPutString(const char *s)
{
    IOWriteDone->P();
    int i;
    for (i = 0; s[i] != '\0'; i++) {
        console->PutChar(s[i]);
        writeDone->P();
    }
    IOWriteDone->V();
}

void SynchConsole::SynchGetString(char *s, int n)
{
    // We execute the entire string reading operation between the P/V calls of
    // the associated semaphore.
    // Thus, if multiple threads call SynchGetString concurrently, we know that
    // each one will get a contiguous sequence of characters, instead of
    // "interleaving" the console's incoming characters between multiple
    // concurrent threads.
    IOReadDone->P();
    int i;
    for (i = 0; i < n - 1; i++) {
        readAvail->P();
        int ch = console->GetChar();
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
    IOReadDone->V();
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