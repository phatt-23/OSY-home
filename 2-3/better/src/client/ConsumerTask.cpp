#include "ConsumerTask.h"
#include <iostream>
#include <ostream>
#include <string>
#include <unistd.h>
#include "../Log/Log.h"

ConsumerTask::ConsumerTask(const ConsumerTaskSpec& spec) 
    : m_Spec(spec)
{

}

ConsumerTask::~ConsumerTask() {

}

void* ConsumerTask::Routine() {
    Log::Info("ConsumerTask routine entered");

    std::string buffer;
    buffer.resize(128);

    std::string acknowledgeMessage = "OK\n";

    while (true) {
        buffer.resize(128);
        int nbytes = read(m_Spec.Socket, buffer.data(), buffer.size());
        if (nbytes == 0 || nbytes == -1) {
            Log::Info("Server closed");
            break;
        }
        buffer.resize(nbytes);

        Log::Info("Received item: %s", buffer.c_str());

        // send OK to server
        write(m_Spec.Socket, acknowledgeMessage.data(), acknowledgeMessage.size());
    }

    close(m_Spec.Socket);
    return nullptr;
}
