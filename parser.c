#include "parser.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// Variables globales
Token currentToken;
SymbolTable symbolTable = {.count = 0};
QuadCode code[MAX_CODE];
int nextQuad = 0;
int tempCounter = 0;
int labelCounter = 0;
int errorCount = 0;

// Prototypes des fonctions de parsing
static void match(TokenType expected);
static void error(const char *msg);
static void P();
static void Dcl();
static void Liste_id(DataType type);
static DataType Type();
static void Inst_composee();
static void Inst();
static void Liste_inst();
static void Liste_inst_prime();
static void I();
static DataType Exp(char *place);
static DataType Exp_prime(DataType inherited, char *place);
static DataType Exp_simple(char *place);
static DataType Exp_simple_prime(DataType inherited, char *place);
static DataType Terme(char *place);
static DataType Terme_prime(DataType inherited, char *place);
static DataType Facteur(char *place);

void initParser(const char *filename) {
    initAnalyzer(filename);
    currentToken = getNextToken();
    symbolTable.count = 0;
    nextQuad = 0;
    tempCounter = 0;
    labelCounter = 0;
    errorCount = 0;
}

void closeParser() {
    closeAnalyzer();
}

static void match(TokenType expected) {
    if (currentToken.code == expected) {
        currentToken = getNextToken();
    } else {
        char msg[100];
        sprintf(msg, "Attendu token %d, reçu %d ('%s')", expected, currentToken.code, currentToken.lexeme);
        error(msg);
    }
}

static void error(const char *msg) {
    fprintf(stderr, "Erreur syntaxique ligne %d, col %d: %s\n", line, column, msg);
    errorCount++;
    exit(1);
}

void semanticError(const char *msg) {
    fprintf(stderr, "Erreur semantique ligne %d: %s\n", line, msg);
    errorCount++;
}

// Generation de code intermediaire selon la machine abstraite a pile
void generateCode(OpCode op, const char *arg1, const char *arg2, const char *result) {
    if (nextQuad >= MAX_CODE) {
        error("Depassement de la memoire code");
        return;
    }
    code[nextQuad].op = op;
    strcpy(code[nextQuad].arg1, arg1 ? arg1 : "");
    strcpy(code[nextQuad].arg2, arg2 ? arg2 : "");
    strcpy(code[nextQuad].result, result ? result : "");
    nextQuad++;
}

char* newTemp() {
    static char temp[MAX_ID_LENGTH];
    sprintf(temp, "t%d", tempCounter++);
    return temp;
}

char* newLabel() {
    static char label[MAX_ID_LENGTH];
    sprintf(label, "L%d", labelCounter++);
    return label;
}

// Gestion table des symboles
int addSymbol(const char *name, DataType type) {
    for (int i = 0; i < symbolTable.count; i++) {
        if (strcmp(symbolTable.entries[i].name, name) == 0) {
            if (symbolTable.entries[i].type == TYPE_UNKNOWN) {
                symbolTable.entries[i].type = type;
            } else {
                char msg[100];
                sprintf(msg, "Variable '%s' deja declaree", name);
                semanticError(msg);
            }
            return i;
        }
    }
    
    if (symbolTable.count >= MAX_IDENTIFIERS) {
        error("Table des symboles pleine");
        return -1;
    }
    
    strcpy(symbolTable.entries[symbolTable.count].name, name);
    symbolTable.entries[symbolTable.count].type = type;
    symbolTable.entries[symbolTable.count].index = symbolTable.count;
    return symbolTable.count++;
}

DataType getSymbolType(const char *name) {
    for (int i = 0; i < symbolTable.count; i++) {
        if (strcmp(symbolTable.entries[i].name, name) == 0) {
            return symbolTable.entries[i].type;
        }
    }
    char msg[100];
    sprintf(msg, "Variable '%s' non declaree", name);
    semanticError(msg);
    return TYPE_ERROR;
}

void printSymbolTable() {
    printf("Index\tNom\t\tType\n");
    printf("-----\t---\t\t----\n");
    for (int i = 0; i < symbolTable.count; i++) {
        const char *typeStr = (symbolTable.entries[i].type == TYPE_INTEGER) ? "integer" : 
                               (symbolTable.entries[i].type == TYPE_CHAR) ? "char" : "unknown";
        printf("%d\t%s\t\t%s\n", symbolTable.entries[i].index, 
               symbolTable.entries[i].name, typeStr);
    }
}

