#include "simulateur.h"

#include <stdio.h>
#include <stdlib.h>

#define NB_MOTS_AFFICHES 8   // nombre de cases mémoire affichées à la fin

// Charge un programme M2M, l'exécute instruction par instruction et affiche l'état de la machine.
// @Input : argc et argv, argument facultatif contenant le chemin du binaire.
// @Output : EXIT_SUCCESS si le programme s'arrête sur STP, EXIT_FAILURE sinon.
int main(int argc, char *argv[])
{
    PROC processeur;
    initialisation(&processeur);

    const char *chemin = argc > 1 ? argv[1] : "fichiers-binaire/addition.bin";
    if (!lecture_fichier(&processeur, chemin)) {
        return EXIT_FAILURE;
    }
    printf("Programme charge : %s\n\n", chemin);

    // On exécute les instructions une par une, jusqu'à une erreur ou STP
    ERRORCODE err = ERR_NONE;
    bool fin = false;

    while (err == ERR_NONE && !fin) {
        err = execution(&processeur);
        affichage_etat(&processeur);

        // Si l'instruction qu'on vient d'exécuter est STP, on s'arrête
        if (err == ERR_NONE && decode(processeur.RG_IR).opcode == STP) {
            fin = true;
        }
    }

    printf("\n");
    affichage_erreur(err);

    // Affiche le début de la mémoire pour vérifier les écritures (STA, STX)
    printf("\nMemoire :\n");
    for (int adresse = 0; adresse < NB_MOTS_AFFICHES; adresse++) {
        uint16_t mot = processeur.memoire[adresse];
        printf("memoire[%d] = 0x%04X (%d)\n", adresse, mot, (int16_t) mot);
    }

    return err == ERR_NONE ? EXIT_SUCCESS : EXIT_FAILURE;
}
