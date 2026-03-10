#ifndef BUILTINS_H
#define BUILTINS_H

//dinh nghia kieu con tro ham
typedef void (*builtin_func)(char **args);

//dinh nghia con tro ham
typedef struct {
    char *name;
    builtin_func func;
}BuiltinCMD;

//khai bao bien toan cuc de cac file khac co the truy cap
//dung extern de bao la bien nay nam o file .c
extern BuiltinCMD builtins[];

//khai bao cac ham
void shell_exit(char **args);
void shell_echo(char **args);
void shell_cd(char **args);
void shell_pwd(char **args);
void shell_type(char **args);

int num_builtins();

#endif