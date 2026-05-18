#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "mongoose.h"

#define TAILLE_ALPHABET 26

// =========================================================================
// STRUCTURES ET FONCTIONS DU TRIE
// =========================================================================

typedef struct NoeudTrie {
    struct NoeudTrie *enfants[TAILLE_ALPHABET];
    bool estFinDeMot;
} NoeudTrie;

NoeudTrie *creerNoeud(void) {
    NoeudTrie *nouveauNoeud = (NoeudTrie *)malloc(sizeof(NoeudTrie));
    if (nouveauNoeud) {
        nouveauNoeud->estFinDeMot = false;
        for (int i = 0; i < TAILLE_ALPHABET; i++) {
            nouveauNoeud->enfants[i] = NULL;
        }
    }
    return nouveauNoeud;
}

void ajouterMot(NoeudTrie *racine, const char *mot) {
    NoeudTrie *courant = racine;
    for (int niveau = 0; niveau < strlen(mot); niveau++) {
        int index = tolower(mot[niveau]) - 'a';
        if (index < 0 || index >= TAILLE_ALPHABET) continue;

        if (!courant->enfants[index]) {
            courant->enfants[index] = creerNoeud();
        }
        courant = courant->enfants[index];
    }
    courant->estFinDeMot = true;
}

bool chercherMot(NoeudTrie *racine, const char *mot) {
    NoeudTrie *courant = racine;
    for (int niveau = 0; niveau < strlen(mot); niveau++) {
        int index = tolower(mot[niveau]) - 'a';
        if (index < 0 || index >= TAILLE_ALPHABET) continue;

        if (!courant->enfants[index]) {
            return false;
        }
        courant = courant->enfants[index];
    }
    return (courant != NULL && courant->estFinDeMot);
}

bool verifierPhrase(NoeudTrie *racine, char *phrase) {
    char copiePhrase[512];
    strncpy(copiePhrase, phrase, sizeof(copiePhrase));
    copiePhrase[sizeof(copiePhrase) - 1] = '\0';

    char *mot = strtok(copiePhrase, " \t\n\r.,!?");
    bool phraseValide = true;

    while (mot != NULL) {
        if (!chercherMot(racine, mot)) {
            printf("Erreur : Le mot '%s' n'est pas dans le langage.\n", mot);
            phraseValide = false;
        }
        mot = strtok(NULL, " \t\n\r.,!?");
    }
    return phraseValide;
}

void parcoursRecursif(NoeudTrie *noeud, char *tampon, int niveau, FILE *fichier) {
    if (!noeud) return;
    if (noeud->estFinDeMot) {
        tampon[niveau] = '\0';
        if (fichier) {
            fprintf(fichier, "%s\n", tampon);
        } else {
            printf("- %s\n", tampon);
        }
    }
    for (int i = 0; i < TAILLE_ALPHABET; i++) {
        if (noeud->enfants[i]) {
            tampon[niveau] = i + 'a';
            parcoursRecursif(noeud->enfants[i], tampon, niveau + 1, fichier);
        }
    }
}

void afficherTousLesMots(NoeudTrie *racine) {
    char tampon[256];
    parcoursRecursif(racine, tampon, 0, NULL);
}

void afficherMotsParPrefixe(NoeudTrie *racine, const char *prefixe) {
    NoeudTrie *courant = racine;
    int longueur = strlen(prefixe);
    char tampon[256];
    int tamponIndex = 0;

    for (int niveau = 0; niveau < longueur; niveau++) {
        int index = tolower(prefixe[niveau]) - 'a';
        if (index < 0 || index >= TAILLE_ALPHABET) continue;

        if (!courant->enfants[index]) {
            printf("Aucun mot ne commence par '%s'.\n", prefixe);
            return;
        }
        courant = courant->enfants[index];
        tampon[tamponIndex++] = index + 'a';
    }
    parcoursRecursif(courant, tampon, tamponIndex, NULL);
}

