#include "CommandLineArgumentHandler.h"
#include "Server.h"
#include <getopt.h>
#include <iostream>
#include "../Log/Log.h"

int main(int argc, char** argv) {

    CommandLineArgumentHandler argsHandler(argc, argv);
    if (!argsHandler.HandleArgs()) {
        exit(1);
    }

    Log::SetDebug(argsHandler.GetInfo().debug); 
    
    Server server(ServerSpec{
        .Port = argsHandler.GetInfo().port,
        .BacklogSize = argsHandler.GetInfo().backlogSize,
    }); 

    server.Run();

    return 0;
}
