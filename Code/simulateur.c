#include "simulateur.h"

#include <stdio.h>


// Étape 5.1 - (25/11/2026)

// Fonction pour décoder une instruction
INSTRUCTION decode(uint16_t word)
{
    INSTRUCTION inst;

    inst.opcode  = word & 0x1F;          // bits 0 à 4
    inst.mode    = (word >> 5) & 0x3;    // bits 5 et 6
    inst.operand = (word >> 7) & 0x1FF;  // bits 7 à 15

    // opérande est signée sur 9 bits : au-dessus de 255 c'est négatif
    if (inst.operand > 255) {
        inst.operand = inst.operand - 512;
    }

    return inst;
}

// Vérifier que instruction correct
ERRORCODE validate(INSTRUCTION inst) {
    // Que 18 instructions (0 --> 17)
    if (inst.opcode > STP) {
        return ERR_CODE_OP;
    }

    // STA et STX écrivent en mémoire : pas de mode immédiat
    if ((inst.opcode == STA || inst.opcode == STX) && inst.mode == MODE_IMMEDIATE) {
        return ERR_ADDR_MODE;
    }

    // INP OUT et STP uniquement le mode immédiat
    if ((inst.opcode == INP || inst.opcode == OUT || inst.opcode == STP) && inst.mode != MODE_IMMEDIATE) {
        return ERR_ADDR_MODE;
    }

    return ERR_NONE;
}


// Étape 5.2 - (29/11/2026 - 30/11/2026)

// Fonction permettant d'initialiser notre processeur
void initialisation(PROC *p) {
    for (int i = 0; i < TAILLE_MEMOIRE; i++) {
        p->memoire[i] = 0;
    }
    p->RG_IR = 0;
    p->RG_ACC = 0;
    p->RG_XR = 0;
    p->RG_SR_N = false;
    p->RG_SR_Z = false;
    p->RG_SR_PC = 0;
}

// Lecture fichier binaire et ajout dans mémoire 512 mots max
// Renvoie false si le fichier ne s'ouvre pas
bool lecture_fichier(PROC *p, const char *nom_fichier) {
    FILE *fichier = fopen(nom_fichier, "rb");
    if (fichier == NULL) {
        perror("Erreur lors de l'ouverture du fichier");
        return false;
    }

    fread(p->memoire, sizeof(uint16_t), TAILLE_MEMOIRE, fichier);

    fclose(fichier);
    return true;
}

// Fonction permettant affichage registres
void affichage_etat(const PROC *p) {
    printf("PC = %d   IR = 0x%04X   ACC = %d   XR = %d   N = %d   Z = %d\n",
           p->RG_SR_PC, p->RG_IR, p->RG_ACC, p->RG_XR, p->RG_SR_N, p->RG_SR_Z);
}

// Tableau de constante pour l'affichage des instructions
const char *NOMS_OPCODE[] = {
    "LDA", "STA", "ADA", "SBA",
    "LDX", "STX", "ADX", "SBX",
    "CPA", "CPX",
    "BRI", "BZT", "BZF", "BNT", "BNF",
    "INP", "OUT",
    "STP"
};

// Tableau de constante de chaque mode d'adressage : immédiat, direct (&), indirect (*), indexé (#)
const char *PREFIXES_MODE[] = { "", "&", "*", "#" };

// Fonction permettant d'afficher l'instruction en cours sous forme assembleur (ex. "ADA &9")
void affichage_symbolique(const PROC *p) {
    uint16_t rg_ir = p->RG_IR;
    INSTRUCTION instruct = decode(rg_ir);

    // Code op inexistant : pas de nom dans le tableau (NOMS_OPCODE n'a que 18 cases)
    if (instruct.opcode > STP) {
        printf("Instruction : ??? (code op %d)\n", instruct.opcode);
        return;
    }

    printf("Instruction : %s %s%d\n",
           NOMS_OPCODE[instruct.opcode], PREFIXES_MODE[instruct.mode], instruct.operand);
}

// Gestion codes erreurs
void affichage_erreur(ERRORCODE err) {
    switch (err) {
        case ERR_NONE:      printf("Pas d'erreur\n"); break;
        case ERR_CODE_OP:   printf("Erreur CODE-OP : code operation inconnu\n"); break;
        case ERR_ADDR_MODE: printf("Erreur ADDR-MODE : mode d'adressage interdit\n"); break;
        case ERR_ADDRESS:   printf("Erreur ADDRESS : adresse hors memoire\n"); break;
        case ERR_OVERFLOW:  printf("Erreur OVERFLOW : debordement\n"); break;
    }
}

// Calcule adresse visée par opérande 
ERRORCODE resolution_ecriture(const PROC *p, INSTRUCTION inst, int *adresse)
{
    // Ici opérande est une adresse (0 à 511) jamais négative :
    int champ = inst.operand;
    if (champ < 0) {
        champ = champ + 512;
    }

    if (inst.mode == MODE_DIRECT) {           // &5 adresse 5
        *adresse = champ;
    } else if (inst.mode == MODE_INDIRECT) {  // *5 adresse est dans memoire[5]
        *adresse = p->memoire[champ];
    } else {                                  // #5 adresse 5 + XR
        *adresse = champ + p->RG_XR;
    }

    if (*adresse < 0 || *adresse >= TAILLE_MEMOIRE) {
        return ERR_ADDRESS;
    }
    return ERR_NONE;
}

