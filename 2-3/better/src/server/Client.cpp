#include "Client.h"

Client::Client(int socket) 
    : m_Socket(socket)
{
}

Client::~Client() {
}

void* Client::PThreadRoutine(void* context) {
    return ((Client*)context)->Routine();
}
