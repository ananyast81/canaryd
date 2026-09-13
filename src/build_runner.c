#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "canaryd_common.h"

int run_build_cmd(char* repo_path, char* build_cmd)
{
    // FALLBACK - build_detect in case no build_cmd was passed
    int pipefd[2];
    if(pipe(pipefd) == -1)
    {
        perror("pipe");
        return EXT_ERR_PIPE;
    }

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
        printf("Child process = %d\n", getpid());
        
        if(chdir(repo_path) == -1)
        {
            perror("chdir");
            return(EXT_ERR_CHDIR);
        }
        execlp("sh", "sh", "-c", build_cmd, NULL);

        // Reached only if exec fails
        perror("execlp");
        return EXT_ERR_EXECLP;
    }
    else
    {
        // Parent process - waits for child to complete build op
        printf("Parent process = %d\n", getpid());

        char buf[128];


        int stat;
        waitpid(pid, &stat, 0);
        if(WIFEXITED(stat))
        {
            printf("Build exited with code: %d\n", WEXITSTATUS(stat));
        }
    }
    return EXT_SUCCESS  ;
}