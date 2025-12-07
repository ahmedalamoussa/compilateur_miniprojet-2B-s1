#ifndef LEXER_H
#define LEXER_H

#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define MAX_ID 1000
#define MAX_LEN 50

// ==================== Token Type ====================
enum TokenType {
    PROGRAM, VAR, INTEGER, CHAR, BEGIN_, END_,
    IF, THEN, ELSE, WHILE, DO,
    READ, READLN, WRITE, WRITELN,
    ID, NUMBER,
    EQ, NEQ, LT, LE, GT, GE,
    PLUS, MINUS, CONCAT,
    MULT, DIV_, MOD, AND,
    ASSIGN, SEMI, COMMA, COLON, DOT,
    LPAREN, RPAREN,
    END_OF_FILE, ERROR
};

// ==================== Table des identificateurs ====================
char ident_table[MAX_ID][MAX_LEN];
int id_count = 0;

int add_identifier(const char *name) {
    strcpy(ident_table[id_count], name);
    return id_count++;
}

// ==================== Table des mots-clés ====================
typedef struct {
    const char *lexeme;
    int token;
} Keyword;

Keyword keywords[] = {
    {"program", PROGRAM}, {"var", VAR},
    {"integer", INTEGER}, {"char", CHAR},
    {"begin", BEGIN_}, {"end", END_},
    {"if", IF}, {"then", THEN}, {"else", ELSE},
    {"while", WHILE}, {"do", DO},
    {"read", READ}, {"readln", READLN},
    {"write", WRITE}, {"writeln", WRITELN},
    {NULL, 0}
};

int find_keyword(const char *str) {
    for (int i = 0; keywords[i].lexeme != NULL; ++i)
        if (strcmp(str, keywords[i].lexeme) == 0)
            return keywords[i].token;
    return -1;
}

// ==================== Scanner ====================
FILE *fp;
char c; // caractère courant
char token_value[MAX_LEN]; // valeur du token courant

void read_char() {
    c = fgetc(fp);
}

void skip_blanks() {
    while (isspace(c)) read_char();
}

void skip_comment() {
    read_char(); // skip '*'
    while (1) {
        if (c == EOF) return;
        if (c == '*') {
            read_char();
            if (c == ')') {
                read_char();
                return;
            }
        } else {
            read_char();
        }
    }
}

int get_token() {
    skip_blanks();

    // commentaires
    if (c == '(') {
        char next = fgetc(fp);
        if (next == '*') {
            c = fgetc(fp);
            skip_comment();
            return get_token();
        }
        ungetc(next, fp);
    }

    // identificateur / mot-clé
    if (isalpha(c)) {
        int i = 0;
        while (isalnum(c)) {
            if (i < MAX_LEN - 1) token_value[i++] = c;
            read_char();
        }
        token_value[i] = '\0';

        int kw = find_keyword(token_value);
        if (kw != -1) return kw;

        add_identifier(token_value);
        return ID;
    }

    // nombre
    if (isdigit(c)) {
        int i=0;
        while (isdigit(c)) {
            if(i<MAX_LEN-1) token_value[i++]=c;
            read_char();
        }
        token_value[i]='\0';
        return NUMBER;
    }

    // opérateurs multi-caractères
    if (c == ':' ) {
        read_char();
        if (c == '=') { read_char(); return ASSIGN; }
        return COLON;
    }
    if (c == '<') {
        read_char();
        if (c == '=') { read_char(); return LE; }
        if (c == '>') { read_char(); return NEQ; }
        return LT;
    }
    if (c == '>') {
        read_char();
        if (c == '=') { read_char(); return GE; }
        return GT;
    }
    if (c == '&') {
        read_char();
        if (c == '&') { read_char(); return AND; }
        return ERROR;
    }
    if (c == '|') {
        read_char();
        if (c == '|') { read_char(); return CONCAT; }
        return ERROR;
    }

    // opérateurs simples et délimiteurs
    switch(c) {
        case '+': read_char(); return PLUS;
        case '-': read_char(); return MINUS;
        case '*': read_char(); return MULT;
        case '/': read_char(); return DIV_;
        case '%': read_char(); return MOD;
        case '=': read_char(); return EQ;
        case ';': read_char(); return SEMI;
        case ',': read_char(); return COMMA;
        case '.': read_char(); return DOT;
        case '(': read_char(); return LPAREN;
        case ')': read_char(); return RPAREN;
    }

    if (c == EOF) return END_OF_FILE;
    return ERROR;
}

#endif
