#pragma once

#define BRK 0x00
#define RTI 0x40

#define LDY_IMM 0xA0
#define LDY_ZP 0xA4
#define LDY_ZP_X 0xB4
#define LDY_ABS 0xAC
#define LDY_ABS_X 0xBC

#define LDX_IMM 0xA2
#define LDX_ZP 0xa6
#define LDX_ZP_Y 0xB6
#define LDX_ABS 0xAE
#define LDX_ABS_Y 0xBE

#define LDA_IMM 0xA9
#define LDA_ZP 0xA5
#define LDA_ZP_X 0xB5
#define LDA_ABS 0xAD
#define LDA_ABS_Y 0xB9
#define LDA_ABS_X 0xBD
#define LDA_INDX 0xA1
#define LDA_INDY 0xB1

#define STA_ZP 0x85
#define STA_ZP_X 0x95
#define STA_ABS 0x8D
#define STA_ABS_X 0x9D
#define STA_ABS_Y 0x99
#define STA_INDX 0x81
#define STA_INDY 0x91

#define STY_ZP 0x84
#define STY_ZP_X 0x94
#define STY_ABS 0x8C

#define STX_ZP 0x86
#define STX_ZP_Y 0x96
#define STX_ABS 0x8E

#define BPL 0x10
#define BMI 0x30
#define BVC 0x50
#define BVS 0x70
#define BCC 0x90
#define BCS 0xB0
#define BNE 0xD0
#define BEQ 0xF0

#define PHA 0x48
#define PLA 0x68
#define PHP 0x08
#define PLP 0x28

#define JSR 0x20
#define RTS 0x60
#define JMP 0x4C
#define JMP_INDIRECT 0x6C

#define INX 0xE8
#define DEX 0xCA
#define INY 0xC8
#define DEY 0x88

#define TAX 0xAA
#define TXA 0x8A
#define TAY 0xA8
#define TYA 0x98
#define TXS 0x9A
#define TSX 0xBA

#define SEC 0x38
#define CLC 0x18
#define CLV 0xB8
#define SEI 0x78
#define CLI 0x58
#define SED 0xF8
#define CLD 0xD8

#define ASL 0x0a
#define ASL_ABS 0x0E
#define ASL_ABS_X 0x1E
#define ASL_ZP 0x06
#define ASL_ZP_X 0x16

#define LSR 0x4a
#define LSR_ABS 0x4e
#define LSR_ABS_X 0x5e
#define LSR_ZP 0x46
#define LSR_ZP_X 0x56

#define ROL 0x2a
#define ROL_ABS 0x2E
#define ROL_ABS_X 0x3E
#define ROL_ZP 0x26
#define ROL_ZP_X 0x36

#define ROR 0x6a
#define ROR_ABS 0x6e
#define ROR_ABS_X 0x7E
#define ROR_ZP 0x66
#define ROR_ZP_X 0x76

#define INC_ZP 0xE6
#define INC_ZP_X 0xF6
#define INC_ABS 0xEE
#define INC_ABS_X 0xFE

#define DEC_ZP 0xC6
#define DEC_ZP_X 0xD6
#define DEC_ABS 0xCE
#define DEC_ABS_X 0xDE

#define ORA 0x09
#define ORA_ZP 0x05
#define ORA_ZP_X 0x15
#define ORA_ABS 0x0d
#define ORA_ABS_X 0x1d
#define ORA_ABS_Y 0x19
#define ORA_INDX 0x01
#define ORA_INDY 0x11

#define AND 0x29
#define AND_ZP 0x25
#define AND_ZP_X 0x35
#define AND_ABS 0x2d
#define AND_ABS_X 0x3d
#define AND_ABS_Y 0x39
#define AND_INDX 0x21
#define AND_INDY 0x31

#define XOR 0x49
#define XOR_ZP 0x45
#define XOR_ZP_X 0x55
#define XOR_ABS 0x4D
#define XOR_ABS_X 0x5D
#define XOR_ABS_Y 0x59
#define XOR_INDX 0x41
#define XOR_INDY 0x51

#define ADC 0x69
#define ADC_ZP 0x65
#define ADC_ZP_X 0x75
#define ADC_ABS 0x6D
#define ADC_ABS_X 0x7D
#define ADC_ABS_Y 0x79
#define ADC_INDX 0x61
#define ADC_INDY 0x71

#define SBC 0xE9
#define SBC_ZP 0xE5
#define SBC_ZP_X 0xF5
#define SBC_ABS 0xED
#define SBC_ABS_X 0xFD
#define SBC_ABS_Y 0xF9
#define SBC_INDX 0xE1
#define SBC_INDY 0xF1

