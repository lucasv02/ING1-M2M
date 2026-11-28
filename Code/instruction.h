#ifndef INSTRUCTION_H
#define INSTRUCTION_H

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
    int opcode;
    int mode;
    int operand;
} INSTRUCTION;

INSTRUCTION decode(uint16_t word);
ERRORCODE validate(INSTRUCTION inst);

#endif
