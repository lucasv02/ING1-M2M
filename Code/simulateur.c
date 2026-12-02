# include <stdio.h>

# include "simulateur.h"

// @Constante
// Tableau de constante de chaque mode d'adressage : immédiat, direct (&), indirect (*), indexé (#)
const char *PREFIXES_MODE[] = { "", "&", "*", "#" };

// @Constante
// Tableau de constante pour l'affichage des instructions
const char *NOMS_OPCODE[] = {
    "LDA", "STA", "ADA", "SBA",
    "LDX", "STX", "ADX", "SBX",
    "CPA", "CPX",
    "BRI", "BZT", "BZF", "BNT", "BNF",
    "INP", "OUT",
    "STP"
};

// @Fonction
// Cette fonction permet de décoder un mot et renvoie un variable du type INSTRUCTION
INSTRUCTION decoder(uint16_t mot){

    INSTRUCTION instruction;

    // Découpage du mot en fonction de la documentation
    instruction.opcode = mot & 0x1F; // Bits (0-4)
    instruction.mode = (mot >> 5) & 0x3; // Bits (5-6)
    instruction.operand = (mot >> 7) & 0x1FF; // Bits (7-15)

    // Gestion de l'opérand pouvant être négatif
    if (instruction.operand > 255){
        instruction.operand = instruction.operand - 512;
    }

    // Renvoie de notre élément instruction
    return instruction;

}

// @Fonction
// Cette fonction permet de valider que l'instruction soit valide
ERRORCODE validation(INSTRUCTION instruction){

    // Gestion du cas ou l'OPCODE est supérieur à 18
    if (instruction.opcode > STP){
        return ERR_CODE_OP;
    }

    // STA et STX s'écrivent en mémoire (cf page 5) : Pas de mode immédiat
    if ((instruction.opcode == STA || instruction.opcode == STX) && instruction.mode == MODE_IMMEDIATE) {
        return ERR_ADDR_MODE;
    }

    // INP OUT et STP uniquement en mode immédiat (cf page 5)
    if ((instruction.opcode == INP || instruction.opcode == STP || instruction.opcode == OUT ) && instruction.mode != MODE_IMMEDIATE){
        return ERR_ADDR_MODE;
    }

    return ERR_NONE;
}

// @Fonction
// Cette fonction permet d'intialiser le processeur
void initialisation(PROC *processeur){

    // Intialisation des registres et de la mémoire
    for (int i = 0; i < TAILLE_MEMOIRE; i++) {
        processeur->memoire[i] = 0;
    }
    processeur->RG_IR = 0;
    processeur->RG_ACC = 0;
    processeur->RG_XR = 0;
    processeur->RG_SR_N = false;
    processeur->RG_SR_Z = false;
    processeur->RG_SR_PC = 0;

}

// @Fonction
// Cette fonction permet d'afficher l'état des registres à un instant t
void affichage_etat(PROC *processeur){

    printf(
        "PC = %d   IR = 0x%04X   ACC = %d   XR = %d   N = %d   Z = %d\n",
        processeur->RG_SR_PC, 
        processeur->RG_IR, 
        processeur->RG_ACC, 
        processeur->RG_XR, 
        processeur->RG_SR_N, 
        processeur->RG_SR_Z);
}

// @Fonction
// Cette fonction permet l'affichage de l'instruction en cours
void affichage_instruction(PROC *processeur){

    // Récupération de l'instruction
    uint16_t RG_IR = processeur->RG_IR;
    INSTRUCTION instruction = decoder(RG_IR);

    // Gestion du cas ou le OPCODE n'existe pas
    if (instruction.opcode > STP){
        printf("L'instruction est invalide (OPCODE %d invalide)\n", instruction.opcode);
        return;
    }

    printf("Instruction : %s %s%d\n",
        NOMS_OPCODE[instruction.opcode], 
        PREFIXES_MODE[instruction.mode], 
        instruction.operand);
}

// @Fonction
// Affichage d'un code erreur
void affichage_erreur(ERRORCODE erreur) {

    switch (erreur) {
        case ERR_NONE:      
            printf("Pas d'erreur\n"); 
            break;
        case ERR_CODE_OP:   
            printf("Erreur CODE-OP : code operation inconnu\n");
            break;
        case ERR_ADDR_MODE: 
            printf("Erreur ADDR-MODE : mode d'adressage interdit\n"); 
            break;
        case ERR_ADDRESS:   
            printf("Erreur ADDRESS : adresse hors memoire\n"); 
            break;
        case ERR_OVERFLOW:  
            printf("Erreur OVERFLOW : debordement\n"); 
            break;
    }

}

