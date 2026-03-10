#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <readline/readline.h>
#include <readline/history.h>

#include "autocomplete.h"
#include "parser.h"
#include "executor.h"
#include "builtins.h"

int main() {
    printf("welcome to my shell!\n");
    setup_autocomplete();

    char *input;
    char *args[100];

    while (1) {
        input = readline("$ ");

        if (input == NULL) {
            printf("\n");
            break;
        }

        if (strlen(input) == 0) {
            free(input);
            continue;
        }
        add_history(input);

        // --- calling modules to work ---

        // parse the input
        parse_input(input, args);

        // execute it
        if (args[0] != NULL) {
            execute_cmd(args);
        }

        //cleanup because of parser
        int i;
        for (i = 0; args[i] != NULL; i++) {
            free(args[i]);
        }
        
        //free because of readline
        free(input); 
    }

    return 0;
}