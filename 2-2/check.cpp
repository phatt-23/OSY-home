#include "check.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>

void check(int result, int error_result, const char* fmt, ...) {
    if (result != error_result)
        return;

    va_list arg;
    va_start(arg, fmt);
    
    char buf[1024];
    vsprintf(buf, fmt, arg);

    va_end(arg);

    fprintf(stderr, "ERROR (%d - %s): %s\n", errno, strerror(errno), buf);
    exit(1);
}


void check_not(int result, int error_result, const char* fmt, ...) {
    if (result != error_result) {
        va_list arg;
        va_start(arg, fmt);
        
        char buf[1024];
        vsprintf(buf, fmt, arg);

        va_end(arg);

        fprintf(stderr, "ERROR (%d - %s): %s\n", errno, strerror(errno), buf);
        exit(1);
    }
}
