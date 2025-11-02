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

constexpr int DEFAULT_PORT = 9999;
constexpr int DEFAULT_BACKLOG_CAPACITY = 5;
constexpr const char* COMMAND_QUIT = ".q";
constexpr const char* MESSAGE_INSERT_NICK = "Insert nickname:";
constexpr const char* MESSAGE_SERVER_FULL = "Server is full, come back later.\0";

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

void* client_handler(void* arg) {
    client_handler_arg_t client_arg = *(client_handler_arg_t*)arg;
    free(arg);

    int client_socket = client_arg.client_socket;

    backlog_register_socket(g_backlog, client_socket);

    char nick[32];
    char buf[128];
    char msg_buf[128];
    int nbytes_read;

    // aquire a nick for this client socket
    {
        nbytes_read = sprintf(msg_buf, "%s", MESSAGE_INSERT_NICK);
        msg_buf[nbytes_read++] = 0;
        write(client_socket, msg_buf, nbytes_read);

        nbytes_read = read(client_socket, nick, sizeof(nick));
        nick[nbytes_read - 1] = 0;  // terminate new line
    }

    // inform other clients about registering this client socket
    {
        nbytes_read = sprintf(msg_buf, "client - %s [%d] registered", nick, client_socket);
        msg_buf[nbytes_read++] = 0;
        
        printf("%s\n", msg_buf);  // print on server
        backlog_write_all(g_backlog, msg_buf, nbytes_read); 
    }

    // process writes from the client
    while (1) {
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
            log_info("client - %s [%d] requested quitting...", nick, client_socket);
            break;
        }

        buf[nbytes_read - 1] = 0;

        nbytes_read = sprintf(msg_buf, "client - %s [%d]: %s", nick, client_socket, buf);
        msg_buf[nbytes_read++] = 0;

        printf("%s\n", msg_buf);  // print on server
        backlog_write_all(g_backlog, msg_buf, nbytes_read);
    }

    backlog_remove_socket(g_backlog, client_socket);

    nbytes_read = sprintf(msg_buf, "client - %s [%d] closed their socket", nick, client_socket);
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
            buf[nbytes_read - 1] = 0;

            if (strncmp(buf, COMMAND_QUIT, strlen(COMMAND_QUIT)) == 0) {
                server_running = false;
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

