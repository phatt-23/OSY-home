#include <assert.h>
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <stdlib.h>
#include <error.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <stdarg.h>
#include <netdb.h>
#include <string.h>
#include <arpa/inet.h>
#include <poll.h>
#include "backlog.h"
#include "log.h"
#include "check.h"
#include "socks.h"
#include "producer_consumer.h"
#include "common.h"



void help(int argc, char** argv) {
    printf(
        "\n"
        "    usage: %s [options]\n"
        "    options:\n"
        "        -p port (default port is %d)\n"
        "        -b backlog_size (default is %d)\n"
        "        -d debug mode\n"
        "\n",
        argv[0], 
        DEFAULT_PORT, 
        DEFAULT_BACKLOG_CAPACITY
    );
}


/**
 * Global socket backlog.
 */
backlog_t* g_backlog = NULL;

/**
 * Client handler
 */
typedef struct {
    int client_socket;
} client_handler_arg_t;

/**
 * Producer consumer
*/

ProducerConsumer producer_consumer;

void producer(int client_socket) {
    int nbytes_read = 0;
    char buf[128];
    char msg_buf[128];

    // process writes from the client
    while (1) {
        // get the item from the client
        nbytes_read = read(client_socket, buf, sizeof(buf));

        if (nbytes_read == -1) {
            perror("client_handler read");
            break;
        }
        else if (nbytes_read == 0) {
            log_info("socket %d is closed", client_socket);
            break;
        }

        if (strncmp(buf, COMMAND_QUIT, nbytes_read) == 0) {
            log_info("client [%d] requested quitting...", client_socket);
            break;
        }

        buf[nbytes_read - 1] = 0;

        nbytes_read = sprintf(msg_buf, "client - [%d]: %s", client_socket, buf);
        msg_buf[nbytes_read++] = 0;

        printf("%s\n", msg_buf);  // print on server
        
        // put the item into the queue
        std::string item(buf);
        producer_consumer.produce(item);

        write(client_socket, MESSAGE_ACK, strlen(MESSAGE_ACK));
    }
}

void consumer(int client_socket) {
    int nbytes_read;
    char buf[128];

    while (1) {
        std::string item = producer_consumer.consume() + "\n";

        // send the item to the consumer
        write(client_socket, item.data(), item.size());

        log_debug("sent to client socket [%d] item: %s", client_socket, item.c_str());

        // wait for acknowledge
        log_debug("waiting for OK from client [%d]", client_socket);
        nbytes_read = read(client_socket, buf, sizeof(buf));
        buf[nbytes_read - 1] = 0;

        if (strncmp(buf, COMMAND_QUIT, nbytes_read) == 0) {
            log_info("client [%d] requested quitting...", client_socket);
            break;
        }
    }
}

void* client_handler(void* arg) {
    client_handler_arg_t client_arg = *(client_handler_arg_t*)arg;
    free(arg);

    int client_socket = client_arg.client_socket;

    backlog_register_socket(g_backlog, client_socket);

    char task[32];
    char buf[128];
    char msg_buf[128];
    int nbytes_read;

    TaskRole role = TaskRole::NONE;

    // aquire what task the client will do
    {
        nbytes_read = sprintf(msg_buf, "%s", MESSAGE_INSERT_TASK);
        msg_buf[nbytes_read++] = 0;
        write(client_socket, msg_buf, nbytes_read);

        nbytes_read = read(client_socket, task, sizeof(task));
        task[nbytes_read - 1] = 0;  // terminate new line
        
        if (!strncmp(task, TASK_PRODUCER, strlen(TASK_PRODUCER))) {
            role = TaskRole::PRODUCER; 
            const char* msg = "You are a producer.\n";
            write(client_socket, msg, strlen(msg));
        }
        else if (!strncmp(task, TASK_CONSUMER, strlen(TASK_CONSUMER))) {
            role = TaskRole::CONSUMER; 
            const char* msg = "You are a consumer.\n";
            write(client_socket, msg, strlen(msg));
        }
        else {
            write(client_socket, ERROR_MESSAGE_INSERT_TASK, strlen(ERROR_MESSAGE_INSERT_TASK));
            goto end;
        }
    }

    if (role == TaskRole::PRODUCER) {
        producer(client_socket);
    }
    else {
        consumer(client_socket);
    }

end:

    backlog_remove_socket(g_backlog, client_socket);

    nbytes_read = sprintf(msg_buf, "client [%d] closed their socket", client_socket);
    msg_buf[nbytes_read++] = 0;

    backlog_write_all(g_backlog, msg_buf, nbytes_read);

    close(client_socket);

    return NULL;
}