#define CMP 0xc9
#define CMP_ZP 0xC5
#define CMP_ZP_X 0xD5
#define CMP_ABS 0xCD
#define CMP_ABS_X 0xDD
#define CMP_ABS_Y 0xD9
#define CMP_INDX 0xC1
#define CMP_INDY 0xD1

#define CPX 0xe0
#define CPX_ZP 0xe4
#define CPX_ABS 0xec
#define CPY 0xC0
#define CPY_ZP 0xC4
#define CPY_ABS 0xcc

#define BIT_ZP 0x24
#define BIT_ABS 0x2C

#define SLO_ZP 0x07
#define SLO_ZP_X 0x17
#define SLO_ABS 0x0F
#define SLO_ABS_Y 0x1b
#define SLO_ABS_X 0x1f
#define SLO_INDX 0x03
#define SLO_INDY 0x13

#define RLA_ZP 0x27
#define RLA_ZP_X 0x37
#define RLA_ABS 0x2F
#define RLA_ABS_X 0x3F
#define RLA_ABS_Y 0x3B
#define RLA_INDX 0x23
#define RLA_INDY 0x33

#define SRE_ZP 0x47
#define SRE_ZP_X 0x57
#define SRE_ABS 0x4F
#define SRE_ABS_X 0x5F
#define SRE_ABS_Y 0x5B
#define SRE_INDX 0x43
#define SRE_INDY 0x53

#define RRA_ZP 0x67
#define RRA_ZP_X 0x77
#define RRA_ABS 0x6F
#define RRA_ABS_X 0x7F
#define RRA_ABS_Y 0x7b
#define RRA_INDX 0x63
#define RRA_INDY 0x73

#define SAX_ZP 0x87
#define SAX_ZP_Y 0x97
#define SAX_ABS 0x8F
#define SAX_INDX 0x83

#define LAX 0xab
#define LAX_ZP 0xA7
#define LAX_ZP_Y 0xb7
#define LAX_ABS 0xAF
#define LAX_ABS_Y 0xbf
#define LAX_INDX 0xA3
#define LAX_INDY 0xb3

#define DCP_ZP 0xc7
#define DCP_ZP_X 0xd7
#define DCP_ABS 0xcf
#define DCP_ABS_X 0xDF
#define DCP_ABS_Y 0xdb
#define DCP_INDX 0xc3
#define DCP_INDY 0xd3

#define ISC_ZP 0xE7
#define ISC_ZP_X 0xf7
#define ISC_ABS 0xEf
#define ISC_ABS_X 0xFF
#define ISC_ABS_Y 0xFB
#define ISC_INDX 0xE3
#define ISC_INDY 0xF3

#define LAS_ABS_Y 0xBB
#define ANC_1 0x0b
#define ANC_2 0x2b
#define ASR 0x4b
#define ARR 0x6b
#define ANE 0x8b
#define AXS 0xCB
#define SBC_UNOF 0xEB

#define SHA_INDY 0x93
#define SHA_ABS_Y 0x9F
#define SHS_ABS_Y 0x9B
#define SHY_ABS_X 0x9C
#define SHX_ABS_Y 0x9E

#define OP_LOAD_IMM(reg)          \
    do                            \
    {                             \
        cycles = 2;               \
        (reg) = bus->fetch();     \
        updateFlagsRegister(reg); \
    } while (0)

#define OP_LOAD_FETCH(reg, fetchFunction, fetchArgs, numCycles) \
    do                                                          \
    {                                                           \
        cycles = numCycles;                                     \
        reg = fetchFunction(fetchArgs);                         \
        updateFlagsRegister(reg);                               \
    } while (0)

#define OP_STORE_RESOLVE(reg, resolveFunction, resolveArgs, numCycles) \
    do                                                                 \
    {                                                                  \
        cycles = numCycles;                                            \
        bus->cpuWrite(resolveFunction(resolveArgs), reg);              \
    } while (0)

#define OP_INDIRECT_JMP(flag, shouldBe)                                     \
    do                                                                      \
    {                                                                       \
        uint8_t offset = bus->fetch();                                      \
        if (getCpuFlag(flag) == shouldBe)                                   \
        {                                                                   \
            uint16_t oldPc = programCounter;                                \
            programCounter = programCounter + (int8_t)(offset);             \
            cycles = (oldPc & 0xFF00) != (programCounter & 0xFF00) ? 4 : 3; \
        }                                                                   \
        else                                                                \
        {                                                                   \
            cycles = 2;                                                     \
        }                                                                   \
    } while (0)

#define OP_INC_REG(reg, op, amount) \
    do                              \
    {                               \
        reg op amount;              \
        updateFlagsRegister(reg);   \
        cycles = 2;                 \
    } while (0)

#define OP_TRANSFER_REG(from, to, updateFlag) \
    do                                        \
    {                                         \
        to = from;                            \
        if (updateFlag)                       \
            updateFlagsRegister(to);          \
        cycles = 2;                           \
    } while (0)

