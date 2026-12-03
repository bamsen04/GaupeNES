#include "cpu.h"
#include "bus.h"
#include "emulator.h"
#include "tracelogger.h"
#include <iostream>
#include <format>

#include "util.h"
#include "cpu_macro.h"

void Cpu::reset()
{
    programCounter = 0xFFFC;
    programCounter = bus->fetch16();
    
    sp = 0xFD;
    setCpuFlag(CpuFlag::InterruptDisable, true);
}

void Cpu::emulate()
{
    cycles = 0;
    extraCycles = 0;

    if (emulator->pollNmi()) {
        pushStack(programCounter >> 8);
        pushStack(programCounter);
        pushStack((cpuFlags | 0x20) & ~0x10);
        setCpuFlag(CpuFlag::InterruptDisable, true);
        programCounter = 0xFFFA;
        programCounter = bus->fetch16();
        cycles = 7;
        return;
    }

    if (emulator->apu.getIrqPending() && !getCpuFlag(CpuFlag::InterruptDisable)) {
        pushStack(programCounter >> 8);
        pushStack(programCounter);
        pushStack((cpuFlags | 0x20) & ~0x10);
        setCpuFlag(CpuFlag::InterruptDisable, true);
        programCounter = 0xFFFE;
        programCounter = bus->fetch16();
        cycles = 7;
        return;
    }

    uint8_t opcode = bus->fetch();
    switch (opcode)
    {
        // JAMS & NOPS
    case 0x02: // JAM
    case 0x12:
    case 0x22:
    case 0x32:
    case 0x42:
    case 0x52:
    case 0x62:
    case 0x72:
    case 0x92:
    case 0xb2:
    case 0xd2:
    case 0xf2:
        halted = true;
        break;

    case 0x1A:
    case 0x3A:
    case 0x5A:
    case 0x7A:
    case 0xDA:
    case 0xFA:
    case 0xEA: // NOP
        cycles = 2;
        break;
    
    case 0x80:
    case 0x82:
    case 0x89:
    case 0xC2:
    case 0xE2: // NOP imm
        bus->cpuRead(bus->fetch());
        cycles = 2;
        break;

    case 0x04:
    case 0x44:
    case 0x64:
        bus->cpuRead(bus->fetch());
        cycles = 3;
        break;

    case 0x14:
    case 0x34:
    case 0x54:
    case 0x74:
    case 0xD4:
    case 0xF4: // NOP zp, x
        fetchZpX();
        cycles = 4;
        break;
    
    case 0x0C: // NOP abs
        bus->cpuRead(bus->fetch16());
        cycles = 4;
        break;
    
    case 0x1C: // NOP abs, x
    case 0x3C:
    case 0x5C:
    case 0x7C:
    case 0xDC:
    case 0xFC:
        fetchAbsX(Access::Read);
        cycles = 4;
        break;

    case LDA_IMM: OP_LOAD_IMM(a); break;
    case LDA_ZP: OP_LOAD_FETCH(a, fetchZp, , 3); break;
    case LDA_ZP_X: OP_LOAD_FETCH(a, fetchZpX, , 4); break;
    case LDA_ABS: OP_LOAD_FETCH(a, fetchAbs, , 4); break;
    case LDA_ABS_Y: OP_LOAD_FETCH(a, fetchAbsY, Access::Read, 4); break;
    case LDA_ABS_X: OP_LOAD_FETCH(a, fetchAbsX, Access::Read, 4); break;
    case LDA_INDX: OP_LOAD_FETCH(a, fetchIndirectX, false, 6); break;
    case LDA_INDY: OP_LOAD_FETCH(a, fetchIndirectY, Access::Read, 5); break;
    
    case LDX_IMM: OP_LOAD_IMM(x); break;
    case LDX_ZP: OP_LOAD_FETCH(x, fetchZp, , 3); break;
    case LDX_ZP_Y: OP_LOAD_FETCH(x, fetchZpY, , 4); break;
    case LDX_ABS: OP_LOAD_FETCH(x, fetchAbs, , 4); break;
    case LDX_ABS_Y: OP_LOAD_FETCH(x, fetchAbsY, Access::Read, 4); break;

    case LDY_IMM: OP_LOAD_IMM(y); break;
    case LDY_ZP: OP_LOAD_FETCH(y, fetchZp, , 3); break;
    case LDY_ZP_X: OP_LOAD_FETCH(y, fetchZpX, , 4); break;
    case LDY_ABS: OP_LOAD_FETCH(y, fetchAbs, , 4); break;
    case LDY_ABS_X: OP_LOAD_FETCH(y, fetchAbsX, Access::Read, 4); break;

    case STA_ZP: OP_STORE_RESOLVE(a, resolveZp, , 3); break;
    case STA_ZP_X: OP_STORE_RESOLVE(a, resolveZpX, , 4); break;
    case STA_ABS: OP_STORE_RESOLVE(a, resolveAbs, , 4); break;
    case STA_ABS_X: OP_STORE_RESOLVE(a, resolveAbsX, Access::Write, 5); break;
    case STA_ABS_Y: OP_STORE_RESOLVE(a, resolveAbsY, Access::Write, 5); break;
    case STA_INDX: OP_STORE_RESOLVE(a, resolveIndirectX, , 6); break;
    case STA_INDY: OP_STORE_RESOLVE(a, resolveIndirectY, Access::Write, 6); break;

    case STY_ZP: OP_STORE_RESOLVE(y, resolveZp, , 3); break; 
    case STY_ZP_X: OP_STORE_RESOLVE(y, resolveZpX, , 4); break;
    case STY_ABS: OP_STORE_RESOLVE(y, resolveAbs, , 4); break;

    case STX_ZP: OP_STORE_RESOLVE(x, resolveZp, , 3); break;
    case STX_ZP_Y: OP_STORE_RESOLVE(x, resolveZpY, , 4); break;
    case STX_ABS: OP_STORE_RESOLVE(x, resolveAbs, , 4); break;

    case BPL: OP_INDIRECT_JMP(CpuFlag::Negative, false); break;
    case BMI: OP_INDIRECT_JMP(CpuFlag::Negative, true); break;
    case BVC: OP_INDIRECT_JMP(CpuFlag::Overflow, false); break;
    case BVS: OP_INDIRECT_JMP(CpuFlag::Overflow, true); break;
    case BCC: OP_INDIRECT_JMP(CpuFlag::Carry, false); break;
    case BCS: OP_INDIRECT_JMP(CpuFlag::Carry, true); break;
    case BNE: OP_INDIRECT_JMP(CpuFlag::Zero, false); break;
    case BEQ: OP_INDIRECT_JMP(CpuFlag::Zero, true); break;

    case PHA: pushStack(a); cycles = 3; break;
    case PLA: OP_LOAD_FETCH(a, pullStack, , 4); break;
    case PHP: pushStack(cpuFlags | 0x30); cycles = 3; break;
    case PLP: cpuFlags = pullStack(); cycles = 4; break;

    case JSR: {
        uint8_t destLow = bus->fetch();
        bus->cpuRead(0x100 + sp);
        pushStack(static_cast<uint8_t>(programCounter >> 8));   // High byte
        pushStack(static_cast<uint8_t>(programCounter & 0xFF)); // Low byte
        uint8_t destHigh = bus->fetch();
        programCounter = toUint16B(destHigh, destLow);
        cycles = 6;
        break;
    }
    case RTS: {
        uint8_t destLow = pullStack();
        uint8_t destHigh = pullStack();
        programCounter = toUint16B(destHigh, destLow);
        programCounter++;
        cycles = 6;
        break;
    }
    case JMP: programCounter = bus->fetch16(); cycles = 3; break;
    case JMP_INDIRECT: {
        uint16_t address = bus->fetch16();
        uint8_t destLow = bus->cpuRead(address);
        uint8_t destHigh = bus->cpuRead(static_cast<uint16_t>((address & 0xFF00) | ((address + 1) & 0x00FF)));
        programCounter = toUint16B(destHigh, destLow);
        cycles = 5;
        break;
    }

    case INX: OP_INC_REG(x, +=, 1); break;
    case DEX: OP_INC_REG(x, -=, 1); break;
    case INY: OP_INC_REG(y, +=, 1); break;
    case DEY: OP_INC_REG(y, -=, 1); break;

    case TAX: OP_TRANSFER_REG(a, x, true); break;
    case TXA: OP_TRANSFER_REG(x, a, true); break;
    case TAY: OP_TRANSFER_REG(a, y, true); break;
    case TYA: OP_TRANSFER_REG(y, a, true); break;
    case TXS: OP_TRANSFER_REG(x, sp, false); break;
    case TSX: OP_TRANSFER_REG(sp, x, true); break;

    case SEC: OP_SET_FLAG(CpuFlag::Carry, true); break;
    case CLC: OP_SET_FLAG(CpuFlag::Carry, false); break;
    case CLV: OP_SET_FLAG(CpuFlag::Overflow, false); break;
    case SEI: OP_SET_FLAG(CpuFlag::InterruptDisable, true); break;
    case CLI: OP_SET_FLAG(CpuFlag::InterruptDisable, false); break;
    case SED: OP_SET_FLAG(CpuFlag::Decimal, true); break;
    case CLD: OP_SET_FLAG(CpuFlag::Decimal, false); break;

    case ASL: OP_OPERATION_IMM(opAsl); break;
    case ASL_ABS: OP_OPERATION_FETCH(opAsl, fetchAbs, , 6); break;
    case ASL_ABS_X: OP_OPERATION_FETCH(opAsl, fetchAbsX, Access::Rmw, 7); break;
    case ASL_ZP: OP_OPERATION_FETCH(opAsl, fetchZp, , 5); break;
    case ASL_ZP_X: OP_OPERATION_FETCH(opAsl, fetchZpX, , 6); break;

    case LSR: OP_OPERATION_IMM(opLsr); break;
    case LSR_ABS: OP_OPERATION_FETCH(opLsr, fetchAbs, , 6); break;
    case LSR_ABS_X: OP_OPERATION_FETCH(opLsr, fetchAbsX, Access::Rmw, 7); break;
    case LSR_ZP: OP_OPERATION_FETCH(opLsr, fetchZp, , 5); break;
    case LSR_ZP_X: OP_OPERATION_FETCH(opLsr, fetchZpX, , 6); break;

    case ROL: OP_OPERATION_IMM(opRol); break;
    case ROL_ABS: OP_OPERATION_FETCH(opRol, fetchAbs, , 6); break;
    case ROL_ABS_X: OP_OPERATION_FETCH(opRol, fetchAbsX, Access::Rmw, 7); break;
    case ROL_ZP: OP_OPERATION_FETCH(opRol, fetchZp, , 5); break;
    case ROL_ZP_X: OP_OPERATION_FETCH(opRol, fetchZpX, , 6); break;

    case ROR: OP_OPERATION_IMM(opRor); break;
    case ROR_ABS: OP_OPERATION_FETCH(opRor, fetchAbs, , 6); break;
    case ROR_ABS_X: OP_OPERATION_FETCH(opRor, fetchAbsX, Access::Rmw, 7); break;
    case ROR_ZP: OP_OPERATION_FETCH(opRor, fetchZp, , 5); break;
    case ROR_ZP_X: OP_OPERATION_FETCH(opRor, fetchZpX, , 6); break;

    case INC_ABS: OP_OPERATION_FETCH(opInc, fetchAbs, , 6); break;
    case INC_ABS_X: OP_OPERATION_FETCH(opInc, fetchAbsX, Access::Rmw, 7); break;
    case INC_ZP: OP_OPERATION_FETCH(opInc, fetchZp, , 5); break;
    case INC_ZP_X: OP_OPERATION_FETCH(opInc, fetchZpX, , 6); break;

    case DEC_ABS: OP_OPERATION_FETCH(opDec, fetchAbs, , 6); break;
    case DEC_ABS_X: OP_OPERATION_FETCH(opDec, fetchAbsX, Access::Rmw, 7); break;
    case DEC_ZP: OP_OPERATION_FETCH(opDec, fetchZp, , 5); break;
    case DEC_ZP_X: OP_OPERATION_FETCH(opDec, fetchZpX, , 6); break;

    case ORA: OP_FETCH(opOra, bus->fetch, , 2); break;
    case ORA_ZP: OP_FETCH(opOra, fetchZp, , 3); break;
    case ORA_ZP_X: OP_FETCH(opOra, fetchZpX, , 4); break;
    case ORA_ABS: OP_FETCH(opOra, fetchAbs, , 4); break;
    case ORA_ABS_X: OP_FETCH(opOra, fetchAbsX, Access::Read, 4); break;
    case ORA_ABS_Y: OP_FETCH(opOra, fetchAbsY, Access::Read, 4); break;
    case ORA_INDX: OP_FETCH(opOra, fetchIndirectX, false, 6); break;
    case ORA_INDY: OP_FETCH(opOra, fetchIndirectY, Access::Read, 5); break;

    case AND: OP_FETCH(opAnd, bus->fetch, , 2); break;
    case AND_ZP: OP_FETCH(opAnd, fetchZp, , 3); break;
    case AND_ZP_X: OP_FETCH(opAnd, fetchZpX, , 4); break;
    case AND_ABS: OP_FETCH(opAnd, fetchAbs, , 4); break;
    case AND_ABS_X: OP_FETCH(opAnd, fetchAbsX, Access::Read, 4); break;
    case AND_ABS_Y: OP_FETCH(opAnd, fetchAbsY, Access::Read, 4); break;
    case AND_INDX: OP_FETCH(opAnd, fetchIndirectX, false, 6); break;
    case AND_INDY: OP_FETCH(opAnd, fetchIndirectY, Access::Read, 5); break;

    case XOR: OP_FETCH(opXor, bus->fetch, , 2); break;
    case XOR_ZP: OP_FETCH(opXor, fetchZp, , 3); break;
    case XOR_ZP_X: OP_FETCH(opXor, fetchZpX, , 4); break;
    case XOR_ABS: OP_FETCH(opXor, fetchAbs, , 4); break;
    case XOR_ABS_X: OP_FETCH(opXor, fetchAbsX, Access::Read, 4); break;
    case XOR_ABS_Y: OP_FETCH(opXor, fetchAbsY, Access::Read, 4); break;
    case XOR_INDX: OP_FETCH(opXor, fetchIndirectX, false, 6); break;
    case XOR_INDY: OP_FETCH(opXor, fetchIndirectY, Access::Read, 5); break;

    case ADC: OP_FETCH(opAdc, bus->fetch, , 2); break;
    case ADC_ZP: OP_FETCH(opAdc, fetchZp, , 3); break;
    case ADC_ZP_X: OP_FETCH(opAdc, fetchZpX, , 4); break;
    case ADC_ABS: OP_FETCH(opAdc, fetchAbs, , 4); break;
    case ADC_ABS_X: OP_FETCH(opAdc, fetchAbsX, Access::Read, 4); break;
    case ADC_ABS_Y: OP_FETCH(opAdc, fetchAbsY, Access::Read, 4); break;
    case ADC_INDX: OP_FETCH(opAdc, fetchIndirectX, false, 6); break;
    case ADC_INDY: OP_FETCH(opAdc, fetchIndirectY, Access::Read, 5); break;

    case SBC: OP_FETCH(opSbc, bus->fetch, , 2); break;
    case SBC_ZP: OP_FETCH(opSbc, fetchZp, , 3); break;
    case SBC_ZP_X: OP_FETCH(opSbc, fetchZpX, , 4); break;
    case SBC_ABS: OP_FETCH(opSbc, fetchAbs, , 4); break;
    case SBC_ABS_X: OP_FETCH(opSbc, fetchAbsX, Access::Read, 4); break;
    case SBC_ABS_Y: OP_FETCH(opSbc, fetchAbsY, Access::Read, 4); break;
    case SBC_INDX: OP_FETCH(opSbc, fetchIndirectX, false, 6); break;
    case SBC_INDY: OP_FETCH(opSbc, fetchIndirectY, Access::Read, 5); break;

    case CMP: OP_FETCH_WA(opCmp, a, bus->fetch, , 2); break;
    case CMP_ZP: OP_FETCH_WA(opCmp, a, fetchZp, , 3); break;
    case CMP_ZP_X: OP_FETCH_WA(opCmp, a, fetchZpX, , 4); break;
    case CMP_ABS: OP_FETCH_WA(opCmp, a, fetchAbs, , 4); break;
    case CMP_ABS_X: OP_FETCH_WA(opCmp, a, fetchAbsX, Access::Read, 4); break;
    case CMP_ABS_Y: OP_FETCH_WA(opCmp, a, fetchAbsY, Access::Read, 4); break;
    case CMP_INDX: OP_FETCH_WA(opCmp, a, fetchIndirectX, false, 6); break;
    case CMP_INDY: OP_FETCH_WA(opCmp, a, fetchIndirectY, Access::Read, 5); break;
    
    case CPX: OP_FETCH_WA(opCmp, x, bus->fetch, , 2); break;
    case CPX_ZP: OP_FETCH_WA(opCmp, x, fetchZp, , 3); break;
    case CPX_ABS: OP_FETCH_WA(opCmp, x, fetchAbs, , 4); break;
    case CPY: OP_FETCH_WA(opCmp, y, bus->fetch, , 2); break;
    case CPY_ZP: OP_FETCH_WA(opCmp, y, fetchZp, , 3); break;
    case CPY_ABS: OP_FETCH_WA(opCmp, y, fetchAbs, , 4); break;

    case BIT_ZP: OP_FETCH(opBit, fetchZp, , 3); break;
    case BIT_ABS: OP_FETCH(opBit, fetchAbs, , 4); break;

    case BRK:
        programCounter++;
        pushStack(programCounter >> 8);
        pushStack(programCounter);
        pushStack(cpuFlags | 0x30);
        setCpuFlag(CpuFlag::InterruptDisable, true);
        programCounter = 0xFFFE;
        programCounter = bus->fetch16();
        cycles = 7;
        break;
    case RTI: {
        cpuFlags = (pullStack() & ~0x10) | 0x20;
        uint8_t destLow = pullStack();
        uint8_t destHigh = pullStack();
        programCounter = toUint16B(destHigh, destLow);
        cycles = 6;
        break;
    }

    case SLO_ZP: OP_SLO(fetchZp, , 5); break;
    case SLO_ZP_X: OP_SLO(fetchZpX, , 6); break;
    case SLO_ABS: OP_SLO(fetchAbs, , 6); break;
    case SLO_ABS_X: OP_SLO(fetchAbsX, Access::Rmw, 7); break;
    case SLO_ABS_Y: OP_SLO(fetchAbsY, Access::Rmw, 7); break;
    case SLO_INDX: OP_SLO(fetchIndirectX, false, 8); break;
    case SLO_INDY: OP_SLO(fetchIndirectY, Access::Rmw, 7); break;

    case RLA_ZP: OP_RLA(fetchZp, , 5); break;
    case RLA_ZP_X: OP_RLA(fetchZpX, , 6); break;
    case RLA_ABS: OP_RLA(fetchAbs, , 6); break;
    case RLA_ABS_X: OP_RLA(fetchAbsX, Access::Rmw, 7); break;
    case RLA_ABS_Y: OP_RLA(fetchAbsY, Access::Rmw, 7); break;
    case RLA_INDX: OP_RLA(fetchIndirectX, false, 8); break;
    case RLA_INDY: OP_RLA(fetchIndirectY, Access::Rmw, 7); break;

    case SRE_ZP: OP_SRE(fetchZp, , 5); break;
    case SRE_ZP_X: OP_SRE(fetchZpX, , 6); break;
    case SRE_ABS: OP_SRE(fetchAbs, , 6); break;
    case SRE_ABS_X: OP_SRE(fetchAbsX, Access::Rmw, 7); break;
    case SRE_ABS_Y: OP_SRE(fetchAbsY, Access::Rmw, 7); break;
    case SRE_INDX: OP_SRE(fetchIndirectX, false, 8); break;
    case SRE_INDY: OP_SRE(fetchIndirectY, Access::Rmw, 7); break;

    case RRA_ZP: OP_RRA(fetchZp, , 5); break;
    case RRA_ZP_X: OP_RRA(fetchZpX, , 6); break;
    case RRA_ABS: OP_RRA(fetchAbs, , 6); break;
    case RRA_ABS_X: OP_RRA(fetchAbsX, Access::Rmw, 7); break;
    case RRA_ABS_Y: OP_RRA(fetchAbsY, Access::Rmw, 7); break;
    case RRA_INDX: OP_RRA(fetchIndirectX, false, 8); break;
    case RRA_INDY: OP_RRA(fetchIndirectY, Access::Rmw, 7); break;

    case SAX_ZP: OP_SAX(resolveZp, , 3); break;
    case SAX_ZP_Y: OP_SAX(resolveZpY, , 4); break;
    case SAX_ABS: OP_SAX(resolveAbs, , 4); break;
    case SAX_INDX: OP_SAX(resolveIndirectX, , 6); break;

    case LAX: 
        a = (uint8_t)((a | 0xFF) & bus->fetch());
        x = a;
        updateFlagsRegister(a);
        cycles = 2;
        break;

    case LAX_ZP: OP_LAX(fetchZp, , 3); break;
    case LAX_ZP_Y: OP_LAX(fetchZpY, , 4); break;
    case LAX_ABS: OP_LAX(fetchAbs, , 4); break;
    case LAX_ABS_Y: OP_LAX(fetchAbsY, Access::Read, 4); break;
    case LAX_INDX: OP_LAX(fetchIndirectX, false, 6); break;
    case LAX_INDY: OP_LAX(fetchIndirectY, Access::Read, 5); break;

    case DCP_ZP: OP_DCP(fetchZp, , 5); break;
    case DCP_ZP_X: OP_DCP(fetchZpX, , 6); break;
    case DCP_ABS: OP_DCP(fetchAbs, , 6); break;
    case DCP_ABS_X: OP_DCP(fetchAbsX, Access::Rmw, 7); break;
    case DCP_ABS_Y: OP_DCP(fetchAbsY, Access::Rmw, 7); break;
    case DCP_INDX: OP_DCP(fetchIndirectX, false, 8); break;
    case DCP_INDY: OP_DCP(fetchIndirectY, Access::Rmw , 8); break;
    
    case ISC_ZP: OP_ISC(fetchZp, , 5); break;
    case ISC_ZP_X: OP_ISC(fetchZpX, , 6); break;
    case ISC_ABS: OP_ISC(fetchAbs, , 6); break;
    case ISC_ABS_X: OP_ISC(fetchAbsX, Access::Rmw, 7); break;
    case ISC_ABS_Y: OP_ISC(fetchAbsY, Access::Rmw, 7); break;
    case ISC_INDX: OP_ISC(fetchIndirectX, false, 8); break;
    case ISC_INDY: OP_ISC(fetchIndirectY, Access::Rmw , 8); break;

    case LAS_ABS_Y: {
        uint8_t temp = fetchAbsY(Access::Read);
        a = (uint8_t)(temp & sp);
        x = a;
        sp = a;
        updateFlagsRegister(a);
        cycles = 4;
        break;
    }

    case ANC_1:
    case ANC_2:
        a &= bus->fetch();
        updateFlagsRegister(a);
        setCpuFlag(CpuFlag::Carry, (a & 0x80) != 0);
        cycles = 2;
        break;
    
    case ASR: {
        uint8_t temp = (uint8_t)(a & bus->fetch());
        setCpuFlag(CpuFlag::Carry, (temp & 1) != 0);
        a = temp >> 1;
        updateFlagsRegister(a);
        cycles = 2;
        break;
    }

    case ARR: {
        uint8_t temp = a & bus->fetch();
        a = ((temp >> 1) | (getCpuFlag(CpuFlag::Carry) ? 0x80 : 0));
        updateFlagsRegister(a);
        setCpuFlag(CpuFlag::Carry, (a & 0x40) != 0);
        setCpuFlag(CpuFlag::Overflow, (((a >> 6) ^ (a >> 5)) & 1) != 0);
        cycles = 2;
        break;
    }

    case ANE:
        a = ((a | 0xFF) & x & bus->fetch());
        updateFlagsRegister(a);
        cycles = 2;
        break;

    case AXS: {
        uint8_t temp = a & x;
        uint8_t result = bus->fetch();
        setCpuFlag(CpuFlag::Carry, temp >= result);
        x = (uint8_t)(temp - result);
        updateFlagsRegister(x);
        cycles = 2;
        break;
    }

    case SBC_UNOF:
        opSbc(bus->fetch());
        cycles = 2;
        break;

    case SHA_INDY: OP_SH(resolveIndirectY, Access::Write, 6, a, x, y,); break;
    case SHA_ABS_Y: OP_SH(resolveAbsY, Access::Write, 5, a, x, y,); break;
    case SHX_ABS_Y: OP_SH(resolveAbsY, Access::Write, 5, x, x, y,); break;
    case SHY_ABS_X: OP_SH(resolveAbsX, Access::Write, 5, y, y, x,); break;
    case SHS_ABS_Y: OP_SH(resolveAbsY, Access::Write, 5, a, x, y, sp = a & x); break;
    }

    cycles += extraCycles;
    tracelog(programCounter, opcode, a, x, y, sp, cpuFlags);
}

