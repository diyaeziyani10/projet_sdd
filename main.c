#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define TAILLE_ALPHABET 26

// Structure d'un nœud de l'arbre
typedef struct Noeud {
    bool estFinDeMot; // true si c'est un nœud "jaune", false sinon
    struct Noeud* enfants[TAILLE_ALPHABET]; // Tableau des 26 branches possibles
} Noeud;

// Fonction pour créer un nouveau nœud vide (cercle blanc par défaut)
Noeud* creerNoeud() {
    Noeud* nouveauNoeud = (Noeud*)malloc(sizeof(Noeud));
    
    if (nouveauNoeud) {
        nouveauNoeud->estFinDeMot = false; // Par défaut, ce n'est pas une fin de mot
        
        // Initialiser tous les enfants à NULL (aucune branche au départ)
        for (int i = 0; i < TAILLE_ALPHABET; i++) {
            nouveauNoeud->enfants[i] = NULL;
        }
    }
    return nouveauNoeud;
}