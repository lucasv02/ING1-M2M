# include <stdio.h>
# include <stdlib.h>
# include <stdint.h>
# include <stdbool.h>
# include "instruction.h"

# define TAILLE_MEMOIRE 512

typedef struct {
    uint16_t RG_IR;
    int16_t RG_ACC; // Type signé pour la gestion du négatif
    int16_t RG_XR; // Idem
    bool RG_SR_N; // N et Z sont encodés sur 1 bits (1 ou 0)
    bool RG_SR_Z;
    uint16_t RG_SR_PC;
    uint16_t memoire[TAILLE_MEMOIRE];
} PROC;

void initialisation(PROC *p) {

    // Intialisation de la mémoire
    for (int i=0; i < TAILLE_MEMOIRE; i++){
        p -> memoire[i] = 0;
    }

    p -> RG_IR = 0;
    p -> RG_ACC = 0;
    p -> RG_XR = 0;
    p -> RG_SR_N = false;
    p -> RG_SR_Z = false;
    p -> RG_SR_PC = 0;
}

int main (void){
    FILE *fichier = fopen("fichiers-binaire/addition.bin", "rb");
    if (fichier == NULL){
        perror("Erreur lors de l'ouverture du fichier");
        return EXIT_FAILURE;
    }

    printf("[RUN] Execution\n");
    uint8_t octets[2];
    while (fread(octets, sizeof octets, 1, fichier) == 1) {
        uint16_t ligne = (uint16_t)(((uint16_t)octets[0] << 8) | octets[1]);
        INSTRUCTION instruction = decode(ligne);
        printf("0x%04X : opcode=%d mode=%d operande=%d\n",
               ligne, instruction.opcode, instruction.mode, instruction.operand);
    }

    fclose(fichier);
    return EXIT_SUCCESS;
}
