#pragma once

#include "Task.h"

struct ProducerTaskSpec {
    int Socket;
};

class ProducerTask : public Task {
public:
    ProducerTask(const ProducerTaskSpec& spec);
    ~ProducerTask() override;

    void* Routine() override;

    float GetSpeed() const { return m_Speed; }
    void SetSpeed(float speed) { m_Speed = speed; }

private:
    float m_Speed = 60;

    ProducerTaskSpec m_Spec;
};
