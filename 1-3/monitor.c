#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <sys/signal.h>
#include <signal.h>
#include <string.h>
#include <errno.h>
#include <time.h>

FILE* f;
int running = 1;

void print_err_and_kill(const char* tag) {
    perror(tag);
    exit(EXIT_FAILURE);
}

void stop_program(int signum) {
    running = 0;
}

size_t ptr = 0;  
size_t last_size = 0;
#define BUFFER_SIZE 1024
char buffer[BUFFER_SIZE];
int firstCheck = 1;

#define MIN(x, y) (((x) < (y)) ? (x) : (y))

void on_check(int signum) {
    struct stat st;
    if (fstat(f->_fileno, &st) == -1)
        perror("fstat");


    if (st.st_size < last_size) {
        printf("--------------------------\n");
        time_t t = time(NULL);
        const char* tstr = ctime(&t);
        printf("Time: %s", tstr);
        printf("File shrunk from %ld to %ld\n", last_size, st.st_size);
        printf("--------------------------\n");
    }

    ptr = MIN(st.st_size, last_size);
    fseek(f, ptr, SEEK_SET);

    memset(buffer, 0, BUFFER_SIZE);
    int nbytes = fread(buffer, 1, BUFFER_SIZE, f);
    if (nbytes == 0 && errno != 0) 
        print_err_and_kill("fread");

    last_size = st.st_size;

    printf("%s", buffer);

    fflush(stdout);
}

int main(int argc, char** argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: ./monitor [file]\n");
        return EXIT_FAILURE;
    }

    // hook up handler for SIGINT to end the program gracefully
    struct sigaction sigint_act;
    sigint_act.sa_handler = &stop_program;
    if (sigaction(SIGINT, &sigint_act, NULL) == -1)
        print_err_and_kill("sigaction");

    // hook up the on_check function with SIGALRM emmited by timer set below
    struct sigaction sigalrm_act;
    sigalrm_act.sa_handler = &on_check;
    if (sigaction(SIGALRM, &sigalrm_act, NULL) == -1)
        print_err_and_kill("sigaction");

    f = fopen(argv[1], "r");
    if (f == NULL) {
        fprintf(stderr, "Couldn't open: %s\n", argv[1]);
        fprintf(stderr, "Exiting...\n");
        return EXIT_FAILURE;
    }

    // make the file not buffered
    // otherwise it behaves like the opened file isn't being tampered with
    // and doesn't register changes
    setvbuf(f, NULL, _IONBF, 0);

    // create a timer 
    struct itimerval timer = {0};
    timer.it_interval.tv_usec = 10000;
    timer.it_value.tv_usec = 1;

    if (setitimer(ITIMER_REAL, &timer, NULL) == -1)
        print_err_and_kill("setitimer");

    // prevent from exiting until 'running' is set to 0
    while (running) {}

    fclose(f);

    return 0;
}

