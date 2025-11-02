#include <pthread.h>
#include <random>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <vector>
#include <queue>
#include <string>
#include <semaphore.h>
#include <array>
#include <iostream>

class ProducerConsumer 
{
public:
    ProducerConsumer() {
        sem_init(&m_sem_queue_lock, 0, 1); 
        sem_init(&m_sem_filled, 0, 0);
        sem_init(&m_sem_empty, 0, m_queue_capacity);
    }

    ~ProducerConsumer() {
        sem_destroy(&m_sem_queue_lock);
        sem_destroy(&m_sem_filled);
        sem_destroy(&m_sem_empty);
    }

    void produce(const std::string& item) {
        sem_wait(&m_sem_empty);
        sem_wait(&m_sem_queue_lock);

        m_queue.push(item);

        sem_post(&m_sem_queue_lock);
        sem_post(&m_sem_filled);
    }

    std::string consume() {
        sem_wait(&m_sem_filled);
        sem_wait(&m_sem_queue_lock);

        std::string item = m_queue.front();
        m_queue.pop();

        sem_post(&m_sem_queue_lock);
        sem_post(&m_sem_empty);

        return item;
    }

private:
    size_t m_queue_capacity = 10;

    std::queue<std::string> m_queue;

    sem_t m_sem_queue_lock; // 1 - binary lock (unlocked by default)
    sem_t m_sem_filled;  // 0 - how many filled spots
    sem_t m_sem_empty; // 0 - how many empty spots
};

ProducerConsumer pc;

std::vector<std::string> names = {
    "0",
    "1",
    "2",
    "3",
    "4",
    "5",
    "6",
    "7",
    "8",
    "9",
    "10",
};

int main() {
    std::array<pthread_t, 10> producers{};
    std::array<pthread_t, 1> consumers{};

    for (int i = 0; i < producers.size(); i++) {
        int* context = (int*)malloc(sizeof(int));
        *context = i;

        std::cout << "Creating producer: " << i << std::endl;

        pthread_create(&producers[i], NULL, [](void* context) -> void* {
            int id = *(int*)context;
            free(context);

            std::uniform_int_distribution<int> uni_dist(0, names.size() - 1);
            std::mt19937 generator(std::random_device{}());

            while (true) {
                const std::string& item = names[uni_dist(generator)];
                printf("producing item [%d]: %s\n", id, item.c_str());

                pc.produce(item);
            }

            return NULL;
        }, context);
    }

    for (int i = 0; i < consumers.size(); i++) {
        int* context = (int*)malloc(sizeof(int));
        *context = i;

        std::cout << "Creating consumer: " << i << std::endl;

        pthread_create(&consumers[i], NULL, [](void* context) -> void* {
            int id = *(int*)context;
            free(context);

            while (true) {
                std::string item = pc.consume();
                printf("consumed item [%d]: %s\n", id, item.c_str());

                sleep(1);
            }

            return NULL;
        }, context);
    }

    for (pthread_t p : producers) {
        pthread_join(p, NULL);
    }

    for (pthread_t c : consumers) {
        pthread_join(c, NULL);
    }

    return 0;
}
