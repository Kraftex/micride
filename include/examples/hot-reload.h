#ifndef __HELLO_H__
#define __HELLO_H__

extern int times;
void hello_world (void);

#ifdef HOT_RELOAD
#include "tools/hot-reload.h"
#include <stdio.h>
int do_print = 1;
void hr_hello_world (void)
{
    if (do_print)
    {
        printf("Called from hot reload!\n");
        printf("File: %s\n", __FILE__);
        printf("Max filename: %d\n", FILENAME_MAX);
        do_print = 0;
    }
    HR_INIT();

    static int (*getter)();
    HR_FOR(get_ktimes, getter);

    static void (*setter)(int);
    HR_FOR(set_ktimes, setter);

    printf("times[%d] - ktimes[%d] - ", times, getter());
    HR_FOR_FUNC(hello_world)();

    HR_END();
    if (getter() == 6)
        setter(10);
}

//Redirect calls
#define hello_world hr_hello_world
#endif

#endif/*__HELLO_H__*/
