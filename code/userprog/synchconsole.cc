#include "copyright.h"
#include "system.h"
#include "synchconsole.h"
#include "synch.h"

static Semaphore *readAvail;
static Semaphore *writeDone;
static Semaphore *stringWriteDone;

static void ReadAvail(int arg) { readAvail->V(); }
static void WriteDone(int arg) { writeDone->V(); }

SynchConsole::SynchConsole(char *readFile, char *writeFile)
{
    readAvail = new Semaphore("read avail", 0);
    writeDone = new Semaphore("write done", 0);
    stringWriteDone = new Semaphore("string write done", 1);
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
    console->PutChar(ch);
    writeDone->P();
}

char SynchConsole::SynchGetChar()
{
    readAvail->P(); // wait for character to arrive
    return console->GetChar();
}

void SynchConsole::SynchPutString(const char *s)
{
    stringWriteDone->P();
    int i;
    for (i = 0; s[i] != '\0'; i++) {
        SynchPutChar(s[i]);
    }
    stringWriteDone->V();
}

void SynchConsole::SynchGetString(char *s, int n)
{
// ...
}