#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#include <stdio.h>
#include <string>
#include <vector>
#include <algorithm>
#include <string.h>

#define ARRAY_LENGTH(x) (sizeof(x)/sizeof(*x))

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: ./program infile [outfile]\n");
        return 1;
    }

    int pipes[2][2];
    pipe(pipes[0]);
    pipe(pipes[1]);

    int sort_pid = fork();
    if (sort_pid == 0) {
        int infile_fd;
        if ((infile_fd = open(argv[1], O_RDONLY)) == -1) {
            perror("open");
            return 1;
        }

        dup2(infile_fd, STDIN_FILENO);
        dup2(pipes[0][1], STDOUT_FILENO);

        close(pipes[0][0]);
        close(pipes[0][1]);
        close(pipes[1][0]);
        close(pipes[1][1]);
        close(infile_fd);

        execlp("sort", "sort", NULL);

        return 0;
    }

    int nl_pid = fork();
    if (nl_pid == 0) {
        dup2(pipes[0][0], STDIN_FILENO);
        dup2(pipes[1][1], STDOUT_FILENO);

        close(pipes[0][0]);
        close(pipes[0][1]);
        close(pipes[1][0]);
        close(pipes[1][1]);

        std::string content;
        char buffer[1 << 8];
        while (fgets(buffer, sizeof(buffer), stdin)) {
            content.append(buffer);
        }

        std::vector<std::string> lines;
        char* tok = strtok(content.data(), "\n");
        while (tok != NULL) {
            lines.push_back(tok);
            tok = strtok(NULL, "\n");
        }

        std::sort(lines.begin(), lines.end(), [](std::string& a, std::string& b) {
            return a < b;
        });

        for (int i = 0; i < lines.size(); i++) {
            printf("%d. %s\n", i + 1, lines[i].c_str());
        }

        // execlp("nl", "nl", "-s", ". ", NULL);

        return 0;
    }

    int tr_pid = fork();
    if (tr_pid == 0) {
        if (argc >= 3) {
            int outfile_fd = open(argv[2], O_WRONLY | O_CREAT, 0777);
            dup2(outfile_fd, STDOUT_FILENO);
            close(outfile_fd);
        }
        dup2(pipes[1][0], STDIN_FILENO);

        close(pipes[0][0]);
        close(pipes[0][1]);
        close(pipes[1][0]);
        close(pipes[1][1]);

        execlp("tr", "tr", "a-z", "A-Z", NULL);

        return 0;
    }

    for (int i = 0; i < ARRAY_LENGTH(pipes); i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    waitpid(sort_pid, NULL, 0);
    waitpid(nl_pid, NULL, 0);

    return 0;
}