#define OP_SET_FLAG(flag, value) \
    do                           \
    {                            \
        setCpuFlag(flag, value); \
        cycles = 2;              \
    } while (0)

#define OP_OPERATION_IMM(operation) \
    a = operation(a);               \
    cycles = 2;

#define OP_OPERATION_FETCH(operation, fetch, fetchArgs, numCycles) \
    do                                                             \
    {                                                              \
        uint8_t temp = fetch(fetchArgs);                           \
        rmwWrite(outFetchAddress, temp, operation(temp));          \
        cycles = numCycles;                                        \
    } while (0)

#define OP_FETCH(operation, fetch, fetchArgs, numCycles) \
    do                                                   \
    {                                                    \
        operation(fetch(fetchArgs));                     \
        cycles = numCycles;                              \
    } while (0)

// With argument for operation
#define OP_FETCH_WA(operation, argument, fetch, fetchArgs, numCycles) \
    do                                                                \
    {                                                                 \
        operation(fetch(fetchArgs), argument);                        \
        cycles = numCycles;                                           \
    } while (0)

#define OP_SLO(fetch, fetchArgs, numCycles)       \
    do                                            \
    {                                             \
        uint8_t temp = fetch(fetchArgs);          \
        uint8_t shifted = opAsl(temp);            \
        rmwWrite(outFetchAddress, temp, shifted); \
        opOra(shifted);                           \
        cycles = numCycles;                       \
    } while (0)

#define OP_RLA(fetch, fetchArgs, numCycles)       \
    do                                            \
    {                                             \
        uint8_t temp = fetch(fetchArgs);          \
        uint8_t shifted = opRol(temp);            \
        rmwWrite(outFetchAddress, temp, shifted); \
        opAnd(shifted);                           \
        cycles = numCycles;                       \
    } while (0)

#define OP_SRE(fetch, fetchArgs, numCycles)       \
    do                                            \
    {                                             \
        uint8_t temp = fetch(fetchArgs);          \
        uint8_t shifted = opLsr(temp);            \
        rmwWrite(outFetchAddress, temp, shifted); \
        opXor(shifted);                           \
        cycles = numCycles;                       \
    } while (0)

#define OP_RRA(fetch, fetchArgs, numCycles)       \
    do                                            \
    {                                             \
        uint8_t temp = fetch(fetchArgs);          \
        uint8_t shifted = opRor(temp);            \
        rmwWrite(outFetchAddress, temp, shifted); \
        opAdc(shifted);                           \
        cycles = numCycles;                       \
    } while (0)

#define OP_SAX(resolve, resolveArgs, numCycles)     \
    do                                              \
    {                                               \
        bus->cpuWrite(resolve(resolveArgs), a & x); \
        cycles = numCycles;                         \
    } while (0)

#define OP_LAX(fetch, fetchArgs, numCycles) \
    do                                      \
    {                                       \
        a = fetch(fetchArgs);               \
        x = a;                              \
        updateFlagsRegister(a);             \
        cycles = numCycles;                 \
    } while (0)

#define OP_DCP(fetch, fetchArgs, numCycles)       \
    do                                            \
    {                                             \
        uint8_t temp = fetch(fetchArgs);          \
        uint8_t shifted = (uint8_t)(temp - 1);    \
        rmwWrite(outFetchAddress, temp, shifted); \
        opCmp(shifted, a);                        \
        cycles = numCycles;                       \
    } while (0)

#define OP_ISC(fetch, fetchArgs, numCycles)       \
    do                                            \
    {                                             \
        uint8_t temp = fetch(fetchArgs);          \
        uint8_t shifted = (uint8_t)(temp + 1);    \
        rmwWrite(outFetchAddress, temp, shifted); \
        opSbc(shifted);                           \
        cycles = numCycles;                       \
    } while (0)

#define OP_SH(resolve, resolveArgs, numCycles, reg1, reg2, index, opt)                         \
    do                                                                                         \
    {                                                                                          \
        cycles = numCycles;                                                                    \
        uint16_t address = resolve(resolveArgs);                                               \
        uint16_t base = address - index;                                                       \
        uint8_t high = base >> 8;                                                              \
        uint8_t value = reg1 & reg2 & (bus->aDmaRanJustBeforeTheLastRead ? (high + 1) : 0xFF); \
        opt;                                                                                   \
        bus->aDmaRanJustBeforeTheLastRead = false;                                             \
        if ((base & 0xFF00) != (address & 0xFF00))                                             \
        {                                                                                      \
            address = (static_cast<uint16_t>(value) << 8) | (address & 0x00FF);                \
        }                                                                                      \
        bus->cpuWrite(address, value);                                                         \
    } while (0)