bool supprimerMotRecursif(NoeudTrie *noeud, const char *mot, int niveau) {
    if (!noeud) return false;
    if (niveau == strlen(mot)) {
        if (!noeud->estFinDeMot) return false;
        noeud->estFinDeMot = false;
        for (int i = 0; i < TAILLE_ALPHABET; i++) {
            if (noeud->enfants[i]) return false;
        }
        return true;
    }
    int index = tolower(mot[niveau]) - 'a';
    if (supprimerMotRecursif(noeud->enfants[index], mot, niveau + 1)) {
        free(noeud->enfants[index]);
        noeud->enfants[index] = NULL;

        if (!noeud->estFinDeMot) {
            for (int i = 0; i < TAILLE_ALPHABET; i++) {
                if (noeud->enfants[i]) return false;
            }
            return true;
        }
    }
    return false;
}

void supprimerMot(NoeudTrie *racine, const char *mot) {
    if (chercherMot(racine, mot)) {
        char motNettoye[256];
        int idx = 0;
        for (int i = 0; i < strlen(mot); i++) {
            if (isalpha(mot[i])) {
                motNettoye[idx++] = tolower(mot[i]);
            }
        }
        motNettoye[idx] = '\0';
        supprimerMotRecursif(racine, motNettoye, 0);
        printf("Le mot '%s' a ete supprime avec succes.\n", mot);
    } else {
        printf("Le mot '%s' n'existe pas.\n", mot);
    }
}

void sauvegarderLangage(NoeudTrie *racine, const char *nomFichier) {
    FILE *fichier = fopen(nomFichier, "w");
    if (fichier == NULL) {
        printf("Erreur lors de l'ouverture ou la creation du fichier %s.\n", nomFichier);
        return;
    }
    char tampon[256];
    parcoursRecursif(racine, tampon, 0, fichier);
    fclose(fichier);
    printf("Langage sauvegarde dans le fichier '%s'.\n", nomFichier);
}

void chargerLangage(NoeudTrie *racine, const char *nomFichier) {
    FILE *fichier = fopen(nomFichier, "r");
    if (fichier == NULL) {
        printf("Erreur : Impossible de lire le fichier '%s'.\n", nomFichier);
        return;
    }
    char tampon[256];
    int compteur = 0;
    while (fscanf(fichier, "%255s", tampon) == 1) {
        ajouterMot(racine, tampon);
        compteur++;
    }
    fclose(fichier);
    printf("%d mots charges avec succes depuis '%s'.\n", compteur, nomFichier);
}

int compterMots(NoeudTrie *noeud) {
    if (!noeud) return 0;
    int compteur = 0;
    if (noeud->estFinDeMot) compteur++;
    for (int i = 0; i < TAILLE_ALPHABET; i++) {
        if (noeud->enfants[i]) {
            compteur += compterMots(noeud->enfants[i]);
        }
    }
    return compteur;
}

void libererTrie(NoeudTrie *racine) {
    if (!racine) return;
    for (int i = 0; i < TAILLE_ALPHABET; i++) {
        libererTrie(racine->enfants[i]);
    }
    free(racine);
}

void viderBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

// =========================================================================
// SECTION SERVEUR WEB (BONUS MONGOOSE) - FONCTIONS ADAPTÉES
// =========================================================================

// Version Web : Vérifier une phrase et stocker le résultat
void verifierPhraseWeb(NoeudTrie *racine, char *phrase, char *resultatFinal, size_t max_len) {
    char copiePhrase[512];
    strncpy(copiePhrase, phrase, sizeof(copiePhrase));
    copiePhrase[sizeof(copiePhrase) - 1] = '\0';

    char *mot = strtok(copiePhrase, " \t\n\r.,!?");
    bool phraseValide = true;
    resultatFinal[0] = '\0';

    while (mot != NULL) {
        if (!chercherMot(racine, mot)) {
            char temp[128];
            snprintf(temp, sizeof(temp), "Erreur : '%s' n'est pas dans l'arbre.\n", mot);
            if (strlen(resultatFinal) + strlen(temp) < max_len) strcat(resultatFinal, temp);
            phraseValide = false;
        }
        mot = strtok(NULL, " \t\n\r.,!?");
    }
    if (phraseValide) {
        strcpy(resultatFinal, "Succès : Tous les mots de la phrase existent dans l'arbre.");
    }
}

