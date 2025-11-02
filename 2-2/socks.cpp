#include "socks.h"
#include "log.h"
#include <arpa/inet.h>
#include <assert.h>
#include <netinet/in.h>

int socks_accept(int host_socket) {
    int client_socket;
    sockaddr_in client_socket_addr;
    socklen_t client_socket_addr_len = sizeof(sockaddr_in);

    if ((client_socket = accept(host_socket, (sockaddr*)&client_socket_addr, &client_socket_addr_len)) == -1) {
        return -1; // "accept failed" 
    }

    assert(client_socket_addr_len == sizeof(sockaddr_in));

    log_info("client accepted: %s:%d with socket: %d", 
             inet_ntoa(client_socket_addr.sin_addr), 
             ntohs(client_socket_addr.sin_port),
             client_socket);

    return client_socket;
}
