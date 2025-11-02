#include "Server.h"
#include "ConsumerClient.h"
#include "ProducerClient.h"
#include <arpa/inet.h>
#include <cassert>
#include <signal.h>
#include <iostream>
#include <ostream>
#include <sys/socket.h>
#include <poll.h>
#include <unistd.h>
#include <vector>
#include <stdio.h>
#include "../Log/Log.h"

Server::Server(ServerSpec spec) 
    : m_Spec(spec)
    , m_Storage(SharedStorageSpec{
        .Capacity = 5,
    })
{
    OpenSocket();
}

Server::~Server() {
    Log::Debug("%s", __PRETTY_FUNCTION__);
    
    for (auto& entry : m_ClientsEntries){
        close(entry.client->GetSocket());
        delete entry.client;
    }

    Log::Debug("END %s", __PRETTY_FUNCTION__);
}
    
void Server::Run() {
   
    std::string buffer; 
    buffer.reserve(256);

    while (m_Running) {
        std::vector<pollfd> polls = {
            {m_Socket, POLLIN},
            {STDIN_FILENO, POLLIN},
        };

        int timeout = -1;
        if (poll(polls.data(), polls.size(), timeout) == -1) {
            Log::Error("Polling failed");
            exit(1);
        }

        if (polls[0].revents & POLLIN) {
            Log::Debug("Socket got something...");

            int clientSocket = AcceptClient();

            pthread_t askThreadID;

            struct AskContext {
                int clientSocket; 
                Server* server;
            };

            AskContext* askContext = new AskContext();
            askContext->clientSocket = clientSocket;
            askContext->server = this;

            pthread_create(&askThreadID, NULL, [](void* context) -> void* {
                Log::Debug("Entered the ask thread");

                AskContext askContext = *(AskContext*)context;
                delete (AskContext*)context;

                // Ask the client wheter it wants to produce or consume
                write(askContext.clientSocket, ServerMessages::ASK_PRODUCER_OR_CONSUMER.data(), ServerMessages::ASK_PRODUCER_OR_CONSUMER.size());

                // get client's response
                std::string buffer;
                buffer.resize(256);
                int nbytes = read(askContext.clientSocket, buffer.data(), buffer.capacity());
                if (nbytes == 0 || nbytes == -1) {
                    Log::Debug("client socket closed");
                    return nullptr;
                }
                buffer.resize(nbytes);

                Log::Debug("Client reponded with: %s", buffer.c_str());

                // client socket closed or error
                if (nbytes == 0 || nbytes == -1) {
                    Log::Info("Client socket closed or error occured");
                    return nullptr;
                }

                if (buffer == ServerMessages::ANSWER_PRODUCER) {
                    Log::Debug("Creating a producer client");

                    pthread_t tid;

                    ProducerClientSpec spec{
                        .Socket = askContext.clientSocket, 
                        .Storage = &askContext.server->m_Storage,
                    };

                    ProducerClient* client = new ProducerClient(spec);

                    pthread_create(&tid, NULL, &ProducerClient::PThreadRoutine, (void*)client);

                    ClientEntry entry{tid, client};
                    askContext.server->m_ClientsEntries.push_back(entry);
                }
                else if (buffer == ServerMessages::ANSWER_CONSUMER) {
                    Log::Debug("Creating a consumer client");

                    pthread_t tid;

                    ConsumerClientSpec spec{
                        .Socket = askContext.clientSocket,
                        .Storage = &askContext.server->m_Storage,
                    };

                    ConsumerClient* client = new ConsumerClient(spec);

                    pthread_create(&tid, NULL, &Client::PThreadRoutine, (void*)client);

                    ClientEntry entry{tid, client};
                    askContext.server->m_ClientsEntries.push_back(entry);
                }
                else {
                    Log::Debug("Client sent wrong answer, sending error message to the client.");

                    const std::string& msg = ServerMessages::WRONG_ANSWER_TO_PRODUCER_OR_CONSUMER;
                    write(askContext.clientSocket, msg.data(), msg.size());
                    close(askContext.clientSocket);
                }

                return nullptr;
            }, askContext);

        }

        if (polls[1].revents & POLLIN) {
            Log::Info("Stdin got something...");

            buffer.resize(256);
            int nbytes = read(polls[1].fd, buffer.data(), buffer.capacity());
            buffer.resize(nbytes);
            
            Log::Info("Stdin got: '%s'", buffer.c_str());

            OnStdinRead(buffer);
        }
    }
}

int Server::AcceptClient() {
    Log::Info("Accepting a new client...");

    sockaddr_in client_socket_addr;
    socklen_t client_socket_addr_len = sizeof(sockaddr_in);

    int client_socket = accept(m_Socket, (sockaddr*)&client_socket_addr, &client_socket_addr_len);
    if ((client_socket) == -1) {
        return -1; // "accept failed" 
    }

    assert(client_socket_addr_len == sizeof(sockaddr_in));

    Log::Info("client accepted: %s:%d, with socket: %d", inet_ntoa(client_socket_addr.sin_addr), ntohs(client_socket_addr.sin_port), client_socket);

    return client_socket;
}

void Server::OnStdinRead(const std::string& message) {
    Log::Info("OnStdinRead: %s", message.c_str());

    if (message == ServerCommands::QUIT) {
        Log::Info("Quitting the server...");
        m_Running = false;
    }
    if (message == ServerCommands::QUEUE_SIZE) {
        Log::Info("Queue size: %d", m_Storage.GetSize());
    }
}

void Server::OpenSocket() {
    struct sockaddr_in server_socket_addr;
    socklen_t server_socket_addr_len = sizeof(sockaddr_in);

    m_Socket = socket(AF_INET, SOCK_STREAM, 0);
    if (m_Socket == -1) {
        Log::Error("socket call failed");
        exit(1);
    }

    int boolean_opt = 1;
    if (setsockopt(m_Socket, SOL_SOCKET, SO_REUSEADDR, &boolean_opt, sizeof(boolean_opt)) == -1) {
        Log::Error("setsockopt failed");
        exit(1);
    }

    server_socket_addr.sin_family = AF_INET;
    server_socket_addr.sin_addr = in_addr { INADDR_ANY }; // localhost
    server_socket_addr.sin_port = htons(m_Spec.Port);

    if (bind(m_Socket, (const sockaddr*)&server_socket_addr, server_socket_addr_len) == -1) {
        Log::Error("bind call failed");
        exit(1);
    }

    if (listen(m_Socket, m_Spec.BacklogSize) == -1) {
        Log::Error("listen call failed");
        exit(1);
    }

    Log::Info("server listening... (host: %s, port: %d, backlog_size: %d)", 
        inet_ntoa(server_socket_addr.sin_addr), 
        ntohs(server_socket_addr.sin_port), 
        m_Spec.BacklogSize);
}