void Cpu::write(uint16_t address, uint8_t value)
{
    ram[address & 0x7FF] = value;
}

uint8_t Cpu::read(uint16_t address)
{
    return ram[address & 0x7FF];
}

bool Cpu::getCpuFlag(CpuFlag flag)
{
    return (cpuFlags & flag) != 0;
}

void Cpu::setCpuFlag(CpuFlag flag, bool state)
{
    if (state)
        cpuFlags |= flag;
    else
        cpuFlags &= ~flag;
}

void Cpu::updateFlagsRegister(uint8_t value)
{
    setCpuFlag(CpuFlag::Zero, value == 0);
    setCpuFlag(CpuFlag::Negative, value > 127);
}

void Cpu::pushStack(uint8_t value)
{
    bus->cpuWrite(0x100 + sp, value);
    sp--;
}

uint8_t Cpu::pullStack()
{
    sp++;
    return bus->cpuRead(0x100 + sp);
}

uint16_t Cpu::resolveZp() { return outFetchAddress = bus->fetch(); }
uint16_t Cpu::resolveZpX() { return outFetchAddress = (uint8_t)(bus->fetch() + x); }
uint16_t Cpu::resolveZpY() { return outFetchAddress = (uint8_t)(bus->fetch() + y); }
uint16_t Cpu::resolveAbs() { return outFetchAddress = bus->fetch16(); }
uint16_t Cpu::resolveAbsX(Access access) { return outFetchAddress = resolveIndexedAddress(bus->fetch16(), x, access); }
uint16_t Cpu::resolveAbsY(Access access) { return outFetchAddress = resolveIndexedAddress(bus->fetch16(), y, access); }

