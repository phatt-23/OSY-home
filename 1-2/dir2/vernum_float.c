#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

#define BUFFER_SIZE 1024

void verify(void)
{
    printf("verify: float version\n");
    char buffer[BUFFER_SIZE];
    while (fgets(buffer, BUFFER_SIZE, stdin) != NULL)
    {
        double v = 0, sum = 0;
        char* token = strtok(buffer, " ");
        while (token != NULL)
        {
            v = atof(token);
            // printf("%.2lf ", v);
            sum += v;

            token = strtok(NULL, " ");
        }
        sum -= v;

        // printf("v: %.2lf ", v);
        // printf("sum: %.2lf\n", sum);

        if (v == sum) puts("OK");
        else puts("WRONG");
    }
}
