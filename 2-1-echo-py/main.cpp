#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/wait.h>

int main(int argc, char** argv) {

    char buffer[] = "print(1+1)\0";

    int echoId = fork();
    if (echoId == 0) {
        execlp("echo", "echo", buffer, NULL);
        exit(0);
    }

    while (waitpid(-1, NULL, 0) > 0);
    return 0;
}
