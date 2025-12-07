#ifndef SYNTAXE_ANALYSEUR_SEM_H
#define SYNTAXE_ANALYSEUR_SEM_H

#include "lex_analyseur.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int tok; // token courant
void next_token() { tok = get_token(); }

void error(const char *msg) {
    printf("Syntax/Semantic error: %s\n", msg);
    exit(1);
}

// ---------------- Table des symboles ----------------
typedef enum { TYPE_INT, TYPE_CHAR, TYPE_UNKNOWN } VarType;

typedef struct {
    char name[MAX_LEN];
    VarType type;
} Symbol;

Symbol symbol_table[MAX_ID];
int sym_count = 0;

int add_symbol(const char *name, VarType type) {
    strcpy(symbol_table[sym_count].name, name);
    symbol_table[sym_count].type = type;
    return sym_count++;
}

VarType get_type(const char *name) {
    for(int i=0;i<sym_count;i++)
        if(strcmp(symbol_table[i].name,name)==0)
            return symbol_table[i].type;
    return TYPE_UNKNOWN;
}

// ---------------- Labels pour code intermédiaire ----------------
int label_count = 0;
int new_label() { return label_count++; }

// ---------------- Prototypes ----------------
VarType Exp();
VarType Exp_simple();
VarType Terme();
VarType Facteur();
void P();
void Dcl();
void Liste_id(char names[][MAX_LEN], int *n);
VarType Type();
void Inst_composee();
void Inst();
void I();

// ---------------- Analyse syntaxique & sémantique ----------------
void P() {
    if(tok != PROGRAM) error("Expected program");
    next_token();
    if(tok != ID) error("Expected program name");
    next_token();
    if(tok != SEMI) error("Expected ; after program name");
    next_token();
    Dcl();
    Inst_composee();
    if(tok != DOT) error("Expected . at end of program");
    next_token();
}

void Dcl() {
    while(tok == VAR) {
        next_token();
        char id_names[MAX_ID][MAX_LEN];
        int n=0;
        Liste_id(id_names, &n);
        if(tok != COLON) error("Expected : after id list");
        next_token();
        VarType t = Type();
        for(int i=0;i<n;i++)
            add_symbol(id_names[i], t);
        if(tok != SEMI) error("Expected ; after type");
        next_token();
    }
}

void Liste_id(char names[][MAX_LEN], int *n) {
    if(tok != ID) error("Expected identifier in Liste_id");
    strcpy(names[(*n)++], token_value);
    next_token();
    while(tok == COMMA) {
        next_token();
        if(tok != ID) error("Expected identifier after ,");
        strcpy(names[(*n)++], token_value);
        next_token();
    }
}

VarType Type() {
    if(tok == INTEGER) { next_token(); return TYPE_INT; }
    else if(tok == CHAR) { next_token(); return TYPE_CHAR; }
    else error("Expected integer or char");
    return TYPE_UNKNOWN;
}

void Inst_composee() {
    if(tok != BEGIN_) error("Expected begin");
    next_token();
    Inst();
    if(tok != END_) error("Expected end");
    next_token();
}

void Inst() {
    while(tok == ID || tok == IF || tok == WHILE || tok == READ || tok == READLN || tok == WRITE || tok == WRITELN || tok == BEGIN_) {
        if(tok == BEGIN_) Inst_composee();
        else I();

        if(tok == SEMI) next_token();

        if(!(tok == ID || tok == IF || tok == WHILE || tok == READ || tok == READLN || tok == WRITE || tok == WRITELN || tok == BEGIN_))
            break;
    }
}