int main(int argc, char** argv) {
    int opt;
    int port = DEFAULT_PORT;
    int backlog_capacity = DEFAULT_BACKLOG_CAPACITY;

    while ((opt = getopt(argc, argv, "p:b:d")) != -1) {
        switch (opt) {
            case 'p':
                port = atoi(optarg);
                continue;
            case 'b':
                backlog_capacity = atoi(optarg);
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

    int server_socket;
    struct sockaddr_in server_socket_addr;
    socklen_t server_socket_addr_len = sizeof(sockaddr_in);
    bool server_running = true;

    g_backlog = backlog_create(backlog_capacity);

    check(server_socket = socket(AF_INET, SOCK_STREAM, 0),
          -1, "socket call failed");

    int boolean_opt = 1;
    check(setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &boolean_opt, sizeof(boolean_opt)), 
          -1, "setsockopt failed");

    server_socket_addr.sin_family = AF_INET;
    server_socket_addr.sin_addr = in_addr { INADDR_ANY }; // localhost
    server_socket_addr.sin_port = htons(port);

    check(bind(server_socket, (const sockaddr*)&server_socket_addr, server_socket_addr_len),
          -1, "bind call failed");

    check(listen(server_socket, g_backlog->capacity), 
          -1, "listen call failed");

    log_info("server listening... (host: %s, port: %d, backlog_size: %d)", 
             inet_ntoa(server_socket_addr.sin_addr), 
             ntohs(server_socket_addr.sin_port), 
             g_backlog->capacity);

    while (server_running) {

        pollfd read_poll[2];
        
        read_poll[0].fd = STDIN_FILENO;
        read_poll[0].events = POLLIN;

        read_poll[1].fd = server_socket;
        read_poll[1].events = POLLIN;

        check(poll(read_poll, 2, 0),
              -1, "poll failed");

        // stdin got something
        if (read_poll[0].revents & POLLIN) {

            char buf[128];
            char msg_buf[128];
            int nbytes_read;

            nbytes_read = read(STDIN_FILENO, buf, sizeof(buf));
            // buf[nbytes_read - 1] = 0; keep the newline

            if (strncmp(buf, COMMAND_QUIT, strlen(COMMAND_QUIT)) == 0) {
                server_running = false;
            }
            else if (strncmp(buf, COMMAND_SHOW_QUEUE, strlen(COMMAND_SHOW_QUEUE)) == 0) {
                auto& queue = producer_consumer.get_queue();
                printf("queue size: %ld\n", queue.size());
            }

            log_debug("stdin: %s\n", buf);

            nbytes_read = sprintf(msg_buf, "server: %s", buf);
            msg_buf[nbytes_read++] = 0;

            for (int i = 0; i < g_backlog->size; i++) {
                int socket = g_backlog->sockets[i];
                write(socket, msg_buf, nbytes_read);
            }
        }

        // socket got something
        if (read_poll[1].revents & POLLIN) {

            int client_socket;

            check(client_socket = socks_accept(server_socket), 
                  -1, "accept failed");

            if (backlog_is_full(g_backlog)) {
                write(client_socket, MESSAGE_SERVER_FULL, strlen(MESSAGE_SERVER_FULL) + 1);
                close(client_socket);
                log_info("Rejected client %d (backlog full)", client_socket);
                continue;
            }

            pthread_t thread_id;

            client_handler_arg_t* arg = (client_handler_arg_t*)malloc(sizeof(client_handler_arg_t));
            arg->client_socket = client_socket;

            pthread_create(&thread_id, NULL, &client_handler, arg);

            sleep(1);
        }
    }

    log_info("server closing...");

    log_info("closing backlogged sockets...");

    for (int i = 0; i < g_backlog->size; i++) {
        int socket = g_backlog->sockets[i];

        log_debug("closing socket %d", socket);
        close(socket);
    }

    backlog_free(g_backlog);

    return 0;
}

