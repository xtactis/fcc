#include "AVR.h"

_generate_dynamic_array_source(AVR);
_generate_dynamic_array_source(AVRPtr);

void printAVR(const AVRArray *instructions) {
    // NOTE(mdizdar): I wonder if there's a nicer way of going about this... (there is)
    AVR *ins = instructions->data;
    for (u64 i = 0; i < instructions->count; ++i) {
        const AVR instruction = ins[i];
        if ((instruction & 0xFC0F) == 0x9000) {
            // LDS/STS - 32-bit instruction
            const u16 SRAMaddress = ins[++i];
            const u16 reg = instruction & 0x003F;
            if (instruction & 0x0200) {
                // STS
                printf("[0x%04x%04x]\tsts r%d, 0x%x\n", instruction, SRAMaddress, reg, SRAMaddress << 1);
            } else {
                // LDS
                printf("[0x%04x%04x]\tlds 0x%x, r%d\n", instruction, SRAMaddress, SRAMaddress << 1, reg);
            }
            continue;
        }
        if ((instruction & 0xFE0C) == 0x940C) {
            // JMP/CALL - 32-bit instruction
            const u16 hi = ins[++i];
            const u32 SRAMaddress = hi | ((instruction & 0x01F0) << 14) | ((instruction & 0x0001) << 16);
            if (instruction & 0x0002) {
                // CALL
                printf("[0x%04x%04x]\tcall 0x%x\n", instruction, hi, SRAMaddress << 1);
            } else {
                // JMP
                printf("[0x%04x%04x]\tjmp 0x%x\n", instruction, hi, SRAMaddress << 1);
            }
            continue;
        }

        // from here on it's only 16 bit instructions

        if (instruction == 0) {
            // NOP
            printf("[0x0000]\tnop\n");
        } else if ((instruction >> 8) == 1) {
            // MOVW
            const u16 r1 = instruction & 0xF;
            const u16 r2 = (instruction & 0xF0) >> 4;
            printf("[0x%04x]\tmovw r%d, r%d\n", instruction, r2+16, r1+16);
        } else if ((instruction >> 8) == 2) {
            // MULS
            const u16 r1 = instruction & 0xF;
            const u16 r2 = (instruction & 0xF0) >> 4;
            printf("[0x%04x]\tmuls r%d, r%d\n", instruction, r2+16, r1+16);
        } else if ((instruction & 0xFF88) == 0x0300) {
            // MULSU
            const u16 r1 = instruction & 0x7;
            const u16 r2 = (instruction & 0x70) >> 4;
            printf("[0x%04x]\tmulsu r%d, r%d\n", instruction, r2+16, r1+16);
        } else if ((instruction & 0xFF88) == 0x0308) {
            // FMUL
            const u16 r1 = instruction & 0x7;
            const u16 r2 = (instruction & 0x70) >> 4;
            printf("[0x%04x]\tfmul r%d, r%d\n", instruction, r2+16, r1+16);
        } else if ((instruction & 0xFF88) == 0x0380) {
            // FMULS
            const u16 r1 = instruction & 0x7;
            const u16 r2 = (instruction & 0x70) >> 4;
            printf("[0x%04x]\tfmuls r%d, r%d\n", instruction, r2+16, r1+16);
        } else if ((instruction & 0xFF88) == 0x0388) {
            // FMULSU
            const u16 r1 = instruction & 0x7;
            const u16 r2 = (instruction & 0x70) >> 4;
            printf("[0x%04x]\tfmulsu r%d, r%d\n", instruction, r2+16, r1+16);
        } else if ((instruction & 0xF000) == 0x3000) {
            // CPI
            const u16 value = ((instruction >> 4) & 0xF0) + (instruction & 0xF);
            const u16 reg = (instruction >> 4) & 0xF;
            printf("[0x%04x]\tcpi r%d, 0x%x\n", instruction, reg+16, value);
        } else if ((instruction >> 14) == 0) {
            // 2-op instruction
            const u16 r2 = (instruction & 0xF) | ((instruction & 0x200) >> 5);
            const u16 r1 = (instruction & 0x1F0) >> 4;
            const u8 op = (instruction & 0x3C00) >> 10;
            const char * opnames[12];
            opnames[0] = ""; opnames[1] = "cpc"; opnames[2] = "sbc"; opnames[3] = "add";
            opnames[4] = "cpse"; opnames[5] = "cp"; opnames[6] = "sub"; opnames[7] = "adc";
            opnames[8] = "and"; opnames[9] = "eor"; opnames[10] = "or"; opnames[11] = "mov";
            printf("[0x%04x]\t%s r%d, r%d\n", instruction, opnames[op], r1, r2);
        } else if ((instruction >> 14) == 0x1) {
            // register-immediate instructions
            const u16 value = ((instruction >> 4) & 0xF0) + (instruction & 0xF);
            const u16 reg = (instruction >> 4) & 0xF;
            const u16 op = (instruction & 0x3000) >> 12;
            const char * opnames[4];
            opnames[0] = "sbci"; opnames[1] = "subi"; opnames[2] = "ori"; opnames[3] = "andi";
            printf("[0x%04x]\t%s r%d, 0x%x\n", instruction, opnames[op], reg+16, value);
        } else if ((instruction >> 10) == 0x24) {
            // load/store instructions
            const u16 reg = (instruction & 0x01F0) >> 4;
            const u8 op = (u8)((instruction & 0xF) | ((instruction & 0x200) >> 5));
            const char * opcodes[32];
            const char * after[32];
            opcodes[0] = "lds"; opcodes[1] = "ld"; opcodes[2] = "ld"; opcodes[3] = "";
            opcodes[4] = "lpm"; opcodes[5] = "lpm"; opcodes[6] = "elpm"; opcodes[7] = "elpm";
            opcodes[8] = ""; opcodes[9] = "ld"; opcodes[10] = "ld"; opcodes[11] = "";
            opcodes[12] = "ld"; opcodes[13] = "ld"; opcodes[14] = "ld"; opcodes[15] = "pop";
            opcodes[16] = "sts"; opcodes[17] = "st"; opcodes[18] = "st"; opcodes[19] = "";
            opcodes[20] = "xch z,"; opcodes[21] = "las z,"; opcodes[22] = "lac z,";
            opcodes[23] = "lat z,"; opcodes[24] = ""; opcodes[25] = "st"; opcodes[26] = "st";
            opcodes[27] = ""; opcodes[28] = "st"; opcodes[29] = "st"; opcodes[30] = "st";
            opcodes[31] = "push";
            after[0] = ""; after[1] = ", y+"; after[2] = ", -y"; after[3] = "";
            after[4] = ", z"; after[5] = ", z+"; after[6] = ", z"; after[7] = ", z+";
            after[8] = ""; after[9] = ", z+"; after[10] = ", -z"; after[11] = "";
            after[12] = ", x"; after[13] = ", x+"; after[14] = ", -x"; after[15] = "";
            after[16] = ""; after[17] = ", y+"; after[18] = ", -y"; after[19] = "";
            after[20] = ""; after[21] = ""; after[22] = ""; after[23] = ""; after[24] = "";
            after[25] = ", z+"; after[26] = ", -z"; after[27] = ""; after[28] = ", x";
            after[29] = ", x+"; after[30] = ", -x"; after[31] = "";
            printf("[0x%04x]\t%s r%d%s\n", instruction, opcodes[op], reg, after[op]);
        } else if ((instruction & 0xD000) == 0x8000) {
            // LDD/STD
            const u16 reg = (instruction & 0x01F0) >> 4;
            const u16 value = (instruction & 0x7) | ((instruction >> 7) & 0x0018) | ((instruction >> 7) & 0x0020);
            const u8 y = (instruction & 0x8) >> 3;
            const u8 s = (instruction & 0x0200) >> 9;
            const char * opnames[2];
            opnames[0] = "ldd";
            opnames[1] = "std";
            const char * after[2];
            after[0] = ", z";
            after[1] = ", y";
            printf("[0x%04x]\t%s r%d%s+%d\n", instruction, opnames[s], reg, after[y], value);
        } else if ((instruction & 0xFE08) == 0x9400) {
            // 1-op instructions
            const u16 reg = (instruction & 0x01F0) >> 4;
            const u8 op = instruction & 0x7;
            const char * opnames[8];
            opnames[0] = "com"; opnames[1] = "neg"; opnames[2] = "swap"; opnames[3] = "inc";
            opnames[4] = ""; opnames[5] = "asr"; opnames[6] = "lsr"; opnames[7] = "ror";
            if (op == 4) {
                error(0, "opcode 0x9408 doesn't exist ");
            }
            printf("[0x%04x]\t%s r%d\n", instruction, opnames[op], reg);
        } else if ((instruction & 0xFF0F) == 0x9408) {
            // SEx/CLx
            const u16 bit = (instruction & 0x0070) >> 4;
            const u8 op = (instruction & 0x0080) >> 7;
            const char * bitnames = "cznvshti";
            const char * opnames[] = {"se", "cl"};
            printf("[0x%04x]\t%s%c\n", instruction, opnames[op], bitnames[bit]);
        } else if ((instruction & 0xFF0F) == 0x9508) {
            // 0-op instructions
            const u8 op = (instruction & 0xF0) >> 4;
            const char * opnames[16];
            opnames[0] = "ret"; opnames[1] = "reti"; opnames[2] = ""; opnames[3] = "";
            opnames[4] = ""; opnames[5] = ""; opnames[6] = ""; opnames[7] = "";
            opnames[8] = "sleep"; opnames[9] = "break"; opnames[10] = "wdr"; opnames[11] = "";
            opnames[12] = "lpm"; opnames[13] = "elpm"; opnames[14] = "spm"; opnames[15] = "spm z+";
            if (!strcmp(opnames[op], "")) {
                error(0, "0-op opcode doesn't exist");
            }
            printf("[0x%04x]\t%s\n", instruction, opnames[op]);
        } else if ((instruction & 0xFEEF) == 0x9409) {
            // Indirect jump/call to Z or EIND:Z
            const u8 op = (u8)(((instruction & 0x0100) >> 7) | (instruction & 0x0010) >> 4);
            const char * opnames[4];
            opnames[0] = "ijmp";
            opnames[1] = "eijmp";
            opnames[2] = "icall";
            opnames[3] = "eicall";
            printf("[0x%04x]\t%s\n", instruction, opnames[op]);
        } else if ((instruction & 0xFE0F) == 0x940A) {
            // DEC
            const u16 reg = (instruction & 0x01F0) >> 4;
            printf("[0x%04x]\tdec r%d\n", instruction, reg);
        } else if ((instruction & 0xFF0F) == 0x940B) {
            // DES
            const u16 value = (instruction & 0x00F0) >> 4;
            printf("[0x%04x]\tdes 0x%x\n", instruction, value);
        } else if ((instruction & 0xFE00) == 0x9600) {
            // ADIW/SBIW
            const u8 value = (instruction & 0x000F) | ((instruction & 0x00C0) >> 2);
            const u8 reg = (instruction & 0x0030) >> 4;
            const u8 op = (instruction & 0x0100) >> 8;
            const char * opnames[2];
            opnames[0] = "adiw";
            opnames[1] = "sbiw";
            printf("[0x%04x]\t%s r%d, 0x%x\t", instruction, opnames[op], (reg+12)*2, value);
        } else if ((instruction & 0xFC00) == 0x9800) {
            // CBI/SBI/SBIC/SBIS
            const u8 value = (instruction & 0x00F8) >> 3;
            const u8 bit = instruction & 0x7;
            const u8 op = (instruction & 0x0300) >> 8;
            const char * opnames[4];
            opnames[0] = "cbi";
            opnames[1] = "sbic";
            opnames[2] = "sbi";
            opnames[3] = "sbis";
            printf("[0x%04x]\t%s 0x%x, 0x%x\n", instruction, opnames[op], value, bit);
        } else if ((instruction & 0xFC00) == 0x9C00) {
            // MUL, unsigned: R1:R0 = Rr x Rd
            const u16 r1 = (instruction & 0xF) | ((instruction & 0x200) >> 5);
            const u16 r2 = (instruction & 0x1F0) >> 4;
            printf("[0x%04x]\tmul r%d, r%d\n", instruction, r2, r1);
        } else if ((instruction & 0xF000) == 0xB000) {
            // IN/OUT to I/O space
            const u16 address = (instruction & 0xF) | ((instruction & 0x600) >> 5);
            const u16 reg = (instruction & 0x1F0) >> 4;
            if (instruction & 0x0800) {
                printf("[0x%04x]\tout 0x%x, r%d\n", instruction, address, reg);
            } else {
                printf("[0x%04x]\tin r%d, 0x%x\n", instruction, reg, address);
            }
        } else if ((instruction & 0xE000) == 0xC000) {
            // RJMP/RCALL
            s16 offset = instruction & 0x0FFF;
            if (offset & 0x0800) {
                offset -= 1 << 12;
            }
            if (instruction & 0x1000) {
                printf("[0x%04x]\trcall %d\n", instruction, offset*2);
            } else {
                printf("[0x%04x]\trjmp %d\n", instruction, offset*2); // NOTE(mdizdar): the offset may be incorrect, figure it out
            }
        } else if ((instruction >> 12) == 0xE) {
            // LDI
            const u16 value = ((instruction >> 4) & 0xF0) + (instruction & 0xF);
            const u16 reg = (instruction >> 4) & 0xF;
            printf("[0x%04x]\tldi r%d, 0x%x\n", instruction, reg+16, value);
        } else if ((instruction & 0xF800) == 0xF000) {
            // breaks
            s8 offset = (s8)((instruction & 0x03F8) >> 3);
            if (offset & 0x40) {
                offset -= 1 << 7;
            }
            const u8 op = (u8)((instruction & 0x7) | ((instruction & 0x0400) >> 7));
            const char * opnames[16];
            opnames[0] = "brcs"; opnames[1] = "breq"; opnames[2] = "brmi"; opnames[3] = "brvs";
            opnames[4] = "brlt"; opnames[5] = "brhs"; opnames[6] = "brts"; opnames[7] = "brie";
            opnames[8] = "brcc"; opnames[9] = "brne"; opnames[10] = "brpl";
            opnames[11] = "brvc"; opnames[12] = "brge"; opnames[13] = "brhc";
            opnames[14] = "brtc"; opnames[15] = "brid";
            printf("[0x%04x]\t%s %d\n", instruction, opnames[op], offset*2);
        } else if ((instruction & 0xFC08) == 0xF800) {
            //BLD/BST
            const u8 bit = (instruction & 0x7);
            const u16 reg = (instruction >> 4) & 0xF;
            if (instruction & 0x0200) {
                printf("[0x%04x]\tbst r%d, %u\n", instruction, reg, bit);
            } else {
                printf("[0x%04x]\tbld r%d, %u\n", instruction, reg, bit);
            }
        } else if ((instruction & 0xFC08) == 0xFC00) {
            // SBRC/SBRS
            const u8 bit = (instruction & 0x7);
            const u16 reg = (instruction >> 4) & 0xF;
            if (instruction & 0x0200) {
                printf("[0x%04x]\tsbrs r%d, %u\n", instruction, reg, bit);
            } else {
                printf("[0x%04x]\tsbrc r%d, %u\n", instruction, reg, bit);
            }
        } else {
            error(0, "You have invented a new AVR instruction, gz");
        }
    }

}

