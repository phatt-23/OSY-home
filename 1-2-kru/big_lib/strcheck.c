#include <stdio.h>
#include <string.h>

#define BUFFER_SIZE 1024

int count() {
    char buffer[BUFFER_SIZE];
    int c = 0;

    while (fgets(buffer, BUFFER_SIZE, stdin) != NULL) {
        for (int i = 0; i < strlen(buffer); i++) {
            if ('a' <= buffer[i] && buffer[i] <= 'z')
                c++; 
        }
    }
    
    return c;
}

