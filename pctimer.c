#include <conio.h>
#include "pctimer.h"

#ifdef __386__

#define BIOS_TICKS (*(volatile unsigned long *)0x46CUL)
#else

#include <dos.h>
#define BIOS_TICKS (*(volatile unsigned long far *)MK_FP(0x40, 0x6C))
#endif

unsigned long pctimer_now(void)
{
    static unsigned long ultimo = 0, total = 0;
    static int init = 0;
    unsigned long bios1, bios2, crudo, dif;
    unsigned char lo, hi;
    unsigned cuenta;
    do {
        bios1 = BIOS_TICKS;
        outp(0x43, 0x00);
        lo = (unsigned char)inp(0x40);
        hi = (unsigned char)inp(0x40);
        cuenta = (unsigned)lo | ((unsigned)hi << 8);
        bios2 = BIOS_TICKS;
    } while (bios1 != bios2);
    crudo = bios1 * 65536UL + (65536UL - cuenta);
    if (!init) { init = 1; ultimo = crudo; }
    dif = crudo - ultimo;
    if (dif < 0x80000000UL) { total += dif; ultimo = crudo; }
    else if (ultimo - crudo > 0x10000000UL) ultimo = crudo;
    return total;
}
