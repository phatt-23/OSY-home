#pragma once

#include "Client.h"
#include "SharedStorage.h"

struct ProducerClientSpec {
    int Socket;
    SharedStorage* Storage;
};

class ProducerClient : public Client {
public:
    ProducerClient(const ProducerClientSpec& spec);
    ~ProducerClient();

    void* Routine() override;

private:
    ProducerClientSpec m_Spec;
};
