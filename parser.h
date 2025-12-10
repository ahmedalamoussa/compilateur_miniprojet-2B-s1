#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"

// Types de données pour l'analyse sémantique
typedef enum {
    TYPE_INTEGER,
    TYPE_CHAR,
    TYPE_UNKNOWN,
    TYPE_ERROR
} DataType;

// Table des symboles étendue avec types
typedef struct {
    char name[MAX_ID_LENGTH];
    DataType type;
    int index;
} SymbolEntry;

typedef struct {
    SymbolEntry entries[MAX_IDENTIFIERS];
    int count;
} SymbolTable;

// Structure pour le code à 3 adresses
typedef enum {
    OP_ADD, OP_SUB, OP_MULT, OP_DIV, OP_MOD,
    OP_AND, OP_OR,
    OP_EQ, OP_NE, OP_LT, OP_LE, OP_GT, OP_GE,
    OP_ASSIGN, OP_COPY,
    OP_GOTO, OP_IF_FALSE, OP_IF_TRUE,
    OP_PARAM, OP_CALL,
    OP_READ, OP_WRITE,
    OP_LABEL,
    OP_PUSH, OP_POP
} OpCode;

typedef struct {
    OpCode op;
    char arg1[MAX_ID_LENGTH];
    char arg2[MAX_ID_LENGTH];
    char result[MAX_ID_LENGTH];
} QuadCode;

#define MAX_CODE 1000
#define MAX_TEMPS 100

// Variables globales pour le parseur
extern Token currentToken;
extern SymbolTable symbolTable;
extern QuadCode code[MAX_CODE];
extern int nextQuad;
extern int tempCounter;
extern int labelCounter;

// Fonctions principales
void initParser(const char *filename);
void parse();
void closeParser();

// Génération de code
void generateCode(OpCode op, const char *arg1, const char *arg2, const char *result);
void printCode();
char* newTemp();
char* newLabel();

// Gestion table des symboles
int addSymbol(const char *name, DataType type);
DataType getSymbolType(const char *name);
void printSymbolTable();

// Analyse sémantique
DataType checkBinaryOp(DataType t1, DataType t2, TokenType op);
void semanticError(const char *msg);

#endif // PARSER_H
