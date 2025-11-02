#include <stdlib.h>
#include <stdio.h>

#define WORD_MAX_LENGTH 5

void generate_line(int m) {
    for (int i = 0; i < m; i++) {
        int length = rand() % WORD_MAX_LENGTH;

        for (int j = 0; j < length; j++) {
            int c = rand() % 2;
            int ch = rand() % ('z' - 'a') + (c ? 'a' : 'A');
            putc(ch, stdout);
        }

        if (i != m - 1) {
            putc(' ', stdout);
        }
    }
    putc('\n', stdout);
}
