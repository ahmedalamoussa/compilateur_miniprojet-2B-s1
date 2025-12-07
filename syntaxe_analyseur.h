#ifndef SYNTAXE_ANALYSEUR_H
#define SYNTAXE_ANALYSEUR_H

#include "lex_analyseur.h"
#include <stdio.h>
#include <stdlib.h>

int tok; // token courant
void next_token() { tok = get_token(); }

void error(const char *msg) {
    printf("Syntax error: %s\n", msg);
    exit(1);
}

// Déclarations
void P();
void Dcl();
void Liste_id();
void Liste_id_prime();
void Type();
void Inst_composee();
void Inst();
void I();
void Exp();
void Exp_prime();
void Exp_simple();
void Exp_simple_prime();
void Terme();
void Terme_prime();
void Facteur();

// ----------------- Analyseur syntaxique -----------------

// P → program id ; Dcl Inst_composee .

void P() {
    if (tok != PROGRAM) error("Expected program");
    next_token();
    if (tok != ID) error("Expected program name");
    next_token();
    if (tok != SEMI) error("Expected ; after program name");
    next_token();
    Dcl();
    Inst_composee();
    if (tok != DOT) error("Expected . at end of program");
    next_token();  // <-- consommer le DOT pour arriver à END_OF_FILE
}


// Dcl → var Liste_id : Type ; Dcl | ε
void Dcl() {
    while (tok == VAR) {
        next_token();
        Liste_id();
        if (tok != COLON) error("Expected : after id list");
        next_token();
        Type();
        if (tok != SEMI) error("Expected ; after type");
        next_token();
    }
}

// Liste_id → id Liste_id'
void Liste_id() {
    if (tok != ID) error("Expected identifier in Liste_id");
    next_token();
    Liste_id_prime();
}

// Liste_id' → , id Liste_id' | ε
void Liste_id_prime() {
    while (tok == COMMA) {
        next_token();
        if (tok != ID) error("Expected identifier after ,");
        next_token();
    }
}

// Type → integer | char
void Type() {
    if (tok == INTEGER || tok == CHAR) next_token();
    else error("Expected type integer or char");
}

// Inst_composee → begin Inst end
void Inst_composee() {
    if (tok != BEGIN_) error("Expected begin");
    next_token();
    Inst();
    if (tok != END_) error("Expected end");
    next_token();
}

// Inst → I ( ; I )* | ε
void Inst() {
    while (tok == ID || tok == IF || tok == WHILE || tok == READ || tok == READLN || tok == WRITE || tok == WRITELN || tok == BEGIN_) {
        if (tok == BEGIN_) Inst_composee();
        else I();

        if (tok == SEMI) next_token();
        else break;
    }
}

// I → id := Exp_simple | if Exp then I/Inst_composee else I/Inst_composee
//      | while Exp do I/Inst_composee | read(id) | readln(id) | write(id) | writeln(id)
void I() {
    if (tok == ID) {
        next_token();
        if (tok != ASSIGN) error("Expected :=");
        next_token();
        Exp_simple();
    }
    else if (tok == IF) {
        next_token();
        Exp();
        if (tok != THEN) error("Expected then");
        next_token();
        if (tok == BEGIN_) Inst_composee(); else I();
        if (tok != ELSE) error("Expected else");
        next_token();
        if (tok == BEGIN_) Inst_composee(); else I();
    }
    else if (tok == WHILE) {
        next_token();
        Exp();
        if (tok != DO) error("Expected do");
        next_token();
        if (tok == BEGIN_) Inst_composee(); else I();
    }
    else if (tok == READ || tok == READLN || tok == WRITE || tok == WRITELN) {
        next_token();
        if (tok != LPAREN) error("Expected (");
        next_token();
        if (tok != ID) error("Expected identifier");
        next_token();
        if (tok != RPAREN) error("Expected )");
        next_token();
    }
    else {
        error("Invalid instruction");
    }
}

// Exp → Exp_simple Exp'
void Exp() {
    Exp_simple();
    Exp_prime();
}

// Exp' → oprel Exp_simple | ε
void Exp_prime() {
    if (tok == EQ || tok == NEQ || tok == LT || tok == LE || tok == GT || tok == GE) {
        next_token();
        Exp_simple();
    }
}

// Exp_simple → Terme Exp_simple'
void Exp_simple() {
    Terme();
    Exp_simple_prime();
}

// Exp_simple' → opadd Terme Exp_simple' | ε
void Exp_simple_prime() {
    while (tok == PLUS || tok == MINUS || tok == CONCAT) {
        next_token();
        Terme();
    }
}

// Terme → Facteur Terme'
void Terme() {
    Facteur();
    Terme_prime();
}

// Terme' → opmul Facteur Terme' | ε
void Terme_prime() {
    while (tok == MULT || tok == DIV_ || tok == MOD || tok == AND) {
        next_token();
        Facteur();
    }
}

// Facteur → id | nb | ( Exp_simple )
void Facteur() {
    if (tok == ID || tok == NUMBER) next_token();
    else if (tok == LPAREN) {
        next_token();
        Exp_simple();
        if (tok != RPAREN) error("Expected )");
        next_token();
    }
    else error("Invalid factor");
}

#endif
