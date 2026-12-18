// SPDX-License-Identifier: GPL-3.0-only

#include "syscall.h"
#include "installer.h"

/* Touch every page of this payload from user mode before entering ring 0.
 *
 * runinstaller() runs in ring 0 on this image's own user pages (code, the
 * embedded kdebugger/debugger blobs, the ksdk pointers). A page fault there is
 * fatal: the kernel has no pcb_onfault set and panics. Loaders that fill the
 * mapping with read() (a BIN loader) leave pages that have never
 * been touched from user mode; on 14.05 the first ring-0 instruction fetch from
 * such a code page took the console down, while code on pages already executed
 * in user mode ran fine. So: read every page, write the data pages, and execute
 * every code page once by calling a `ret` byte (0xC3) found in it. */
extern char _start[];
extern char kernelelf[];
extern char __data_start[];
extern char __image_end[];

static void prefault_image(void) {
    volatile unsigned char *start = (volatile unsigned char *)_start;
    volatile unsigned char *end = (volatile unsigned char *)__image_end;
    volatile unsigned char *code_end = (volatile unsigned char *)kernelelf;
    volatile unsigned char *data = (volatile unsigned char *)__data_start;
    unsigned char sink = 0;

    for (volatile unsigned char *p = start; p < end; p += 0x1000) {
        sink ^= *p;
    }
    sink ^= end[-1];

    for (volatile unsigned char *p = data; p < end; p += 0x1000) {
        *p = *p;
    }
    end[-1] = end[-1];

    for (volatile unsigned char *page = start; page < code_end; page += 0x1000) {
        volatile unsigned char *stop = page + 0x1000 < code_end ? page + 0x1000 : code_end;
        for (volatile unsigned char *q = page; q < stop; ++q) {
            if (*q == 0xC3) {
                ((void (*)(void))(unsigned long)q)();
                break;
            }
        }
    }
    (void)sink;
}

int _main(void) {
    prefault_image();
    return syscall(11, runinstaller);
}
