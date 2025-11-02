#pragma once

/**
 * Accept a socket connection for `host_socket` socket.
 * On success returns the accepted socket.
 * On failure returns -1.
 */
int socks_accept(int host_socket);
