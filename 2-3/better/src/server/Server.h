#pragma once

#include "Client.h"
#include "SharedStorage.h"
#include <string>
#include <vector>

struct ServerSpec {
    int Port = 9999;
    int BacklogSize = 10;
};

struct ServerCommands {
    inline static std::string QUIT = ".quit\n";
    inline static std::string QUEUE_SIZE = ".queue\n";
};

struct ServerMessages {
    inline static std::string ASK_PRODUCER_OR_CONSUMER = "Task?\n";
    inline static std::string WRONG_ANSWER_TO_PRODUCER_OR_CONSUMER = "Wrong answer\n";
    inline static std::string ANSWER_PRODUCER = "p\n";
    inline static std::string ANSWER_CONSUMER = "c\n";
};

class Server 
{
public:
    Server(ServerSpec spec);
    ~Server();
    
    void Run();

private:
    void OpenSocket();
    int AcceptClient();

    void OnStdinRead(const std::string& message);

private:
    int m_Socket;
    bool m_Running = true;

    ServerSpec m_Spec;
    
    struct ClientEntry {
        pthread_t threadID;
        Client* client;
    };

    std::vector<ClientEntry> m_ClientsEntries;

    SharedStorage m_Storage;
};
