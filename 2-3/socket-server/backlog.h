#pragma once

/**
 * It only holds the sockets. 
 * It doesn't own the sockets, therefore it doesn't open or close them.
 * This is the responsibility of the user.
 */
typedef struct {
    int* sockets;
    int size;
    int capacity;
} backlog_t;

backlog_t* backlog_create(int capacity);
void backlog_free(backlog_t* backlog);

bool backlog_register_socket(backlog_t* self, int socket);

bool backlog_remove_socket(backlog_t* self, int socket);

void backlog_write_all(backlog_t* self, const char* msg, int msg_size);

bool backlog_is_full(backlog_t* self);
