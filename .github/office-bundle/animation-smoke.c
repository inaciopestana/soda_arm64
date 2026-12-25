/* SPI_GETANIMATION is on by default, can be turned off, and is kept in the registry. Excel turns its own animations off when the answer is 0. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv)
{
    ANIMATIONINFO a = { sizeof(a), -5 };
    if (argc > 1)
    {
        a.iMinAnimate = atoi(argv[1]);
        if (!SystemParametersInfoW(SPI_SETANIMATION, sizeof(a), &a, SPIF_UPDATEINIFILE)) printf("not set\n");
        a.iMinAnimate = -5;
    }
    if (!SystemParametersInfoW(SPI_GETANIMATION, sizeof(a), &a, 0)) printf("no answer\n");
    printf("animation=%d\n", a.iMinAnimate);
    return 0;
}
