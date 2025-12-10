#include "lexer.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Table des mots-clés
KeywordEntry keywords[] = {
    {"program", PROGRAM}, {"var", VAR}, {"begin", BEGIN}, {"end", END},
    {"if", IF}, {"then", THEN}, {"else", ELSE}, {"while", WHILE}, {"do", DO},
    {"read", READ}, {"readln", READLN}, {"write", WRITE}, {"writeln", WRITELN},
    {"integer", INTEGER}, {"char", CHAR},
    {NULL, 0}
};

// Variables globales
FILE *source = NULL;
IdentifierTable idTable = {.count = 0};
int line = 1, column = 1;
char currentChar;

// Prototypes de fonctions internes
static char nextChar();
static void skipWhitespace();
static void skipComment();
static int isKeyword(const char *str, TokenType *code);
static int addIdentifier(const char *name);

// Initialisation de l'analyseur
void initAnalyzer(const char *filename) {
    source = fopen(filename, "r");
    if (!source) {
        perror("Erreur ouverture fichier");
        exit(1);
    }
    currentChar = fgetc(source);
    line = 1;
    column = 1;
    idTable.count = 0;
}

// Fermeture de l'analyseur
void closeAnalyzer() {
    if (source) {
        fclose(source);
        source = NULL;
    }
}

// Lire le caractère suivant
static char nextChar() {
    if (currentChar == '\n') {
        line++;
        column = 1;
    } else {
        column++;
    }
    currentChar = fgetc(source);
    return currentChar;
}

// Ignorer les espaces
static void skipWhitespace() {
    while (currentChar == ' ' || currentChar == '\t' || currentChar == '\n' || currentChar == '\r') {
        nextChar();
    }
}

// Ignorer les commentaires (* ... *)
static void skipComment() {
    if (currentChar == '(') {
        char next = fgetc(source);
        if (next == '*') {
            nextChar();
            nextChar();
            while (1) {
                if (currentChar == EOF) return;
                if (currentChar == '*') {
                    nextChar();
                    if (currentChar == ')') {
                        nextChar();
                        return;
                    }
                } else {
                    nextChar();
                }
            }
        } else {
            ungetc(next, source);
        }
    }
}

// Vérifier si un mot est un mot-clé
static int isKeyword(const char *str, TokenType *code) {
    for (int i = 0; keywords[i].keyword != NULL; i++) {
        if (strcmp(str, keywords[i].keyword) == 0) {
            *code = keywords[i].code;
            return 1;
        }
    }
    return 0;
}

// Ajouter un identificateur dans la table
static int addIdentifier(const char *name) {
    // Vérifier si l'identificateur existe déjà
    for (int i = 0; i < idTable.count; i++) {
        if (strcmp(idTable.entries[i].name, name) == 0) {
            return i;
        }
    }
    
    // Ajouter un nouvel identificateur
    if (idTable.count < MAX_IDENTIFIERS) {
        strcpy(idTable.entries[idTable.count].name, name);
        idTable.entries[idTable.count].index = idTable.count;
        return idTable.count++;
    }
    return -1;
}

