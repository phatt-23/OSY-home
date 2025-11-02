#pragma once

#include <string>
class CommandLineArgs {
public:
    struct Info {
        const char* options = "h:p:d";
        int port;
        std::string hostname;
        bool debug = false;
    };

    CommandLineArgs(int argc, char** argv);
    bool HandleArgs();
    void Help();
    const Info& GetInfo() const { return m_Info; }

private:
    int m_Argc;
    char** m_Argv;

    Info m_Info;
};
