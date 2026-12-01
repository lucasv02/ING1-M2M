#ifndef SIMULATEUR_H
#define SIMULATEUR_H

#include <stdbool.h>
#include <stdint.h>

#define TAILLE_MEMOIRE 512

// Les 18 instructions : chaque nom vaut le numéro de son code op
typedef enum {
    LDA = 0, STA = 1, ADA = 2, SBA = 3,
    LDX = 4, STX = 5, ADX = 6, SBX = 7,
    CPA = 8, CPX = 9,
    BRI = 10, BZT = 11, BZF = 12, BNT = 13, BNF = 14,
    INP = 15, OUT = 16,
    STP = 17
} OPCODE;

// Les 4 modes d'adressage
typedef enum {
    MODE_IMMEDIATE = 0,
    MODE_DIRECT = 1,
    MODE_INDIRECT = 2,
    MODE_INDEXED = 3
} ADDRMODE;

// Les codes d'erreur (déroutements de l'annexe A.5)
typedef enum {
    ERR_NONE = 0,
    ERR_CODE_OP,
    ERR_ADDR_MODE,
    ERR_ADDRESS,
    ERR_OVERFLOW
} ERRORCODE;

// Une instruction décodée en 3 parties
typedef struct {
    int opcode;     // bits 0 à 4
    int mode;       // bits 5 et 6
    int operand;    // bits 7 à 15, signé (-256 à +255)
} INSTRUCTION;

// La machine M2M : registres + mémoire
typedef struct {
    uint16_t RG_IR;                     // instruction en cours
    int16_t RG_ACC;                     // accumulateur (signé : il peut être négatif)
    int16_t RG_XR;                      // registre d'index (signé)
    bool RG_SR_N;                       // N : dernier résultat négatif
    bool RG_SR_Z;                       // Z : dernier résultat nul
    uint16_t RG_SR_PC;                  // compteur ordinal : adresse de la prochaine instruction
    uint16_t memoire[TAILLE_MEMOIRE];   // 512 mots de 16 bits
} PROC;

// Step 1 (5.1) : décodage
INSTRUCTION decode(uint16_t word);
ERRORCODE validate(INSTRUCTION inst);

// Step 2 (5.2) : machine et exécution
void initialisation(PROC *p);
bool lecture_fichier(PROC *p, const char *nom_fichier);
void affichage_etat(const PROC *p);
void affichage_symbolique(const PROC *p);
void affichage_erreur(ERRORCODE err);
ERRORCODE resolution_ecriture(const PROC *p, INSTRUCTION inst, int *adresse);
ERRORCODE resolution_lecture(const PROC *p, INSTRUCTION inst, int *valeur);
void update_NZ(PROC *p, int resultat);
ERRORCODE execution(PROC *p);

#endif
