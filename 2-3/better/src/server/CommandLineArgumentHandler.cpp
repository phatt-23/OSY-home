#include "CommandLineArgumentHandler.h"
#include <bits/getopt_core.h>
#include <iostream>
#include <ostream>

CommandLineArgumentHandler::CommandLineArgumentHandler(int argc, char** argv) 
    : m_Argc(argc)
    , m_Argv(argv)
{
}

bool CommandLineArgumentHandler::HandleArgs() {
    int opt;
    while ((opt = getopt(m_Argc, m_Argv, m_Info.options)) != -1) {
        switch (opt) {
            case 'p':
                m_Info.port = atoi(optarg);
                continue;
            case 'b':
                m_Info.backlogSize = atoi(optarg);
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

    for (int i = optind; i < m_Argc; i++) {
        m_Rest.push_back(m_Argv[i]);
    }

    return true;
}

void CommandLineArgumentHandler::Help() {
    std::cout << "usage: " << m_Argv[0] << " [options]" << std::endl;
    std::cout << "    options:" << std::endl;
    std::cout << "        -p port" << std::endl;
    std::cout << "        -b backlog_size" << std::endl;
    std::cout << "        -d - debug_mode" << std::endl;
}
