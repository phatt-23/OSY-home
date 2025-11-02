#pragma once

#include "Client.h"
#include "SharedStorage.h"

struct ConsumerClientSpec {
    int Socket;
    SharedStorage* Storage;
};

class ConsumerClient : public Client {
public:
    ConsumerClient(const ConsumerClientSpec& spec);
    ~ConsumerClient();

    void* Routine() override;

private:
    ConsumerClientSpec m_Spec;
};
