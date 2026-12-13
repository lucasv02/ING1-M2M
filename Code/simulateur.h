/**
 * @file simulateur.h
 * @brief Types et prototypes du simulateur M2M
 */

#ifndef SIMULATEUR_H
#define SIMULATEUR_H

# include <stdbool.h>
# include <stdint.h>

/**
 * @brief Taille de la mémoire de notre processeur
 */
# define TAILLE_MEMOIRE 512

/**
 * @brief Gestion des OPCODE
 */
typedef enum {
    LDA = 0, STA = 1, ADA = 2, SBA = 3,
    LDX = 4, STX = 5, ADX = 6, SBX = 7,
    CPA = 8, CPX = 9,
    BRI = 10, BZT = 11, BZF = 12, BNT = 13, BNF = 14,
    INP = 15, OUT = 16,
    STP = 17
} OPCODE;

/**
 * @brief Gestion des modes d'adressage
 */
typedef enum {
    MODE_IMMEDIATE = 0,     ///< Valeur directe
    MODE_DIRECT = 1,        ///< Contenu de l'adresse (&)
    MODE_INDIRECT = 2,      ///< Contenu de l'adresse contenue à l'adresse (*)
    MODE_INDEXED = 3        ///< Adresse + registre d'index (#)
} ADDRMODE;

/**
 * @brief Taille maximale du nom d'un label (1 à 4 caractères alphanumériques)
 */
# define TAILLE_LABEL 4

/**
 * @brief Déclaration d'un label (assembleur.c) : son nom et l'adresse qu'il désigne
 */
typedef struct {
    char nom[TAILLE_LABEL + 1];     ///< Nom du label
    int adresse;                    ///< Adresse du label (pour CON : valeur de la constante)
} LABEL;

/**
 * @brief Déclaration de la structure instruction
 */
typedef struct {
    int opcode;     ///< Bits (0-4)
    int mode;       ///< Bits (5-6)
    int operand;    ///< Bits (7-15) signé (-256 +255)
    LABEL label;    ///< Label de l'instruction (assembleur.c), nom vide s'il n'y en a pas
} INSTRUCTION;

/**
 * @brief Déclaration des codes erreurs
 */
typedef enum {
    ERR_NONE = 0,   ///< Pas d'erreur
    ERR_CODE_OP,    ///< OPCODE invalide
    ERR_ADDR_MODE,  ///< Mode d'adressage interdit
    ERR_ADDRESS,    ///< Adresse hors mémoire
    ERR_OVERFLOW    ///< Débordement
} ERRORCODE;

/**
 * @brief Déclaration du processeur (registre + mémoire)
 */
typedef struct {
    uint16_t RG_IR;                    ///< Instruction en cours
    int16_t RG_ACC;                    ///< Accumulateur signé (Il peux être négatif et positif)
    int16_t RG_XR;                     ///< Registre d'index (signé)
    bool RG_SR_N;                      ///< N : Dernier résultat négatif
    bool RG_SR_Z;                      ///< Z : Dernier résultat nul
    uint16_t RG_SR_PC;                 ///< Compteur ordinal : adresse de la prochaine instruction
    uint16_t memoire[TAILLE_MEMOIRE];  ///< 512 mots de 16 bits
} PROC;

// Section 5.1 : Décodage et validation d'un mot
INSTRUCTION decoder(uint16_t mot);
ERRORCODE validation(INSTRUCTION instruct);

// Section 5.2 : Initialisation et exécution

// Fonctions d'affichage
void affichage_etat(PROC *processeur);
void affichage_instruction(PROC *processeur);
void affichage_erreur(ERRORCODE erreur);

// Fonctions d'initialisation et dépendances
void initialisation(PROC *processeur);
bool lecture_fichier(PROC *processeur, const char *nom_fichier);
ERRORCODE resolution_adressage(PROC *processeur, INSTRUCTION instruction, int *adresse);
ERRORCODE resolution_valeur(PROC *processeur, INSTRUCTION instruction, int *valeur);
void calcul_NZ(PROC *processeur, int resultat);

// Fonction d'exécution
ERRORCODE execution(PROC *processeur);
ERRORCODE executer_programme(PROC *processeur, bool affichage);

#endif
