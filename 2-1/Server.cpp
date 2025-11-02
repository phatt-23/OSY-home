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

static unsigned int g_Flags = 0;

enum Flags {
    FlagDebug = 1 << 0,
};

constexpr auto LOG_ERROR = 0;   // errors
constexpr auto LOG_INFO = 1;    // information and notifications
constexpr auto LOG_DEBUG = 2;   // debug messages

constexpr auto MAX_LISTENERS = 10;

constexpr auto COMMAND_QUIT = ".q";
constexpr auto COMMAND_CLOSE = ".c";
constexpr auto COMMAND_PYTHON = ".p";
constexpr auto COMMAND_REQUEST_FILE = ".f";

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
        "    usage: %s [-d] port\n"
        "\n",
        argv[0]
    );
}

void ChildRoutine(
    int clientSock, 
    sockaddr_in clientSockAddress
) {
    Log(LOG_DEBUG, "Child Process: %d", getpid());

    char socketAddr[100] = {0};
    sprintf(socketAddr, "%s:%d",
        inet_ntoa(clientSockAddress.sin_addr),
        ntohs(clientSockAddress.sin_port));

    while (1) {
        pollfd pollFD = {0};
        pollFD.fd = clientSock;
        pollFD.events = POLLIN;

        if (poll(&pollFD, 1, -1) == -1) {
            Log(LOG_ERROR, "Polling on socket %d failed.", clientSock);
            break;
        }
        
        // client got data
        if (pollFD.revents & POLLIN) {
            char buffer[1024] = {0};
            int result = read(clientSock, buffer, sizeof(buffer));

            if (result == -1) {
                Log(LOG_ERROR, "Couldn't read from socket %d", clientSock);
                break;
            }

            if (result == 0) {
                Log(LOG_ERROR, "Client socket %d is closed.", clientSock);
                break;
            }

            printf("Client [%s]: %s\n", socketAddr, buffer);

            // wanna .quit?
            if (!StrCmp(buffer, COMMAND_QUIT)) {
                Log(LOG_INFO, "Client [%s] requested closing of the socket %d.", 
                    socketAddr, 
                    clientSock);

                break;
            }
            else if (!StrCmp(buffer, COMMAND_PYTHON)) {
                Log(LOG_DEBUG, "Client [%s] requested python command.", socketAddr);

                std::string expr = std::string(buffer).substr(
                        strlen(COMMAND_PYTHON) + 1, 
                        strlen(buffer) - strlen(COMMAND_PYTHON) - 2);

                // create python code input
                std::stringstream ss;
                ss << "print(";
                ss << "'" << expr << " =', ";
                ss << expr;
                ss << ")";

                std::string pyIn = ss.str();
                Log(LOG_DEBUG, "Python in: %s", pyIn.c_str());

                int pyChild = fork();
                if (pyChild == 0) {
                    dup2(clientSock, STDOUT_FILENO);
                    close(clientSock);

                    Exec("python", "-c", pyIn.c_str());

                    exit(0);
                }

                while (waitpid(-1, NULL, 0) > 0);
            }
            else if (!StrCmp(buffer, COMMAND_REQUEST_FILE)) {
                Log(LOG_DEBUG, "Client [%s] requested file.", buffer);

                std::string file = std::string(buffer)
                    .substr(
                        strlen(COMMAND_REQUEST_FILE) + 1, 
                        strlen(buffer) - strlen(COMMAND_REQUEST_FILE) - 2);

                int fd = open(file.c_str(), O_RDONLY);
                if (fd < 0) {
                    Log(LOG_ERROR, "File '%s' couldn't open.", file.c_str());
                    continue;
                }

                char chunk[128] = {0};
                while (1) {
                    size_t len = read(fd, chunk, sizeof(chunk) - 10);

                    if (len == 0) {
                        break;
                    }

                    if (len < 0) {
                        Log(LOG_ERROR, "Couldn't read from file: %s.", file.c_str());
                    }

                    len = write(clientSock, chunk, strlen(chunk));
                    Log(LOG_INFO, "Sending:");
                    Log(LOG_INFO, "%s", chunk);
                    if (len < 0) {
                        Log(LOG_ERROR, "Sending chunk to socket failed.");
                        break;
                    }

                    bzero(chunk, sizeof(chunk));
                }
                const char* endToken = "@END@";
                write(clientSock, endToken, strlen(endToken));
                Log(LOG_INFO, "[Server] Sending ended.");
            }
        }
    }

    // terminate the client socket
    close(clientSock);

    return;
}

