#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>

extern void generate_line(int m);

int main(int argc, char** argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: genstr m n");
        exit(EXIT_FAILURE);
    }

    int n = atoi(argv[1]);
    int m = atoi(argv[2]);

    for (int i = 0; i < n; i++) {
        generate_line(m);
    }

    return EXIT_SUCCESS; 
}