uint16_t Cpu::resolveIndirectX()
{
    uint8_t ptr = bus->fetch() + x;
    uint8_t lo = bus->cpuRead(ptr);
    uint8_t hi = bus->cpuRead((uint8_t)(ptr + 1));
    return outFetchAddress = toUint16B(hi, lo);
}

uint16_t Cpu::resolveIndirectY(Access access)
{
    uint8_t ptr = bus->fetch();
    uint8_t lo = bus->cpuRead(ptr);
    uint8_t hi = bus->cpuRead((uint8_t)(ptr + 1));
    return outFetchAddress = resolveIndexedAddress(toUint16B(hi, lo), y, access);
}

uint16_t Cpu::resolveIndexedAddress(uint16_t baseAddress, uint8_t index, Access access)
{
    uint16_t address = baseAddress + index;
    bool crossed = (baseAddress & 0xFF00) != (address & 0xFF00);
    if (crossed || access != Access::Read)
        bus->cpuRead((baseAddress & 0xFF00) | (address & 0x00FF));
    if (crossed && access == Access::Read)
        extraCycles = 1;
    return address;
}

uint8_t Cpu::fetchZp() { return bus->cpuRead(resolveZp()); }
uint8_t Cpu::fetchZpX() { return bus->cpuRead(resolveZpX()); }
uint8_t Cpu::fetchZpY() { return bus->cpuRead(resolveZpY()); }
uint8_t Cpu::fetchAbs() { return bus->cpuRead(resolveAbs()); }

