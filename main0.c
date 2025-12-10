#include "lexer.h"
#include <stdio.h>
#include <stdlib.h>

int main() {
    // Lire le fichier input.txt
    FILE *f = fopen("input.txt","r");
    if(!f){ perror("input.txt"); return 1; }
    fseek(f,0,SEEK_END);
    long len = ftell(f);
    fseek(f,0,SEEK_SET);
    char *src = malloc(len+1);
    fread(src,1,len,f);
    src[len]='\0';
    fclose(f);

    // Initialiser le lexer
    initScanner(src);

    char lex[128];
    int tok;
    while((tok = getNextToken(lex,128)) != TOK_EOF){
        printf("Token: %-10s Lexeme: %s\n", token_name(tok), lex);
    }

    printf("Token: %-10s Lexeme: %s\n", token_name(tok), lex);

    free(src);
    return 0;
}
