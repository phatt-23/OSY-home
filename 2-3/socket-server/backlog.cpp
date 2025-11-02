#include "backlog.h"
#include "log.h"
#include <cstdlib>
#include <netinet/in.h>
#include <unistd.h>

backlog_t* backlog_create(int capacity) {
    backlog_t* self = (backlog_t*)malloc(sizeof(backlog_t));
    
    self->sockets = (int*)malloc(sizeof(self->sockets[0]) * capacity);
    self->size = 0;
    self->capacity = capacity;

    return self;
}

void backlog_free(backlog_t* backlog) {
    free(backlog->sockets);
}

bool backlog_register_socket(backlog_t* self, int socket) {
    if (backlog_is_full(self)) {
        return false;
    }
    self->sockets[self->size++] = socket;
    return true;
}

bool backlog_remove_socket(backlog_t* self, int socket) {
    for (int i = 0; i < self->size; i++) {
        // find the socket
        if (self->sockets[i] == socket) {

            // shift everything to fill up its space
            for (int j = i; j < self->size - 1; j++)
                self->sockets[j] = self->sockets[j + 1];

            self->size--;
            return true;
        }
    }

    return false;
}

void backlog_write_all(backlog_t* self, const char* msg, int msg_size) {
    for (int i = 0; i < self->size; i++) {
        int socket = self->sockets[i];
        write(socket, msg, msg_size);  
    }
}

bool backlog_is_full(backlog_t* backlog) {
    return backlog->size >= backlog->capacity;
}
