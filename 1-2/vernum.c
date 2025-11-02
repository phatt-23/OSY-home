#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

extern void verify(void);

int main(void)
{
    verify();
    return 0;
}
