/**
 * @file assembleur.c
 * @brief Assembleur M2M : lit un fichier .m2m et produit un fichier binaire
 */

# include <stdio.h>
# include <stdbool.h>
# include <ctype.h>
# include <stdlib.h>
# include <string.h>

# include "simulateur.h"
# include "assembleur.h"

/**
 * @brief Liste des mnémoniques (la position dans le tableau = l'opcode)
 */
const char *MNEMONIQUES[NB_MNEMONIQUES] = {
    "LDA", "STA", "ADA", "SBA",
    "LDX", "STX", "ADX", "SBX",
    "CPA", "CPX",
    "BRI", "BZT", "BZF", "BNT", "BNF",
    "INP", "OUT",
    "STP"
};

/**
 * @brief Liste des directives (opcode = NB_MNEMONIQUES + la position dans le tableau)
 */
const char *DIRECTIVES[NB_DIRECTIVES] = { "DAT", "VAR", "CON" };

// Step 4 : Analyse lexicale

/**
 * @brief L'objectif de cette fonction est de pouvoir parcourir une ligne et vérifier s'il s'agit d'un commentaire ou d'une ligne vide
 *
 * @param ligne Ligne du fichier
 * @return true si la ligne est vide ou si c'est un commentaire
 */
bool verification_ligne(char *ligne){

    // Placement de notre curseur au début des caracteurs
    while (isspace(*ligne)) {
        ligne++;
    }

    // Renvoie de true si la ligne est vide ou si y'a une étoile (symbole du commentaire)
    if (*ligne == '\0') {
        return true;
    }

    if (*ligne == '*') {
        return true;
    }

    // Renvoie false dans les autres cas (ligne valide)
    return false;

}

/**
 * @brief Stockage des lignes non commentées dans data, renvoie leur nombre (-1 si erreur)
 *
 * @param nom_fichier Chemin du fichier
 * @param data        Reçoit les lignes non commentées
 * @param max         Nombre maximal de lignes
 * @return Nombre de lignes stockées, -1 en cas d'erreur
 */
int lecture_fichier_assembleur(const char *nom_fichier, char data[][TAILLE_LIGNE], int max){

    char ligne[TAILLE_LIGNE];
    int compteur = 0;

    // Ouverture du fichier passé en paramètre
    FILE *fichier = fopen(nom_fichier, "r");
    if (fichier == NULL){
        perror("Impossible d'ouvrir le fichier");
        return -1;
    }

    // On lit notre fichier ligne par ligne jusqu'à la fin
    while (fgets(ligne, TAILLE_LIGNE, fichier) != NULL){

        // Arrêter la lecture si le tableau est plein
        if (compteur == max){
            printf("Nombre maximal de lignes atteint (max = %d).\n", max);
            break;
        }

        // Si ce n'est pas commentaire ou une ligne vide, on copie la ligne et incrémente le compteur
        if (!verification_ligne(ligne)){
            strcpy(data[compteur], ligne);
            compteur++;
        }
    }

    fclose(fichier);
    return compteur;

}

/**
 * @brief Extrait d'une ligne le label (vide si absent), le code opération et l'opérande, le reste = commentaire.
 *
 * @param ligne    Ligne du fichier
 * @param label    Reçoit le label (vide s'il n'y en a pas)
 * @param code     Reçoit le code opération
 * @param operande Reçoit l'opérande
 */
void extraction_ligne(const char *ligne, char *label, char *code, char *operande){
    
    // Instanciation des éléments comme vide
    label[0] = '\0';
    code[0] = '\0';
    operande[0] = '\0';

    // Cas ou il n'y as pas de label
    if (isspace(ligne[0])) {
        // Lit les 2 premiers mots, on ignore le reste (utilisant de sscanf avec comme entrée notre ligne)
        sscanf(ligne, "%s %s", code, operande);

    } 
        // Commence par un caractère : c'est un label
        else {
        // Lit les 3 premiers mots, on ignore le reste
        sscanf(ligne, "%s %s %s", label, code, operande);
    }

}

// Step 5 : Analyse syntaxique

/**
 * @brief Renvoie l'opcode du mnémonique ou de la directive, ou -1 s'il n'existe pas
 *
 * @param mot Mot à tester
 * @return L'opcode, ou -1 s'il n'existe pas
 */
