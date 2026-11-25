#include <stdio.h>
#include <stdint.h>

// Les 18 instructions : chaque nom vaut le numéro de son code op
typedef enum {
    LDA = 0,  STA = 1,  ADA = 2,  SBA = 3,
    LDX = 4,  STX = 5,  ADX = 6,  SBX = 7,
    CPA = 8,  CPX = 9,
    BRI = 10, BZT = 11, BZF = 12, BNT = 13, BNF = 14,
    INP = 15, OUT = 16,
    STP = 17
} OPCODE;

// Les 4 modes d'adressage
typedef enum {
    MODE_IMMEDIATE = 0,
    MODE_DIRECT    = 1,
    MODE_INDIRECT  = 2,
    MODE_INDEXED   = 3
} ADDRMODE;

// Les codes d'erreur
typedef enum {
    ERR_NONE = 0,
    ERR_CODE_OP,
    ERR_ADDR_MODE,
    ERR_ADDRESS,
    ERR_OVERFLOW
} ERRORCODE;

// Une instruction en 3 parties
typedef struct {
    int opcode;    // bits 0 à 4
    int mode;      // bits 5 et 6
    int operand;   // bits 7 à 15
} INSTRUCTION;


// Découpe un mot 16 bits en instruction définie précedemment
INSTRUCTION decode(uint16_t word)
{
    INSTRUCTION inst;

    inst.opcode  = word & 0x1F;          // garde les 5 bits de droite et mets la valeur décimale dans inst.opcode
    inst.mode    = (word >> 5) & 0x3;    // décale de 5, garde 2 bits
    inst.operand = (word >> 7) & 0x1FF;  // décale de 7, garde 9 bits

    // L'opérande peut être négative : si elle dépasse 255, on retire 512
    if (inst.operand > 255)
        inst.operand = inst.operand - 512;

    return inst;
}


// Vérifie que l'instruction est dans notre BDD
ERRORCODE validate(INSTRUCTION inst)
{
    // Il n'y a que 18 instructions (de 0 à 17)
    if (inst.opcode > STP)
        return ERR_CODE_OP;

    // STA et STX ne peuvent pas être en mode immédiat
    if ((inst.opcode == STA || inst.opcode == STX) && inst.mode == MODE_IMMEDIATE)
        return ERR_ADDR_MODE;

    // INP et OUT et STP doivent être en mode immédiat
    if ((inst.opcode == INP || inst.opcode == OUT || inst.opcode == STP) && inst.mode != MODE_IMMEDIATE)
        return ERR_ADDR_MODE;

    return ERR_NONE;
}


int main(void)
{
    // Quelques tests (binaire et hexadécimal)
    uint16_t tests[] = {
        0x0280,              // LDA 5
        0xFD80,              // LDA -5
        0x04A2,              // ADA &9
        0x0485,              // STX 9 : mode interdit
        0x02D8,              // code op 24 : inexistant
        0b0000001010000000,  // LDA 5
        0b0000001010110001,  // STP &5 : mode interdit
    };
    int nb_tests = sizeof tests / sizeof tests[0];

    // Même ordre que ERRORCODE
    const char *messages[] = { "valide", "code op inexistant", "mode interdit",
                               "adresse invalide", "debordement" };

    for (int i = 0; i < nb_tests; i++) {
        INSTRUCTION inst = decode(tests[i]);
        ERRORCODE err = validate(inst);

        printf("0x%04X : opcode=%d mode=%d operand=%d -> %s\n",
               tests[i], inst.opcode, inst.mode, inst.operand, messages[err]);
    }

    return 0;
}