DataType checkBinaryOp(DataType t1, DataType t2, TokenType op) {
    if (t1 == TYPE_ERROR || t2 == TYPE_ERROR) return TYPE_ERROR;
    
    if (op >= OPADD_PLUS && op <= OPMUL_AND) {
        if (t1 == TYPE_INTEGER && t2 == TYPE_INTEGER) {
            return TYPE_INTEGER;
        }
        semanticError("Types incompatibles pour operation arithmetique/logique");
        return TYPE_ERROR;
    }
    
    if (op >= OPREL_EQ && op <= OPREL_GE) {
        if (t1 == t2) return TYPE_INTEGER;
        semanticError("Types incompatibles pour comparaison");
        return TYPE_ERROR;
    }
    
    return TYPE_UNKNOWN;
}

// Regles de grammaire

static void P() {
    match(PROGRAM);
    if (currentToken.code == ID) {
        match(ID);
    } else {
        error("Identificateur attendu apres 'program'");
    }
    match(SEMICOLON);
    Dcl();
    Inst_composee();
    match(DOT);
}

static void Dcl() {
    if (currentToken.code == VAR) {
        match(VAR);
        DataType declType = TYPE_UNKNOWN;
        
        char ids[MAX_IDENTIFIERS][MAX_ID_LENGTH];
        int idCount = 0;
        
        if (currentToken.code == ID) {
            strcpy(ids[idCount++], currentToken.lexeme);
            match(ID);
        }
        
        while (currentToken.code == COMMA) {
            match(COMMA);
            if (currentToken.code == ID) {
                strcpy(ids[idCount++], currentToken.lexeme);
                match(ID);
            }
        }
        
        match(COLON);
        declType = Type();
        match(SEMICOLON);
        
        for (int i = 0; i < idCount; i++) {
            addSymbol(ids[i], declType);
        }
        
        Dcl();
    }
}

static DataType Type() {
    if (currentToken.code == INTEGER) {
        match(INTEGER);
        return TYPE_INTEGER;
    } else if (currentToken.code == CHAR) {
        match(CHAR);
        return TYPE_CHAR;
    } else {
        error("Type attendu (integer ou char)");
        return TYPE_ERROR;
    }
}

static void Inst_composee() {
    match(BEGIN);
    Inst();
    match(END);
}

static void Inst() {
    if (currentToken.code == ID || currentToken.code == IF || 
        currentToken.code == WHILE || currentToken.code == READ ||
        currentToken.code == READLN || currentToken.code == WRITE ||
        currentToken.code == WRITELN || currentToken.code == BEGIN) {
        Liste_inst();
    }
}

static void Liste_inst() {
    I();
    Liste_inst_prime();
}

static void Liste_inst_prime() {
    if (currentToken.code == SEMICOLON) {
        match(SEMICOLON);
        I();
        Liste_inst_prime();
    }
}

