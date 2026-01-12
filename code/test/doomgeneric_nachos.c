#include "doomgeneric.h"

void DG_Init()
{
    // TODO
}

void DG_DrawFrame()
{
    // TODO
}

void DG_SleepMs(unsigned int ms)
{
    // TODO
}

unsigned int DG_GetTicksMs()
{
    return 0;
}

int DG_GetKey(int* pressed, unsigned char* doomKey)
{
    // TODO
    return 0;
}

void DG_SetWindowTitle(const char *title)
{
    // TODO
}

int main(int argc, char **argv)
{
    doomgeneric_Create(argc, argv);

    while (1)
    {
        doomgeneric_Tick();
    }
    
    return 0;
}