// Version Web : DFS pour stocker dans un buffer texte
void parcoursRecursifWeb(NoeudTrie *noeud, char *tampon, int niveau, char *resultatFinal, size_t max_len) {
    if (!noeud) return;
    if (noeud->estFinDeMot) {
        tampon[niveau] = '\0';
        if (strlen(resultatFinal) + strlen(tampon) + 5 < max_len) {
            strcat(resultatFinal, "- ");
            strcat(resultatFinal, tampon);
            strcat(resultatFinal, "\n");
        }
    }
    for (int i = 0; i < TAILLE_ALPHABET; i++) {
        if (noeud->enfants[i]) {
            tampon[niveau] = i + 'a';
            parcoursRecursifWeb(noeud->enfants[i], tampon, niveau + 1, resultatFinal, max_len);
        }
    }
}

// Version Web : Afficher tous
void afficherTousLesMotsWeb(NoeudTrie *racine, char *resultatFinal, size_t max_len) {
    char tampon[256];
    resultatFinal[0] = '\0';
    parcoursRecursifWeb(racine, tampon, 0, resultatFinal, max_len);
    if (strlen(resultatFinal) == 0) strcpy(resultatFinal, "Le langage est vide.");
}

// Version Web : Afficher Préfixe
void afficherMotsParPrefixeWeb(NoeudTrie *racine, const char *prefixe, char *resultatFinal, size_t max_len) {
    NoeudTrie *courant = racine;
    int longueur = strlen(prefixe);
    char tampon[256];
    int tamponIndex = 0;
    resultatFinal[0] = '\0';

    for (int niveau = 0; niveau < longueur; niveau++) {
        int index = tolower(prefixe[niveau]) - 'a';
        if (index < 0 || index >= TAILLE_ALPHABET) continue;

        if (!courant->enfants[index]) {
            snprintf(resultatFinal, max_len, "Aucun mot ne commence par '%s'.", prefixe);
            return;
        }
        courant = courant->enfants[index];
        tampon[tamponIndex++] = index + 'a';
    }
    parcoursRecursifWeb(courant, tampon, tamponIndex, resultatFinal, max_len);
    if (strlen(resultatFinal) == 0) snprintf(resultatFinal, max_len, "Aucun mot ne commence par '%s'.", prefixe);
}