uint8_t Cpu::fetchAbsX(Access access)
{
    uint16_t addr = resolveAbsX(access);
    return access == Access::Write ? 0 : bus->cpuRead(addr);
}

uint8_t Cpu::fetchAbsY(Access access)
{
    uint16_t addr = resolveAbsY(access);
    return access == Access::Write ? 0 : bus->cpuRead(addr);
}

uint8_t Cpu::fetchIndirectY(Access access)
{
    uint16_t addr = resolveIndirectY(access);
    return access == Access::Write ? 0 : bus->cpuRead(addr);
}

uint8_t Cpu::fetchIndirectX(bool isStore)
{
    uint16_t addr = resolveIndirectX();
    return isStore ? 0 : bus->cpuRead(addr);
}

void Cpu::rmwWrite(uint16_t address, uint8_t original, uint8_t result)
{
    bus->cpuWrite(address, original);
    bus->cpuWrite(address, result);
}

// Operations
uint8_t Cpu::opAsl(uint8_t input) {
    setCpuFlag(CpuFlag::Carry, input >= 0x80);
    uint8_t output = input;
    output <<= 1;

    setCpuFlag(CpuFlag::Negative, output >= 0x80);
    setCpuFlag(CpuFlag::Zero, output == 0x0);
    return output;
}

