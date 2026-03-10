#include "autocomplete.h"
#include "builtins.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <unistd.h>

static char **matches = NULL;
static int match_count = 0;

static void clear_matches(void) {
    if (matches) {
        int i;
        for (i = 0; i < match_count; i++) free(matches[i]);
        free(matches);
        matches = NULL;
        match_count = 0;
    }
}

static void add_match(const char *name) {
    int i;
    for (i = 0; i < match_count; i++) {
        if (strcmp(matches[i], name) == 0) return;
    }
    matches = realloc(matches, sizeof(char *) * (match_count + 1));
    matches[match_count++] = strdup(name);
}


static void collect_matches(const char *text) {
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

char *command_generator(const char *text, int state){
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

char **command_completion(const char *text, int start, int end){
    rl_attempted_completion_over = 1;

    if (start == 0) {
        return rl_completion_matches(text, command_generator);
    }

    return NULL;
}

void setup_autocomplete(){
    rl_attempted_completion_function = command_completion;
}