// L'interface HTML/JS complète (Mise à jour avec un layout split-screen et console collante)
static const char *s_page_html =
"<!DOCTYPE html>\n"
"<html lang='fr'>\n"
"<head>\n"
"  <meta charset='utf-8'>\n"
"  <title>Projet SDD - Trie Tree</title>\n"
"  <style>\n"
"    body { font-family: system-ui, sans-serif; background: #eef2f5; padding: 2rem; max-width: 1200px; margin: auto; }\n"
"    h1 { text-align: center; color: #333; margin-bottom: 2rem; }\n"
"    .layout { display: flex; gap: 2rem; align-items: flex-start; }\n"
"    .actions { flex: 1; display: grid; grid-template-columns: repeat(auto-fit, minmax(280px, 1fr)); gap: 1rem; }\n"
"    .console-container { flex: 1; position: sticky; top: 2rem; height: calc(100vh - 4rem); display: flex; flex-direction: column; }\n"
"    .console { background: #1e1e1e; color: #00ff00; padding: 1.5rem; border-radius: 8px; font-family: monospace; white-space: pre-wrap; flex-grow: 1; overflow-y: auto; box-shadow: inset 0 0 10px #000; margin: 0; }\n"
"    .card { background: white; padding: 1.5rem; border-radius: 8px; box-shadow: 0 4px 6px rgba(0,0,0,0.05); display: flex; flex-direction: column; justify-content: space-between;}\n"
"    h3 { margin-top: 0; color: #444; font-size: 1.1rem; border-bottom: 2px solid #007bff; padding-bottom: 0.5rem;}\n"
"    input { padding: 0.6rem; margin-bottom: 0.8rem; border: 1px solid #ccc; border-radius: 4px; width: 90%; box-sizing: border-box; }\n"
"    button { background: #007bff; color: white; border: none; padding: 0.6rem; border-radius: 4px; cursor: pointer; font-weight: bold; width: 100%; transition: background 0.2s;}\n"
"    button:hover { background: #0056b3; }\n"
"    @media (max-width: 768px) { .layout { flex-direction: column-reverse; } .console-container { position: relative; height: 300px; width: 100%; top: 0; } }\n"
"  </style>\n"
"</head>\n"
"<body>\n"
"  <h1>Arbre Lexicographique (Trie)</h1>\n"
"  <div class='layout'>\n"
"    <div class='actions'>\n"
"      <div class='card'><h3>1. Ajouter un mot</h3>\n"
"        <input type='text' id='valAjout' placeholder='Mot à ajouter'>\n"
"        <button onclick='call(\"/api/ajouter?mot=\", \"valAjout\")'>Ajouter</button></div>\n"
"      <div class='card'><h3>2. Chercher un mot</h3>\n"
"        <input type='text' id='valCherche' placeholder='Mot à chercher'>\n"
"        <button onclick='call(\"/api/chercher?mot=\", \"valCherche\")'>Chercher</button></div>\n"
"      <div class='card'><h3>3. Vérifier une phrase</h3>\n"
"        <input type='text' id='valPhrase' placeholder='Ex: la maison est belle'>\n"
"        <button onclick='call(\"/api/verifier?phrase=\", \"valPhrase\")'>Vérifier</button></div>\n"
"      <div class='card'><h3>4. Afficher le dictionnaire</h3>\n"
"        <p style='color:#666; font-size:0.9rem; margin-bottom: 1rem;'>Affiche tous les mots dans l'ordre alphabétique.</p>\n"
"        <button onclick='call(\"/api/afficher_tous\", null)'>Afficher Tous</button></div>\n"
"      <div class='card'><h3>5. Par Préfixe</h3>\n"
"        <input type='text' id='valPrefixe' placeholder='Ex: lou'>\n"
"        <button onclick='call(\"/api/afficher_prefixe?prefixe=\", \"valPrefixe\")'>Chercher</button></div>\n"
"      <div class='card'><h3>6. Supprimer un mot</h3>\n"
"        <input type='text' id='valSuppr' placeholder='Mot à supprimer'>\n"
"        <button onclick='call(\"/api/supprimer?mot=\", \"valSuppr\")' style='background:#dc3545;'>Supprimer</button></div>\n"
"      <div class='card'><h3>7. Sauvegarder</h3>\n"
"        <input type='text' id='valSave' placeholder='nom_fichier.txt'>\n"
"        <button onclick='call(\"/api/sauvegarder?fichier=\", \"valSave\")' style='background:#28a745;'>Sauvegarder</button></div>\n"
"      <div class='card'><h3>8. Charger</h3>\n"
"        <input type='text' id='valLoad' placeholder='nom_fichier.txt'>\n"
"        <button onclick='call(\"/api/charger?fichier=\", \"valLoad\")' style='background:#ffc107; color:black;'>Charger</button></div>\n"
"      <div class='card'><h3>9. Statistiques</h3>\n"
"        <p style='color:#666; font-size:0.9rem; margin-bottom: 1rem;'>Compter le nombre total de mots dans l'arbre.</p>\n"
"        <button onclick='call(\"/api/compter\", null)' style='background:#17a2b8;'>Compter les mots</button></div>\n"
"    </div>\n"
"    <div class='console-container'>\n"
"      <div class='console' id='resultat'>Serveur démarré. Prêt pour les commandes...</div>\n"
"    </div>\n"
"  </div>\n"
"  <script>\n"
"    async function call(route, inputId) {\n"
"      let url = route;\n"
"      if(inputId) {\n"
"        const val = document.getElementById(inputId).value;\n"
"        if(!val) { document.getElementById('resultat').innerText = 'Erreur : champ vide.'; return; }\n"
"        url += encodeURIComponent(val);\n"
"      }\n"
"      try {\n"
"        const res = await fetch(url);\n"
"        const text = await res.text();\n"
"        document.getElementById('resultat').innerText = text;\n"
"      } catch (err) {\n"
"        document.getElementById('resultat').innerText = 'Erreur de connexion serveur.';\n"
"      }\n"
"    }\n"
"  </script>\n"
"</body>\n"
"</html>";

