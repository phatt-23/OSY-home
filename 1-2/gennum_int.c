#include "gennum_int.h"
#include <stdio.h>
#include <stdlib.h>

void gennum_int(int m, int n)
{
    for (int i = 0; i < n; i++)
    {
        int k = rand() % m + 1;
        int sum = 0;
        for (int j = 0; j < k; j++)
        {
            int r = rand() % 10000;
            printf("%d ", r);
            sum += r;
        }
        printf("%d\n", sum);
    }
}
