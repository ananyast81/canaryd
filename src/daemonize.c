#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <stdint.h>

#include <syslog.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/resource.h>
#include <sys/stat.h>

#include "daemonize.h"


int daemonize()
{
    pid_t pid;

    umask(0);

    if((pid = fork()) < 0)
        fprintf(stderr, "1st fork failed");
    else if (pid > 0)
        exit(EXIT_SUCCESS);

    if(setsid() == -1)
    {
        fprintf(stderr, "New session failed");
        exit(EXIT_FAILURE);
    }

    if((pid = fork()) < 0)
        fprintf(stderr, "2nd fork failed");
    else if (pid > 0)
        exit(EXIT_SUCCESS);

    if(chdir("/") < 0)
    {
        fprintf(stderr, "Change dir failed");
        exit(EXIT_FAILURE);
    }

    while(true)
    {
        sleep(1);
    }
}