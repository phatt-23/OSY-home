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

    while (1) {
        pollfd read_poll[2];

        read_poll[0].fd = STDIN_FILENO;
        read_poll[0].events = POLLIN;

        read_poll[1].fd = client_socket;
        read_poll[1].events = POLLIN;

        check(poll(read_poll, 2, 0),
              -1, "poll failed");

        // stdin have something
        if (read_poll[0].revents & POLLIN) {
            // log_debug("stdin has something");

            int nbytes_read;
            char buf[128];

            nbytes_read = read(STDIN_FILENO, buf, sizeof(buf));

            write(client_socket, buf, nbytes_read);
        }

        // socket (host server) has something
        if (read_poll[1].revents & POLLIN) {
            log_debug("socket has something");

            int nbytes_read;
            char buf[128];

            nbytes_read = read(client_socket, buf, sizeof(buf));

            if (nbytes_read == -1) {
                perror("read");
                break;
            }
            else if (nbytes_read == 0) {
                log_info("host server closed");
                break;
            }

            buf[nbytes_read - 1] = 0;

            log_debug("my socket address received something: %s:%d", 
                     inet_ntoa(client_socket_addr.sin_addr), 
                     ntohs(client_socket_addr.sin_port));
            printf("> %s\n", buf);
        }
    }

    return 0;
}
