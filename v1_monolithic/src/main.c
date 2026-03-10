#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <dirent.h>

typedef void (*builtin_func)(char **args);

void shell_exit(char **args);
void shell_echo(char **args);
void shell_type(char **args);
void shell_pwd(char **args);
void shell_cd(char **args);

typedef struct {
  char *name;
  builtin_func func;
}BuiltinCMD;

BuiltinCMD builtins[] = {
  {"exit", shell_exit},
  {"echo", shell_echo},
  {"type", shell_type},
  {"pwd",  shell_pwd} ,
  {"cd",   shell_cd} 
};

//COUNT_CMD
int num_builtins() {
  return sizeof(builtins) / sizeof(BuiltinCMD);
}

static char **matches = NULL;
static int match_count = 0;

void clear_matches(void) {
  if (matches) {
    int i;
    for (i = 0; i < match_count; i++) free(matches[i]);
    free(matches);
    matches = NULL;
    match_count = 0;
  }
}

void add_match(const char *name) {
  int i;
  for (i = 0; i < match_count; i++) {
    if (strcmp(matches[i], name) == 0) return;
  }
  matches = realloc(matches, sizeof(char *) * (match_count + 1));
  matches[match_count++] = strdup(name);
}


void collect_matches(const char *text) {
  clear_matches();
  int len = strlen(text);

  int i;
  for (i = 0; i < num_builtins(); i++) {
    if (strncmp(builtins[i].name, text, len) == 0) {
      add_match(builtins[i].name);
    }
  }

  char *pathEnv = getenv("PATH");
  if (pathEnv) {
    char *pathCopy = strdup(pathEnv);
    char *dirStr = strtok(pathCopy, ":");
    
    while (dirStr != NULL) {
      DIR *d = opendir(dirStr);
      if (d) {
        struct dirent *entry;
        while ((entry = readdir(d)) != NULL) {
          if (strncmp(entry->d_name, text, len) == 0) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
            
            char fullPath[1024];
            snprintf(fullPath, sizeof(fullPath), "%s/%s", dirStr, entry->d_name);
            if (access(fullPath, X_OK) == 0) {
              add_match(entry->d_name);
            }
          }
        }
        closedir(d);
      }
      dirStr = strtok(NULL, ":");
    }
    free(pathCopy);
  }
}

char *command_generator(const char *text, int state) {
  static int list_index;
  
  if (state == 0) {
    list_index = 0;
    collect_matches(text);
  }


  if (list_index < match_count) {
    return strdup(matches[list_index++]);
  }

  return NULL;
}

char **command_completion(const char *text, int start, int end) {
  rl_attempted_completion_over = 1;

  if (start == 0) {
    return rl_completion_matches(text, command_generator);
  }

  return NULL;
}

/*char *theGenerator(const char *txt, int state){
  static int listIdx, len;
  static char *pathEnv;
  static char *currentPath;
  static DIR *dir;

  char *name;

  if(!state){
    listIdx = 0;
    len     = strlen(txt);

    char *env = getenv("PATH");

    if(pathEnv) free(pathEnv);
    pathEnv = env ? strdup(env) : NULL;
    currentPath = pathEnv;
    dir = NULL;
  }

  while((name = builtinCMDs[listIdx++])){
    if(strncmp(name, txt, len) == 0){
      return strdup(name);
    }
  }

  if(!pathEnv)  return NULL;

  while(1){
    if(!dir){
      if(!currentPath || *currentPath == '\0')  break;

      char *end = strchr(currentPath, ':');
      char dirName[1000] = {0};

      if(end){
        strncpy(dirName, currentPath, end - currentPath);
        currentPath = end + 1;
      }else{
        strcpy(dirName, currentPath);
        currentPath = NULL;
      }
      dir = opendir(dirName);
    }

    if(dir){
      struct dirent *entry;
      while ((entry = readdir(dir)) != NULL) {
        if (strncmp(entry->d_name, txt, len) == 0) {
          if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;     
          return strdup(entry->d_name);
        }
      }
      closedir(dir);
      dir = NULL;
    }
  }
  return NULL;
}

char **theHook(const char *txt, int start, int end){
  rl_attempted_completion_over = 1;
  //printf("\x07");
  fprintf(stderr, "\x07");

  if(start == 0){//typing the first word
    return rl_completion_matches(txt, theGenerator);
  }

  return NULL;
}

int compareStrings(const void *a, const void *b){
  return strcmp(*(const char **)a, *(const char **)b);
}

void customDisplay(char **matches, int numMatches, int maxLen){
  qsort(matches + 1 , numMatches , sizeof(char*) , compareStrings);

  //printf("\n");
  int i;
  for(i = 1; i <= numMatches; i++){
    printf("%s  ", matches[i]);
  }
  printf("\n");

  rl_on_new_line();
  rl_forced_update_display();
}
*/



//INITIATE
//exit
void shell_exit(char **args){
  exit(0);
}

//echo
void shell_echo(char **args){
  int i;
  //arg[1] is echo
  for(i = 1; args[i] != NULL ; i++){
    printf("%s", args[i]);
    if(args[i+1] != NULL) printf(" ");
  }
  printf("\n");
}

//pwd
void shell_pwd(char **args){
  char cwd[1000];
  if(getcwd(cwd, sizeof(cwd)) != NULL)  printf("%s\n", cwd);
  else perror("getcwd() error");
}