void I() {
    if(tok == ID) {
        char name[MAX_LEN];
        strcpy(name, token_value);
        next_token();
        if(tok != ASSIGN) error("Expected :=");
        next_token();
        VarType t_expr = Exp_simple();
        VarType t_var = get_type(name);
        if(t_var == TYPE_UNKNOWN) error("Undeclared variable");
        if(t_expr != t_var) error("Type mismatch in assignment");
        printf("STORE %s\n", name);
    }
    else if(tok == IF) {
        next_token();
        VarType t_cond = Exp();
        if(t_cond != TYPE_INT) error("Condition must be integer (0/1)");

        int label_else = new_label();
        int label_end = new_label();

        printf("JZ L%d\n", label_else);

        if(tok == BEGIN_) Inst_composee(); else I();

        printf("JMP L%d\n", label_end);
        printf("L%d:\n", label_else);

        if(tok == ELSE) next_token(); else error("Expected else after if-then");
        if(tok == BEGIN_) Inst_composee(); else I();

        printf("L%d:\n", label_end);
    }
    else if(tok == WHILE) {
        next_token();
        int label_start = new_label();
        int label_exit = new_label();

        printf("L%d:\n", label_start);

        VarType t_cond = Exp();
        if(t_cond != TYPE_INT) error("Condition must be integer (0/1)");

        printf("JZ L%d\n", label_exit);

        if(tok == BEGIN_) Inst_composee(); else I();

        printf("JMP L%d\n", label_start);
        printf("L%d:\n", label_exit);
    }
    else if(tok == READ || tok == READLN || tok == WRITE || tok == WRITELN) {
        int func = tok;
        next_token();
        if(tok != LPAREN) error("Expected (");
        next_token();
        if(tok != ID) error("Expected identifier");
        char name[MAX_LEN];
        strcpy(name, token_value);
        VarType t_var = get_type(name);
        if(t_var == TYPE_UNKNOWN) error("Undeclared variable");
        next_token();
        if(tok != RPAREN) error("Expected )");
        next_token();

        if(func == READ || func == READLN) printf("READ %s\n", name);
        else printf("WRITE %s\n", name);
    }
    else error("Invalid instruction");
}

VarType Exp() {
    VarType t1 = Exp_simple();
    if(tok == EQ || tok == NEQ || tok == LT || tok == LE || tok == GT || tok == GE) {
        next_token();
        VarType t2 = Exp_simple();
        if(t1 != TYPE_INT || t2 != TYPE_INT) error("Relational operators need integer");
        t1 = TYPE_INT;
    }
    return t1;
}

VarType Exp_simple() {
    VarType t1 = Terme();
    while(tok == PLUS || tok == MINUS || tok == CONCAT) {
        int op = tok;
        next_token();
        VarType t2 = Terme();
        if(op == CONCAT) {
            if(t1 != TYPE_CHAR || t2 != TYPE_CHAR) error("Concatenation requires char");
        } else {
            if(t1 != TYPE_INT || t2 != TYPE_INT) error("Arithmetic requires integer");
        }
        t1 = (op==CONCAT)? TYPE_CHAR : TYPE_INT;
        printf("%s\n", (op==PLUS)?"ADD":(op==MINUS)?"SUB":"CONCAT");
    }
    return t1;
}

VarType Terme() {
    VarType t1 = Facteur();
    while(tok == MULT || tok == DIV_ || tok == MOD || tok == AND) {
        int op = tok;
        next_token();
        VarType t2 = Facteur();
        if(t1 != TYPE_INT || t2 != TYPE_INT) error("Term operations require integer");
        printf("%s\n", (op==MULT)?"MULT":(op==DIV_)?"DIV":(op==MOD)?"MOD":"AND");
        t1 = TYPE_INT;
    }
    return t1;
}

VarType Facteur() {
    if(tok == ID) {
        char name[MAX_LEN];
        strcpy(name, token_value);
        VarType t = get_type(name);
        if(t == TYPE_UNKNOWN) error("Undeclared variable");
        next_token();
        printf("LOAD %s\n", name);
        return t;
    }
    else if(tok == NUMBER) {
        next_token();
        printf("PUSH_CONST\n");
        return TYPE_INT;
    }
    else if(tok == LPAREN) {
        next_token();
        VarType t = Exp_simple();
        if(tok != RPAREN) error("Expected )");
        next_token();
        return t;
    }
    else error("Invalid factor");
    return TYPE_UNKNOWN;
}

#endif