int trouver_opcode(const char *mot){

    // Parcours de notre tableau de mnemoniques
    for (int i = 0; i < NB_MNEMONIQUES; i++) {
        if (strcmp(mot, MNEMONIQUES[i]) == 0) {
            return i;
        }
    }

    // Parcours de notre tableau de directives
    for (int i = 0; i < NB_DIRECTIVES; i++) {
        if (strcmp(mot, DIRECTIVES[i]) == 0) {
            return NB_MNEMONIQUES + i;
        }
    }
    return -1;

}

/**
 * @brief Renvoie true si le mot est un nombre (ex : "5", "-1")
 *
 * @param mot Mot à tester
 * @return true si le mot est un nombre
 */
bool est_nombre(const char *mot){

    int i = 0;
    // On accepte un signe moins au début
    if (mot[0] == '-') {
        i = 1;
    }

    // Il faut au moins un chiffre
    if (mot[i] == '\0') {
        return false;
    }

    // Tous les caractères restants doivent être des chiffres
    while (mot[i] != '\0') {
        if (!isdigit(mot[i])) {
            return false;
        }
        i++;
    }

    return true;

}

/**
 * @brief Renvoie true si la valeur tient dans l'opérande : immédiat (-256 à 255), sinon une adresse (0 à 511)
 *
 * @param mode   Mode d'adressage
 * @param valeur Valeur à tester
 * @return true si la valeur tient dans l'opérande
 */
bool valeur_valide(int mode, long valeur){

    // MODE IMMEDIATE entre -256 et 255
    if (mode == MODE_IMMEDIATE) {
        if (valeur < -256) {
            return false;
        }
        if (valeur > 255) {
            return false;
        }
        return true;
    }

    // Les autres modes
    if (valeur < 0) {
        return false;
    }
    if (valeur >= TAILLE_MEMOIRE) {
        return false;
    }
    return true;

}

/**
 * @brief Renvoie true si le mot est un label : 1 à 4 caractères alphanumériques, le 1er est une lettre
 *
 * @param mot Mot à tester
 * @return true si le mot est un label valide
 */
bool est_label(const char *mot){

    // Le premier caractère est une lettre
    if (!isalpha(mot[0])) {
        return false;
    }

    // Au plus TAILLE_LABEL caractères
    if (strlen(mot) > TAILLE_LABEL) {
        return false;
    }

    // Les suivants sont alphanumériques

    int i = 1;
    while (mot[i] != '\0') {
        if (!isalnum(mot[i])) {
            return false;
        }
        i++;
    }

    return true;

}

/**
 * @brief Renvoie le mode d'adressage selon le premier caractère de l'opérande
 *
 * @param operande Opérande de la ligne
 * @return Le mode d'adressage
 */
int trouver_mode(const char *operande){

    // Le mode est donné par le premier caractère de l'opérande : & direct, * indirect, # indexé
    // Sans symbole, c'est le mode immédiat
    if (operande[0] == '&') {
        return MODE_DIRECT;
    } else if (operande[0] == '*') {
        return MODE_INDIRECT;
    } else if (operande[0] == '#') {
        return MODE_INDEXED;
    } else {
        return MODE_IMMEDIATE;
    }

}

/**
 * @brief Affichage d'un code erreur de l'analyse syntaxique
 *
 * @param erreur Code erreur
 */
void affichage_erreur_asm(ERREURASM erreur){

    switch (erreur) {
        case ASM_ERR_NONE:
            printf("Pas d'erreur\n");
            break;
        case ASM_ERR_LABEL:
            printf("Erreur LABEL : label invalide (1 a %d caracteres alphanumeriques, le premier est une lettre)\n", TAILLE_LABEL);
            break;
        case ASM_ERR_CODE:
            printf("Erreur CODE : instruction ou directive inconnue\n");
            break;
        case ASM_ERR_OPERANDE:
            printf("Erreur OPERANDE : operande invalide\n");
            break;
        case ASM_ERR_VALEUR:
            printf("Erreur VALEUR : valeur hors limites\n");
            break;
        case ASM_ERR_MODE:
            printf("Erreur MODE : mode d'adressage interdit pour cette instruction\n");
            break;
        case ASM_ERR_DEFINI:
            printf("Erreur LABEL : label deja defini\n");
            break;
        case ASM_ERR_TABLE:
            printf("Erreur TABLE : trop de labels (maximum %d)\n", TAILLE_MEMOIRE);
            break;
        case ASM_ERR_CON:
            printf("Erreur CON : la directive CON demande un label\n");
            break;
        case ASM_ERR_DAT:
            printf("Erreur DAT : la directive DAT doit reserver au moins 1 mot\n");
            break;
        case ASM_ERR_MEMOIRE:
            printf("Erreur MEMOIRE : le programme depasse %d mots\n", TAILLE_MEMOIRE);
            break;
        case ASM_ERR_DEBUT:
            printf("Erreur DEBUT : le programme doit commencer par une instruction\n");
            break;
        case ASM_ERR_VIDE:
            printf("Erreur VIDE : le fichier ne contient aucune instruction\n");
            break;
        case ASM_ERR_INCONNU:
            printf("Erreur LABEL : label utilise mais jamais defini\n");
            break;
    }

}

