#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

#define BUFFER_SIZE 1024

void verify(void)
{
    printf("verify: int version\n");
    char buffer[BUFFER_SIZE];
    while (fgets(buffer, BUFFER_SIZE, stdin) != NULL)
    {
        int v = 0, sum = 0;
        char* token = strtok(buffer, " ");
        while (token != NULL)
        {
            if (strstr(token, ".") != NULL)
            {
                fprintf(stderr, "int version works only for integers\n");
                exit(EXIT_FAILURE);
            }

            v = atoi(token);
            sum += v;
            token = strtok(NULL, " ");
        }
        sum -= v;

        if (v == sum) puts("OK");
        else puts("WRONG");
    }
}

