#ifndef SIMULATEUR_H
#define SIMULATEUR_H

# include <stdbool.h>
# include <stdint.h>

// Taille de la mémoire de notre processeur
# define TAILLE_MEMOIRE 512

// @Typedef : Enum
// Gestion des OPCODE
typedef enum {
    LDA = 0, STA = 1, ADA = 2, SBA = 3,
    LDX = 4, STX = 5, ADX = 6, SBX = 7,
    CPA = 8, CPX = 9,
    BRI = 10, BZT = 11, BZF = 12, BNT = 13, BNF = 14,
    INP = 15, OUT = 16,
    STP = 17
} OPCODE; 

// @TypeDef : Enum
// Gestion des modes d'addressages
typedef enum {
    MODE_IMMEDIATE = 0,
    MODE_DIRECT = 1,
    MODE_INDIRECT = 2,
    MODE_INDEXED = 3,
} ADDRMODE;

// @TypeDef : Structure
// Déclaration de la structure instruction
typedef struct {
    int opcode;  // Bits (0-4)
    int mode;    // Bites (5-6)
    int operand; // Bits (7-15) signé (-256 +255)
}INSTRUCTION;

// @TypeDef : Enum
// Déclaration des codes erreurs
typedef enum {
    ERR_NONE = 0,
    ERR_CODE_OP,
    ERR_ADDR_MODE,
    ERR_ADDRESS,
    ERR_OVERFLOW
} ERRORCODE;

// @TypeDef : Structure
// Déclaration du processeur (registre + mémoire)
typedef struct {
    uint16_t RG_IR;                     // Instruction en cours
    int16_t RG_ACC;                     // Accumulateur signé (Il peux être négatif et positif)
    int16_t RG_XR;                      // Registre d'index (signé)
    bool RG_SR_N;                       // N : Dernier résultat négatif
    bool RG_SR_Z;                       // Z : Dernier résultat nul
    uint16_t RG_SR_PC;                  // Compteur ordinal : adresse de la prochaine instruction
    uint16_t memoire[TAILLE_MEMOIRE];   // 512 mots de 16 bits
} PROC;

// Étape 5.1 (Décodage et validation d'un mot)
INSTRUCTION decoder(uint16_t mot);
ERRORCODE validation(INSTRUCTION instruct);

// Étape 5.2 (Initiation et exécution)

// Fonction d'affichage
void affichage_etat(PROC *processeur);
void affichage_instruction(PROC *processeur);
void affichage_erreur(ERRORCODE erreur);

// Fonction d'initialisation et dépendances
void initialisation(PROC *processeur);
bool lecture_fichier(PROC *processeur, const char *nom_fichier);
ERRORCODE resolution_adressage(PROC *processeur, INSTRUCTION instruction, int *adresse);
ERRORCODE resolution_valeur(PROC *processeur, INSTRUCTION instruction, int *valeur);
void calcul_NZ(PROC *processeur, int resultat);

// Fonction d'exécution
ERRORCODE execution(PROC *processeur);

#endif