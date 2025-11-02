#pragma once

#include <cstddef>
#include <queue>
#include <semaphore.h>
#include <string>

enum class TaskRole {
    NONE,
    PRODUCER,
    CONSUMER,
};

class ProducerConsumer 
{
public:
    ProducerConsumer();
    ~ProducerConsumer();

    void produce(const std::string& item);
    std::string consume();

    const std::queue<std::string>& get_queue() const { return m_queue; }

private:
    size_t m_queue_capacity = 10;

    std::queue<std::string> m_queue;

    sem_t m_sem_queue_lock; // 1 - binary lock (unlocked by default)
    sem_t m_sem_filled;  // 0 - how many filled spots
    sem_t m_sem_empty; // 0 - how many empty spots
};