static bool route_match(struct mg_http_message *hm, const char *chemin) {
    size_t longueur = strlen(chemin);
    return (hm->uri.len == longueur && strncmp(hm->uri.buf, chemin, longueur) == 0);
}

// Gestionnaire API Mongoose
static void gestionnaire_serveur_web(struct mg_connection *c, int ev, void *ev_data) {
    if (ev == MG_EV_HTTP_MSG) {
        struct mg_http_message *hm = (struct mg_http_message *) ev_data;
        NoeudTrie *racine = (NoeudTrie *) c->fn_data;

        char parametre[512];
        char grandBuffer[8192]; // Grand buffer pour stocker les listes de mots retournées à la page Web

        if (route_match(hm, "/")) {
            mg_http_reply(c, 200, "Content-Type: text/html\r\n", s_page_html);
        }
        else if (route_match(hm, "/api/ajouter")) {
            if (mg_http_get_var(&hm->query, "mot", parametre, sizeof(parametre)) > 0) {
                ajouterMot(racine, parametre);
                mg_http_reply(c, 200, "Content-Type: text/plain\r\n", "Succès : '%s' a été ajouté à l'arbre.", parametre);
            }
        }
        else if (route_match(hm, "/api/chercher")) {
            if (mg_http_get_var(&hm->query, "mot", parametre, sizeof(parametre)) > 0) {
                if (chercherMot(racine, parametre)) {
                    mg_http_reply(c, 200, "Content-Type: text/plain\r\n", "VRAI : Le mot '%s' existe dans le langage.", parametre);
                } else {
                    mg_http_reply(c, 200, "Content-Type: text/plain\r\n", "FAUX : Le mot '%s' n'existe PAS dans le langage.", parametre);
                }
            }
        }
        else if (route_match(hm, "/api/verifier")) {
            if (mg_http_get_var(&hm->query, "phrase", parametre, sizeof(parametre)) > 0) {
                verifierPhraseWeb(racine, parametre, grandBuffer, sizeof(grandBuffer));
                mg_http_reply(c, 200, "Content-Type: text/plain\r\n", "%s", grandBuffer);
            }
        }
        else if (route_match(hm, "/api/afficher_tous")) {
            afficherTousLesMotsWeb(racine, grandBuffer, sizeof(grandBuffer));
            mg_http_reply(c, 200, "Content-Type: text/plain\r\n", "%s", grandBuffer);
        }
        else if (route_match(hm, "/api/afficher_prefixe")) {
            if (mg_http_get_var(&hm->query, "prefixe", parametre, sizeof(parametre)) > 0) {
                afficherMotsParPrefixeWeb(racine, parametre, grandBuffer, sizeof(grandBuffer));
                mg_http_reply(c, 200, "Content-Type: text/plain\r\n", "%s", grandBuffer);
            }
        }
        else if (route_match(hm, "/api/supprimer")) {
            if (mg_http_get_var(&hm->query, "mot", parametre, sizeof(parametre)) > 0) {
                if (chercherMot(racine, parametre)) {
                    supprimerMot(racine, parametre); // Supprime via la fonction d'origine
                    mg_http_reply(c, 200, "Content-Type: text/plain\r\n", "Succès : '%s' a été supprimé.", parametre);
                } else {
                    mg_http_reply(c, 200, "Content-Type: text/plain\r\n", "Erreur : '%s' n'existe pas.", parametre);
                }
            }
        }
        else if (route_match(hm, "/api/sauvegarder")) {
            if (mg_http_get_var(&hm->query, "fichier", parametre, sizeof(parametre)) > 0) {
                sauvegarderLangage(racine, parametre);
                mg_http_reply(c, 200, "Content-Type: text/plain\r\n", "Langage sauvegardé dans '%s'.", parametre);
            }
        }
        else if (route_match(hm, "/api/charger")) {
            if (mg_http_get_var(&hm->query, "fichier", parametre, sizeof(parametre)) > 0) {
                chargerLangage(racine, parametre);
                int total = compterMots(racine);
                mg_http_reply(c, 200, "Content-Type: text/plain\r\n", "Fichier '%s' chargé. L'arbre contient maintenant %d mots.", parametre, total);
            }
        }
        else if (route_match(hm, "/api/compter")) {
            int total = compterMots(racine);
            mg_http_reply(c, 200, "Content-Type: text/plain\r\n", "Le langage contient actuellement %d mots.", total);
        }
        else {
            mg_http_reply(c, 404, "", "API introuvable");
        }
    }
}

