#include "ProducerClient.h"
#include <unistd.h>
#include "../Log/Log.h"

ProducerClient::ProducerClient(const ProducerClientSpec& spec) 
    : Client(spec.Socket)
    , m_Spec(spec)
{

}

ProducerClient::~ProducerClient() {

}

void* ProducerClient::Routine() {
    Log::Info("producer routine started");

    std::string buffer;
    buffer.resize(128);

    std::string ack = "OK\n";

    while (true) {
        buffer.resize(128);
        int nbytes = read(m_Spec.Socket, buffer.data(), buffer.size());
        if (nbytes == 0 || nbytes == -1) {
            Log::Info("client socket closed");
            break;
        }
        buffer.resize(nbytes);

        Log::Info("Producer client - Received item: %s", buffer.c_str());

        std::string item = buffer.substr(0, buffer.size() - 1);
        m_Spec.Storage->Add(item);

        write(m_Spec.Socket, ack.data(), ack.size());
    }

    close(m_Spec.Socket);
    return nullptr;
}
