#pragma once
#include <print>
#include <string>
#include <error.h>
#include <errno.h>
#include <string.h>

class Log {
public:
    template<typename ...Args>
    static void Debug(const char* format, Args&&... args) {
        if (s_Debug) {
            std::string fmt = "[DEBUG]: " + std::string(format) + "\n";
            printf(fmt.c_str(),  std::forward<Args>(args)...);
        }
    }

    template<typename ...Args>
    static void Info(const char* format, Args&&... args) {
        std::string fmt = "[INFO]: " + std::string(format) + "\n";
        printf(fmt.c_str(),  std::forward<Args>(args)...);
    }

    template<typename ...Args>
    static void Error(const char* format, Args&&... args) {
        std::string fmt = "[ERROR]: " + std::string(format) + "\n";
        printf(fmt.c_str(),  std::forward<Args>(args)...);

        printf("[Errno Message]: %s\n", strerror(errno));
    }

    static void SetDebug(bool debug) { s_Debug = debug; }

private:
    inline static bool s_Debug = false;
};