// @Fonction
// Cette fonction permet de calculer l'adresse visé par l'opérande
ERRORCODE resolution_adressage(PROC *processeur, INSTRUCTION instruction, int *adresse){

    int operand = instruction.operand;

    // Par défault l'opérand est sur (-256 à +255) or ici nous avons besoin d'être sur du positif
    if (operand < 0){
        operand = operand + 512;
    }

    // Gestion du cas ou le mode est direct et indirect
    if (instruction.mode ==  MODE_DIRECT){
        *adresse = operand;
    }  else if (instruction.mode == MODE_INDIRECT) {
        *adresse = processeur -> memoire[operand];
    } else {
        *adresse = operand + processeur ->RG_XR;
    }

    // Gestion du cas ou l'adresse est incorrect
    if (*adresse < 0 || *adresse >= TAILLE_MEMOIRE){
        return ERR_ADDRESS;
    }

    return ERR_NONE;
}

// @Fonction
// Cette fonction permet de calculer la valeur de l'opérande selon le mode d'adressage
ERRORCODE resolution_valeur(PROC *processeur, INSTRUCTION instruction, int *valeur){
    
    // Gestion du mode immédiat
    if (instruction.mode == MODE_IMMEDIATE){
        *valeur = instruction.operand;
        return ERR_NONE;
    }

    // Gestion des autres cas
    int adresse;
    ERRORCODE erreur = resolution_adressage(processeur, instruction, &adresse);
    // Gestion du cas d'erreur dans la résolution de l'adresse
    if (erreur != ERR_NONE){
        return erreur;
    }

    *valeur = (int16_t) processeur->memoire[adresse];
    return ERR_NONE;
}

// @Fonction
// Cette fonction permet de recalculer N et Z en fonction du résultat
void calcul_NZ(PROC *processeur, int resultat) {

    // Cas 1 N = 1 si R < 0
    if (resultat < 0){
        processeur->RG_SR_N = true;
    } else {
        processeur->RG_SR_N = false;
    }

    // Cas 2 Z = 1 si R = 0
    if (resultat == 0){
        processeur -> RG_SR_Z = true;
    } else {
        processeur -> RG_SR_Z = false;
    }

}

