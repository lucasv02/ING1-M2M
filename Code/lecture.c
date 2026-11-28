# include <stdio.h>
# include <stdlib.h>
# include <stdint.h>

# define TAILLE_MEMOIRE 512

// Une instruction en 3 parties
typedef struct {
    uint16_t RG_IR;
    uint16_t RG_ACC;
    uint16_t RG_XR;
    uint16_t RE_SR;
    uint16_t memoire[TAILLE_MEMOIRE];
} MACHINE;



int main (void){
    FILE *fichier = fopen("fichiers-binaire/addition.bin", "rb");
    if (fichier == NULL){
        perror("Erreur lors de l'ouverture du fichier");
        return EXIT_FAILURE;
    }

    uint16_t ligne; 
    while (fread(&ligne, sizeof(ligne), 1 , fichier) == 1 ){
        printf("0x%04X\n", ligne);
    }

    fclose(fichier);
    return EXIT_SUCCESS;
}