// Fonction principale d'analyse lexicale
Token getNextToken() {
    Token token;
    memset(&token, 0, sizeof(Token));
    
    skipWhitespace();
    
    // Gestion commentaires
    while (currentChar == '(' ) {
        long pos = ftell(source);
        char next = fgetc(source);
        if (next == '*') {
            fseek(source, pos, SEEK_SET);
            skipComment();
            skipWhitespace();
        } else {
            fseek(source, pos, SEEK_SET);
            break;
        }
    }
    
    // EOF
    if (currentChar == EOF) {
        token.code = EOF_TOKEN;
        strcpy(token.lexeme, "EOF");
        return token;
    }
    
    // Identificateurs et mots-clés
    if (isalpha(currentChar)) {
        int i = 0;
        while (isalnum(currentChar) && i < MAX_ID_LENGTH - 1) {
            token.lexeme[i++] = currentChar;
            nextChar();
        }
        token.lexeme[i] = '\0';
        
        TokenType kwCode;
        if (isKeyword(token.lexeme, &kwCode)) {
            token.code = kwCode;
        } else {
            token.code = ID;
            addIdentifier(token.lexeme);
        }
        return token;
    }
    
    // Nombres
    if (isdigit(currentChar)) {
        int i = 0, value = 0;
        while (isdigit(currentChar) && i < MAX_ID_LENGTH - 1) {
            token.lexeme[i++] = currentChar;
            value = value * 10 + (currentChar - '0');
            nextChar();
        }
        token.lexeme[i] = '\0';
        token.code = NB;
        token.value = value;
        return token;
    }
    
    // Opérateurs et symboles
    switch (currentChar) {
        case ';': token.code = SEMICOLON; strcpy(token.lexeme, ";"); nextChar(); break;
        case ',': token.code = COMMA; strcpy(token.lexeme, ","); nextChar(); break;
        case '.': token.code = DOT; strcpy(token.lexeme, "."); nextChar(); break;
        case '(': token.code = LPAREN; strcpy(token.lexeme, "("); nextChar(); break;
        case ')': token.code = RPAREN; strcpy(token.lexeme, ")"); nextChar(); break;
        case '+': token.code = OPADD_PLUS; strcpy(token.lexeme, "+"); nextChar(); break;
        case '-': token.code = OPADD_MINUS; strcpy(token.lexeme, "-"); nextChar(); break;
        case '*': token.code = OPMUL_MULT; strcpy(token.lexeme, "*"); nextChar(); break;
        case '/': token.code = OPMUL_DIV; strcpy(token.lexeme, "/"); nextChar(); break;
        case '%': token.code = OPMUL_MOD; strcpy(token.lexeme, "%"); nextChar(); break;
        
        case ':':
            nextChar();
            if (currentChar == '=') {
                token.code = ASSIGN;
                strcpy(token.lexeme, ":=");
                nextChar();
            } else {
                token.code = COLON;
                strcpy(token.lexeme, ":");
            }
            break;
            
        case '<':
            nextChar();
            if (currentChar == '=') {
                token.code = OPREL_LE;
                strcpy(token.lexeme, "<=");
                nextChar();
            } else if (currentChar == '>') {
                token.code = OPREL_NE;
                strcpy(token.lexeme, "<>");
                nextChar();
            } else {
                token.code = OPREL_LT;
                strcpy(token.lexeme, "<");
            }
            break;
            
        case '>':
            nextChar();
            if (currentChar == '=') {
                token.code = OPREL_GE;
                strcpy(token.lexeme, ">=");
                nextChar();
            } else {
                token.code = OPREL_GT;
                strcpy(token.lexeme, ">");
            }
            break;
            
        case '=':
            token.code = OPREL_EQ;
            strcpy(token.lexeme, "=");
            nextChar();
            break;
            
        case '|':
            nextChar();
            if (currentChar == '|') {
                token.code = OPADD_OR;
                strcpy(token.lexeme, "||");
                nextChar();
            } else {
                token.code = ERROR;
                strcpy(token.lexeme, "|");
            }
            break;
            
        case '&':
            nextChar();
            if (currentChar == '&') {
                token.code = OPMUL_AND;
                strcpy(token.lexeme, "&&");
                nextChar();
            } else {
                token.code = ERROR;
                strcpy(token.lexeme, "&");
            }
            break;
            
        default:
            token.code = ERROR;
            token.lexeme[0] = currentChar;
            token.lexeme[1] = '\0';
            nextChar();
    }
    
    return token;
}

// Afficher un token
void printToken(Token t) {
    printf("<%d, '%s'", t.code, t.lexeme);
    if (t.code == NB) printf(", %d", t.value);
    printf(">\n");
}

// Afficher la table des identificateurs
void printIdentifierTable() {
    printf("\n=== Table des Identificateurs ===\n");
    printf("Index\tNom\n");
    printf("-----\t----\n");
    for (int i = 0; i < idTable.count; i++) {
        printf("%d\t%s\n", idTable.entries[i].index, idTable.entries[i].name);
    }
}
