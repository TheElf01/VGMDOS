#include <conio.h>
#include "pgus_tandy.h"

static unsigned puerto = 0xC0;

void pgus_tandy_init(unsigned port)
{
    puerto = port ? port : 0xC0;
}

void pgus_tandy_write(unsigned char data)
{
    outp(puerto, data);
}

void pgus_tandy_silence(void)
{
    outp(puerto, 0x9F);
    outp(puerto, 0xBF);
    outp(puerto, 0xDF);
    outp(puerto, 0xFF);
}
