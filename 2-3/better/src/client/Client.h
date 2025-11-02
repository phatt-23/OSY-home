#pragma once

#include <string>

struct ClientSpec {
    std::string Hostname;
    int Port;
};

struct ClientCommands {
    inline static std::string QUIT = ".q";
    inline static std::string SPEED = ".s";
};

struct ClientMessages {
    inline static std::string ANSWER_PRODUCER = "p\n";
    inline static std::string ANSWER_CONSUMER = "c\n";
};

enum class TaskRole {
    None = 0,
    Producer,
    Consumer,
};

class Client {
public:
    Client(const ClientSpec& spec);
    void Run();

private:
    void OpenSocket();
    void ResolveTaskRole();

private:
    int m_Socket;
    
    ClientSpec m_Spec;

    TaskRole m_Role = TaskRole::None;
};
