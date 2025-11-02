#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <stdarg.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/param.h>
#include <sys/time.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <assert.h>
#include <sys/wait.h>
#include <string>
#include <string.h>
#include <sstream>
#include <random>

static unsigned int g_Flags = 0;

enum Flags {
    FlagDebug = 1 << 0,
    FlagAutoSend = 1 << 1,
    FlagSaveRecvFiles = 1 << 2,
};

constexpr auto LOG_ERROR = 0;   // errors
constexpr auto LOG_INFO = 1;    // information and notifications
constexpr auto LOG_DEBUG = 2;   // debug messages

constexpr auto MAX_LISTENERS = 10;

constexpr auto COMMAND_QUIT = ".q";
constexpr auto COMMAND_CLOSE = ".c";
constexpr auto COMMAND_PYTHON = ".p";

#define LogAndDie(...) { Log(__VA_ARGS__); exit(1); }
#define ArrayLen(x) (sizeof(x)/sizeof(*x))
#define StrCmp(x,y) (strncmp(x,y,strlen(y)))
#define Exec(command, ...) execlp(command, command __VA_OPT__(, __VA_ARGS__), NULL)

inline void Log(int logLevel, const char* fmt, ...) {
    const char* outFmts[] = {
        "ERROR: (%d-%s) %s\n",
        "INFO: %s\n",
        "DEBUG: %s\n" 
    };

    char buffer[1024];
    va_list arg;
    va_start(arg, fmt);
    vsprintf(buffer, fmt, arg);
    va_end(arg);

    if (logLevel == LOG_DEBUG && !(g_Flags & FlagDebug))
        return;

    switch (logLevel) {
    case LOG_INFO:
        fprintf(stdout, outFmts[logLevel], buffer);
        break;
    case LOG_DEBUG:
        fprintf(stdout, outFmts[logLevel], buffer);
        break;
    case LOG_ERROR:
        fprintf(stderr, outFmts[logLevel], errno, strerror(errno), buffer);
        break;
    }
}

void Help(int argc, char** argv) {
    printf(
        "\n"
        "    Usage: %s [-d] [-a] host port\n"
        "         -d - Debug mode\n"
        "         -a - Automatically send python expression\n"
        "\n",
        argv[0]
    );
}

int main(int argc, char** argv) {
    int opt;
    while ((opt = getopt(argc, argv, "das")) != -1) {
        switch (opt) {
            case 'd':
                g_Flags |= FlagDebug;
                continue;
            case 'a':
                g_Flags |= FlagAutoSend;
                continue;
            case 's':
                g_Flags |= FlagSaveRecvFiles;
                continue;
            case '?':
                Help(argc, argv);
                exit(1);
            default:
                continue;
        }
    }
    
    printf("optind = %d, argc = %d\n", optind, argc);
    
    if (optind + 2 > argc) {
        Help(argc, argv);
        exit(1);
    }

    const char* hostAddress = argv[optind];
    int port = atoi(argv[optind + 1]);

    // get address info
    addrinfo hints = {0};
    addrinfo* answers = nullptr;

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(hostAddress, nullptr, &hints, &answers)) {
        LogAndDie(LOG_ERROR, "Unknown host name.");
    }

    // construct server's sock address
    sockaddr_in serverAddr = *(sockaddr_in*)answers[0].ai_addr;
    serverAddr.sin_port = htons(port);

    // free answers
    freeaddrinfo(answers);



    // create client's socket 
    int clientSock = socket(AF_INET, SOCK_STREAM, 0);

    // connect it to server's socket
    if (connect(clientSock, (sockaddr*)&serverAddr, sizeof(serverAddr)) == -1) {
        LogAndDie(LOG_ERROR, "Connecting to host failed.");
    }

    // print out information
    sockaddr_in clientAddr = {0};
    socklen_t addrLen = sizeof(sockaddr_in);

    // client IP
    getsockname(clientSock, (sockaddr*)&clientAddr, &addrLen);
    Log(LOG_INFO, "My socket address: %s:%d",
            inet_ntoa(clientAddr.sin_addr), 
            ntohs(clientAddr.sin_port));

    // server IP
    getpeername(clientSock, (sockaddr*)&serverAddr, &addrLen);
    Log(LOG_INFO, "Server socket address: %s:%d",
            inet_ntoa(serverAddr.sin_addr), 
            ntohs(serverAddr.sin_port ) );

    pollfd readPoll[2];
    readPoll[0].fd = STDIN_FILENO;
    readPoll[0].events = POLLIN;
    readPoll[1].fd = clientSock;
    readPoll[1].events = POLLIN;

    while (1) {
        int timeout = 1 * 1000;
        if (poll(readPoll, 2, timeout) == -1) {
            LogAndDie(LOG_ERROR, "Polling failed.");
        }

        char buffer[1024] = {0};
    
        // stdin got data
        if (readPoll[0].revents & POLLIN) {
            int result = read(readPoll[0].fd, buffer, sizeof(buffer));

            if (result == 0) {
                LogAndDie(LOG_ERROR, "Stdin is closed.");
            }
            if (result < 0) {
                LogAndDie(LOG_ERROR, "Reading from stdin failed.");
            }

            result = write(clientSock, buffer, strlen(buffer));
            if (result < 0) {
                Log(LOG_INFO, "Sending to server failed.");
            } else {
                Log(LOG_INFO, "Sent %d bytes to server.", result);
            }
        }

        // client socket (server) got data
        else if (readPoll[1].revents & POLLIN) {
            
            while (1) {
                bzero(buffer, sizeof(buffer));
                int result = read(readPoll[1].fd, buffer, sizeof(buffer));
                printf("%s", buffer);

                if (strstr(buffer, "@END@") != NULL) {
                    Log(LOG_INFO, "Server sending ended.");
                    break;
                }

                if (result == 0) {
                    Log(LOG_DEBUG, "Client socket is closed.");
                    break;
                }
                if (result < 0) {
                    Log(LOG_ERROR, "Reading from client socket failed.");
                    break;
                }

                if (g_Flags & FlagSaveRecvFiles) {
                    int fd = open("save.txt", O_CREAT | O_WRONLY | O_APPEND, 0777);
                    write(fd, buffer, strlen(buffer));
                    close(fd);
                }
                
            }
        }
        
        // timeout - send python
        else if (g_Flags & FlagAutoSend) {
            int a = rand() % 1000;
            int b = rand() % 1000;
            char ops[] = "-+/*%";
            int op = rand() % ArrayLen(ops);

            sprintf(buffer, ".p %d %c %d", a, ops[op], b);
            int result = write(clientSock, buffer, strlen(buffer));

            if (result < 0) {
                Log(LOG_INFO, "[AUTO] Sending '%s' to server failed.", buffer);
            } else {
                Log(LOG_INFO, "[AUTO] Sent '%s' (%d bytes) to server.", buffer, result);
            }
        }
    }


    return 0;
}
