#ifndef LEXER_H
#define LEXER_H

#include <stdio.h>

#define MAX_ID_LENGTH 50
#define MAX_IDENTIFIERS 100

// Définition des codes des unités lexicales
typedef enum {
    PROGRAM = 1, VAR, BEGIN, END, IF, THEN, ELSE, WHILE, DO,
    READ, READLN, WRITE, WRITELN, INTEGER, CHAR,
    ID = 16, NB,
    SEMICOLON, COMMA, COLON, DOT, ASSIGN,
    LPAREN, RPAREN,
    OPREL_EQ, OPREL_NE, OPREL_LT, OPREL_LE, OPREL_GT, OPREL_GE,
    OPADD_PLUS, OPADD_MINUS, OPADD_OR,
    OPMUL_MULT, OPMUL_DIV, OPMUL_MOD, OPMUL_AND,
    ERROR = 38, EOF_TOKEN
} TokenType;

// Structure pour un token
typedef struct {
    TokenType code;
    char lexeme[MAX_ID_LENGTH];
    int value;  // pour les nombres
} Token;

// Table des identificateurs
typedef struct {
    char name[MAX_ID_LENGTH];
    int index;
} IdentifierEntry;

typedef struct {
    IdentifierEntry entries[MAX_IDENTIFIERS];
    int count;
} IdentifierTable;

// Table des symboles (mots-clés)
typedef struct {
    char *keyword;
    TokenType code;
} KeywordEntry;

// Variables globales externes
extern IdentifierTable idTable;
extern int line, column;

// Fonctions publiques
void initAnalyzer(const char *filename);
Token getNextToken();
void printToken(Token t);
void printIdentifierTable();
void closeAnalyzer();

#endif // LEXER_H