/**
 * @brief Vérifie la syntaxe d'une ligne et remplit l'instruction, renvoie ASM_ERR_NONE si elle est correcte
 *
 * Si l'opérande est un label, son nom est copié dans symbole
 *
 * @param label       Label de la ligne (vide s'il n'y en a pas)
 * @param code        Mnémonique ou directive
 * @param operande    Opérande de la ligne
 * @param instruction Reçoit l'instruction analysée
 * @param symbole     Reçoit le label utilisé comme opérande (vide sinon)
 * @return ASM_ERR_NONE si la ligne est correcte, sinon le code de l'erreur
 */
ERREURASM analyse_syntaxe(const char *label, const char *code, const char *operande, INSTRUCTION *instruction, char *symbole){

    // On part d'une instruction immédiate à 0, sans label utilisé comme opérande
    symbole[0] = '\0';
    instruction -> mode = MODE_IMMEDIATE;
    instruction -> operand = 0;


    // Étape 1 : Vérifier le label, puis le copier dans l'instruction
    // On teste avant de copier : un label trop long dépasserait la taille du nom
    if (label[0] != '\0') {
        if (!est_label(label)) {
            return ASM_ERR_LABEL;
        }
    }
    strcpy(instruction -> label.nom, label);


    // Étape 2 : Trouver l'opcode (-1 si le mnémonique ou la directive n'existe pas)
    instruction -> opcode = trouver_opcode(code);
    if (instruction -> opcode == -1) {
        return ASM_ERR_CODE;
    }


    // Étape 3 : Cas d'une directive (opcode après les mnémoniques)
    // Son opérande est un nombre qui doit tenir sur un mot de 16 bits (signé ou non), sans mode ni label
    if (instruction -> opcode >= NB_MNEMONIQUES) {

        if (!est_nombre(operande)) {
            return ASM_ERR_OPERANDE;
        }

        long nombre = strtol(operande, NULL, 10);
        if (nombre < -32768) {
            return ASM_ERR_VALEUR;
        }
        if (nombre > 65535) {
            return ASM_ERR_VALEUR;
        }

        instruction -> operand = (int) nombre;
        return ASM_ERR_NONE;
    }

    // Étape 4 : Trouver le mode d'adressage, puis garder la valeur sans son préfixe (&, * ou #)
    instruction -> mode = trouver_mode(operande);
    const char *valeur = operande;
    if (instruction -> mode != MODE_IMMEDIATE) {
        valeur = operande + 1;
    }

    // Étape 5 : Vérifier la valeur de l'opérande
    // Un nombre doit tenir dans l'opérande (on le compare en long avant de le ranger dans un int)
    // Un label n'est pas encore connu : on garde son nom pour la seconde passe
    if (est_nombre(valeur)) {

        long nombre = strtol(valeur, NULL, 10);
        if (!valeur_valide(instruction -> mode, nombre)) {
            return ASM_ERR_VALEUR;
        }
        instruction -> operand = (int) nombre;

    } else if (est_label(valeur)) {
        strcpy(symbole, valeur);
    } else {
        return ASM_ERR_OPERANDE;
    }


    // Étape 6 : Vérifier que ce mnémonique accepte ce mode (même règle que le simulateur)
    if (validation(*instruction) != ERR_NONE) {
        return ASM_ERR_MODE;
    }

    return ASM_ERR_NONE;

}

// Step 6 : Liste des instructions (AST) et table des symboles

/**
 * @brief Initialise un programme vide
 *
 * @param programme Le programme en cours d'assemblage
 */
void initialisation_programme(PROGRAMME *programme){

    programme -> nb_instructions = 0;
    programme -> nb_labels = 0;
    programme -> adresse_courante = 0;

}

