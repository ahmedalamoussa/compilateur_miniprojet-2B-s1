#include "parser.h"
#include <stdio.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <fichier_source>\n", argv[0]);
        return 1;
    }
    
    printf("=================================================================\n");
    printf("        COMPILATEUR - ANALYSE LEXICALE, SYNTAXIQUE ET SEMANTIQUE\n");
    printf("=================================================================\n\n");
    printf("Fichier source: %s\n\n", argv[1]);
    
    // Initialisation de l'analyseur
    initParser(argv[1]);
    
    // Phase d'analyse
    printf("Phase 1: Analyse lexicale et syntaxique...\n");
    parse();
    
    // Affichage de la table des symboles
    printf("\n");
    printf("Phase 2: Table des symboles\n");
    printf("-----------------------------------------------------------------\n");
    printSymbolTable();
    
    // Affichage du code intermediaire genere
    printf("\n");
    printf("Phase 3: Generation du code intermediaire\n");
    printf("-----------------------------------------------------------------\n");
    printCode();
    
    printf("\n=================================================================\n");
    printf("Compilation terminee avec succes.\n");
    printf("=================================================================\n");
    
    closeParser();
    return 0;
}
