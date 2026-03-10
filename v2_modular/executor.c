#include "executor.h"
#include "builtins.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

void execute_cmd(char **args);

static void launch_external(char **args) {
  pid_t pid = fork();
  if (pid == 0) {
    // Child process
    execvp(args[0], args);
    printf("%s: command not found\n", args[0]);
    exit(1);
  } else if (pid > 0) {
    wait(NULL);
  } else {
    perror("fork failed");
  }
}

static void run_pipe(char **cmd1, char **cmd2){
  int fd[2];
  if(pipe(fd) == -1){
    perror("pipe failed");
    return;
  }

  //child n1
  pid_t pid1 = fork();
  if(pid1 == 0){
    close(fd[0]);
    dup2(fd[1], STDOUT_FILENO);
    close(fd[1]);

    execute_cmd(cmd1);

    exit(EXIT_SUCCESS);
  }
  //child n2
  pid_t pid2 = fork();
  if(pid2 == 0){
    close(fd[1]);
    dup2(fd[0], STDIN_FILENO);
    close(fd[0]);

    execute_cmd(cmd2);
    exit(EXIT_SUCCESS);
  }

  //dad
  close(fd[0]);
  close(fd[1]);
  waitpid(pid1, NULL, 0);
  waitpid(pid2, NULL, 0);
}

void execute_cmd(char **args){
    if(args[0] == NULL) return;

    //pipe handling
    int i;
    int pipe_idx = -1;

    for(i = 0; args[i] != NULL; i++){
        if(strcmp(args[i] , "|" ) == 0){
            pipe_idx = i;
            break;
        }
    }

    if(pipe_idx != -1){
        if(args[pipe_idx +1] == NULL){
            printf("Syntax Error: No command after pipe!\n");
            return;
        }

        free(args[pipe_idx]);
        args[pipe_idx] = NULL;

        char **leftArgs = args;
        char **rightArgs= &args[pipe_idx +1];
        
        run_pipe(leftArgs, rightArgs);
        return;
    }

    //redirection
    int redirectIdx = -1;
    int targetFD    =  1;
    int openFlags   = O_WRONLY | O_CREAT | O_TRUNC;

    for(i = 0; args[i] != NULL; i++){
        if(strcmp(args[i] , ">") == 0 || strcmp(args[i] , "1>") == 0){
        redirectIdx = i; targetFD = 1; openFlags = O_WRONLY | O_CREAT | O_TRUNC; break;  
        }else if(strcmp(args[i], "2>") == 0){
            redirectIdx = i; targetFD = 2; openFlags = O_WRONLY | O_CREAT | O_TRUNC; break;
        }else if(strcmp(args[i], ">>") == 0 || strcmp(args[i], "1>>") == 0){
            redirectIdx = i; targetFD = 1; openFlags = O_WRONLY | O_CREAT | O_APPEND; break;
        }else if(strcmp(args[i], "2>>") == 0){
            redirectIdx = i; targetFD = 2; openFlags = O_WRONLY | O_CREAT | O_APPEND; break;
        }
    }

    int savedFD = -1;
    int fileFD  = -1;

    if(redirectIdx != -1){
        if(args[redirectIdx + 1] == NULL){
            printf("Syntax error: Expected file name after redirection\n");
            return;
    }
        char *path = args[redirectIdx + 1];

        fileFD = open(path, openFlags, 0644);
        if(fileFD < 0){
         perror("open");
        return;
    }

        savedFD = dup(targetFD);
        dup2(fileFD, targetFD);
        close(fileFD);

        free(args[redirectIdx]);
        free(args[redirectIdx + 1]);
    
        args[redirectIdx] = NULL; 
        args[redirectIdx + 1] = NULL;
    }

    //check builtins
    int found_builtin = 0;
    int j;
    for (j = 0; j < num_builtins(); j++) {
        if (strcmp(args[0], builtins[j].name) == 0) {
            builtins[j].func(args);
            found_builtin = 1;
            break;
        }
    }
    if(!found_builtin){
        launch_external(args);
    }


    //redirection cleanup
    if(redirectIdx != -1) {
        dup2(savedFD, targetFD); //restore
        close(savedFD);          //remove the clone
    }
}