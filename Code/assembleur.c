#include <stdio.h>

char lecture_fichier_comparaison(const char *nom_fichier) {
    char BDD[100] = {"0"};
    char buffer[10]; // taille max d'une ligne = 50 (valeur arbitraire)
    FILE *fichier = fopen(nom_fichier, "r");
    if (fichier == NULL) {
        perror("Erreur lors de l'ouverture du fichier");
        return false;
    }
    int index = 0;
    while (fgets(buffer, sizeof(buffer), fichier) != NULL){
        if ((buffer[0] == " ") && (isalnum(buffer[1])) ) {
            BDD[index] = buffer;
            index += 1;
        }
    }
}

bool ecriture_fichier_binaire(const char *nom_fichier, char ligne) {
    FILE *fichier = fopen(nom_fichier, "w");
    if (fichier == NULL) {
        perror("Erreur lors de l'ouverture du fichier");
        return false;
    fwrite(nom_fichier, ligne);
    }
}
