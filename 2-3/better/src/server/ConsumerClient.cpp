#include "ConsumerClient.h"
#include <iostream>
#include <unistd.h>
#include "../Log/Log.h"

ConsumerClient::ConsumerClient(const ConsumerClientSpec& spec) 
    : Client(spec.Socket)
    , m_Spec(spec)
{

}
ConsumerClient::~ConsumerClient() {

}

void* ConsumerClient::Routine() {
    Log::Info("consumer routine started");

    std::string buffer;
    buffer.resize(256);

    bool running = true;

    while (running) {
        std::string item = m_Spec.Storage->Poll();
        
        std::string message = item + "\n";

        write(m_Spec.Socket, message.data(), message.size());

        // wait for OK
        while (true) {
            int nbytes = read(m_Spec.Socket, buffer.data(), buffer.size());
            if (nbytes == 0 || nbytes == -1) {
                Log::Info("client socket closed");
                running = false;
                break;
            }
            buffer.resize(nbytes);

            if (buffer == "OK\n") {
                Log::Info("Received OK from client");
                break;
            }
        }
    }

    close(m_Spec.Socket);
    return nullptr;
}

