#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <sys/time.h>
#include <sys/signal.h>
#include <signal.h>

int m, n;
int running = 1;

void print_number_line(int signal_number) {
    for (int i = 0; i < m; i++) {
        int r = rand();
        fprintf(stdout, "%d", r);
        if (i != m - 1) {
            fprintf(stdout, " ");
        }
    }

    fprintf(stdout, "\n");
    fflush(stdout);
}

void stop_handler(int signum) {
    running = 0;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: ./gennum [numbers per line] [line per minute]\n");
        exit(EXIT_FAILURE);
    }

    m = atoi(argv[1]);
    n = atoi(argv[2]);

    if (m < 1 || n < 1) {
        fprintf(stderr, "numbers per line and line per line must be greater than 0");
        exit(EXIT_FAILURE);
    }

    // set the SIGALRM before the timer, otherwise timer might expire before handler is mounted
    struct sigaction act;
    act.sa_handler = &print_number_line;
    if (sigaction(SIGALRM, &act, NULL) == -1) {
        perror("sigaction");
    }

    // SIGINT (Ctrl+D) will set running to 0, thus ending program
    struct sigaction stop;
    stop.sa_handler = &stop_handler;
    if (sigaction(SIGINT, &stop, NULL) == -1) {
        perror("sigaction");
    }

    double sleep_sec = 1.f/(double)n;
    long sleep_whole = (long)sleep_sec;
    long sleep_decimal = (sleep_sec - (long)sleep_sec) * 1000000;
    printf("Sleep: %ld (seconds), %ld (decimal)\n", (long)sleep_sec, (long)sleep_decimal);

    struct itimerval timer;
    timer.it_interval.tv_sec = sleep_whole;
    timer.it_interval.tv_usec = sleep_decimal;
    timer.it_value.tv_sec = 0;
    timer.it_value.tv_usec = 1;

    // will send out SIGALRM
    if (setitimer(ITIMER_REAL, &timer, NULL) == -1) {
        perror("setitimer");
    }

    while (running) {}

    return 0;
}