/**
 * @brief Cherche un label dans la table des symboles, renvoie true s'il existe et met sa valeur dans valeur
 *
 * @param programme Le programme en cours d'assemblage
 * @param nom       Nom du label
 * @param valeur    Reçoit la valeur du label
 * @return true si le label existe
 */
bool chercher_label(const PROGRAMME *programme, const char *nom, int *valeur){

    // On parcourt la table des symboles
    // La valeur est rendue par pointeur : une constante CON peut valoir -1, on ne peut pas s'en servir pour dire "introuvable"
    for (int i = 0; i < programme -> nb_labels; i++) {
        if (strcmp(nom, programme -> table_labels[i].nom) == 0) {
            *valeur = programme -> table_labels[i].adresse;
            return true;
        }
    }
    return false;

}

/**
 * @brief Ajoute un label dans la table des symboles
 *
 * @param programme Le programme en cours d'assemblage
 * @param nom       Nom du label
 * @param valeur    Adresse du label, ou valeur d'une constante CON
 * @return ASM_ERR_NONE, ASM_ERR_DEFINI si le label existe déjà, ASM_ERR_TABLE si la table est pleine
 */
ERREURASM ajouter_label(PROGRAMME *programme, const char *nom, int valeur){

    // Un label ne peut être défini qu'une seule fois
    int existant;
    if (chercher_label(programme, nom, &existant)) {
        return ASM_ERR_DEFINI;
    }

    if (programme -> nb_labels >= TAILLE_MEMOIRE) {
        return ASM_ERR_TABLE;
    }

    // Ajout à la fin de la table
    LABEL *etiquette = &programme -> table_labels[programme -> nb_labels];
    strcpy(etiquette -> nom, nom);
    etiquette -> adresse = valeur;
    programme -> nb_labels++;
    return ASM_ERR_NONE;

}

/**
 * @brief Ajoute une ligne analysée dans la liste des instructions
 *
 * @param programme   Le programme en cours d'assemblage
 * @param instruction L'instruction
 * @param symbole     Label utilisé comme opérande (vide sinon)
 * @return ASM_ERR_NONE, ou le code de l'erreur
 */
ERREURASM ajouter_ligne(PROGRAMME *programme, INSTRUCTION instruction, const char *symbole){

    // Étape 1 : CON est une constante, elle ne prend pas de place en mémoire
    // Elle n'est donc pas dans la liste des instructions : seulement dans la table des symboles, avec sa valeur
    if (instruction.opcode == OP_CON) {
        if (instruction.label.nom[0] == '\0') {
            return ASM_ERR_CON;
        }
        return ajouter_label(programme, instruction.label.nom, instruction.operand);
    }

    // Étape 2 : Calculer le nombre de mots réservés (n pour DAT, 1 sinon) et vérifier qu'il reste de la place
    int taille = 1;
    if (instruction.opcode == OP_DAT) {
        taille = instruction.operand;
        if (taille < 1) {
            return ASM_ERR_DAT;
        }
    }
    if (programme -> adresse_courante + taille > TAILLE_MEMOIRE) {
        return ASM_ERR_MEMOIRE;
    }

    // Étape 3 : Donner à la ligne son adresse, et déclarer son label (il désigne cette adresse)
    instruction.label.adresse = programme -> adresse_courante;
    if (instruction.label.nom[0] != '\0') {
        ERREURASM erreur = ajouter_label(programme, instruction.label.nom, programme -> adresse_courante);
        if (erreur != ASM_ERR_NONE) {
            return erreur;
        }
    }

    // Étape 4 : Ranger la ligne (operandes_label a le même indice que instructions), puis avancer l'adresse courante
    programme -> instructions[programme -> nb_instructions] = instruction;
    strcpy(programme -> operandes_label[programme -> nb_instructions], symbole);
    programme -> nb_instructions++;
    programme -> adresse_courante += taille;
    return ASM_ERR_NONE;

}

/**
 * @brief Première passe : analyse chaque ligne et la range dans le programme, s'arrête à la première erreur
 *
 * @param programme Le programme en cours d'assemblage
 * @param data      Tableau des lignes du fichier
 * @param nb_lignes Nombre de lignes à analyser
 * @param ligne     Reçoit le numéro de la ligne en cause en cas d'erreur
 * @return ASM_ERR_NONE, ou le code de l'erreur
 */
