#include <stdio.h>
#include <stdbool.h>
#include <ctype.h>
#include <string.h>
#include <simulateur.h>

// Renvoie true si la ligne est un commentaire (commence par '*')
bool verification_commentaire(const char *ligne){
    // Gestion des espaces
    while (isspace((unsigned char)*ligne)) {
        ligne++;
    }
    return *ligne == '*';
}

// Stocke les lignes non commentées dans data, renvoie leur nombre (-1 si erreur)
int lecture_fichier_asm(const char *nom_fichier, char data[][100], int max){
    char ligne[100];
    int compteur = 0;

    FILE *fichier = fopen(nom_fichier, "r");
    if (fichier == NULL){
        perror("Impossible d'ouvrir le fichier");
        return -1;
    }

    while (compteur < max && fgets(ligne, sizeof(ligne), fichier) != NULL){
        if (!verification_commentaire(ligne)){
            strcpy(data[compteur], ligne);
            compteur++;
        }
    }

    fclose(fichier);
    return compteur;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage : %s <fichier>\n", argv[0]);
        return 1;
    }
    char data[100][100];
    int nb = lecture_fichier_asm(argv[1], data, 100);
    if (nb < 0) {
        return 1;
    }
    for (int i = 0; i < nb; i++) {
        printf("%s", data[i]);
    }
    return 0;
}