//type
void shell_type(char **args){
  if(args[1] == NULL)  return;
  char *checkCMD = args[1];

  int i;
  for(i = 0; i < num_builtins(); i++){
    if (strcmp(checkCMD, builtins[i].name) == 0) {
      printf("%s is a shell builtin\n", checkCMD);
      return;
    }
  }

  char *path = getenv("PATH");
  if (!path) {
      printf("%s: not found\n", checkCMD);
      return;
  }
  char *dupPath = strdup(path);
  char *smallPath = strtok(dupPath, ":");

  while (smallPath != NULL){
    char fullPath[1000];
    snprintf(fullPath, sizeof(fullPath), "%s/%s", smallPath, checkCMD);

    if(access(fullPath, X_OK) == 0){
      printf("%s is %s\n", checkCMD, fullPath);
      free(dupPath);
      return;
    }
    smallPath = strtok(NULL , ":");
  }

  free(dupPath);
  printf("%s: not found\n", checkCMD);
}

//cd
void shell_cd(char **args){
  if (args[1] == NULL) {
    fprintf(stderr, "cd: missing argument\n");
    return; 
  }

  char *direct = args[1];

  if (strcmp(args[1], "~") == 0){
    char *homeSweetHome = getenv("HOME");

    if (homeSweetHome == NULL) {
      fprintf(stderr, "cd: HOME not set\n");
      return;
    }

    direct = homeSweetHome;
  }

  if (chdir(direct) != 0) {
    printf("cd: %s: No such file or directory\n", args[1]);
  }
}

//run a program
void launch_external(char **args) {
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

void execute_cmd(char **args); //forward declare

void run_pipe(char **cmd1, char **cmd2){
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

void parseArgs(char *input, char **args){ // parse argument
  int argCount = 0;
  char quoteChar = 0;

  char *currentToken = malloc(strlen(input) +1);
  int tokenIndex     = 0;

  int i;
  for(i = 0; input[i] != '\0'; i++){
    char c = input[i];

    //BACKSLASH OUTSIDE QUOTES
    if (c == '\\' && quoteChar == 0) {
      i++; 
      if (input[i] != '\0') {
        currentToken[tokenIndex++] = input[i];
      }
    }
    //BACKSLASH INSIDE DOUBLE QUOTES
    else if(c == '\\' && quoteChar == '\"'){
      char nextChar = input[i+1];
      if (nextChar == '\\' || nextChar == '\"') {
        currentToken[tokenIndex++] = nextChar;
        i++;
      }else{
        currentToken[tokenIndex++] = c;
      }
    }
    //QUOTES ON
    else if(quoteChar == 0 && (c == '\'' || c == '\"')){//on
      quoteChar = c;
    }
    //QUOTES OFF
    else if(quoteChar == c){//off
      quoteChar = 0;
    }
    //CUT SPACES
    else if(c == ' ' && quoteChar == 0){//if not in quotes and meets space 
        if(tokenIndex > 0){
          currentToken[tokenIndex] = '\0';
          args[argCount++] = strdup(currentToken);
          tokenIndex = 0;
        }
    }
    //NORMAL CHARACTERS
    else{
      currentToken[tokenIndex++] = c;
    }
  }

  if(tokenIndex > 0){
    currentToken[tokenIndex] = '\0';
    args[argCount++] = strdup(currentToken);
  }

  args[argCount] = NULL;
  free(currentToken);
}


//sortCMD
void execute_cmd(char **args) {
  if (args[0] == NULL) return;

  int i;
  int pipe_idx = -1;

  // --- 1. PIPE ---
  for(i = 0; args[i] != NULL; i++){
    if(strcmp(args[i] , "|") == 0){
      pipe_idx = i;
      break; // tuf ngay
    }
  }

  // found pipe
  if(pipe_idx != -1){
    if(args[pipe_idx + 1] == NULL){
      printf("Syntax Error: No command after pipe!\n");
      return;
    }
    
    free(args[pipe_idx]); 
    args[pipe_idx] = NULL; // block the tail

    char **leftArgs = args;
    char **rightArgs= &args[pipe_idx + 1];

    run_pipe(leftArgs, rightArgs);
    return;
  }


  // --- 2. REDIRECTION ---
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

  // --- 3. EXECUTE ---
  int found_builtin = 0;
  int j;
  for (j = 0; j < num_builtins(); j++) {
    if (strcmp(args[0], builtins[j].name) == 0) {
        builtins[j].func(args);
        found_builtin = 1;
        break;
    }
  }
  if (!found_builtin) {
    launch_external(args);
  }

  // --- 4. RESTORE ---
  if(redirectIdx != -1){
    dup2(savedFD, targetFD);
    close(savedFD);
  }
}

int main(int argc, char *argv[]) {
  setbuf(stdout, NULL);

  rl_variable_bind("bell-style", "audible");
  rl_variable_bind("show-all-if-ambiguous", "off");
  //rl_variable_bind("mark-directories", "on");

  rl_attempted_completion_function = command_completion;
  //rl_completion_display_matches_hook = customDisplay;

  char *input;

  while ((input = readline("$ ")) != NULL) {
    if(strlen(input) > 0){
      add_history(input);
      
      char *args[100];
      int i;
      for (i = 0; i < 100; i++) args[i] = NULL;

      parseArgs(input, args);
      execute_cmd(args);

      for (i = 0; i < 100; i++) {
        if (args[i] != NULL) free(args[i]);
      }
    }
    free(input);
  }
  return 0;
}