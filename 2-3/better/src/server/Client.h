#pragma once

class Client {
public:
    Client(int Socket);
    virtual ~Client();

    virtual void* Routine() = 0;

    static void* PThreadRoutine(void* context);

    int GetSocket() const { return m_Socket; }

private:
    int m_Socket;
};

