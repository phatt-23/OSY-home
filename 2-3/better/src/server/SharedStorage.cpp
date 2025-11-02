#include "SharedStorage.h"

SharedStorage::SharedStorage(const SharedStorageSpec& spec) 
    : m_Spec(spec)
{
    sem_init(&m_Sync.BufferLock, 0, 1);
    sem_init(&m_Sync.SemFull, 0, 0);
    sem_init(&m_Sync.SemEmpty, 0, m_Spec.Capacity);
}

void SharedStorage::Add(const std::string& item) {
    sem_wait(&m_Sync.SemEmpty);
    sem_wait(&m_Sync.BufferLock);
    
    m_Buffer.push_back(item);

    sem_post(&m_Sync.BufferLock);
    sem_post(&m_Sync.SemFull);
}

std::string SharedStorage::Poll() {
    sem_wait(&m_Sync.SemFull);
    sem_wait(&m_Sync.BufferLock);

    std::string item = m_Buffer.front();
    m_Buffer.erase(m_Buffer.begin());

    sem_post(&m_Sync.BufferLock);
    sem_post(&m_Sync.SemEmpty);

    return std::move(item);
}

size_t SharedStorage::GetSize() {
    sem_wait(&m_Sync.BufferLock);
    size_t size = m_Buffer.size();
    sem_post(&m_Sync.BufferLock);
    return size;
}