ERREURASM construire_programme(PROGRAMME *programme, char data[][TAILLE_LIGNE], int nb_lignes, int *ligne){

    // On traite les lignes une par une : l'adresse de chaque ligne dépend des précédentes
    for (int i = 0; i < nb_lignes; i++) {
        char label[TAILLE_LIGNE];
        char code[TAILLE_LIGNE];
        char operande[TAILLE_LIGNE];
        char symbole[TAILLE_LABEL + 1];
        INSTRUCTION instruction;

        // Étape 1 : Découper la ligne en label, code et opérande
        extraction_ligne(data[i], label, code, operande);

        // Étape 2 : Vérifier la syntaxe et remplir l'instruction
        ERREURASM erreur = analyse_syntaxe(label, code, operande, &instruction, symbole);
        if (erreur != ASM_ERR_NONE) {
            *ligne = i + 1;
            return erreur;
        }

        // Étape 3 : Le programme doit commencer par une instruction (pas par une directive)
        if (programme -> nb_instructions == 0) {
            if (instruction.opcode >= NB_MNEMONIQUES) {
                *ligne = i + 1;
                return ASM_ERR_DEBUT;
            }
        }

        // Étape 4 : Ranger la ligne dans le programme
        erreur = ajouter_ligne(programme, instruction, symbole);
        if (erreur != ASM_ERR_NONE) {
            *ligne = i + 1;
            return erreur;
        }
    }

    // Un fichier sans instruction ne donne aucun programme
    if (programme -> nb_instructions == 0) {
        *ligne = nb_lignes;
        return ASM_ERR_VIDE;
    }
    return ASM_ERR_NONE;

}

/**
 * @brief Affichage des instructions et de la table des symboles (pour le débogage)
 *
 * @param programme Le programme à afficher
 */
void affichage_programme(const PROGRAMME *programme){

    // Les instructions, avec leur adresse et leur label
    printf("\nInstructions (%d enregistrement(s), %d mot(s)) :\n", programme -> nb_instructions, programme -> adresse_courante);
    for (int i = 0; i < programme -> nb_instructions; i++) {
        const INSTRUCTION *instruction = &programme -> instructions[i];

        // Nom du mnémonique ou de la directive
        const char *nom;
        if (instruction -> opcode < NB_MNEMONIQUES) {
            nom = MNEMONIQUES[instruction -> opcode];
        } else {
            nom = DIRECTIVES[instruction -> opcode - NB_MNEMONIQUES];
        }

        // Adresse, label (s'il y en a un), mnémonique et mode
        printf("%d ", instruction -> label.adresse);
        if (instruction -> label.nom[0] != '\0') {
            printf("%s ", instruction -> label.nom);
        }
        printf("%s ", nom);
        printf("%s", PREFIXES_MODE[instruction -> mode]);

        // Opérande : un label ou un nombre
        if (programme -> operandes_label[i][0] != '\0') {
            printf("%s\n", programme -> operandes_label[i]);
        } else {
            printf("%d\n", instruction -> operand);
        }
    }

    // La table des symboles
    printf("\nTable des symboles (%d label(s)) :\n", programme -> nb_labels);
    for (int i = 0; i < programme -> nb_labels; i++) {
        printf("%s = %d\n", programme -> table_labels[i].nom, programme -> table_labels[i].adresse);
    }

}

// Step 7 : Assemblage

/**
 * @brief Construit le mot de 16 bits d'une instruction (inverse de decoder)
 *
 * @param instruction L'instruction
 * @return Le mot de 16 bits
 */
uint16_t encoder(INSTRUCTION instruction){

    uint16_t mot = 0;

    // On place chaque champ à sa position dans le mot (inverse de decoder)
    // L'opérande peut être négatif : on garde seulement ses 9 bits (complément à 2)
    mot = mot | instruction.opcode;                     // Bits (0-4)
    mot = mot | (instruction.mode << 5);                // Bits (5-6)
    mot = mot | ((instruction.operand & 0x1FF) << 7);   // Bits (7-15)

    return mot;

}

/**
 * @brief Seconde passe : remplit la mémoire avec le mot de chaque instruction, s'arrête à la première erreur
 *
 * @param programme Le programme en cours d'assemblage
 * @param memoire   Reçoit les mots du programme
 * @param adresse   Reçoit l'adresse de l'instruction en cause en cas d'erreur
 * @return ASM_ERR_NONE, ou le code de l'erreur
 */