static void I() {
    char place[MAX_ID_LENGTH];
    char idName[MAX_ID_LENGTH];
    
    if (currentToken.code == ID) {
        strcpy(idName, currentToken.lexeme);
        DataType idType = getSymbolType(idName);
        match(ID);
        match(ASSIGN);
        DataType expType = Exp_simple(place);
        
        if (idType != expType && idType != TYPE_ERROR && expType != TYPE_ERROR) {
            semanticError("Types incompatibles dans affectation");
        }
        // Valeurg @id
        char varAddr[MAX_ID_LENGTH];
        sprintf(varAddr, "@%s", idName);
        generateCode(OP_PUSH, varAddr, NULL, NULL);  // Empiler Valeurg
        generateCode(OP_COPY, place, NULL, NULL);    // Copier la valeur
        generateCode(OP_ASSIGN, NULL, NULL, NULL);   // :=
        
    } else if (currentToken.code == IF) {
        match(IF);
        char condPlace[MAX_ID_LENGTH];
        Exp(condPlace);
        char *labelElse = newLabel();
        char *labelEnd = newLabel();
        generateCode(OP_IF_FALSE, condPlace, labelElse, NULL);  // Aller-si-faux
        match(THEN);
        I();
        generateCode(OP_GOTO, labelEnd, NULL, NULL);
        generateCode(OP_LABEL, labelElse, NULL, NULL);
        match(ELSE);
        I();
        generateCode(OP_LABEL, labelEnd, NULL, NULL);
        
    } else if (currentToken.code == WHILE) {
        match(WHILE);
        char *labelBegin = newLabel();
        char *labelEnd = newLabel();
        generateCode(OP_LABEL, labelBegin, NULL, NULL);  // Etiq Test
        char condPlace[MAX_ID_LENGTH];
        Exp(condPlace);
        generateCode(OP_IF_FALSE, condPlace, labelEnd, NULL);  // Aller-si-faux
        match(DO);
        I();
        generateCode(OP_GOTO, labelBegin, NULL, NULL);  // Aller a Test
        generateCode(OP_LABEL, labelEnd, NULL, NULL);   // Etiq Sortie
        
    } else if (currentToken.code == BEGIN) {
        Inst_composee();
        
    } else if (currentToken.code == READ) {
        match(READ);
        match(LPAREN);
        if (currentToken.code == ID) {
            strcpy(idName, currentToken.lexeme);
            generateCode(OP_READ, NULL, NULL, idName);
            match(ID);
        }
        match(RPAREN);
        
    } else if (currentToken.code == READLN) {
        match(READLN);
        match(LPAREN);
        if (currentToken.code == ID) {
            strcpy(idName, currentToken.lexeme);
            generateCode(OP_READ, NULL, NULL, idName);
            match(ID);
        }
        match(RPAREN);
        
    } else if (currentToken.code == WRITE) {
        match(WRITE);
        match(LPAREN);
        if (currentToken.code == ID) {
            strcpy(idName, currentToken.lexeme);
            generateCode(OP_WRITE, idName, NULL, NULL);
            match(ID);
        }
        match(RPAREN);
        
    } else if (currentToken.code == WRITELN) {
        match(WRITELN);
        match(LPAREN);
        if (currentToken.code == ID) {
            strcpy(idName, currentToken.lexeme);
            generateCode(OP_WRITE, idName, NULL, NULL);
            match(ID);
        }
        match(RPAREN);
    } else {
        error("Instruction attendue");
    }
}

static DataType Exp(char *place) {
    DataType t = Exp_simple(place);
    return Exp_prime(t, place);
}

static DataType Exp_prime(DataType inherited, char *place) {
    if (currentToken.code >= OPREL_EQ && currentToken.code <= OPREL_GE) {
        TokenType op = currentToken.code;
        match(currentToken.code);
        char place2[MAX_ID_LENGTH];
        DataType t2 = Exp_simple(place2);
        DataType resultType = checkBinaryOp(inherited, t2, op);
        
        char *temp = newTemp();
        const char *opStr;
        switch(op) {
            case OPREL_EQ: opStr = "Comparer-si-egal"; break;
            case OPREL_NE: opStr = "Comparer-si-different"; break;
            case OPREL_LT: opStr = "Comparer-si-inf"; break;
            case OPREL_LE: opStr = "Comparer-si-inf-ou-egal"; break;
            case OPREL_GT: opStr = "Comparer-si-sup"; break;
            case OPREL_GE: opStr = "Comparer-si-sup-ou-egal"; break;
            default: opStr = "Comparer-si-egal";
        }
        generateCode(OP_COPY, place2, NULL, temp);
        generateCode(OP_COPY, place, NULL, NULL);
        strcpy(place, temp);
        return resultType;
    }
    return inherited;
}

static DataType Exp_simple(char *place) {
    DataType t = Terme(place);
    return Exp_simple_prime(t, place);
}

static DataType Exp_simple_prime(DataType inherited, char *place) {
    if (currentToken.code == OPADD_PLUS || currentToken.code == OPADD_MINUS || 
        currentToken.code == OPADD_OR) {
        TokenType op = currentToken.code;
        match(currentToken.code);
        char place2[MAX_ID_LENGTH];
        DataType t2 = Terme(place2);
        DataType resultType = checkBinaryOp(inherited, t2, op);
        
        char *temp = newTemp();
        const char *opStr;
        if (op == OPADD_PLUS) opStr = "+";
        else if (op == OPADD_MINUS) opStr = "-";
        else opStr = "||";
        
        generateCode(OP_COPY, place, NULL, NULL);
        generateCode(OP_COPY, place2, NULL, temp);
        strcpy(place, temp);
        return Exp_simple_prime(resultType, place);
    }
    return inherited;
}

