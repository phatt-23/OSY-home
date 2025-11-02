#pragma once 

#include <cerrno>
#include <cstdarg>
#include <cstdio>
#include <cstring>

static unsigned int g_Flags = 0;

enum Flags {
    FlagDebug = 1 << 0,
};

constexpr auto LOG_ERROR = 0;   // errors
constexpr auto LOG_INFO = 1;    // information and notifications
constexpr auto LOG_DEBUG = 2;   // debug messages

constexpr auto MAX_LISTENERS = 10;

constexpr auto COMMAND_QUIT = ".q";
constexpr auto COMMAND_CLOSE = ".c";
constexpr auto COMMAND_PYTHON = ".p";

#define LogAndDie(...) { Log(__VA_ARGS__); exit(1); }
#define ArrayLen(x) (sizeof(x)/sizeof(*x))
#define StrCmp(x,y) (strncmp(x,y,strlen(y)))
#define Exec(command, ...) execlp(command, command __VA_OPT__(, __VA_ARGS__), NULL)

inline void Log(int logLevel, const char* fmt, ...) {
    const char* outFmts[] = {
        "ERROR: (%d-%s) %s\n",
        "INFO: %s\n",
        "DEBUG: %s\n" 
    };

    char buffer[1024];
    va_list arg;
    va_start(arg, fmt);
    vsprintf(buffer, fmt, arg);
    va_end(arg);

    if (logLevel == LOG_DEBUG && !(g_Flags & FlagDebug))
        return;

    switch (logLevel) {
    case LOG_INFO:
        fprintf(stdout, outFmts[logLevel], buffer);
        break;
    case LOG_DEBUG:
        fprintf(stdout, outFmts[logLevel], buffer);
        break;
    case LOG_ERROR:
        fprintf(stderr, outFmts[logLevel], errno, strerror(errno), buffer);
        break;
    }
}
