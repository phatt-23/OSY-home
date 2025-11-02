#include "ProducerTask.h"
#include <fstream>
#include <iostream>
#include <random>
#include <unistd.h>
#include <vector>
#include "../Log/Log.h"

ProducerTask::ProducerTask(const ProducerTaskSpec& spec) 
    : m_Spec(spec)
{

}

ProducerTask::~ProducerTask() {

}

void* ProducerTask::Routine() {
    Log::Info("ProducerTask routine entered");

    std::string buffer;
    buffer.resize(128);

    std::vector<std::string> items;
    {
        const char* filepath =  "jmena.txt";
        std::ifstream file(filepath); 
        if (!file.is_open()) {
            Log::Error("File '%s' couldn't open", filepath);
            return nullptr;
        }
        std::string line;
        while (std::getline(file, line)) {
            items.push_back(line);
        }
        file.close();
    }

    Log::Debug("Read %d items", items.size());

    std::uniform_int_distribution<int> uniDist(0, items.size() - 1);
    std::mt19937 generator(std::random_device{}()); 

    bool runnnig = true;

    while (runnnig) {
        usleep(60.0f / m_Speed * 1000000);

        std::string item = items[uniDist(generator)] + "\n";
        
        Log::Info("Sending item: %s", item.c_str());

        write(m_Spec.Socket, item.data(), item.size());

        // wait for OK from the server before preceeding
        for (;;) {
            buffer.resize(128);
            int nbytes = read(m_Spec.Socket, buffer.data(), buffer.size());
            if (nbytes == 0 || nbytes == -1) {
                Log::Info("server closed");
                runnnig = false;
                break;
            }
            buffer.resize(nbytes);

            if (buffer == "OK\n") {
                Log::Info("Received OK from server");
                break;
            }
        }
    }

    close(m_Spec.Socket);
    return nullptr;
}
