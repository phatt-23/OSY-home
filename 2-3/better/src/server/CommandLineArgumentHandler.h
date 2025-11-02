#pragma once

#include <string>
#include <vector>

class CommandLineArgumentHandler {
public:
    struct Info {
        const char* options = "p:b:d";
        int port = -1;
        int backlogSize = 10;
        bool debug = false;
    };

    CommandLineArgumentHandler(int argc, char** argv);
    bool HandleArgs();
    void Help();
    const Info& GetInfo() const { return m_Info; }
    const std::vector<std::string>& GetRest() const { return m_Rest; } 

private:
    int m_Argc;
    char** m_Argv;
    Info m_Info;
    std::vector<std::string> m_Rest;
};
