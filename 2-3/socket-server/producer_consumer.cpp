#include "producer_consumer.h"

ProducerConsumer::ProducerConsumer() {
    sem_init(&m_sem_queue_lock, 0, 1); 
    sem_init(&m_sem_filled, 0, 0);
    sem_init(&m_sem_empty, 0, m_queue_capacity);
}

ProducerConsumer::~ProducerConsumer() {
    sem_destroy(&m_sem_queue_lock);
    sem_destroy(&m_sem_filled);
    sem_destroy(&m_sem_empty);
}

void ProducerConsumer::produce(const std::string& item) {
    sem_wait(&m_sem_empty);
    sem_wait(&m_sem_queue_lock);

    m_queue.push(item);

    sem_post(&m_sem_queue_lock);
    sem_post(&m_sem_filled);
}

std::string ProducerConsumer::consume() {
    sem_wait(&m_sem_filled);
    sem_wait(&m_sem_queue_lock);

    std::string item = m_queue.front();
    m_queue.pop();

    sem_post(&m_sem_queue_lock);
    sem_post(&m_sem_empty);

    return item;
}