void saveAVR(const AVRArray *instructions, char *outfile) {
    u64 len = strlen(outfile);
    char *of = malloc(sizeof(char) * len+5);
    strcpy(of, outfile);
    strcat(of, ".asm");
    FILE *fp = fopen(of, "w");
    AVR *ins = instructions->data;
    for (u64 i = 0; i < instructions->count; ++i) {
        fprintf(fp, "%4lx:\t", i*2);
        const AVR instruction = ins[i];
        if ((instruction & 0xFC0F) == 0x9000) {
            // LDS/STS - 32-bit instruction
            const u16 SRAMaddress = ins[++i];
            const u16 reg = instruction & 0x003F;
            if (instruction & 0x0200) {
                // STS
                fprintf(fp, "[0x%04x%04x]\tsts r%d, 0x%x\n", instruction, SRAMaddress, reg, SRAMaddress << 1);
            } else {
                // LDS
                fprintf(fp, "[0x%04x%04x]\tlds 0x%x, r%d\n", instruction, SRAMaddress, SRAMaddress << 1, reg);
            }
            continue;
        }
        if ((instruction & 0xFE0C) == 0x940C) {
            // JMP/CALL - 32-bit instruction
            const u16 hi = ins[++i];
            const u32 SRAMaddress = hi | ((instruction & 0x01F0) << 14) | ((instruction & 0x0001) << 16);
            if (instruction & 0x0002) {
                // CALL
                fprintf(fp, "[0x%04x%04x]\tcall 0x%x\n", instruction, hi, SRAMaddress << 1);
            } else {
                // JMP
                fprintf(fp, "[0x%04x%04x]\tjmp 0x%x\n", instruction, hi, SRAMaddress << 1);
            }
            continue;
        }

        // from here on it's only 16 bit instructions

        if (instruction == 0) {
            // NOP
            fprintf(fp, "[0x0000]\tnop\n");
        } else if ((instruction >> 8) == 1) {
            // MOVW
            const u16 r1 = instruction & 0xF;
            const u16 r2 = (instruction & 0xF0) >> 4;
            fprintf(fp, "[0x%04x]\tmovw r%d, r%d\n", instruction, r2+16, r1+16);
        } else if ((instruction >> 8) == 2) {
            // MULS
            const u16 r1 = instruction & 0xF;
            const u16 r2 = (instruction & 0xF0) >> 4;
            fprintf(fp, "[0x%04x]\tmuls r%d, r%d\n", instruction, r2+16, r1+16);
        } else if ((instruction & 0xFF88) == 0x0300) {
            // MULSU
            const u16 r1 = instruction & 0x7;
            const u16 r2 = (instruction & 0x70) >> 4;
            fprintf(fp, "[0x%04x]\tmulsu r%d, r%d\n", instruction, r2+16, r1+16);
        } else if ((instruction & 0xFF88) == 0x0308) {
            // FMUL
            const u16 r1 = instruction & 0x7;
            const u16 r2 = (instruction & 0x70) >> 4;
            fprintf(fp, "[0x%04x]\tfmul r%d, r%d\n", instruction, r2+16, r1+16);
        } else if ((instruction & 0xFF88) == 0x0380) {
            // FMULS
            const u16 r1 = instruction & 0x7;
            const u16 r2 = (instruction & 0x70) >> 4;
            fprintf(fp, "[0x%04x]\tfmuls r%d, r%d\n", instruction, r2+16, r1+16);
        } else if ((instruction & 0xFF88) == 0x0388) {
            // FMULSU
            const u16 r1 = instruction & 0x7;
            const u16 r2 = (instruction & 0x70) >> 4;
            fprintf(fp, "[0x%04x]\tfmulsu r%d, r%d\n", instruction, r2+16, r1+16);
        } else if ((instruction & 0xF000) == 0x3000) {
            // CPI
            const u16 value = ((instruction >> 4) & 0xF0) + (instruction & 0xF);
            const u16 reg = (instruction >> 4) & 0xF;
            fprintf(fp, "[0x%04x]\tcpi r%d, 0x%x\n", instruction, reg+16, value);
        } else if ((instruction >> 14) == 0) {
            // 2-op instruction
            const u16 r2 = (instruction & 0xF) | ((instruction & 0x200) >> 5);
            const u16 r1 = (instruction & 0x1F0) >> 4;
            const u8 op = (instruction & 0x3C00) >> 10;
            const char * opnames[12];
            opnames[0] = ""; opnames[1] = "cpc"; opnames[2] = "sbc"; opnames[3] = "add";
            opnames[4] = "cpse"; opnames[5] = "cp"; opnames[6] = "sub"; opnames[7] = "adc";
            opnames[8] = "and"; opnames[9] = "eor"; opnames[10] = "or"; opnames[11] = "mov";
            fprintf(fp, "[0x%04x]\t%s r%d, r%d\n", instruction, opnames[op], r1, r2);
        } else if ((instruction >> 14) == 0x1) {
            // register-immediate instructions
            const u16 value = ((instruction >> 4) & 0xF0) + (instruction & 0xF);
            const u16 reg = (instruction >> 4) & 0xF;
            const u16 op = (instruction & 0x3000) >> 12;
            const char * opnames[4];
            opnames[0] = "sbci"; opnames[1] = "subi"; opnames[2] = "ori"; opnames[3] = "andi";
            fprintf(fp, "[0x%04x]\t%s r%d, 0x%x\n", instruction, opnames[op], reg+16, value);
        } else if ((instruction >> 10) == 0x24) {
            // load/store instructions
            const u16 reg = (instruction & 0x01F0) >> 4;
            const u8 op = (u8)((instruction & 0xF) | ((instruction & 0x200) >> 5));
            const char * opcodes[32];
            const char * after[32];
            opcodes[0] = "lds"; opcodes[1] = "ld"; opcodes[2] = "ld"; opcodes[3] = "";
            opcodes[4] = "lpm"; opcodes[5] = "lpm"; opcodes[6] = "elpm"; opcodes[7] = "elpm";
            opcodes[8] = ""; opcodes[9] = "ld"; opcodes[10] = "ld"; opcodes[11] = "";
            opcodes[12] = "ld"; opcodes[13] = "ld"; opcodes[14] = "ld"; opcodes[15] = "pop";
            opcodes[16] = "sts"; opcodes[17] = "st"; opcodes[18] = "st"; opcodes[19] = "";
            opcodes[20] = "xch z,"; opcodes[21] = "las z,"; opcodes[22] = "lac z,";
            opcodes[23] = "lat z,"; opcodes[24] = ""; opcodes[25] = "st"; opcodes[26] = "st";
            opcodes[27] = ""; opcodes[28] = "st"; opcodes[29] = "st"; opcodes[30] = "st";
            opcodes[31] = "push";
            after[0] = ""; after[1] = ", y+"; after[2] = ", -y"; after[3] = "";
            after[4] = ", z"; after[5] = ", z+"; after[6] = ", z"; after[7] = ", z+";
            after[8] = ""; after[9] = ", z+"; after[10] = ", -z"; after[11] = "";
            after[12] = ", x"; after[13] = ", x+"; after[14] = ", -x"; after[15] = "";
            after[16] = ""; after[17] = ", y+"; after[18] = ", -y"; after[19] = "";
            after[20] = ""; after[21] = ""; after[22] = ""; after[23] = ""; after[24] = "";
            after[25] = ", z+"; after[26] = ", -z"; after[27] = ""; after[28] = ", x";
            after[29] = ", x+"; after[30] = ", -x"; after[31] = "";
            fprintf(fp, "[0x%04x]\t%s r%d%s\n", instruction, opcodes[op], reg, after[op]);
        } else if ((instruction & 0xD000) == 0x8000) {
            // LDD/STD
            const u16 reg = (instruction & 0x01F0) >> 4;
            const u16 value = (instruction & 0x7) | ((instruction >> 7) & 0x0018) | ((instruction >> 7) & 0x0020);
            const u8 y = (instruction & 0x8) >> 3;
            const u8 s = (instruction & 0x0200) >> 9;
            const char * opnames[2];
            opnames[0] = "ldd";
            opnames[1] = "std";
            const char * after[2];
            after[0] = ", z";
            after[1] = ", y";
            fprintf(fp, "[0x%04x]\t%s r%d%s+%d\n", instruction, opnames[s], reg, after[y], value);
        } else if ((instruction & 0xFE08) == 0x9400) {
            // 1-op instructions
            const u16 reg = (instruction & 0x01F0) >> 4;
            const u8 op = instruction & 0x7;
            const char * opnames[8];
            opnames[0] = "com"; opnames[1] = "neg"; opnames[2] = "swap"; opnames[3] = "inc";
            opnames[4] = ""; opnames[5] = "asr"; opnames[6] = "lsr"; opnames[7] = "ror";
            if (op == 4) {
                error(0, "opcode 0x9408 doesn't exist ");
            }
            fprintf(fp, "[0x%04x]\t%s r%d\n", instruction, opnames[op], reg);
        } else if ((instruction & 0xFF0F) == 0x9408) {
            // SEx/CLx
            const u16 bit = (instruction & 0x0070) >> 4;
            const u8 op = (instruction & 0x0080) >> 7;
            const char * bitnames = "cznvshti";
            const char * opnames[] = {"se", "cl"};
            fprintf(fp, "[0x%04x]\t%s%c\n", instruction, opnames[op], bitnames[bit]);
        } else if ((instruction & 0xFF0F) == 0x9508) {
            // 0-op instructions
            const u8 op = (instruction & 0xF0) >> 4;
            const char * opnames[16];
            opnames[0] = "ret"; opnames[1] = "reti"; opnames[2] = ""; opnames[3] = "";
            opnames[4] = ""; opnames[5] = ""; opnames[6] = ""; opnames[7] = "";
            opnames[8] = "sleep"; opnames[9] = "break"; opnames[10] = "wdr"; opnames[11] = "";
            opnames[12] = "lpm"; opnames[13] = "elpm"; opnames[14] = "spm"; opnames[15] = "spm z+";
            if (!strcmp(opnames[op], "")) {
                error(0, "0-op opcode doesn't exist");
            }
            fprintf(fp, "[0x%04x]\t%s\n", instruction, opnames[op]);
        } else if ((instruction & 0xFEEF) == 0x9409) {
            // Indirect jump/call to Z or EIND:Z
            const u8 op = (u8)(((instruction & 0x0100) >> 7) | (instruction & 0x0010) >> 4);
            const char * opnames[4];
            opnames[0] = "ijmp";
            opnames[1] = "eijmp";
            opnames[2] = "icall";
            opnames[3] = "eicall";
            fprintf(fp, "[0x%04x]\t%s\n", instruction, opnames[op]);
        } else if ((instruction & 0xFE0F) == 0x940A) {
            // DEC
            const u16 reg = (instruction & 0x01F0) >> 4;
            fprintf(fp, "[0x%04x]\tdec r%d\n", instruction, reg);
        } else if ((instruction & 0xFF0F) == 0x940B) {
            // DES
            const u16 value = (instruction & 0x00F0) >> 4;
            fprintf(fp, "[0x%04x]\tdes 0x%x\n", instruction, value);
        } else if ((instruction & 0xFE00) == 0x9600) {
            // ADIW/SBIW
            const u8 value = (instruction & 0x000F) | ((instruction & 0x00C0) >> 2);
            const u8 reg = (instruction & 0x0030) >> 4;
            const u8 op = (instruction & 0x0100) >> 8;
            const char * opnames[2];
            opnames[0] = "adiw";
            opnames[1] = "sbiw";
            fprintf(fp, "[0x%04x]\t%s r%d, 0x%x\t", instruction, opnames[op], (reg+12)*2, value);
        } else if ((instruction & 0xFC00) == 0x9800) {
            // CBI/SBI/SBIC/SBIS
            const u8 value = (instruction & 0x00F8) >> 3;
            const u8 bit = instruction & 0x7;
            const u8 op = (instruction & 0x0300) >> 8;
            const char * opnames[4];
            opnames[0] = "cbi";
            opnames[1] = "sbic";
            opnames[2] = "sbi";
            opnames[3] = "sbis";
            fprintf(fp, "[0x%04x]\t%s 0x%x, 0x%x\n", instruction, opnames[op], value, bit);
        } else if ((instruction & 0xFC00) == 0x9C00) {
            // MUL, unsigned: R1:R0 = Rr x Rd
            const u16 r1 = (instruction & 0xF) | ((instruction & 0x200) >> 5);
            const u16 r2 = (instruction & 0x1F0) >> 4;
            fprintf(fp, "[0x%04x]\tmul r%d, r%d\n", instruction, r2, r1);
        } else if ((instruction & 0xF000) == 0xB000) {
            // IN/OUT to I/O space
            const u16 address = (instruction & 0xF) | ((instruction & 0x600) >> 5);
            const u16 reg = (instruction & 0x1F0) >> 4;
            if (instruction & 0x0800) {
                fprintf(fp, "[0x%04x]\tout 0x%x, r%d\n", instruction, address, reg);
            } else {
                fprintf(fp, "[0x%04x]\tin r%d, 0x%x\n", instruction, reg, address);
            }
        } else if ((instruction & 0xE000) == 0xC000) {
            // RJMP/RCALL
            s16 offset = instruction & 0x0FFF;
            if (offset & 0x0800) {
                offset -= 1 << 12;
            }
            if (instruction & 0x1000) {
                fprintf(fp, "[0x%04x]\trcall %d\n", instruction, offset*2);
            } else {
                fprintf(fp, "[0x%04x]\trjmp %d\n", instruction, offset*2); // NOTE(mdizdar): the offset may be incorrect, figure it out
            }
        } else if ((instruction >> 12) == 0xE) {
            // LDI
            const u16 value = ((instruction >> 4) & 0xF0) + (instruction & 0xF);
            const u16 reg = (instruction >> 4) & 0xF;
            fprintf(fp, "[0x%04x]\tldi r%d, 0x%x\n", instruction, reg+16, value);
        } else if ((instruction & 0xF800) == 0xF000) {
            // breaks
            s8 offset = (s8)((instruction & 0x03F8) >> 3);
            if (offset & 0x40) {
                offset -= 1 << 7;
            }
            const u8 op = (u8)((instruction & 0x7) | ((instruction & 0x0400) >> 7));
            const char * opnames[16];
            opnames[0] = "brcs"; opnames[1] = "breq"; opnames[2] = "brmi"; opnames[3] = "brvs";
            opnames[4] = "brlt"; opnames[5] = "brhs"; opnames[6] = "brts"; opnames[7] = "brie";
            opnames[8] = "brcc"; opnames[9] = "brne"; opnames[10] = "brpl";
            opnames[11] = "brvc"; opnames[12] = "brge"; opnames[13] = "brhc";
            opnames[14] = "brtc"; opnames[15] = "brid";
            fprintf(fp, "[0x%04x]\t%s %d\n", instruction, opnames[op], offset*2);
        } else if ((instruction & 0xFC08) == 0xF800) {
            //BLD/BST
            const u8 bit = (instruction & 0x7);
            const u16 reg = (instruction >> 4) & 0xF;
            if (instruction & 0x0200) {
                fprintf(fp, "[0x%04x]\tbst r%d, %u\n", instruction, reg, bit);
            } else {
                fprintf(fp, "[0x%04x]\tbld r%d, %u\n", instruction, reg, bit);
            }
        } else if ((instruction & 0xFC08) == 0xFC00) {
            // SBRC/SBRS
            const u8 bit = (instruction & 0x7);
            const u16 reg = (instruction >> 4) & 0xF;
            if (instruction & 0x0200) {
                fprintf(fp, "[0x%04x]\tsbrs r%d, %u\n", instruction, reg, bit);
            } else {
                fprintf(fp, "[0x%04x]\tsbrc r%d, %u\n", instruction, reg, bit);
            }
        } else {
            error(0, "You have invented a new AVR instruction, gz");
        }
    }
    fclose(fp);
}