ERREURASM assemblage(const PROGRAMME *programme, uint16_t memoire[TAILLE_MEMOIRE], int *adresse){

    // On part d'une mémoire à 0 : les mots réservés par DAT n'ont pas besoin d'être écrits
    for (int i = 0; i < TAILLE_MEMOIRE; i++) {
        memoire[i] = 0;
    }

    // On parcourt les lignes et on écrit chaque mot à l'adresse trouvée lors de la première passe
    for (int i = 0; i < programme -> nb_instructions; i++) {
        INSTRUCTION instruction = programme -> instructions[i];
        int mot_adresse = instruction.label.adresse;

        // DAT : rien à écrire, les mots restent à 0
        if (instruction.opcode == OP_DAT) {
            continue;
        }

        // VAR : le mot vaut la valeur donnée
        if (instruction.opcode == OP_VAR) {
            memoire[mot_adresse] = (uint16_t) instruction.operand;
            continue;
        }

        // Instruction dont l'opérande est un label : on le remplace par son adresse (ou la valeur de la constante CON)
        // Il faut que le label existe, et que sa valeur tienne dans l'opérande selon le mode
        if (programme -> operandes_label[i][0] != '\0') {

            int valeur;
            if (!chercher_label(programme, programme -> operandes_label[i], &valeur)) {
                *adresse = mot_adresse;
                return ASM_ERR_INCONNU;
            }

            if (!valeur_valide(instruction.mode, valeur)) {
                *adresse = mot_adresse;
                return ASM_ERR_VALEUR;
            }
            instruction.operand = valeur;
        }

        // Instruction complète : on construit son mot et on l'écrit
        memoire[mot_adresse] = encoder(instruction);
    }

    return ASM_ERR_NONE;

}

/**
 * @brief Écrit les mots dans le fichier binaire, poids faible en premier
 *
 * @param nom_fichier Chemin du fichier
 * @param memoire     Mots à écrire
 * @param nb_mots     Nombre de mots à écrire
 * @return false si le fichier ne peut pas être écrit
 */
bool ecriture_fichier_bin(const char *nom_fichier, const uint16_t memoire[], int nb_mots){

    FILE *fichier = fopen(nom_fichier, "wb");
    if (fichier == NULL) {
        perror("Impossible de creer le fichier");
        return false;
    }

    // Chaque mot est écrit sur 2 octets, l'octet de poids faible en premier (comme le lit le simulateur)
    for (int i = 0; i < nb_mots; i++) {
        fputc(memoire[i] & 0xFF, fichier);
        fputc(memoire[i] >> 8, fichier);
    }

    if (fclose(fichier) != 0) {
        perror("Erreur lors de l'ecriture du fichier");
        return false;
    }
    return true;

}

/**
 * @brief Assemble un fichier source .m2m en un fichier binaire
 *
 * @param nom_source Chemin du fichier source (.m2m)
 * @param nom_sortie Chemin du fichier binaire à créer
 * @return false à la première erreur
 */
bool assembler_fichier(const char *nom_source, const char *nom_sortie){

    printf("\n--- Assembleur : %s ---\n", nom_source);

    // Step 4 : lecture du fichier source
    char data[MAX_LIGNES][TAILLE_LIGNE];
    int nb_lignes = lecture_fichier_assembleur(nom_source, data, MAX_LIGNES);
    if (nb_lignes < 0) {
        return false;
    }

    // Steps 5 et 6 : analyse du programme
    PROGRAMME programme;
    initialisation_programme(&programme);
    int ligne;
    ERREURASM erreur = construire_programme(&programme, data, nb_lignes, &ligne);
    if (erreur != ASM_ERR_NONE) {
        printf("\n--- Erreur ---\n");
        affichage_erreur_asm(erreur);
        printf("Arret a la ligne %d\n", ligne);
        return false;
    }
    affichage_programme(&programme);

    // Step 7 : assemblage et écriture du fichier binaire
    uint16_t memoire[TAILLE_MEMOIRE];
    int adresse;
    erreur = assemblage(&programme, memoire, &adresse);
    if (erreur != ASM_ERR_NONE) {
        printf("\n--- Erreur ---\n");
        affichage_erreur_asm(erreur);
        printf("Instruction a l'adresse %d\n", adresse);
        return false;
    }

    if (!ecriture_fichier_bin(nom_sortie, memoire, programme.adresse_courante)) {
        return false;
    }
    printf("\n--- Résultat ---\n");
    printf("Assemblage terminé : %d mot(s) écrit(s) dans %s\n", programme.adresse_courante, nom_sortie);

    return true;

}