// @Fonction
// Cette fonction permet d'executer le code
ERRORCODE execution(PROC *processeur){

    int operante = 0;   // valeur de l'opérande
    int adresse = 0;    // adresse ou l'on va écrire
    int resultat;       // résultat d'un calcul

    ERRORCODE erreur;

    // Étape 1 : Charger l'instruction dans IR
    if (processeur->RG_SR_PC >= TAILLE_MEMOIRE){
        // Gestion des cas erreur mémoire
        return ERR_ADDRESS;
    } processeur -> RG_IR = processeur -> memoire[processeur -> RG_SR_PC];

    // Étape 2 : Décoder l'instruction et valider
    INSTRUCTION instruction = decoder(processeur->RG_IR);
    erreur = validation(instruction);
    if (erreur != ERR_NONE) {
        return erreur;
    }

    // Étape 3 : Passer à la prochaine instruction
    processeur->RG_SR_PC = processeur -> RG_SR_PC + 1;

    // Étape 4 : Trouver l'adresse ou la valeur de l'opérande
    if (instruction.opcode == STA || instruction.opcode == STX){
        erreur = resolution_adressage(processeur, instruction, &adresse);
    } else {
        erreur = resolution_valeur(processeur, instruction, &operante);
    }
    
    if (erreur != ERR_NONE){
        return erreur;
    }

    // Étape 5 : Faire l'opération
    switch (instruction.opcode) {
        
        // LDA : ACC = valeur de l'opérande
        case LDA : processeur -> RG_ACC = operante; calcul_NZ(processeur, processeur -> RG_ACC); break;
        
        // STA : memoire[adresse] = ACC
        case STA : processeur -> memoire[adresse] = processeur -> RG_ACC; break;
        
        // ADA : ACC = ACC + valeur de l'opérande
        case ADA :
            resultat = processeur -> RG_ACC + operante;
            if (resultat > 32767 || resultat < -32768){
                return ERR_OVERFLOW;
            }
            processeur -> RG_ACC = resultat;
            calcul_NZ(processeur, processeur -> RG_ACC);
            break;

        // SBA : ACC = ACC - valeur de l'opérande
        case SBA :
            resultat = processeur -> RG_ACC - operante;
            if (resultat > 32767 || resultat < -32768){
                return ERR_OVERFLOW;
            }
            processeur -> RG_ACC = resultat;
            calcul_NZ(processeur, processeur -> RG_ACC);
            break;

        // LDX : XR = valeur de l'opérande
        case LDX :
            processeur -> RG_XR = operante;
            calcul_NZ(processeur, processeur -> RG_XR);
            break;

        // STX : memoire[adresse] = XR
        case STX :
            processeur -> memoire[adresse] = processeur -> RG_XR;
            break;

        // ADX : XR = XR + valeur de l'opérande
        case ADX :
            resultat = processeur -> RG_XR + operante;
            if (resultat > 32767 || resultat < -32768){
                return ERR_OVERFLOW;
            }
            processeur -> RG_XR = resultat;
            calcul_NZ(processeur, processeur -> RG_XR);
            break;

        // SBX : XR = XR - valeur de l'opérande
        case SBX :
            resultat = processeur -> RG_XR - operante;
            if (resultat > 32767 || resultat < -32768){
                return ERR_OVERFLOW;
            }
            processeur -> RG_XR = resultat;
            calcul_NZ(processeur, processeur -> RG_XR);
            break;

        // CPA : compare ACC et l'opérande (N et Z seulement, ACC ne change pas)
        case CPA :
            calcul_NZ(processeur, processeur -> RG_ACC - operante);
            break;

        // CPX : compare XR et l'opérande (N et Z seulement, XR ne change pas)
        case CPX :
            calcul_NZ(processeur, processeur -> RG_XR - operante);
            break;

        // BRI : branchement inconditionnel
        case BRI :
            processeur -> RG_SR_PC = operante;
            break;

        // BZT : branchement si Z = 1
        case BZT :
            if (processeur -> RG_SR_Z == true){
                processeur -> RG_SR_PC = operante;
            }
            break;

        // BZF : branchement si Z = 0
        case BZF :
            if (processeur -> RG_SR_Z == false){
                processeur -> RG_SR_PC = operante;
            }
            break;

        // BNT : branchement si N = 1
        case BNT :
            if (processeur -> RG_SR_N == true){
                processeur -> RG_SR_PC = operante;
            }
            break;

        // BNF : branchement si N = 0
        case BNF :
            if (processeur -> RG_SR_N == false){
                processeur -> RG_SR_PC = operante;
            }
            break;

        // INP : ACC = nombre saisi au clavier (l'opérande est le port, seul le port 0 existe)
        case INP :
            printf("Entrer un nombre : ");
            if (scanf("%d", &resultat) != 1){
                return ERR_OVERFLOW;    // saisie illisible : pas de valeur représentable
            }
            if (resultat > 32767 || resultat < -32768){
                return ERR_OVERFLOW;
            }
            processeur -> RG_ACC = resultat;
            calcul_NZ(processeur, processeur -> RG_ACC);
            break;

        // OUT : affiche ACC à l'écran (port 0)
        case OUT :
            printf("Sortie : %d\n", processeur -> RG_ACC);
            break;

        // STP : ACC = code de statut (l'opérande), l'arrêt est géré par le client
        case STP :
            processeur -> RG_ACC = operante;
            calcul_NZ(processeur, processeur -> RG_ACC);
            break;

    }

    return ERR_NONE;

}

// @Fonction
// Cette fonction permet de charger un fichier binaire dans la mémoire (512 mots de 16 bits max)
// Chaque mot est stocké sur 2 octets, l'octet de poids faible en premier
// Renvoie false si le fichier est inutilisable
bool lecture_fichier(PROC *processeur, const char *nom_fichier){

    FILE *fichier = fopen(nom_fichier, "rb");
    if (fichier == NULL){
        perror("Erreur lors de l'ouverture du fichier");
        return false;
    }

    int nb_mots = 0;
    while (nb_mots < TAILLE_MEMOIRE){

        int poids_faible = fgetc(fichier);
        if (poids_faible == EOF){
            break;      // fin normale du fichier
        }

        int poids_fort = fgetc(fichier);
        if (poids_fort == EOF){
            printf("Erreur : le fichier %s a un nombre impair d'octets\n", nom_fichier);
            fclose(fichier);
            return false;
        }

        processeur -> memoire[nb_mots] = (uint16_t) (poids_faible | (poids_fort << 8));
        nb_mots = nb_mots + 1;
    }

    // Mémoire pleine mais il reste des octets : le programme ne tient pas
    if (nb_mots == TAILLE_MEMOIRE && fgetc(fichier) != EOF){
        printf("Erreur : le programme dépasse %d mots\n", TAILLE_MEMOIRE);
        fclose(fichier);
        return false;
    }

    fclose(fichier);
    return true;
}

