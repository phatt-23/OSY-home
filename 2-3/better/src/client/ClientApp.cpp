#include "Client.h"
#include "CommandLineArgs.h"
#include "../Log/Log.h"

int main(int argc, char** argv) {
    CommandLineArgs args(argc, argv);
    if (!args.HandleArgs()) {
        exit(1);
    }

    Log::SetDebug(args.GetInfo().debug);

    Client client(ClientSpec{
        .Hostname = args.GetInfo().hostname,
        .Port = args.GetInfo().port,
    });

    client.Run();

    return 0;
}
