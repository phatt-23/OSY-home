#include <random>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <getopt.h>
#include "log.h"
#include "check.h"
#include <netdb.h>
#include <assert.h>
#include <poll.h>
#include <unistd.h>
#include "common.h"
#include "producer_consumer.h"
#include <fstream>
#include <iostream>

void help(int argc, char** argv) {
    printf(
        "\n"
        "    usage: %s -h host_address -p port_number [options]\n"
        "    options:\n"
        "        -d debug mode\n"
        "\n",
        argv[0]
    ); 
}

float speed = 60.0;
TaskRole role;

struct Context {
    int socket;
};

void* producer(void* p_context) {
    Context context = *(Context*)p_context;
    delete (Context*)p_context;

    std::vector<std::string> names;
    {
        std::ifstream file("jmena.txt");
        std::string line;
        while (std::getline(file, line)) {
            names.push_back(line);
        }
        file.close();
    }

    std::uniform_int_distribution<int> uni_dist(0, names.size() - 1);
    std::mt19937 generator(std::random_device{}());

    std::cout << "BEGIN PRODUCER" << std::endl;

    bool running = true;

    while (running) {
        sleep(60.0 / speed);

        std::string item = names[uni_dist(generator)] + "\n";

        printf("Sending name: %s\n", item.c_str());

        // send the item to socket
        check(write(context.socket, item.data(), item.size()),
              -1, "writing to socket failed.");

        // wait for OK from socket
        while (1) {
            char buffer[128] = {0};
            int nbytes_read = read(context.socket, buffer, sizeof(buffer));

            if (nbytes_read == 0 || nbytes_read == -1) {
                printf("Didn't read shit\n");
                running = false;
                break;
            }

            if (strncmp(buffer, MESSAGE_ACK, strlen(MESSAGE_ACK)) == 0) {
                printf("Received OK from socket\n");
                break;
            } 
        }
    }

    close(context.socket);
    exit(0);
    return NULL;
}

void* consumer(void* parg) {
    Context context = *(Context*)parg;
    delete (Context*)parg;
   
    while (1) {
        char buf[128] = {0};
        int nbytes_read = read(context.socket, buf, sizeof(buf));
        
        if (nbytes_read == 0 || nbytes_read == -1) {
            break;
        }

        buf[nbytes_read - 1] = 0;

        printf("Received item: %s\n", buf);

        write(context.socket, MESSAGE_ACK, strlen(MESSAGE_ACK));
    }

    exit(0);
    return NULL;
}

typedef void*(*thread_routine)(void*);

int main(int argc, char** argv) {
    int opt;
    char* host = NULL;
    int port = -1;

    while ((opt = getopt(argc, argv, "h:p:d")) != -1) {
        switch (opt) {
            case 'h':
                host = optarg;
                continue;
            case 'p':
                port = atoi(optarg);
                continue;
            case 'd':
                log_set_min_level(LOG_DEBUG);
                continue;
            case '?':
            default:
                help(argc, argv);
                exit(1);
        }
    }

    if (host == NULL) {
        fprintf(stderr, "host wans't specified\n");
        help(argc, argv);
        exit(1);
    }

    if (port == -1) {
        fprintf(stderr, "port wans't specified\n");
        help(argc, argv);
        exit(1);
    }

    int client_socket;
    sockaddr_in client_socket_addr, host_socket_addr;
    socklen_t addr_len = sizeof(sockaddr_in);

    addrinfo hints = {0};
    addrinfo* answers = NULL;

    check_not(getaddrinfo(host, NULL, &hints, &answers), 
              0, "getaddr failed");

    host_socket_addr = *(sockaddr_in*)answers[0].ai_addr;
    host_socket_addr.sin_port = htons(port);

    freeaddrinfo(answers);

    log_info("connecting to host %s:%d", host, port);

    check(client_socket = socket(AF_INET, SOCK_STREAM, 0),
          -1, "socket call failed");

    check(connect(client_socket, (const sockaddr*)&host_socket_addr, addr_len), 
          -1, "connect failed");

    getsockname(client_socket, (sockaddr*)&client_socket_addr, &addr_len);
    assert(addr_len == sizeof(client_socket_addr));

    getpeername(client_socket, (sockaddr*)&host_socket_addr, &addr_len);
    assert(addr_len == sizeof(host_socket_addr));

    log_info("my socket address: %s:%d", 
             inet_ntoa(client_socket_addr.sin_addr), 
             ntohs(client_socket_addr.sin_port));
    log_info("host socket address: %s:%d", 
             inet_ntoa(host_socket_addr.sin_addr), 
             ntohs(host_socket_addr.sin_port));


    // excpects a task question
    char buf[128] = {0};
    int nbytes_read = read(client_socket, buf, sizeof(buf));
    buf[nbytes_read - 1] = 0;
    printf("?? %s ??\n", buf);

    nbytes_read = read(STDIN_FILENO, buf, sizeof(buf));
    write(client_socket, buf, nbytes_read);

    if (!strncmp(buf, TASK_PRODUCER, strlen(TASK_PRODUCER))) {
        role = TaskRole::PRODUCER;
    }
    else if (!strncmp(buf, TASK_CONSUMER, strlen(TASK_CONSUMER))) {
        role = TaskRole::CONSUMER;
    }

    pthread_t tid;
    thread_routine fn_ptr = role == TaskRole::PRODUCER ? &producer : &consumer;

    Context* context = new Context;
    context->socket = client_socket;

    pthread_create(&tid, NULL, fn_ptr, context);

    while (1) {
        int nbytes_read = 0;
        char buf[128] = {0};

        nbytes_read = read(STDIN_FILENO, buf, sizeof(buf));
        if (strncmp(buf, COMMAND_QUIT, nbytes_read) == 0) {
            break;
        }

        buf[nbytes_read - 1] = 0;
        int new_speed = atoi(buf);
        if (new_speed != 0) {
            printf("New speed: %d\n", new_speed);
            speed = new_speed;
        }
    }

    return 0;
}
