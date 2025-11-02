#include "log.h"

#include <stdarg.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>

log_level_t g_min_importance_level = LOG_INFO;

void log(int level, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    
    char msg[1024];
    vsprintf(msg, fmt, args);

    va_end(args);
    
    if (level < g_min_importance_level)
        return;

    if (level == LOG_INFO) {
        fprintf(stdout, "INFO: %s\n", msg);
    }
    else if (level == LOG_DEBUG) {
        fprintf(stdout, "DEBUG: %s\n", msg);
    }
    else if (level == LOG_ERROR) {
        fprintf(stderr, "ERROR (%d - %s): %s\n", errno, strerror(errno), msg);
    }
}

void log_set_min_level(log_level_t level) {
    g_min_importance_level = level;
}
