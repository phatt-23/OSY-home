#pragma once

/**
 * With increasing level of importance.
 */
typedef enum {
    LOG_DEBUG = 0, 
    LOG_INFO = 1,  
    LOG_ERROR = 2, 
} log_level_t;

void log(int level, const char* fmt, ...);

/**
 * Set minimal importance level. Logging only this level and up.
 */
void log_set_min_level(log_level_t level);

#define log_info(fmt, ...) log(LOG_INFO, fmt __VA_OPT__(, __VA_ARGS__))
#define log_debug(fmt, ...) log(LOG_DEBUG, fmt __VA_OPT__(, __VA_ARGS__))
#define log_error(fmt, ...) log(LOG_ERROR, fmt __VA_OPT__(, __VA_ARGS__))
