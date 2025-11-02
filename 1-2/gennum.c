#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <getopt.h>
#include "gennum_float.h"
#include "gennum_int.h"

void usage(void)
{
    fprintf(stderr, "usage: gennum [-f] m n\n");
    exit(EXIT_FAILURE);    
}

static int g_flags = 0;
#define FLAG_FLOAT_INOUT (1 << 0)

int main(int argc, char** argv)
{
    int m, n; 
    int opt;
    while ((opt = getopt(argc, argv, "f")) != -1)
    {
        switch(opt)
        {
            case 'f':
                g_flags |= FLAG_FLOAT_INOUT;
                continue; 
            default:
                usage();
                break;
        }
    }

    if (argc - optind < 2)
        usage();

    m = atoi(argv[optind]);
    n = atoi(argv[optind + 1]);

    if (g_flags & FLAG_FLOAT_INOUT)
    {
        gennum_float(m, n);
    }
    else
    {
        gennum_int(m, n);
    }

    return 0;
}
