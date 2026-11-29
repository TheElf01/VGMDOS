#include <conio.h>
#include <dos.h>
#include "swaudio.h"

#define PIT_CLOCK 1193182UL
#define OLD_DIVISOR 65536UL

static const unsigned char far *g_buf = 0;
static unsigned g_buf_len = 0;
static volatile unsigned pos_leer = 0;
static volatile unsigned pos_escr = 0;
static unsigned long nuevo_div = 0;
static unsigned long acum = 0;
static long g_err = 0;
static unsigned puerto_lpt = 0;
static SwaudioMode modo = 0;
static void (__interrupt __far *vect_viejo)(void) = 0;
static int instalado = 0;

#define SPEAKER_OVERSAMPLE 2
static unsigned cont_over = 0;

static void __interrupt __far swaudio_isr(void)
{
    static unsigned char muestra = 128;
    if (modo == SWAUDIO_SPEAKER) {
        if (cont_over == 0 && g_buf && pos_leer != pos_escr) {
            muestra = g_buf[pos_leer];
            pos_leer++;
            if (pos_leer >= g_buf_len) pos_leer = 0;
        }
        cont_over++;
        if (cont_over >= SPEAKER_OVERSAMPLE) cont_over = 0;
        {
            int centrado = (int)muestra - 128;
            unsigned char port61 = inp(0x61) & 0xFC;
            g_err += centrado;
            if (g_err > 0) {
                port61 |= 0x02;
                g_err -= 128;
            } else {
                g_err += 128;
            }
            outp(0x61, port61);
        }
    } else if (g_buf && pos_leer != pos_escr) {
        outp(puerto_lpt, g_buf[pos_leer]);
        pos_leer++;
        if (pos_leer >= g_buf_len) pos_leer = 0;
    }
    acum += nuevo_div;
    if (acum >= OLD_DIVISOR) {
        acum -= OLD_DIVISOR;
        _chain_intr(vect_viejo);
    }
    outp(0x20, 0x20);
}

unsigned swaudio_detect_lpt(int n)
{
    unsigned far *bda;
    if (n < 1 || n > 4) return 0;
    bda = (unsigned far *)MK_FP(0x0040, 0x0008 + (n - 1) * 2);
    return *bda;
}

int swaudio_start(SwaudioMode mode, unsigned sample_rate,
                   const unsigned char far *buffer, unsigned buffer_len,
                   unsigned lpt_port)
{
    if (!sample_rate || !buffer || !buffer_len) return 0;
    if (mode != SWAUDIO_SPEAKER && !lpt_port) return 0;
    g_buf = buffer;
    g_buf_len = buffer_len;
    pos_leer = 0;
    pos_escr = 0;
    acum = 0;
    g_err = 0;
    cont_over = 0;
    modo = mode;
    puerto_lpt = lpt_port;
    nuevo_div = PIT_CLOCK / (sample_rate * (mode == SWAUDIO_SPEAKER ? SPEAKER_OVERSAMPLE : 1));
    if (nuevo_div < 1) nuevo_div = 1;
    if (nuevo_div > 65535) nuevo_div = 65535;
    vect_viejo = _dos_getvect(0x08);
    _dos_setvect(0x08, swaudio_isr);
    outp(0x43, 0x36);
    outp(0x40, (unsigned char)(nuevo_div & 0xFF));
    outp(0x40, (unsigned char)((nuevo_div >> 8) & 0xFF));
    instalado = 1;
    return 1;
}

void swaudio_set_write_pos(unsigned write_pos)
{
    pos_escr = write_pos;
}

void swaudio_stop(void)
{
    if (!instalado) return;
    outp(0x43, 0x36);
    outp(0x40, 0x00);
    outp(0x40, 0x00);
    _dos_setvect(0x08, vect_viejo);
    if (modo == SWAUDIO_SPEAKER)
        outp(0x61, inp(0x61) & 0xFC);
    instalado = 0;
    g_buf = 0;
}