uint8_t Cpu::opLsr(uint8_t input) {
    setCpuFlag(CpuFlag::Carry, (input & 0x01) != 0);
    uint8_t output = input;
    output >>= 1;

    setCpuFlag(CpuFlag::Negative, false);
    setCpuFlag(CpuFlag::Zero, output == 0);
    return output;
}

uint8_t Cpu::opRol(uint8_t input) {
    uint8_t output = input;
    output <<= 1;
    if (getCpuFlag(CpuFlag::Carry)) {
        output |= 1;
    }

    setCpuFlag(CpuFlag::Carry, input >= 0x80);
    setCpuFlag(CpuFlag::Negative, output >= 0x80);
    setCpuFlag(CpuFlag::Zero, output == 0x0);
    
    return output;
}

uint8_t Cpu::opRor(uint8_t input) {
    uint8_t output = input;
    output >>= 1;
    if (getCpuFlag(CpuFlag::Carry)) output |= 0x80;

    setCpuFlag(CpuFlag::Carry, (input & 0x01) != 0);
    setCpuFlag(CpuFlag::Negative, output >= 0x80);
    setCpuFlag(CpuFlag::Zero, output == 0x0);

    return output;
}

uint8_t Cpu::opInc(uint8_t input) {
    uint8_t output = input;
    output++;

    setCpuFlag(CpuFlag::Negative, output >= 0x80);
    setCpuFlag(CpuFlag::Zero, output == 0x0);
    return output;
}

