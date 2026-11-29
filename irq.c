#include <conio.h>
#include <dos.h>
#include "irq.h"

static volatile unsigned long cuenta_irq = 0;
static unsigned base_sb = 0;
static int g_vector = 0;
static int num_irq = 0;
static void (__interrupt __far *vector_viejo)(void) = 0;
static int instalado = 0;

static void __interrupt __far irq_isr(void)
{
    inp(base_sb + 0x0E);
    inp(base_sb + 0x0F);
    cuenta_irq++;
    if (num_irq >= 8)
        outp(0xA0, 0x20);
    outp(0x20, 0x20);
}

int irq_install(int irq_num, unsigned sb_base)
{
    if (irq_num < 0 || irq_num > 15) return 0;
    base_sb = sb_base;
    num_irq = irq_num;
    g_vector = (irq_num < 8) ? (0x08 + irq_num) : (0x70 + (irq_num - 8));
    vector_viejo = _dos_getvect(g_vector);
    _dos_setvect(g_vector, irq_isr);
    if (irq_num < 8)
        outp(0x21, (unsigned char)(inp(0x21) & ~(1 << irq_num)));
    else
        outp(0xA1, (unsigned char)(inp(0xA1) & ~(1 << (irq_num - 8))));
    instalado = 1;
    return 1;
}

void irq_remove(void)
{
    if (instalado) {
        _dos_setvect(g_vector, vector_viejo);
        instalado = 0;
    }
}

unsigned long irq_get_count(void)
{
    return cuenta_irq;
}
