#ifndef SYNCHCONSOLE_H
#define SYNCHCONSOLE_H

#include "copyright.h"
#include "utility.h"
#include "console.h"

class SynchConsole {
  public:
    SynchConsole(char *readFile, char *writeFile); // initialize the hardware console device
    ~SynchConsole(); // clean up console emulation
    void SynchPutChar(const char ch); // Unix putchar(3S)
    int SynchGetChar(); // Unix getchar(3S)
    int AsynchGetChar();
    void SynchPutString(const char *s); // Unix puts(3S)
    void SynchGetString(char *s, int n); // Unix fgets(3S)
    int SynchCheckEOF(void); // Unix feof(3S): test End-Of-File (EOF).
    int SynchGetInt(int *n);
    void SynchPutInt(int n);
  private:
    Console *console;
};

#endif // SYNCHCONSOLE_H