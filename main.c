#include <stdio.h>
#include <stdlib.h>
#include "lex_analyseur.h"
#include "syntax_sem.h"

int main(int argc, char *argv[]) {
    if(argc != 2) {
        printf("Usage: %s <input_file>\n", argv[0]);
        return 1;
    }

    fp = fopen(argv[1], "r");
    if(!fp) {
        perror("Error opening file");
        return 1;
    }

    read_char();
    next_token();

    P();

    if(tok != END_OF_FILE) {
        printf("Syntax error: unexpected token at the end\n");
        return 1;
    }

    printf("\nParsing completed successfully!\n");
    fclose(fp);
    return 0;
}
