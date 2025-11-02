#pragma once
#include "Task.h"

struct ConsumerTaskSpec {
    int Socket;
};

class ConsumerTask : public Task {
public:
    ConsumerTask(const ConsumerTaskSpec& spec);
    ~ConsumerTask() override;

    void* Routine() override;

private:
    ConsumerTaskSpec m_Spec;
};
