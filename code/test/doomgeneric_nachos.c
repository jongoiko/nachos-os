#include "doomgeneric.h"
#include "syscall.h"

void DG_Init()
{
    // TODO
}

static unsigned char compressPixel(int pixel) {
    unsigned char red = pixel >> 16;
    unsigned char green = pixel >> 8;
    unsigned char blue = pixel >> 0;
    return (blue + green  + red) / 3;
}

static char valueToChar(unsigned char value) {
    if (value < 85) {
        return ' ';
    }
    if (value < 170) {
        return '!';
    }
    return '#';
}

static char screen[DOOMGENERIC_RESX * DOOMGENERIC_RESY];

void DG_DrawFrame()
{
    PutString("\e[1;1H\e[2J");
    int index = 0;
    for (int i = 1; i < DOOMGENERIC_RESY - 1; i += 4) {
        for (int j = 1; j < DOOMGENERIC_RESX - 1; j += 2) {
            int currentFlatIndex = i * DOOMGENERIC_RESX + j;
            int centerPixel = DG_ScreenBuffer[currentFlatIndex];
            int centerPixelValue = compressPixel(centerPixel);
            screen[index++] = valueToChar(centerPixelValue);
        }
        screen[index++] = '\n';
    }
    screen[index] = '\0';
    PutString(screen);
}

void DG_SleepMs(unsigned int ms)
{
}

int x = 0;
unsigned int DG_GetTicksMs()
{
    return x += 100;
}

int DG_GetKey(int* pressed, unsigned char* doomKey)
{
    *pressed = 0;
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