void saveIntelHex_helper(const AVRArray *instructions, FILE *fp) {
    u8 checksum = 0;
    AVR *ins = instructions->data;
    for (u64 i = 0; i < instructions->count; ++i) {
        if (i % 8 == 0) {
            if (i) {
                fprintf(fp, "%02X\n", (u8)(-checksum));
            }
            u8 numberOfRecords = (u8)(min(16, (int)(instructions->count-i)*2));
            fprintf(fp, ":%02X%04X00", numberOfRecords, (u16)(i*2));
            checksum = numberOfRecords;
            checksum += (u8)((2*i) & 0xFFFF);
            checksum += (u8)((2*i) >> 8);
            //checksum = (u8)(numberOfRecords+i*2);
        }
        u16 x = swapEndiannes16(ins[i]);
        fprintf(fp, "%04X", x);
        checksum += (u8)(x & 0xFFFF);
        checksum += (u8)(x >> 8);
    }
    fprintf(fp, "%02X\n", (u8)(-checksum));
    fprintf(fp, ":00000001FF\n");
}

void printIntelHex(const AVRArray *instructions) {
    saveIntelHex_helper(instructions, stdout);
}

void saveIntelHex(const AVRArray *instructions, char *outfile) {
    u64 len = strlen(outfile);
    char *of = malloc(sizeof(char) * len+5);
    strcpy(of, outfile);
    strcat(of, ".hex");
    FILE *fp = fopen(of, "w");
    saveIntelHex_helper(instructions, fp);
    fclose(fp);
}
