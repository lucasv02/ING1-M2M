/**
 * @file tests.c
 * @brief Tests du simulateur et de l'assembleur
 */

# include <stdio.h>
# include <stdlib.h>

# include "simulateur.h"
# include "assembleur.h"
# include "tests.h"

/// Nombre de tests lancés
static int total = 0;

/// Nombre de tests réussis
static int reussis = 0;

/**
 * @brief Affiche si un test est réussi et met à jour les compteurs
 *
 * @param nom        Description du test
 * @param condition  Résultat du test (vrai si réussi)
 */
static void verifier(const char *nom, bool condition){

    total = total + 1;

    if (condition) {
        reussis = reussis + 1;
        printf("[OK]     %s\n", nom);
    } else {
        printf("[ECHEC]  %s\n", nom);
    }

}

/**
 * @brief Lance les tests puis affiche le bilan
 *
 * @return EXIT_SUCCESS si tous les tests sont réussis
 */
int lancer_tests(void){

    PROC processeur;
    INSTRUCTION instruction;
    char symbole[TAILLE_LABEL + 1];

    // Tests du simulateur
    printf("\n Simulateur \n");
    verifier("0x0280 = LDA 5", decoder(0x0280).operand == 5);
    verifier("0x0485 = STX 9 : mode interdit", validation(decoder(0x0485)) == ERR_ADDR_MODE);

    initialisation(&processeur);
    lecture_fichier(&processeur, "fichiers-binaire/addition.bin");
    execution(&processeur);
    execution(&processeur);
    verifier("addition.bin : ACC = 8", processeur.RG_ACC == 8);

    // Tests de l'assembleur
    printf("\n Assembleur \n");
    verifier("FOO : code inconnu", analyse_syntaxe("", "FOO", "1", &instruction, symbole) == ASM_ERR_CODE);
    verifier("trop5 : label trop long", est_label("trop5") == false);

    printf("\n%d tests réussis sur %d\n", reussis, total);

    if (reussis != total) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;

}
