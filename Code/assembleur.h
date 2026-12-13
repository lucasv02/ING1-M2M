/**
 * @file assembleur.h
 * @brief Types et prototypes de l'assembleur M2M
 */

#ifndef ASSEMBLEUR_H
#define ASSEMBLEUR_H

# include <stdbool.h>
# include <stdint.h>

# include "simulateur.h"

/**
 * @brief Taille maximale d'une ligne du fichier source (caractères, '\n' et '\0' compris)
 */
# define TAILLE_LIGNE 100

/**
 * @brief Nombre maximal de lignes (sans les commentaires) lues dans le fichier source
 */
# define MAX_LIGNES 100

/**
 * @brief Nombre de mnémoniques (opcodes 0 à 17)
 */
# define NB_MNEMONIQUES 18

/**
 * @brief Nombre de directives (DAT, VAR, CON)
 */
# define NB_DIRECTIVES 3

/**
 * @brief Opcode de la directive DAT (réserve des mots)
 */
# define OP_DAT (NB_MNEMONIQUES + 0)

/**
 * @brief Opcode de la directive VAR (un mot initialisé)
 */
# define OP_VAR (NB_MNEMONIQUES + 1)

/**
 * @brief Opcode de la directive CON (une constante)
 */
# define OP_CON (NB_MNEMONIQUES + 2)

/**
 * @brief Préfixes des modes d'adressage (défini dans simulateur.c)
 */
extern const char *PREFIXES_MODE[];

/**
 * @brief Déclaration des codes erreurs de l'analyse syntaxique
 */
typedef enum {
    ASM_ERR_NONE = 0,
    ASM_ERR_LABEL,     ///< Label invalide
    ASM_ERR_CODE,      ///< Instruction ou directive inconnue
    ASM_ERR_OPERANDE,  ///< Opérande invalide
    ASM_ERR_VALEUR,    ///< Valeur hors limites
    ASM_ERR_MODE,      ///< Mode d'adressage interdit pour cette instruction
    ASM_ERR_DEFINI,    ///< Label défini deux fois
    ASM_ERR_TABLE,     ///< Table des symboles pleine
    ASM_ERR_CON,       ///< Directive CON sans label
    ASM_ERR_DAT,       ///< Directive DAT qui réserve moins d'un mot
    ASM_ERR_MEMOIRE,   ///< Programme plus grand que la mémoire
    ASM_ERR_DEBUT,     ///< Programme qui ne commence pas par une instruction
    ASM_ERR_VIDE,      ///< Fichier sans instruction
    ASM_ERR_INCONNU    ///< Label utilisé mais jamais défini
} ERREURASM;

/**
 * @brief Le programme en cours d'assemblage
 */
typedef struct {
    INSTRUCTION instructions[TAILLE_MEMOIRE];                   // Instructions (AST)
    char operandes_label[TAILLE_MEMOIRE][TAILLE_LABEL + 1];     // Label utilisé comme opérande (même indice)
    int nb_instructions;                                        // Nombre d'instructions
    LABEL table_labels[TAILLE_MEMOIRE];                         // Table des symboles
    int nb_labels;                                              // Nombre de labels
    int adresse_courante;                                       // Adresse du prochain mot à réserver
} PROGRAMME;

// Step 4 : Analyse lexicale
bool verification_ligne(char *ligne);
int lecture_fichier_assembleur(const char *nom_fichier, char data[][TAILLE_LIGNE], int max);
void extraction_ligne(const char *ligne, char *label, char *code, char *operande);

// Step 5 : Analyse syntaxique
int trouver_opcode(const char *mot);
bool est_nombre(const char *mot);
bool est_label(const char *mot);
bool valeur_valide(int mode, long valeur);
int trouver_mode(const char *operande);
void affichage_erreur_asm(ERREURASM erreur);
ERREURASM analyse_syntaxe(const char *label, const char *code, const char *operande, INSTRUCTION *instruction, char *symbole);

// Step 6 : Liste des instructions (AST) et table des symboles
void initialisation_programme(PROGRAMME *programme);
bool chercher_label(const PROGRAMME *programme, const char *nom, int *valeur);
ERREURASM ajouter_label(PROGRAMME *programme, const char *nom, int valeur);
ERREURASM ajouter_ligne(PROGRAMME *programme, INSTRUCTION instruction, const char *symbole);
ERREURASM construire_programme(PROGRAMME *programme, char data[][TAILLE_LIGNE], int nb_lignes, int *ligne);
void affichage_programme(const PROGRAMME *programme);

// Step 7 : Assemblage
uint16_t encoder(INSTRUCTION instruction);
ERREURASM assemblage(const PROGRAMME *programme, uint16_t memoire[TAILLE_MEMOIRE], int *adresse);
bool ecriture_fichier_bin(const char *nom_fichier, const uint16_t memoire[], int nb_mots);
bool assembler_fichier(const char *nom_source, const char *nom_sortie);

#endif
