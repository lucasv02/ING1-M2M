/**
 * @file client.c
 * @brief Programme principal : choisit entre le simulateur, l'assembleur et les tests
 */

# include <stdio.h>
# include <stdlib.h>
# include <string.h>

# include "simulateur.h"
# include "assembleur.h"
# include "tests.h"

/**
 * @brief Affiche comment utiliser le programme
 */
void affichage_usage(void){

    printf("Utilisation du client :\n");
    printf("  ./client simulateur [fichier.bin]          exécute un programme (par défaut : fichiers-binaire/memory.bin)\n");
    printf("  ./client assembleur fichier.m2m fichier.bin   assemble un programme\n");
    printf("  ./client test                              lance tous les tests\n");

}

/**
 * @brief Charge un programme binaire, puis l'exécute en affichant chaque étape
 *
 * @param chemin Chemin du fichier binaire
 * @return EXIT_SUCCESS si le programme s'est terminé sans erreur
 */
int lancer_simulateur(const char *chemin){

    printf("\nSimulateur : %s \n", chemin);

    PROC processeur;
    initialisation(&processeur);

    if (lecture_fichier(&processeur, chemin) == false) {
        return EXIT_FAILURE;
    }

    // Exécution, une étape par instruction
    ERRORCODE erreur = executer_programme(&processeur, true);

    // Résultat : erreur éventuelle, puis les 8 premières cases de la mémoire pour vérifier les écritures
    printf("\n Résultat \n");
    affichage_erreur(erreur);

    printf("\nMémoire (8 premiers mots) :\n");
    for (int i = 0; i < 8; i++) {
        printf("memoire[%d] = %d\n", i, (int16_t) processeur.memoire[i]);
    }

    if (erreur != ERR_NONE) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;

}

/**
 * @brief Assemble un fichier source .m2m en un fichier binaire
 *
 * @param source Chemin du fichier source
 * @param sortie Chemin du fichier binaire à créer
 * @return EXIT_SUCCESS si l'assemblage s'est bien passé
 */
int lancer_assembleur(const char *source, const char *sortie){

    if (assembler_fichier(source, sortie) == false) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;

}

/**
 * @brief Point d'entrée : choisit entre le simulateur, l'assembleur et les tests
 *
 * @param argc Nombre d'arguments
 * @param argv Arguments de la ligne de commande
 * @return EXIT_SUCCESS si tout s'est bien passé
 */
int main(int argc, char *argv[]){

    // Aucun mode donné
    if (argc < 2) {
        affichage_usage();
        return EXIT_FAILURE;
    }

    // Mode test
    if (strcmp(argv[1], "test") == 0) {
        return lancer_tests();
    }

    // Mode simulateur : le fichier binaire est facultatif
    if (strcmp(argv[1], "simulateur") == 0) {
        const char *chemin = "fichiers-binaire/memory.bin";
        if (argc > 2) {
            chemin = argv[2];
        }
        return lancer_simulateur(chemin);
    }

    // Mode assembleur : il faut le fichier source et le fichier de sortie
    if (strcmp(argv[1], "assembleur") == 0) {
        if (argc < 4) {
            affichage_usage();
            return EXIT_FAILURE;
        }
        return lancer_assembleur(argv[2], argv[3]);
    }

    affichage_usage();
    return EXIT_FAILURE;

}