int main(int argc, char** argv) {
    int opt;
    while ((opt = getopt(argc, argv, "d")) != -1) {
        switch (opt) {
        case 'd':
            g_Flags |= FlagDebug;
            break;
        case 'h':
        case '?':
            Help(argc, argv);
            exit(1);
        }
    }

    if (optind >= argc) {
        Help(argc, argv);
        exit(1);
    }

    int port = atoi(argv[optind]);
    Log(LOG_INFO, "Server will open at port: %d", port);

    int serverSock = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr = in_addr { INADDR_ANY };  // will use localhost
    serverAddr.sin_port = htons(port);

    int serverAddrLen = sizeof(serverAddr);

    // Enable the port number reusing
    int booleanOption = 1;
    if (setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR, 
                   &booleanOption, sizeof(booleanOption)) == -1) {
        Log(LOG_ERROR, "Unable to set socket option!");
    }

    if (bind(serverSock, (sockaddr*)&serverAddr, serverAddrLen) == -1) {
        close(serverSock);
        LogAndDie(LOG_ERROR, "Binding of socket failed!");
    }

    if (listen(serverSock, MAX_LISTENERS) == -1) {
        close(serverSock);
        LogAndDie(LOG_ERROR, "Cannot listen on port: %d", port);
    }

    while (1) {
        int timeout = 1000;

        pollfd readFDs[2] = {0};
        readFDs[0].fd = STDIN_FILENO;
        readFDs[0].events = POLLIN;
        readFDs[1].fd = serverSock;
        readFDs[1].events = POLLIN;

        if (poll(readFDs, ArrayLen(readFDs), timeout) == -1) {
            LogAndDie(LOG_ERROR, "Poll failed");
        }

        // stdin got data
        if (readFDs[0].revents & POLLIN) {
            char buffer[1024] = {0};
            int result = read(STDIN_FILENO, buffer, sizeof(buffer));

            if (result == -1) {
                LogAndDie(LOG_ERROR, "Couldn't read from stdin.");
            }

            if (result == 0) {
                Log(LOG_INFO, "Stdin is closed.");
                exit(0);
            }

            if (!strncmp(buffer, COMMAND_QUIT, strlen(COMMAND_QUIT))) {
                Log(LOG_INFO, "Quitting now.");
                break;
            }
        }

        // client got data
        if (readFDs[1].revents & POLLIN) {
            sockaddr_in clientAddr;
            socklen_t clientAddrLen = sizeof(clientAddr);

            // accept and open client socket
            int clientSock = accept(serverSock, 
                                (sockaddr*)&clientAddr, 
                                &clientAddrLen);

            assert(clientAddrLen == sizeof(clientAddr));

            if (clientSock == -1) {
                LogAndDie(LOG_ERROR, "Accepting new client failed.");
            }

            // address of the client: inet_ntoa
            // number to host port: ntohs
            Log(LOG_INFO, "Client: %s:%d",
                inet_ntoa(clientAddr.sin_addr), 
                ntohs(clientAddr.sin_port));    

            int child = fork();
            if (child == 0) {
                ChildRoutine(clientSock, clientAddr);
                return 0;
            }

            // close client socket
            close(clientSock);
        }
    }

    // parent ignore's SigQuit
    signal(SIGQUIT, SIG_IGN);
    // signal SigQuit to all children
    kill(0, SIGQUIT);

    // server shouldn't wait for client child processes
    // this is just for testing
    // while (waitpid(-1, NULL, 0) > 0);
    
    close(serverSock);

    return 0;
}
