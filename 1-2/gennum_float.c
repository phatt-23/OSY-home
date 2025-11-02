#include "gennum_float.h"
#include <stdio.h>
#include <stdlib.h>

void gennum_float(int m, int n)
{
    for (int i = 0; i < n; i++)
    {
        int k = rand() % m + 1;
        float sum = 0;
        for (int j = 0; j < k; j++)
        {
            float r = ((float)rand() / RAND_MAX) * 9999;
            printf("%.2f ", r);
            sum += r;
        }
        printf("%.2f\n", sum);
    }
   
}