uint8_t Cpu::opDec(uint8_t input) {
    uint8_t output = input;
    output--;

    setCpuFlag(CpuFlag::Negative, output >= 0x80);
    setCpuFlag(CpuFlag::Zero, output == 0x0);
    return output;
}

void Cpu::opOra(uint8_t input) {
    a |= input;
    updateFlagsRegister(a);
}

void Cpu::opAnd(uint8_t input) {
    a &= input;
    updateFlagsRegister(a);
}

void Cpu::opXor(uint8_t input) {
    a ^= input;
    updateFlagsRegister(a);
}

void Cpu::opAdc(uint8_t input) {
    int sum = input + a + (getCpuFlag(CpuFlag::Carry) ? 1 : 0);
    setCpuFlag(CpuFlag::Overflow, (~(a ^ input) & (a ^ sum) & 0x80) != 0);
    setCpuFlag(CpuFlag::Carry, sum > 0xFF);
    a = sum;
    updateFlagsRegister(a);
}

void Cpu::opSbc(uint8_t input) {
    int sum = a - input - (getCpuFlag(CpuFlag::Carry) ? 0 : 1);
    setCpuFlag(CpuFlag::Overflow, ((a ^ input) & (a ^ sum) & 0x80) != 0);
    setCpuFlag(CpuFlag::Carry, sum >= 0);
    a = sum;
    updateFlagsRegister(a);
}

void Cpu::opBit(uint8_t input) {
    setCpuFlag(CpuFlag::Zero, (a & input) == 0);
    setCpuFlag(CpuFlag::Negative, (input & 0x80) != 0);
    setCpuFlag(CpuFlag::Overflow, (input & 0x40) != 0);
}

void Cpu::opCmp(uint8_t input, uint8_t reg) {
    setCpuFlag(CpuFlag::Carry, input <= reg);
    setCpuFlag(CpuFlag::Zero, input == reg);
    setCpuFlag(CpuFlag::Negative, (uint8_t)(reg - input) > 127);
}