#include "simulateur.h"

#include <stdio.h>
#include <stdlib.h>

// Charge un programme M2M, puis l'exécute instruction par instruction
// Utilisation : ./client [fichier.bin]   (par défaut : fichiers-binaire/addition.bin)
int main(int argc, char *argv[])
{
    PROC processeur;
    initialisation(&processeur);

    // Nom du fichier : donné sur la ligne de commande, sinon le fichier par défaut
    const char *chemin = "fichiers-binaire/memory.bin";
    if (argc > 1) {
        chemin = argv[1];
    }

    if (lecture_fichier(&processeur, chemin) == false) {
        return EXIT_FAILURE;
    }

    // On exécute les instructions une par une, jusqu'à une erreur ou STP
    ERRORCODE err;
    while (true) {
        err = execution(&processeur);
        affichage_symbolique(&processeur);
        affichage_etat(&processeur);

        if (err != ERR_NONE) {
            break;                                      // erreur : on arrête
        }
        if (decode(processeur.RG_IR).opcode == STP) {
            break;                                      // STP : fin du programme
        }
    }

    affichage_erreur(err);

    // Affiche les 8 premières cases de la mémoire, pour vérifier les écritures
    for (int i = 0; i < 8; i++) {
        printf("memoire[%d] = %d\n", i, (int16_t) processeur.memoire[i]);
    }

    return 0;
}
