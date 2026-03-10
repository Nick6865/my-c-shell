#include"parser.h"
#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include <unistd.h>
void parse_input(char *input, char **args){ // parse argument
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