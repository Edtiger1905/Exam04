#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>

int picoshell(char **cmds[])
{
    int     i = 0, in = 0, fd[2], ret = 0;
    pid_t   pid;

    while (cmds[i])
    {
        if (cmds[i + 1] && pipe(fd) < 0)
        {
            ret = 1;
            break ;
        }
        if ((pid = fork()) < 0)
        {
            if (cmds[i + 1])
            {
                close(fd[0]);
                close(fd[1]);
            }
            ret = 1;
            break ;
        }
        if (pid == 0)
        {
            if (in)
            {    
                dup2(in, 0); 
                close(in);
            }
            if (cmds[i + 1])
            {    
                dup2(fd[1], 1);
                close(fd[0]);
                close(fd[1]);
            }
            execvp(cmds[i][0], cmds[i]);
            exit(1);
        }
        if (in)
            close(in);
        if (cmds[i + 1])
        {    
            close(fd[1]);
            in = fd[0];
        }
        else
            in = 0;
        i++;
    }
    while (wait(NULL) > 0)
        ;
    return ret;
}