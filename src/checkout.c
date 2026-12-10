/* Exposes mkdtemp() and nftw() under -std=c11 */
#define _XOPEN_SOURCE 700

#include "checkout.h"
#include "canaryd_common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <fcntl.h>
#include <ftw.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>

#define SHA_LEN 40

/* A commit hash must be exactly 40 hex characters. This also guarantees
 * it can't carry path separators or option-like text into a command.
 */
int is_valid_sha(char *s)
{
    if (s == NULL || strlen(s) != SHA_LEN)
        return 0;
    for (int i=0; i<SHA_LEN; i++)
    {
        if(!isxdigit((unsigned char) s[i]))
            return 0;
    }
    return 1;
}

int run_argv(char *argv[])
{
    pid_t pid = fork();

    if (pid < 0)
    {   
        perror("fork");
        return EXT_ERR_FORK;
    }
    else if(pid == 0)
    {
        // Child process
        int devnull = open("dev/null", O_WRONLY);
        if(devnull == 0)
            _exit(EXT_ERR_OPEN_DEVNULL);
        
        dup2(devnull, STDOUT_FILENO);
        dup2(devnull, STDERR_FILENO);
        if (devnull != STDOUT_FILENO && devnull != STDERR_FILENO)
            close(devnull);
        execvp(argv[0], argv);
        _exit(127);                 // only reached if exec failed
    }

    int status;
    if (waitpid(pid, &status, 0) == -1)
        return EXT_ERR_WAITPID;

    if(WIFEXITED(status) && WEXITSTATUS(status) == 0)
        return EXT_SUCCESS;
    else
        return EXT_ERR_CHILD_EXIT;
}

/* nftw (walk a file tree) callback: delete each entry. FTW_DEPTH visits children first. */
static int remove_cb(const char *path, const struct stat *sb, int type, struct FTW *ftwbuf)
{
    (void)sb; (void)type; (void)ftwbuf;
    return remove(path);
}

void checkout_destroy(char *dir)
{
    if (dir == NULL || dir[0] == '\0')
        return;
    /* FTW_PHYS: don't follow symlinks, so a link can't make us delete
     * files outside the temp dir. */
    nftw(dir, remove_cb, 16, FTW_DEPTH | FTW_PHYS);
}

int checkout_create(char *repo_path, char *commit, char *dir_out, size_t dir_size)
{
    printf("Checkout create started ...\n");
    printf("Repo path: %s\nCommit: %s\n", repo_path, commit);
    
    if (repo_path == NULL)
        return EXT_NULL_REPO_PATH;
    if(dir_out == NULL)
        return EXT_NULL_DIR_OUT;
    if(!is_valid_sha(commit))
        return EXT_INVALID_SHA;

    char dir[] = "/tmp/canaryd-XXXXXX";
    if(strlen(dir) >= dir_size)     // check if length of dir path buf is >= input output dir path len
        return EXT_ERR_DIR_BUFF_TOO_SMALL;
    if(mkdtemp(dir) == NULL)
    {
        perror("checkout: mkdtemp fail");
        return EXT_ERR_MKDTEMP;
    }
    
    char tarpath[PATH_LENGTH];
    if (snprintf(tarpath, sizeof(tarpath), "%s.tar", dir) >= (int)sizeof(tarpath)) {
        checkout_destroy(dir);
        return EXT_ERR_TAR_BUFF_TOO_SMALL;
    }

    char *git_argv[] = {"git", "-C", (char *)repo_path, "archive", "--format=tar", "-o", tarpath, (char *)commit, NULL};
    char *tar_argv[] = {"tar", "-xf", tarpath, "-C", dir, NULL};

    int stat = run_argv(git_argv);
    int rc;
    if (stat == EXT_SUCCESS)
        rc = run_argv(tar_argv);
    else
        rc = stat;
    unlink(tarpath);

    if(rc != EXT_SUCCESS)
    {
        fprintf(stderr, "checkout: failed to extract %s from %s\n", commit, repo_path);
        checkout_destroy(dir);
        return EXT_ERR_CHECKOUT_COMMIT;
    }

    strcpy(dir_out, dir);
    return EXT_SUCCESS;
}