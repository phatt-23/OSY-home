#include "CommandLineArgs.h"
#include <getopt.h>
#include <iostream>
#include <ostream>

CommandLineArgs::CommandLineArgs(int argc, char** argv) 
    : m_Argc(argc)
    , m_Argv(argv)
{

}

bool CommandLineArgs::HandleArgs() {
    int opt;
    while ((opt = getopt(m_Argc, m_Argv, m_Info.options)) != -1) {
        switch (opt) {
            case 'h':
                m_Info.hostname = std::string(optarg);
                continue;
            case 'p':
                m_Info.port = atoi(optarg);
                continue;
            case 'd':
                m_Info.debug = true;
                continue;
            case '?':
                Help();
                return false;
            default:
                continue;
        }
    }

    return true;
}

void CommandLineArgs::Help() {
    std::cout << "usage: " << m_Argv[0] << "-h hostname -p port_number [options]" << std::endl;
    std::cout << "    options:" << std::endl;
    std::cout << "        -d - debug mode" << std::endl;
}