static DataType Terme(char *place) {
    DataType t = Facteur(place);
    return Terme_prime(t, place);
}

static DataType Terme_prime(DataType inherited, char *place) {
    if (currentToken.code == OPMUL_MULT || currentToken.code == OPMUL_DIV ||
        currentToken.code == OPMUL_MOD || currentToken.code == OPMUL_AND) {
        TokenType op = currentToken.code;
        match(currentToken.code);
        char place2[MAX_ID_LENGTH];
        DataType t2 = Facteur(place2);
        DataType resultType = checkBinaryOp(inherited, t2, op);
        
        char *temp = newTemp();
        const char *opStr;
        if (op == OPMUL_MULT) opStr = "*";
        else if (op == OPMUL_DIV) opStr = "/";
        else if (op == OPMUL_MOD) opStr = "%";
        else opStr = "&&";
        
        generateCode(OP_COPY, place, NULL, NULL);
        generateCode(OP_COPY, place2, NULL, temp);
        strcpy(place, temp);
        return Terme_prime(resultType, place);
    }
    return inherited;
}

static DataType Facteur(char *place) {
    if (currentToken.code == ID) {
        strcpy(place, currentToken.lexeme);
        DataType t = getSymbolType(currentToken.lexeme);
        char varAddr[MAX_ID_LENGTH];
        sprintf(varAddr, "@%s", currentToken.lexeme);
        generateCode(OP_PUSH, varAddr, NULL, NULL);  // Valeurd @id
        match(ID);
        return t;
        
    } else if (currentToken.code == NB) {
        strcpy(place, currentToken.lexeme);
        generateCode(OP_PUSH, currentToken.lexeme, NULL, NULL);  // Empiler nb
        match(NB);
        return TYPE_INTEGER;
        
    } else if (currentToken.code == LPAREN) {
        match(LPAREN);
        DataType t = Exp_simple(place);
        match(RPAREN);
        return t;
        
    } else if (currentToken.code == OPADD_MINUS) {
        match(OPADD_MINUS);
        char place2[MAX_ID_LENGTH];
        DataType t = Facteur(place2);
        char *temp = newTemp();
        generateCode(OP_PUSH, "0", NULL, NULL);
        generateCode(OP_COPY, place2, NULL, temp);
        strcpy(place, temp);
        return t;
    } else {
        error("Facteur attendu (id, nombre, ou expression)");
        return TYPE_ERROR;
    }
}

void parse() {
    P();
    if (currentToken.code != EOF_TOKEN) {
        error("Symboles inattendus apres la fin du programme");
    }
    printf("\nAnalyse terminee avec succes.\n");
}

void printCode() {
    printf("Numero\tInstruction\t\t\tDescription\n");
    printf("------\t-----------\t\t\t-----------\n");
    
    for (int i = 0; i < nextQuad; i++) {
        printf("%d\t", i);
        
        switch(code[i].op) {
            case OP_PUSH:
                printf("Empiler %s", code[i].arg1);
                break;
            case OP_READ:
                printf("Lire %s", code[i].result);
                break;
            case OP_WRITE:
                printf("Ecrire %s", code[i].arg1);
                break;
            case OP_ASSIGN:
                printf(":=");
                break;
            case OP_COPY:
                printf("Copier %s", code[i].arg1);
                break;
            case OP_LABEL:
                printf("Etiq %s", code[i].arg1);
                break;
            case OP_GOTO:
                printf("Aller a %s", code[i].arg1);
                break;
            case OP_IF_FALSE:
                printf("Aller-si-faux %s", code[i].arg2);
                break;
            case OP_IF_TRUE:
                printf("Aller-si-vrai %s", code[i].arg2);
                break;
            case OP_ADD:
                printf("+");
                break;
            case OP_SUB:
                printf("-");
                break;
            case OP_MULT:
                printf("*");
                break;
            case OP_DIV:
                printf("/");
                break;
            case OP_MOD:
                printf("%%");
                break;
            case OP_AND:
                printf("&&");
                break;
            case OP_OR:
                printf("||");
                break;
            default:
                printf("Operation %d", code[i].op);
        }
        printf("\n");
    }
}