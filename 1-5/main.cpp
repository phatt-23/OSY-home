#include <iostream>
#include <string>
#include <vector>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <string.h>
#include <sys/wait.h>
#include <algorithm>
#include <format>

size_t digit_count(size_t number, int base = 10) {
    int i = 0;
    while (number > 0) {
        number /= base;
        i++;
    }
    return i;
}


std::vector<std::string> 
string_split(std::string& s, std::string const& delim) {
    std::vector<std::string> v;
    char *token = strtok(s.data(), delim.c_str());
    while (token != NULL) {
        v.push_back(token);
        token = strtok(NULL, delim.c_str());
    }
    return v;
}

#define ARRAY_SIZE(x) (sizeof(x)/sizeof(*x))

int main (int argc, char **argv) {
    std::ios::sync_with_stdio(false);

    if (argc != 2) {
        fprintf(stderr, "Usage: ./program [file]\n");
        return 1;
    }

    // parent open file, but don't use
    int fd = open(argv[1], O_RDONLY);

    pid_t pids[3] = {0};
    int pipes[2][2] = {0};

    // open pipes
    for (int i = 0; i < ARRAY_SIZE(pipes); i++) {
        pipe(pipes[i]);
    }

    // reading in the file as if it was STDIN
    pids[0] = fork();
    if (pids[0] == 0) {
        close(pipes[0][0]);
        // close(pipes[0][1]); 
        close(pipes[1][0]);
        close(pipes[1][1]);

        dup2(fd, 0);  // dup the file's fd into this process's STDIN

        std::string content;

        char buffer[1024];
        ssize_t bytes;
        while ((bytes = read(fd, buffer, sizeof(buffer))) > 0) {
            content.append(buffer, bytes);
        }

        fflush(stdin);
        fflush(stdout);

        std::vector<std::string> names = string_split(content, "\n");
        // printf("name count: %zu\n", names.size());
        
        std::sort(names.begin(), names.end(), [&](auto& a, auto& b){ 
            std::string aCopy = a;
            std::string bCopy = b;
            if ('a' <= aCopy[0] && aCopy[0] <= 'z') {
                aCopy[0] += 'A' - 'a';
            }
            if ('a' <= bCopy[0] && bCopy[0] <= 'z') {
                bCopy[0] += 'A' - 'a';
            }
            return aCopy < bCopy; 
        });

        // for (auto& name : names) {
        //     std::cout << name << std::endl;
        // }

        dup2(pipes[0][1], 1); // dup the pipe into this process's STDOUT

        for (auto& name : names) {
            printf("%s\n", name.c_str());
        }

        close(pipes[0][1]);
        close(fd);

        // by not exiting right away, 
        // this process won't disrupt 
        // the process reading from the pipe
        // _exit(0);
    }

    // numbers the lines
    pids[1] = fork();
    if (pids[1] == 0) {
        // close(pipes[0][0]);
        close(pipes[0][1]);
        close(pipes[1][0]);
        // close(pipes[1][1]);
    
        dup2(pipes[0][0], 0);  // dup the read-end to STDIN
        
        std::string content;
        char line[1 << 10];
        while (fgets(line, sizeof(line), stdin)) {
            content.append(line);
        }

        std::vector<std::string> lines = string_split(content, "\n");
        // printf("line count: %zu\n", lines.size());

        char format[1 << 8] = {0};
        sprintf(format, "%%%zuzu. %%s\n", digit_count(lines.size()));

        dup2(pipes[1][1], 1);
        for (size_t i = 0; i < lines.size(); i++) {
            printf(format, i, lines[i].c_str());
        }

        close(pipes[0][0]);
        close(pipes[1][1]);
        // _exit(0);
    }

    pids[2] = fork();
    if (pids[2] == 0) {
        close(pipes[0][0]);
        close(pipes[0][1]);
        // close(pipes[1][0]);
        close(pipes[1][1]);

        dup2(pipes[1][0], 0);

        std::string content;
        char buffer[1 << 10];
        while (fgets(buffer, sizeof(buffer), stdin)) {
            content.append(buffer);
        }

        std::vector<std::string> lines = string_split(content, "\n");
        for (auto line : lines) {
            for (int i = 0; i < line.size(); i++) {
                if ('a' <= line[i] && line[i] <= 'z') {
                    line[i] = line[i] + ('A' - 'a');
                }
            }
            printf("%s\n", line.c_str());
        }

        close(pipes[1][0]);
        _exit(0);
    }

    // catch the processes, and end them here.
    for (int i = 0; i < ARRAY_SIZE(pids); i++) {
        if (pids[i] == 0) 
            return 0;
    }

    // parent stuff
    close(pipes[0][0]);
    close(pipes[0][1]);
    close(pipes[1][0]);
    close(pipes[1][1]);

    for (int i = 0; i < ARRAY_SIZE(pids); i++) {
        waitpid(pids[i], NULL, 0);
    }

    return 0;
}
