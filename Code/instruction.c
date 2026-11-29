#include "instruction.h"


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