// =========================================================================
// FONCTION PRINCIPALE
// =========================================================================

int main() {
    setbuf(stdout, NULL);
    setbuf(stderr, NULL);
    NoeudTrie *racine = creerNoeud();
    int choix;
    char buffer[256];
    char phrase[512];

    do {
        printf("\n========== MENU PRINCIPAL ==========\n");
        printf("1) Ajouter un mot\n");
        printf("2) Chercher un mot\n");
        printf("3) Verifier une phrase\n");
        printf("4) Afficher tous les mots (alphabetique)\n");
        printf("5) Afficher les mots commencant par...\n");
        printf("6) Supprimer un mot\n");
        printf("7) Sauvegarder le langage\n");
        printf("8) Charger le langage\n");
        printf("9) Compter le nombre de mots\n");
        printf("10) Lancer l'interface Web\n");
        printf("11) Quitter\n");
        printf("Votre choix : ");

        if (scanf("%d", &choix) != 1) {
            viderBuffer();
            continue;
        }
        viderBuffer();

        switch(choix) {
            case 1:
                printf("Entrez le mot a ajouter : ");
                scanf("%255s", buffer);
                ajouterMot(racine, buffer);
                printf("=> Mot '%s' ajoute.\n", buffer);
                break;
            case 2:
                printf("Entrez le mot a chercher : ");
                scanf("%255s", buffer);
                if (chercherMot(racine, buffer)) {
                    printf("=> Le mot '%s' existe dans le langage.\n", buffer);
                } else {
                    printf("=> Le mot '%s' n'existe pas.\n", buffer);
                }
                break;
            case 3:
                printf("Entrez la phrase a verifier : ");
                if (fgets(phrase, sizeof(phrase), stdin)) {
                    if (verifierPhrase(racine, phrase)) {
                        printf("=> Tous les mots de la phrase appartiennent au langage.\n");
                    }
                }
                break;
            case 4:
                printf("=> Mots du langage :\n");
                afficherTousLesMots(racine);
                break;
            case 5:
                printf("Entrez le prefixe : ");
                scanf("%255s", buffer);
                printf("=> Mots commencant par '%s' :\n", buffer);
                afficherMotsParPrefixe(racine, buffer);
                break;
            case 6:
                printf("Entrez le mot a supprimer : ");
                scanf("%255s", buffer);
                supprimerMot(racine, buffer);
                break;
            case 7:
                printf("Nom du fichier de sauvegarde (ex: dico.txt) : ");
                scanf("%255s", buffer);
                sauvegarderLangage(racine, buffer);
                break;
            case 8:
                printf("Nom du fichier a charger (ex: dico.txt) : ");
                scanf("%255s", buffer);
                chargerLangage(racine, buffer);
                break;
            case 9:
                printf("=> Le langage contient un total de %d mots.\n", compterMots(racine));
                break;
            case 10:
                printf("=> Demarrage du serveur web sur http://localhost:8000\n");
                printf("=> Appuyez sur CTRL+C dans ce terminal pour arreter le serveur.\n");

                struct mg_mgr mgr;
                mg_mgr_init(&mgr);
                mg_http_listen(&mgr, "http://0.0.0.0:8000", gestionnaire_serveur_web, racine);

                for (;;) {
                    mg_mgr_poll(&mgr, 1000);
                }
                mg_mgr_free(&mgr);
                break;
            case 11:
                printf("Fermeture du programme. Nettoyage de la memoire en cours...\n");
                break;
            default:
                printf("Choix invalide. Veuillez reessayer.\n");
        }
    } while (choix != 11);

    libererTrie(racine);
    return 0;
}