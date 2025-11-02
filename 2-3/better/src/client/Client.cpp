#include "Client.h"
#include <cassert>
#include <iostream>
#include <ostream>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <stdlib.h>
#include "ProducerTask.h"
#include "ConsumerTask.h"
#include <signal.h>
#include "../Log/Log.h"

Client::Client(const ClientSpec& spec) 
    : m_Spec(spec)
{
    OpenSocket();

    Log::Debug("Resolving Task Role");
    ResolveTaskRole();
    Log::Debug("Resolved Task Role");

    assert(m_Role != TaskRole::None);
}

void Client::ResolveTaskRole() {
    // excpects a task question
    std::string buffer;
    buffer.resize(128);

    int nbytes = read(m_Socket, buffer.data(), buffer.capacity());

    if (nbytes == 0 || nbytes == -1) {
        Log::Error("Socket closed");
        exit(1);
    }

    buffer.resize(nbytes);

    std::cout << "Server asks: " << buffer << std::endl;

    buffer.resize(128);
    nbytes = read(STDIN_FILENO, buffer.data(), buffer.capacity());
    buffer.resize(nbytes);

    Log::Debug("Respoding with: '%s'", buffer.c_str());
    write(m_Socket, buffer.data(), nbytes);

    if (buffer == ClientMessages::ANSWER_PRODUCER) {
        Log::Info("Setting role to producer");
        m_Role = TaskRole::Producer;
    }
    else if (buffer == ClientMessages::ANSWER_CONSUMER) {
        Log::Info("Setting role to consumer");
        m_Role = TaskRole::Consumer;
    }
    else {
        Log::Info("Wrong input, waiting for server's response");

        nbytes = read(m_Socket, buffer.data(), buffer.capacity());
        buffer.resize(nbytes);

        Log::Info("Server response: %s", buffer.c_str());
        exit(1);
    }
}

void Client::Run() 
{
    pthread_t taskThreadID;
    Task* task = nullptr;

    if (m_Role == TaskRole::Producer) {
        task = new ProducerTask(ProducerTaskSpec{
            .Socket = m_Socket,
        });

        pthread_create(&taskThreadID, NULL, &ProducerTask::PThreadRoutine, task);
    }
    else if (m_Role == TaskRole::Consumer) {
        task = new ConsumerTask(ConsumerTaskSpec{
            .Socket = m_Socket,
        });

        pthread_create(&taskThreadID, NULL, &ConsumerTask::PThreadRoutine, task);
    }

    assert(task != nullptr);

    std::string buffer; 
    buffer.reserve(128);
    
    while (1) {
        buffer.resize(128);
        int nbytes = read(STDIN_FILENO, buffer.data(), buffer.size());
        if (nbytes == 0 || nbytes == -1) {
            Log::Info("Stdin closed");
            exit(0);
        }

        buffer.resize(nbytes - 1);

        Log::Debug("Stdin got: %s", buffer.c_str());

        if (buffer == ClientCommands::QUIT) {
            Log::Info("Quitting now...");
            break;
        }

        // start with
        if (buffer.find(ClientCommands::SPEED) == 0) {
            std::string value = buffer.substr(ClientCommands::SPEED.size());
            Log::Debug("Speed you inputed: %s", value.c_str());
            
            int newSpeed = std::atoi(value.c_str());
            Log::Debug("Converted: %d", newSpeed);

            if (newSpeed != 0 && m_Role == TaskRole::Producer) { 
                Log::Debug("New speed: %d", newSpeed);
                ((ProducerTask*)task)->SetSpeed(newSpeed);
            }
        }
    }
}


void Client::OpenSocket() {
    Log::Info("Attempting to connect to %s:%d", m_Spec.Hostname.c_str(), m_Spec.Port);

    sockaddr_in client_socket_addr, host_socket_addr;
    socklen_t addr_len = sizeof(sockaddr_in);

    addrinfo hints = {0};
    addrinfo* answers = NULL;

    if (getaddrinfo(m_Spec.Hostname.c_str(), NULL, &hints, &answers) != 0) {
        Log::Error("getaddr failed");
        exit(1);
    }

    host_socket_addr = *(sockaddr_in*)answers[0].ai_addr;
    host_socket_addr.sin_port = htons(m_Spec.Port);

    freeaddrinfo(answers);

    Log::Info("connecting to host: %s:%d", m_Spec.Hostname.c_str(), m_Spec.Port);

    m_Socket = socket(AF_INET, SOCK_STREAM, 0);
    if (m_Socket == -1) {
        Log::Error("socket call failed");
        exit(1);
    }

    int ret = connect(m_Socket, (const sockaddr*)&host_socket_addr, addr_len);
    if (ret == -1) {
        Log::Error("connect failed");
        exit(1);
    }

    getsockname(m_Socket, (sockaddr*)&client_socket_addr, &addr_len);
    assert(addr_len == sizeof(client_socket_addr));

    getpeername(m_Socket, (sockaddr*)&host_socket_addr, &addr_len);
    assert(addr_len == sizeof(host_socket_addr));

    Log::Info("my socket address: %s:%d", inet_ntoa(client_socket_addr.sin_addr), ntohs(client_socket_addr.sin_port));
    Log::Info("host socket address: %s:%d", inet_ntoa(host_socket_addr.sin_addr), ntohs(host_socket_addr.sin_port));
}
