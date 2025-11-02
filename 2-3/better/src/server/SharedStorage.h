#pragma once

#include <string>
#include <vector>
#include <semaphore.h>

struct SharedStorageSpec {
    int Capacity;
};

class SharedStorage {
public:
    SharedStorage(const SharedStorageSpec& spec);

    void Add(const std::string& item);
    std::string Poll();
    size_t GetSize();

private:
    std::vector<std::string> m_Buffer;

    SharedStorageSpec m_Spec;
    
    struct Sync {
        sem_t BufferLock;
        sem_t SemEmpty;
        sem_t SemFull;
    } m_Sync;
};
