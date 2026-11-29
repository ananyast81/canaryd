#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <time.h>

#include "canaryd_common.h"

int run_build_cmd(char* repo_path, char* build_cmd, canaryd_build_response_t *resp)
{
    // FALLBACK - build_detect in case no build_cmd was passed
    int pipefd[2];
    if(pipe(pipefd) == -1)
    {
        perror("pipe");
        return EXT_ERR_PIPE;
    }

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    pid_t pid;
    pid = fork();

    if(pid < 0)
    {
        perror("fork");
        return EXT_ERR_FORK;
    }
    else if(pid == 0)
    {
        // Child process - exec

        // Close unused read end
        if(close(pipefd[0]) == -1)
            perror("[child] close pipe read end");

        // pipefd and STDOUT/ERR refer to the same fd
        dup2(pipefd[1], STDOUT_FILENO);
        dup2(pipefd[1], STDERR_FILENO);

        // Close pipefd[1] since fd=1 and fd=2 now point to write end of pipe
        if(close(pipefd[1]) == -1)
            perror("[child] close pipe write end");
        
        if(chdir(repo_path) == -1)
        {
            perror("chdir");
            _exit(EXT_ERR_CHDIR);
        }
        execlp("sh", "sh", "-c", build_cmd, NULL);

        // Reached only if exec fails
        perror("execlp");
        _exit(EXT_ERR_EXECLP);
    }
    else
    {
        // Parent process - waits for child to complete build op

        if(close(pipefd[1]) == -1)
            perror("[parent] close pipe write end");

        char buf[1024];
        ssize_t bytes_read;
        size_t total_bytes = 0; 
        int log_file_fd = open("clogs.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);

        while((bytes_read = read(pipefd[0], buf, sizeof(buf)-1)) > 0)
        {
            buf[bytes_read] = '\0';
            write(log_file_fd, buf, bytes_read);
            total_bytes += bytes_read;
            printf("Log file write complete\n");
            printf("Output (received from pipe): \n%s\n", buf);
        }

        close(pipefd[0]);
        close(log_file_fd);

        int stat;
        waitpid(pid, &stat, 0);
        if(WIFEXITED(stat))
        {
            resp->exit_code = WEXITSTATUS(stat);
            printf("Build exited with code: %d\n", WEXITSTATUS(stat));
        }
        else
        {
            resp->exit_code = -1;
        }

        clock_gettime(CLOCK_MONOTONIC, &end);

        resp->output_len = total_bytes;
        resp->build_duration_ms = (end.tv_sec - start.tv_sec) * 1000 + (end.tv_nsec - start.tv_nsec) / 1000000;

    }
    return EXT_SUCCESS;
}