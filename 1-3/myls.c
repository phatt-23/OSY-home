#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <time.h>


#define  WRONG_INDICES_SIZE 1024

int main(int argc, char** argv) {
    int opt;
    while ((opt = getopt(argc, argv, "str")) != -1) {
        switch (opt) {
        case 's':
        case 't':
        case 'r':
            continue;
        case '?':
            fprintf(stderr, "Unknown option.\n");
            exit(1);
        default: 
            break;
        }
    }

    if (optind >= argc) {
        fprintf(stderr, "No files were provided.\n");
    }

    int wrongIndices[WRONG_INDICES_SIZE] = {0};
    int wrongIndicesCount = 0;

    for (int i = optind; i < argc; i++) {
        const char* fileName = argv[i];
        struct stat st = {0};

        if (stat(fileName, &st) == -1) {
            wrongIndices[wrongIndicesCount++] = i;
        }

        printf("%s ", fileName);

        for (int j = 1; j < optind; j++) {
            const char* option = argv[j];

            if (!strcmp(option, "-s")) {
                printf("size: %ld", st.st_size);
            } else if (!strcmp(option, "-t")) {
                char* timeStr = ctime(&st.st_mtime);
                timeStr[strlen(timeStr) - 1] = 0;  // terminate the newline
                printf("time: %s", timeStr);
            } else if (!strcmp(option, "-r")) {
                printf("rights: %o", st.st_mode);
            }

            if (j != optind - 1) {
                printf(", ");
            }
        }

        printf("\n");
    }

    if (wrongIndicesCount)
        printf("These files weren't found:\n");

    for (int i = 0; i < wrongIndicesCount; i++) {
        printf("%d: %s\n", i, argv[wrongIndices[i]]);
    }

    return 0;
}
