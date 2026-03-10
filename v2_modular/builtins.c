#include"builtins.h"
#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include<unistd.h>

//dinh nghia thuc su mang buitin
BuiltinCMD builtins[] = {
    {"exit", shell_exit},
    {"echo", shell_echo},
    {"type", shell_type},
    {"cd"  , shell_cd  },
    {"pwd", shell_pwd }
};

int num_builtins(){
    return sizeof(builtins)/sizeof(BuiltinsCMD);
}

void shell_exit(char **arg){
    exit(0);
}

void shell_echo(char **args){
    int i;//args[0] is echo
    for(i = 1; args[i] != NULL; i++){
        printf("%s", args[i]);
        if(args[i+1] != NULL)   printf(" ");       
    }
    printf("\n");
}

void shell_pwd (char **args){
    char cwd[1000];
    if(getcwd(cwd, sizeof(cwd)) != NULL)    printf("%s\n", cwd);
    else perror("getcwd() error!\n");
}

void shell_type(char **args){
    if(args[1] == NULL){printf("Syntax error!\n");    return;}
    
    char *checkCMD = args[1];
    int i;
    for(i = 0; i < num_builtins(); i++){
        if(strcmp(checkCMD, builtins[i].name) == 0){
            printf("%s is a shell builtin!\n", checkCMD);
            return;
        }
    }

    char *path = getenv("PATH");
    if(!path){
        printf("%s: not found\n", checkCMD);
        return;
    }

    char *dupPath = strdup(path);
    char *smallPath = strtok(dupPath, ":");

    while(smallPath != NULL){
        char fullPath[1000];
        snprintf(fullPath, sizeof(fullPath), "%s/%s", smallPath, checkCMD);

        if(access(fullPath, X_OK) == 0){
            printf("%s is %s\n", checkCMD, fullPath);
            free(dupPath);
            return;
        }

        smallPath = strtok(NULL, ":");
    }

    free(dupPath);
    printf("%s: not found\n", checkCMD);
}

void shell_cd(char **args){
    if(args[1] == NULL){fprintf(stderr,"cd: missing argument!\n");    return;}

    char *direct = args[1];

    if(strcmp(args[1], "~") == 0){
        char *home = getenv("HOME");

        if(home == NULL){
            fprintf(stderr, "cd: HOME not set\n");
            return;
        }

        direct = home;
    }

    if(chdir(direct) != 0){
        printf("cd: %s: No such file or directory\n", args[1]);
    }
}   