// Calcule valeur opérande selon le mode d'adressage
ERRORCODE resolution_lecture(const PROC *p, INSTRUCTION inst, int *valeur) {
    // Mode immédiat : valeur est l'opérande 
    if (inst.mode == MODE_IMMEDIATE) {
        *valeur = inst.operand;
        return ERR_NONE;
    }

    // autres modes on calcule l'adresse puis on lit la mémoire
    int adresse;
    ERRORCODE err = resolution_ecriture(p, inst, &adresse);
    if (err != ERR_NONE) {
        return err;
    }
    *valeur = (int16_t) p->memoire[adresse];   // lu comme nombre signé
    return ERR_NONE;
}

// N = résultat négatif Z = résultat nul
void update_NZ(PROC *p, int resultat) {
    p->RG_SR_N = (resultat < 0);
    p->RG_SR_Z = (resultat == 0);
}

// Exécute instruction qui est à l'adresse PC
ERRORCODE execution(PROC *p) {
    int valeur = 0;     // valeur de l'opérande 
    int adresse = 0;    // adresse où écrire 
    int resultat;       // résultat d'un calcul avant de check qu'il tient sur 16 bits
    ERRORCODE err;

    // 1--> Charger l'instruction dans IR
    if (p->RG_SR_PC >= TAILLE_MEMOIRE) {
        return ERR_ADDRESS;
    }
    p->RG_IR = p->memoire[p->RG_SR_PC];

    // 2--> Décoder et valider
    INSTRUCTION inst = decode(p->RG_IR);
    err = validate(inst);
    if (err != ERR_NONE) {
        return err;
    }

    // 3--> Passer à la next instruction
    p->RG_SR_PC = p->RG_SR_PC + 1;

    // 4--> Trouver l'adresse (STA, STX) ou la valeur (les autres)
    if (inst.opcode == STA || inst.opcode == STX) {
        err = resolution_ecriture(p, inst, &adresse);
    } else {
        err = resolution_lecture(p, inst, &valeur);
    }
    if (err != ERR_NONE) {
        return err;
    }

    // 5--> Faire l'opération
    switch (inst.opcode) {
        case LDA:   // ACC = valeur
            p->RG_ACC = valeur;
            update_NZ(p, p->RG_ACC);
            break;

        case STA:   // memoire[adresse] = ACC
            p->memoire[adresse] = p->RG_ACC;
            break;

        case ADA:   // ACC = ACC + valeur
            resultat = p->RG_ACC + valeur;
            if (resultat > 32767 || resultat < -32768) {
                return ERR_OVERFLOW;
            }
            p->RG_ACC = resultat;
            update_NZ(p, p->RG_ACC);
            break;

        case SBA:   // ACC = ACC - valeur
            resultat = p->RG_ACC - valeur;
            if (resultat > 32767 || resultat < -32768) {
                return ERR_OVERFLOW;
            }
            p->RG_ACC = resultat;
            update_NZ(p, p->RG_ACC);
            break;

        case LDX:   // XR = valeur
            p->RG_XR = valeur;
            update_NZ(p, p->RG_XR);
            break;

        case STX:   // memoire[adresse] = XR
            p->memoire[adresse] = p->RG_XR;
            break;

        case ADX:   // XR = XR + valeur
            resultat = p->RG_XR + valeur;
            if (resultat > 32767 || resultat < -32768) {
                return ERR_OVERFLOW;
            }
            p->RG_XR = resultat;
            update_NZ(p, p->RG_XR);
            break;

        case SBX:   // XR = XR - valeur
            resultat = p->RG_XR - valeur;
            if (resultat > 32767 || resultat < -32768) {
                return ERR_OVERFLOW;
            }
            p->RG_XR = resultat;
            update_NZ(p, p->RG_XR);
            break;

        case CPA:   // compare ACC et valeur ACC change pas
            update_NZ(p, p->RG_ACC - valeur);
            break;

        case CPX:   // compare XR et valeur XR change pas
            update_NZ(p, p->RG_XR - valeur);
            break;

        case BRI:   // saute toujours
            p->RG_SR_PC = valeur;
            break;

        case BZT:   // saute si Z = 1
            if (p->RG_SR_Z == true) {
                p->RG_SR_PC = valeur;
            }
            break;

        case BZF:   // saute si Z = 0
            if (p->RG_SR_Z == false) {
                p->RG_SR_PC = valeur;
            }
            break;

        case BNT:   // saute si N = 1
            if (p->RG_SR_N == true) {
                p->RG_SR_PC = valeur;
            }
            break;

        case BNF:   // saute si N = 0
            if (p->RG_SR_N == false) {
                p->RG_SR_PC = valeur;
            }
            break;

        case INP:   // ACC = nombre tapé au clavier
            printf("Entrer un nombre : ");
            scanf("%d", &valeur);
            if (valeur > 32767 || valeur < -32768) {
                return ERR_OVERFLOW;
            }
            p->RG_ACC = valeur;
            update_NZ(p, p->RG_ACC);
            break;

        case OUT:   // affichage ACC
            printf("Sortie : %d\n", p->RG_ACC);
            break;

        case STP:   // ACC = code de fin - arrêt est fait dans le main
            p->RG_ACC = valeur;
            update_NZ(p, p->RG_ACC);
            break;
    }

    return ERR_NONE;
}