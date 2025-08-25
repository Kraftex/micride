#undef HOT_RELOAD
#include "examples/hot-reload.h"
#include <stdio.h>
#include <stdlib.h>

static int k_times = 0;
int times = 0;

static void nothing () { }
void hello_world ()
{
    nothing();
    printf("Hello World! [%04dk]\r", k_times);
    if ( times++ > 100 )
    {
        k_times++;
        times = 0;
    }
}

int get_ktimes () { return k_times; }
void set_ktimes ( int value ) { k_times = value; }
