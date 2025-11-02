#include <stdlib.h>
#include <unistd.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <unordered_map>
#include <sys/wait.h>
#include <string.h>
#include <poll.h>

int get_random_count() {
    return (getpid() % 10) + 10;
}

bool is_pipe_closed(int fd) {
    struct pollfd pfd = { .fd = fd, .events = POLLOUT };
    if (poll(&pfd, 1, 1) < 0)
        return false;
    return pfd.revents & POLLERR;
}

std::vector<std::string> 
split_string(const std::string& str, const std::string& delim) {
    std::vector<std::string> words;

    const char* delimiters = delim.c_str();
    char* sentence = new char[str.size()];
    strcpy(sentence, str.data());

    char* token = strtok(sentence, delimiters);
    while (token != NULL) {
        std::string word(token);
        words.push_back(word);
        token = strtok(NULL, delim.c_str());
    }
    return words;
}

// closes the reading end of a pipe
void pipe_close_r(int pipe[2]) {
    close(pipe[0]);
}

// closes the writing end of a pipe
void pipe_close_w(int pipe[2]) {
    close(pipe[1]);
}

// get reading end of a pipe
int pipe_get_r(int pipe[2]) {
    return pipe[0];
}

// get writing end of a pipe
int pipe_get_w(int pipe[2]) {
    return pipe[1];
}

// pipe_fds - array of pipe's read and write file descriptors as tuples
// if you want to keep only one end, put in -1 to the other
void pipes_close_unneeded(int pipes[][2], int pipe_count, int keep_r, int keep_w) {
    for (int i = 0; i < pipe_count; i++) {
        if (i != keep_r) 
            pipe_close_r(pipes[i]);
        if (i != keep_w) 
            pipe_close_w(pipes[i]);
    }
}

int main(int argc, char** argv) {
    if(argc != 2) { fprintf(stderr, "usage: ./program [jmena.txt]\n"); return 1; }
    
    std::vector<std::string> names;
    {
        std::ifstream file(argv[1], std::ios::binary); std::string line;
        while (std::getline(file, line) && !line.empty()) { names.push_back(line); }
        file.close();
    }

    // process ids
    pid_t pid[3] = {0};

    // first open all pipes 
    int pipe_count = 3;
    int pipes[pipe_count][2];

    pipe(pipes[0]);  // comm between pid[0] and pid[1]
    pipe(pipes[1]);  // comm between pid[1] and pid[2]
    pipe(pipes[2]);  // comm between pid[2] and parent

    pid[0] = fork();
    if (pid[0] == 0) {   // child 0 work
        pipes_close_unneeded(pipes, pipe_count, -1, 0); // comm with pid[1] as sender

        int count = get_random_count();

        for (int i = 0; i < count; i++) {
            int idx = rand() % names.size();

            dprintf(pipe_get_w(pipes[0]), "%s", names[idx].c_str());

            usleep(100 * 1000);
        }

        pipe_close_w(pipes[0]);
        exit(0);
    }
    
    pid[1] = fork();
    if (pid[1] == 0) {  // child 1 work
        // comm with pid[1] as receiver
        // comm with pid[2] as sender
        pipes_close_unneeded(pipes, pipe_count, 0, 1);
        
        int i = 0;
        char buffer[1024] = {0};
        int res;

        while (read(pipe_get_r(pipes[0]), buffer, sizeof(buffer)) > 0) {
            dprintf(pipe_get_w(pipes[1]), "%d: %s", i++, buffer);

            memset(buffer, 0, strlen(buffer));
        }

        pipe_close_r(pipes[0]);
        pipe_close_w(pipes[1]);
        exit(0);
    }

    pid[2] = fork();
    if (pid[2] == 0) { // child 2 work
        // comm with pid[1] as receiver 
        // comm with parent as sender
        pipes_close_unneeded(pipes, pipe_count, 1, 2); 

        char buffer[1024];

        while (read(pipe_get_r(pipes[1]), buffer, sizeof(buffer)) > 0) {
            auto words = split_string(buffer, " ");

            dprintf(pipe_get_w(pipes[2]), "%s (%zu)", buffer, words[1].size());  // send to parent

            memset(buffer, 0, strlen(buffer));
        }

        pipe_close_r(pipes[1]);
        pipe_close_w(pipes[2]);
        exit(0);
    }

    // parent has to close the file descriptors
    // otherwise the 'read' and 'fgets'... calls will block
    // only after the file descriptors are closed the do they 
    // receive EOF and resume execution
    pipes_close_unneeded(pipes, pipe_count, 2, -1);

    char buffer[1024] = {0};
    while (read(pipe_get_r(pipes[2]), buffer, sizeof(buffer)) > 0) {

        auto words = split_string(buffer, " ");
        for (int n = 0; n < names.size(); n++) {
            if (words[1] == names[n]) {
                printf("%s - %d\n", buffer, n);
            }
        }

        memset(buffer, 0, strlen(buffer));
    }

    pipe_close_r(pipes[2]);

    for (int i = 0; i < sizeof(pid)/sizeof(*pid); i++) {
        waitpid(pid[i], NULL, 0);  // wait for child processes
    }

    return 0;
}
    
