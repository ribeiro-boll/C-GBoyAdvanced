//
// Created by bolota on 12/10/2026.
//
#include "include/glossary.h"
#include "include/headers.h"
#include "include/tests_suit.h"
#include "include/arm_opcode_handler.h"

// Fixture da suite: usa o estado da CPU sem depender da API sob teste.
extern CPU_Agregator cpu;
// -------------- debug start -------------

#ifndef ARM_TEST_PRINT_PASSES
#define ARM_TEST_PRINT_PASSES 0
#endif


#ifndef ARM_TEST_PAUSE_ON_FAIL
#define ARM_TEST_PAUSE_ON_FAIL 1
#endif

static void arm_test_pause_after_failure(void) {
    if (ARM_TEST_PAUSE_ON_FAIL) {
        printf("    [ENTER] continuar para o proximo teste...\n");
        getchar();
    }
}

#define MEM_TEST_BYTE     0u
#define MEM_TEST_HALFWORD 1u
#define MEM_TEST_WORD     2u

#define CPU_TEST_MODE_SYS 0x1Fu
#define CPU_TEST_MODE_FIQ 0x11u
#define CPU_TEST_MODE_SVC 0x13u
#define CPU_TEST_MODE_ABT 0x17u
#define CPU_TEST_MODE_IRQ 0x12u
#define CPU_TEST_MODE_UND 0x1Bu

static bool mem_test_word_bytes_match(word_type anchor, word_type expected, word_type got_bytes[4]) {
    bool ok = true;
    for (unsigned lane = 0; lane < 4; lane++) {
        got_bytes[lane] = read_from_memory_via_databus(anchor + lane, MEM_TEST_BYTE);
        word_type expected_byte = (expected >> (lane * 8u)) & 0xFFu;
        if (got_bytes[lane] != expected_byte) {
            ok = false;
        }
    }
    return ok;
}

static bool mem_test_word_halfwords_match(word_type anchor, word_type expected, word_type got_hw[2]) {
    got_hw[0] = read_from_memory_via_databus(anchor, MEM_TEST_HALFWORD);
    got_hw[1] = read_from_memory_via_databus(anchor + 2u, MEM_TEST_HALFWORD);
    return (got_hw[0] == (expected & 0xFFFFu)) &&
           (got_hw[1] == ((expected >> 16u) & 0xFFFFu));
}

// ============================================================
//              DATA PROCESSING TEST ECOSYSTEM
//
// Cobre os 16 opcodes:
//
// 0000 AND
// 0001 EOR
// 0010 SUB
// 0011 RSB
// 0100 ADD
// 0101 ADC
// 0110 SBC
// 0111 RSC
// 1000 TST
// 1001 TEQ
// 1010 CMP
// 1011 CMN
// 1100 ORR
// 1101 MOV
// 1110 BIC
// 1111 MVN
//
// Cobre também:
//   - instruções com e sem S
//   - N / Z / C / V
//   - carry / borrow
//   - signed overflow
//   - shifter carry x arithmetic carry
//   - carry de entrada de ADC/SBC/RSC
//   - shift imediato
//   - shift por registrador
//   - low 8 bits de Rs
//   - immediate rotated
//   - preservação de flags
//   - preservação de source registers
//
// NÃO cobre:
//   - S=1 + Rd=R15
//     porque aí entra SPSR/CPSR + processor modes/exceptions.
// ============================================================


#define DP_TEST_SENTINEL 0xDEADBEEF


// ============================================================
// OPCODES
// ============================================================

enum {
    DP_OP_AND = 0b0000,
    DP_OP_EOR = 0b0001,
    DP_OP_SUB = 0b0010,
    DP_OP_RSB = 0b0011,
    DP_OP_ADD = 0b0100,
    DP_OP_ADC = 0b0101,
    DP_OP_SBC = 0b0110,
    DP_OP_RSC = 0b0111,
    DP_OP_TST = 0b1000,
    DP_OP_TEQ = 0b1001,
    DP_OP_CMP = 0b1010,
    DP_OP_CMN = 0b1011,
    DP_OP_ORR = 0b1100,
    DP_OP_MOV = 0b1101,
    DP_OP_BIC = 0b1110,
    DP_OP_MVN = 0b1111
};


enum {
    DP_SHIFT_LSL = 0b00,
    DP_SHIFT_LSR = 0b01,
    DP_SHIFT_ASR = 0b10,
    DP_SHIFT_ROR = 0b11
};


// ============================================================
// OPCODE BUILDERS
// ============================================================


// ------------------------------------------------------------
// Data Processing
//
// Operand2 = Rm
//
// Na prática:
//
// Rm LSL #0
// ------------------------------------------------------------

#define ARM_DP_REG(OP, S, RN, RD, RM) ( \
    0xE0000000u |                      \
    (((OP) & 0xFu) << 21) |            \
    (((S)  & 0x1u) << 20) |            \
    (((RN) & 0xFu) << 16) |            \
    (((RD) & 0xFu) << 12) |            \
    ((RM) & 0xFu)                       \
)


// ------------------------------------------------------------
// Data Processing
//
// Operand2 = Rm shift #immediate
// ------------------------------------------------------------

#define ARM_DP_SHIFT_IMM(OP, S, RN, RD, RM, TYPE, AMOUNT) ( \
    0xE0000000u |                                           \
    (((OP)     & 0xFu)  << 21) |                            \
    (((S)      & 0x1u)  << 20) |                            \
    (((RN)     & 0xFu)  << 16) |                            \
    (((RD)     & 0xFu)  << 12) |                            \
    (((AMOUNT) & 0x1Fu) << 7) |                             \
    (((TYPE)   & 0x3u)  << 5) |                             \
    ((RM) & 0xFu)                                           \
)


// ------------------------------------------------------------
// Data Processing
//
// Operand2 = Rm shift Rs
//
// bit4 = 1
// bit7 = 0
// ------------------------------------------------------------

#define ARM_DP_SHIFT_REG(OP, S, RN, RD, RM, TYPE, RS) ( \
    0xE0000000u |                                      \
    (((OP)   & 0xFu) << 21) |                          \
    (((S)    & 0x1u) << 20) |                          \
    (((RN)   & 0xFu) << 16) |                          \
    (((RD)   & 0xFu) << 12) |                          \
    (((RS)   & 0xFu) << 8) |                           \
    (((TYPE) & 0x3u) << 5) |                           \
    (1u << 4) |                                        \
    ((RM) & 0xFu)                                      \
)


// ------------------------------------------------------------
// Data Processing immediate
//
// Operand2:
//
//     imm8 ROR (ROT * 2)
//
// ROT é o campo de 4 bits do opcode.
//
// Ex:
//
// ROT = 4
// rotate real = 8
// ------------------------------------------------------------

#define ARM_DP_IMM(OP, S, RN, RD, ROT, IMM8) ( \
    0xE2000000u |                              \
    (((OP)   & 0xFu) << 21) |                  \
    (((S)    & 0x1u) << 20) |                  \
    (((RN)   & 0xFu) << 16) |                  \
    (((RD)   & 0xFu) << 12) |                  \
    (((ROT)  & 0xFu) << 8) |                   \
    ((IMM8) & 0xFFu)                           \
)


// ============================================================
// TEST STATE HELPERS
// ============================================================

static void arm_test_reset_state(void) {
    // Reset somente para testes: todos os bancos, SPSRs, PC e flags.
    // Modo normal em ARM state, com M[4:0] valido. Nao usa write_to_register()
    // para evitar que uma falha de banking contamine o setup.
    cpu = (CPU_Agregator){0};
#ifdef USER
    cpu.CPSR = 0x10u;
#else
    cpu.CPSR = 0x1Fu;
#endif
}


static void arm_test_set_flags(
    bool N,
    bool Z,
    bool C,
    bool V
) {

    flip_flag_N(false);
    flip_flag_Z(false);
    flip_flag_C(false);
    flip_flag_V(false);

    if (N) {
        flip_flag_N(true);
    }

    if (Z) {
        flip_flag_Z(true);
    }

    if (C) {
        flip_flag_C(true);
    }

    if (V) {
        flip_flag_V(true);
    }
}


// ============================================================
// TEST STRUCT
// ============================================================

typedef struct {

    const char *name;

    word_type opcode;

    /*
     * Convenção de todos os testes:
     *
     * R0 = destino / sentinel
     * R1 = Rn
     * R2 = Rm
     * R3 = Rs
     */

    word_type r1;
    word_type r2;
    word_type r3;

    /*
     * Flags ANTES da instrução
     */
    bool N;
    bool Z;
    bool C;
    bool V;

    /*
     * Estado esperado DEPOIS
     */
    word_type expected_r0;

    bool expected_N;
    bool expected_Z;
    bool expected_C;
    bool expected_V;

} dp_torture_test_t;


// ============================================================
// TEST DATABASE
// ============================================================

static dp_torture_test_t dp_torture_tests[] = {

    // ========================================================
    // 00 - 11
    //
    // OPERAÇÕES SEM S
    //
    // Resultado deve estar correto e TODAS as flags devem
    // permanecer exatamente como estavam.
    // ========================================================

    {
        "AND sem S - resultado + flags preservadas",

        ARM_DP_REG(DP_OP_AND, 0, 1, 0, 2),

        0xF0F0F0F0,
        0x0FF00FF0,
        0,

        true, true, false, true,

        0x00F000F0,

        true, true, false, true
    },

    {
        "EOR sem S - resultado + flags preservadas",

        ARM_DP_REG(DP_OP_EOR, 0, 1, 0, 2),

        0xF0F0F0F0,
        0x0FF00FF0,
        0,

        true, true, false, true,

        0xFF00FF00,

        true, true, false, true
    },

    {
        "SUB sem S - 10 - 3",

        ARM_DP_REG(DP_OP_SUB, 0, 1, 0, 2),

        10,
        3,
        0,

        true, true, false, true,

        7,

        true, true, false, true
    },

    {
        "RSB sem S - 3 - 10",

        ARM_DP_REG(DP_OP_RSB, 0, 1, 0, 2),

        10,
        3,
        0,

        true, true, false, true,

        0xFFFFFFF9,

        true, true, false, true
    },

    {
        "ADD sem S - 10 + 3",

        ARM_DP_REG(DP_OP_ADD, 0, 1, 0, 2),

        10,
        3,
        0,

        true, true, false, true,

        13,

        true, true, false, true
    },

    {
        "ADC sem S - C=1",

        ARM_DP_REG(DP_OP_ADC, 0, 1, 0, 2),

        10,
        3,
        0,

        true, false, true, true,

        14,

        true, false, true, true
    },

    {
        "SBC sem S - C=1",

        ARM_DP_REG(DP_OP_SBC, 0, 1, 0, 2),

        10,
        3,
        0,

        true, false, true, true,

        7,

        true, false, true, true
    },

    {
        "RSC sem S - C=1",

        ARM_DP_REG(DP_OP_RSC, 0, 1, 0, 2),

        10,
        3,
        0,

        true, false, true, true,

        0xFFFFFFF9,

        true, false, true, true
    },

    {
        "ORR sem S",

        ARM_DP_REG(DP_OP_ORR, 0, 1, 0, 2),

        0xF000F000,
        0x0F0F00F0,
        0,

        true, true, false, true,

        0xFF0FF0F0,

        true, true, false, true
    },

    {
        "MOV sem S",

        ARM_DP_REG(DP_OP_MOV, 0, 0, 0, 2),

        0,
        0x12345678,
        0,

        true, true, false, true,

        0x12345678,

        true, true, false, true
    },

    {
        "BIC sem S",

        ARM_DP_REG(DP_OP_BIC, 0, 1, 0, 2),

        0xFFFF00FF,
        0x00FF0F0F,
        0,

        true, true, false, true,

        0xFF0000F0,

        true, true, false, true
    },

    {
        "MVN sem S",

        ARM_DP_REG(DP_OP_MVN, 0, 0, 0, 2),

        0,
        0x12345678,
        0,

        true, true, false, true,

        0xEDCBA987,

        true, true, false, true
    },


    // ========================================================
    // 12 - 19
    //
    // LÓGICAS COM S
    //
    // N = bit31 do resultado
    // Z = resultado == 0
    // C = carry produzido pelo barrel shifter
    // V = preservado
    // ========================================================

    {
        "ANDS - resultado zero - C preservado",

        ARM_DP_REG(DP_OP_AND, 1, 1, 0, 2),

        0x000000F0,
        0x0000000F,
        0,

        true, false, true, true,

        0x00000000,

        false, true, true, true
    },

    {
        "ANDS - LSL #1 gera N=1 C=1",

        ARM_DP_SHIFT_IMM(
            DP_OP_AND,
            1,
            1,
            0,
            2,
            DP_SHIFT_LSL,
            1
        ),

        0xFFFFFFFF,
        0xC0000000,
        0,

        false, false, false, true,

        0x80000000,

        true, false, true, true
    },

    {
        "EORS - resultado negativo",

        ARM_DP_REG(DP_OP_EOR, 1, 1, 0, 2),

        0xFFFFFFFF,
        0x7FFFFFFF,
        0,

        false, false, false, true,

        0x80000000,

        true, false, false, true
    },

    {
        "ORRS - ROR #1 - shifter C=1",

        ARM_DP_SHIFT_IMM(
            DP_OP_ORR,
            1,
            1,
            0,
            2,
            DP_SHIFT_ROR,
            1
        ),

        0x00000000,
        0x00000001,
        0,

        false, false, false, false,

        0x80000000,

        true, false, true, false
    },

    {
        "BICS - resultado zero",

        ARM_DP_REG(DP_OP_BIC, 1, 1, 0, 2),

        0xFFFFFFFF,
        0xFFFFFFFF,
        0,

        true, false, true, true,

        0x00000000,

        false, true, true, true
    },

    {
        "MVNS - resultado zero",

        ARM_DP_REG(DP_OP_MVN, 1, 0, 0, 2),

        0,
        0xFFFFFFFF,
        0,

        true, false, true, false,

        0x00000000,

        false, true, true, false
    },

    {
        "MOVS - zero",

        ARM_DP_REG(DP_OP_MOV, 1, 0, 0, 2),

        0,
        0x00000000,
        0,

        true, false, true, true,

        0x00000000,

        false, true, true, true
    },

    {
        "MOVS - negativo",

        ARM_DP_REG(DP_OP_MOV, 1, 0, 0, 2),

        0,
        0x80000000,
        0,

        false, true, false, true,

        0x80000000,

        true, false, false, true
    },


    // ========================================================
    // 20 - 23
    //
    // TST / TEQ
    //
    // NÃO escrevem Rd.
    //
    // Portanto R0 tem que continuar DEADBEEF.
    // ========================================================

    {
        "TST - resultado zero - nao escreve R0",

        ARM_DP_REG(DP_OP_TST, 1, 1, 0, 2),

        0x000000F0,
        0x0000000F,
        0,

        true, false, true, true,

        DP_TEST_SENTINEL,

        false, true, true, true
    },

    {
        "TST - LSL #1 - N=1 C=1",

        ARM_DP_SHIFT_IMM(
            DP_OP_TST,
            1,
            1,
            0,
            2,
            DP_SHIFT_LSL,
            1
        ),

        0xFFFFFFFF,
        0xC0000000,
        0,

        false, false, false, true,

        DP_TEST_SENTINEL,

        true, false, true, true
    },

    {
        "TEQ - iguais - Z=1",

        ARM_DP_REG(DP_OP_TEQ, 1, 1, 0, 2),

        0x12345678,
        0x12345678,
        0,

        true, false, false, true,

        DP_TEST_SENTINEL,

        false, true, false, true
    },

    {
        "TEQ - resultado negativo",

        ARM_DP_REG(DP_OP_TEQ, 1, 1, 0, 2),

        0xFFFFFFFF,
        0x7FFFFFFF,
        0,

        false, true, true, false,

        DP_TEST_SENTINEL,

        true, false, true, false
    },


    // ========================================================
    // 24 - 26
    //
    // ADD + FLAGS
    // ========================================================

    {
        "ADDS - unsigned carry + zero",

        ARM_DP_REG(DP_OP_ADD, 1, 1, 0, 2),

        0xFFFFFFFF,
        0x00000001,
        0,

        false, false, false, false,

        0x00000000,

        false, true, true, false
    },

    {
        "ADDS - signed overflow positivo",

        ARM_DP_REG(DP_OP_ADD, 1, 1, 0, 2),

        0x7FFFFFFF,
        0x00000001,
        0,

        false, false, true, false,

        0x80000000,

        true, false, false, true
    },

    {
        "ADDS - dois negativos - C=1 V=1",

        ARM_DP_REG(DP_OP_ADD, 1, 1, 0, 2),

        0x80000000,
        0x80000000,
        0,

        false, false, false, false,

        0x00000000,

        false, true, true, true
    },


    // ========================================================
    // 27 - 29
    //
    // SUB + FLAGS
    //
    // ARM em subtração:
    //
    // C=1 -> NÃO houve borrow
    // C=0 -> houve borrow
    // ========================================================

    {
        "SUBS - 5 - 3 - sem borrow",

        ARM_DP_REG(DP_OP_SUB, 1, 1, 0, 2),

        5,
        3,
        0,

        false, false, false, true,

        2,

        false, false, true, false
    },

    {
        "SUBS - 3 - 5 - borrow",

        ARM_DP_REG(DP_OP_SUB, 1, 1, 0, 2),

        3,
        5,
        0,

        false, false, true, true,

        0xFFFFFFFE,

        true, false, false, false
    },

    {
        "SUBS - signed overflow",

        ARM_DP_REG(DP_OP_SUB, 1, 1, 0, 2),

        0x80000000,
        0x00000001,
        0,

        false, false, false, false,

        0x7FFFFFFF,

        false, false, true, true
    },


    // ========================================================
    // 30 - 31
    //
    // RSB
    //
    // resultado = Operand2 - Rn
    // ========================================================

    {
        "RSBS - 3 - 5",

        ARM_DP_REG(DP_OP_RSB, 1, 1, 0, 2),

        5,
        3,
        0,

        false, false, true, true,

        0xFFFFFFFE,

        true, false, false, false
    },

    {
        "RSBS - signed overflow",

        ARM_DP_REG(DP_OP_RSB, 1, 1, 0, 2),

        0x80000000,
        0x7FFFFFFF,
        0,

        false, false, true, false,

        0xFFFFFFFF,

        true, false, false, true
    },


    // ========================================================
    // 32 - 35
    //
    // ADC
    //
    // resultado:
    //
    // Rn + Operand2 + CarryAntigo
    // ========================================================

    {
        "ADCS - C entrada 0",

        ARM_DP_REG(DP_OP_ADC, 1, 1, 0, 2),

        1,
        2,
        0,

        false, false, false, true,

        3,

        false, false, false, false
    },

    {
        "ADCS - C entrada 1",

        ARM_DP_REG(DP_OP_ADC, 1, 1, 0, 2),

        1,
        2,
        0,

        false, false, true, true,

        4,

        false, false, false, false
    },

    {
        "ADCS - carry out",

        ARM_DP_REG(DP_OP_ADC, 1, 1, 0, 2),

        0xFFFFFFFF,
        0x00000000,
        0,

        false, false, true, false,

        0x00000000,

        false, true, true, false
    },

    {
        "ADCS - overflow usando carry-in",

        ARM_DP_REG(DP_OP_ADC, 1, 1, 0, 2),

        0x7FFFFFFF,
        0x00000000,
        0,

        false, false, true, false,

        0x80000000,

        true, false, false, true
    },


    // ========================================================
    // 36 - 39
    //
    // SBC
    //
    // resultado:
    //
    // Rn - Operand2 - NOT(C)
    //
    // C=1:
    //      Rn - Operand2
    //
    // C=0:
    //      Rn - Operand2 - 1
    // ========================================================

    {
        "SBCS - C=1",

        ARM_DP_REG(DP_OP_SBC, 1, 1, 0, 2),

        5,
        3,
        0,

        false, false, true, true,

        2,

        false, false, true, false
    },

    {
        "SBCS - C=0 acrescenta borrow",

        ARM_DP_REG(DP_OP_SBC, 1, 1, 0, 2),

        5,
        3,
        0,

        false, false, false, true,

        1,

        false, false, true, false
    },

    {
        "SBCS - 0 - 0 com C=0",

        ARM_DP_REG(DP_OP_SBC, 1, 1, 0, 2),

        0,
        0,
        0,

        false, false, false, true,

        0xFFFFFFFF,

        true, false, false, false
    },

    {
        "SBCS - signed overflow",

        ARM_DP_REG(DP_OP_SBC, 1, 1, 0, 2),

        0x80000000,
        0x00000001,
        0,

        false, false, true, false,

        0x7FFFFFFF,

        false, false, true, true
    },


    // ========================================================
    // 40 - 43
    //
    // RSC
    //
    // resultado:
    //
    // Operand2 - Rn - NOT(C)
    // ========================================================

    {
        "RSCS - C=1",

        ARM_DP_REG(DP_OP_RSC, 1, 1, 0, 2),

        5,
        3,
        0,

        false, false, true, true,

        0xFFFFFFFE,

        true, false, false, false
    },

    {
        "RSCS - C=0",

        ARM_DP_REG(DP_OP_RSC, 1, 1, 0, 2),

        5,
        3,
        0,

        false, false, false, true,

        0xFFFFFFFD,

        true, false, false, false
    },

    {
        "RSCS - sem borrow",

        ARM_DP_REG(DP_OP_RSC, 1, 1, 0, 2),

        3,
        5,
        0,

        false, false, true, true,

        2,

        false, false, true, false
    },

    {
        "RSCS - signed overflow",

        ARM_DP_REG(DP_OP_RSC, 1, 1, 0, 2),

        0x80000000,
        0x7FFFFFFF,
        0,

        false, false, true, false,

        0xFFFFFFFF,

        true, false, false, true
    },


    // ========================================================
    // 44 - 46
    //
    // CMP
    //
    // Executa:
    //
    // Rn - Operand2
    //
    // SOMENTE para gerar flags.
    //
    // R0 continua sentinel.
    // ========================================================

    {
        "CMP - iguais",

        ARM_DP_REG(DP_OP_CMP, 1, 1, 0, 2),

        5,
        5,
        0,

        true, false, false, true,

        DP_TEST_SENTINEL,

        false, true, true, false
    },

    {
        "CMP - unsigned borrow",

        ARM_DP_REG(DP_OP_CMP, 1, 1, 0, 2),

        3,
        5,
        0,

        false, true, true, true,

        DP_TEST_SENTINEL,

        true, false, false, false
    },

    {
        "CMP - signed overflow",

        ARM_DP_REG(DP_OP_CMP, 1, 1, 0, 2),

        0x80000000,
        0x00000001,
        0,

        false, false, false, false,

        DP_TEST_SENTINEL,

        false, false, true, true
    },


    // ========================================================
    // 47 - 48
    //
    // CMN
    //
    // Executa:
    //
    // Rn + Operand2
    //
    // somente para flags.
    // ========================================================

    {
        "CMN - carry + zero",

        ARM_DP_REG(DP_OP_CMN, 1, 1, 0, 2),

        0xFFFFFFFF,
        0x00000001,
        0,

        true, false, false, true,

        DP_TEST_SENTINEL,

        false, true, true, false
    },

    {
        "CMN - signed overflow",

        ARM_DP_REG(DP_OP_CMN, 1, 1, 0, 2),

        0x7FFFFFFF,
        0x00000001,
        0,

        false, false, true, false,

        DP_TEST_SENTINEL,

        true, false, false, true
    },


    // ========================================================
    // 49
    //
    // ADC:
    //
    // C ANTIGO != SHIFTER C
    //
    // Isso pega uma armadilha importante:
    //
    // ADC precisa usar o Carry que existia ANTES da instrução.
    //
    // O barrel shifter também pode gerar um Carry.
    //
    // O Carry do shifter NÃO pode substituir o C antigo antes
    // de calcular o ADC.
    // ========================================================

    {
        "ADCS - usa C antigo, nao C produzido pelo LSR",

        ARM_DP_SHIFT_IMM(
            DP_OP_ADC,
            1,
            1,
            0,
            2,
            DP_SHIFT_LSR,
            1
        ),

        /*
         * Rn
         */
        0x00000000,

        /*
         * Rm
         *
         * 2 LSR 1 = 1
         *
         * shifter C = bit0 original = 0
         */
        0x00000002,

        0,

        /*
         * C antigo = 1
         */
        false, false, true, false,

        /*
         * ADC:
         *
         * 0 + 1 + CarryAntigo(1)
         *
         * = 2
         */
        0x00000002,

        false, false, false, false
    },


    // ========================================================
    // 50
    //
    // SBC:
    //
    // Mesmo problema ao contrário.
    //
    // C antigo = 0
    //
    // Operand2 gera shifter C = 1.
    //
    // O SBC ainda precisa usar o C ANTIGO = 0.
    // ========================================================

    {
        "SBCS - usa C antigo, nao C produzido pelo LSR",

        ARM_DP_SHIFT_IMM(
            DP_OP_SBC,
            1,
            1,
            0,
            2,
            DP_SHIFT_LSR,
            1
        ),

        /*
         * Rn = 5
         */
        0x00000005,

        /*
         * 1 LSR 1 = 0
         *
         * shifter C = 1
         */
        0x00000001,

        0,

        /*
         * Carry ANTIGO = 0
         */
        false, false, false, false,

        /*
         * SBC:
         *
         * 5 - 0 - NOT(0)
         *
         * 5 - 0 - 1
         *
         * = 4
         */
        0x00000004,

        false, false, true, false
    },


    // ========================================================
    // 51
    //
    // ARITHMETIC C x SHIFTER C
    //
    // ADD com S:
    //
    // Carry final vem da SOMA.
    //
    // NÃO vem do barrel shifter.
    // ========================================================

    {
        "ADDS immediate rotated - shifter C=1 mas arithmetic C=0",

        ARM_DP_IMM(
            DP_OP_ADD,
            1,
            1,
            0,
            4,
            0x80
        ),

        /*
         * Rn
         */
        0x00000000,

        0,
        0,

        false, false, false, false,

        /*
         * immediate:
         *
         * 0x80 ROR 8
         *
         * = 0x80000000
         *
         * shifter C = 1
         *
         * porém:
         *
         * 0 + 0x80000000
         *
         * não produz unsigned carry.
         *
         * C final = 0
         */
        0x80000000,

        true, false, false, false
    },


    // ========================================================
    // 52
    //
    // LOGICAL C x SHIFTER C
    //
    // Para ANDS:
    //
    // Carry final DEVE vir do shifter.
    // ========================================================

    {
        "ANDS immediate rotated - C vem do shifter",

        ARM_DP_IMM(
            DP_OP_AND,
            1,
            1,
            0,
            4,
            0x80
        ),

        0xFFFFFFFF,
        0,
        0,

        false, false, false, true,

        /*
         * Operand2:
         *
         * 0x80 ROR 8
         *
         * = 0x80000000
         *
         * shifter C = 1
         *
         * AND:
         *
         * FFFFFFFF & 80000000
         *
         * = 80000000
         */
        0x80000000,

        true, false, true, true
    },


    // ========================================================
    // 53
    //
    // CMP COM SHIFT
    //
    // Shifter gera C=1.
    //
    // CMP deve gerar o C da SUBTRAÇÃO.
    // ========================================================

    {
        "CMP com LSL - arithmetic C sobrescreve shifter C",

        ARM_DP_SHIFT_IMM(
            DP_OP_CMP,
            1,
            1,
            0,
            2,
            DP_SHIFT_LSL,
            1
        ),

        /*
         * Rn = 0
         */
        0x00000000,

        /*
         * C0000000 LSL 1
         *
         * = 80000000
         *
         * shifter C = 1
         */
        0xC0000000,

        0,

        false, false, false, false,

        /*
         * CMP:
         *
         * 00000000 - 80000000
         *
         * resultado interno = 80000000
         *
         * houve borrow:
         * C = 0
         *
         * signed overflow:
         * V = 1
         */
        DP_TEST_SENTINEL,

        true, false, false, true
    },


    // ========================================================
    // 54
    //
    // CMN COM SHIFT
    //
    // Mesmo conceito:
    //
    // Carry final vem da soma.
    // ========================================================

    {
        "CMN com LSL - arithmetic C sobrescreve shifter C",

        ARM_DP_SHIFT_IMM(
            DP_OP_CMN,
            1,
            1,
            0,
            2,
            DP_SHIFT_LSL,
            1
        ),

        0x00000000,

        /*
         * C0000000 LSL 1
         *
         * = 80000000
         *
         * shifter C = 1
         */
        0xC0000000,

        0,

        false, false, false, true,

        DP_TEST_SENTINEL,

        /*
         * 0 + 80000000
         *
         * N=1
         * Z=0
         * C=0
         * V=0
         */
        true, false, false, false
    },


    // ========================================================
    // 55
    //
    // SHIFT POR REGISTER USA APENAS LOW 8 BITS DE Rs
    //
    // R3 = 0x101
    //
    // amount efetivo = 0x01
    // ========================================================

    {
        "ANDS LSL R3 - usa low 8 bits de R3",

        ARM_DP_SHIFT_REG(
            DP_OP_AND,
            1,
            1,
            0,
            2,
            DP_SHIFT_LSL,
            3
        ),

        0xFFFFFFFF,

        /*
         * 80000001 LSL 1
         *
         * = 00000002
         *
         * carry = bit31 original = 1
         */
        0x80000001,

        /*
         * low 8 bits:
         *
         * 0x101 -> 0x01
         */
        0x00000101,

        false, false, false, true,

        0x00000002,

        false, false, true, true
    },


    // ========================================================
    // 56
    //
    // SEM S + SHIFT QUE PRODUZ C
    //
    // O barrel shifter pode calcular carry internamente,
    // mas CPSR NÃO deve ser alterado.
    // ========================================================

    {
        "AND sem S com LSL - shifter nao pode alterar flags",

        ARM_DP_SHIFT_IMM(
            DP_OP_AND,
            0,
            1,
            0,
            2,
            DP_SHIFT_LSL,
            1
        ),

        0xFFFFFFFF,
        0xC0000000,
        0,

        true, true, false, true,

        /*
         * C0000000 << 1
         *
         * = 80000000
         */
        0x80000000,

        /*
         * flags completamente preservadas
         */
        true, true, false, true
    },


    // ========================================================
    // 57
    //
    // IMMEDIATE ROTATE = 0
    //
    // Para operação lógica com S:
    //
    // se rotate == 0:
    //
    // shifter carry = Carry antigo.
    // ========================================================

    {
        "ANDS immediate rotate=0 - preserva C",

        ARM_DP_IMM(
            DP_OP_AND,
            1,
            1,
            0,
            0,
            0xF0
        ),

        0x000000FF,
        0,
        0,

        /*
         * C antigo = 1
         */
        false, false, true, false,

        /*
         * FF & F0 = F0
         */
        0x000000F0,

        false, false, true, false
    },


    // ========================================================
    // 58
    //
    // SHIFT REGISTER = 32 DENTRO DE UMA ARITMÉTICA
    //
    // Rm = 80000001
    // Rs = 32
    //
    // LSL 32:
    //
    // Operand2 = 0
    // shifter C = bit0 original = 1
    //
    // MAS ADDS deve usar arithmetic carry como C final.
    // ========================================================

    {
        "ADDS com LSL R3=32 - C final e arithmetic carry",

        ARM_DP_SHIFT_REG(
            DP_OP_ADD,
            1,
            1,
            0,
            2,
            DP_SHIFT_LSL,
            3
        ),

        /*
         * Rn = 1
         */
        0x00000001,

        /*
         * Rm
         */
        0x80000001,

        /*
         * Rs
         */
        32,

        false, false, false, false,

        /*
         * Operand2:
         *
         * 80000001 LSL 32
         *
         * = 00000000
         *
         * shifter C = 1
         *
         * ADD:
         *
         * 1 + 0 = 1
         *
         * arithmetic C = 0
         */
        0x00000001,

        false, false, false, false
    },
};


#define DP_TORTURE_TEST_COUNT \
    (sizeof(dp_torture_tests) / sizeof(dp_torture_tests[0]))


// ============================================================
// RUNNER
// ============================================================

void run_data_processing_torture_tests(void) {

    int passed = 0;
    int failed = 0;

    printf("\n");
    // printf("=============================================================\n");
    // printf("                DATA PROCESSING TORTURE TESTS\n");
    // printf("=============================================================\n\n");


    for (size_t i = 0; i < DP_TORTURE_TEST_COUNT; i++) {

        dp_torture_test_t *test = &dp_torture_tests[i];


        // ----------------------------------------------------
        // RESET
        // ----------------------------------------------------

        arm_test_reset_state();


        // ----------------------------------------------------
        // REGISTERS
        // ----------------------------------------------------

        write_to_register(0, DP_TEST_SENTINEL);
        write_to_register(1, test->r1);
        write_to_register(2, test->r2);
        write_to_register(3, test->r3);


        // ----------------------------------------------------
        // CPSR FLAGS
        // ----------------------------------------------------

        arm_test_set_flags(
            test->N,
            test->Z,
            test->C,
            test->V
        );


        // ----------------------------------------------------
        // EXECUÇÃO REAL
        //
        // condition verifier
        //      ->
        // instruction bus
        //      ->
        // DP bus
        //      ->
        // handler
        //      ->
        // Operand2
        // ----------------------------------------------------

        instruction_processing(test->opcode);


        // ----------------------------------------------------
        // READ RESULT
        // ----------------------------------------------------

        word_type got_r0 = read_register(0);
        word_type got_r1 = read_register(1);
        word_type got_r2 = read_register(2);
        word_type got_r3 = read_register(3);


        bool got_N = is_flag_N_on();
        bool got_Z = is_flag_Z_on();
        bool got_C = is_flag_C_on();
        bool got_V = is_flag_V_on();


        // ----------------------------------------------------
        // VERIFY DESTINATION
        // ----------------------------------------------------

        bool result_ok =
            got_r0 == test->expected_r0;


        // ----------------------------------------------------
        // VERIFY SOURCE REGISTERS
        //
        // Nenhum teste usa R1/R2/R3 como destino.
        //
        // Se algum deles mudou, alguma coisa fez merda.
        // ----------------------------------------------------

        bool source_registers_ok =
            got_r1 == test->r1 &&
            got_r2 == test->r2 &&
            got_r3 == test->r3;


        // ----------------------------------------------------
        // VERIFY FLAGS
        // ----------------------------------------------------

        bool flags_ok =
            got_N == test->expected_N &&
            got_Z == test->expected_Z &&
            got_C == test->expected_C &&
            got_V == test->expected_V;


        bool ok =
            result_ok &&
            source_registers_ok &&
            flags_ok;


        // ----------------------------------------------------
        // COUNTER
        // ----------------------------------------------------

        if (ok) {
            passed++;
            //continue;
        }
        else {
            failed++;
        }


        // ----------------------------------------------------
        // OUTPUT
        // ----------------------------------------------------

        if (!ok || ARM_TEST_PRINT_PASSES) {
            printf(
                "[%s] #%02zu - %s\n"
                "    opcode: 0x%08X\n"
                "\n"
                "    R1: 0x%08X\n"
                "    R2: 0x%08X\n"
                "    R3: 0x%08X\n"
                "\n"
                "    R0 esperado: 0x%08X\n"
                "    R0 recebido: 0x%08X\n"
                "\n"
                "    flags entrada:  N=%d Z=%d C=%d V=%d\n"
                "    flags esperada: N=%d Z=%d C=%d V=%d\n"
                "    flags recebida: N=%d Z=%d C=%d V=%d\n"
                "\n",

                ok ? "PASS" : "FAIL",

                i,
                test->name,

                test->opcode,

                test->r1,
                test->r2,
                test->r3,

                test->expected_r0,
                got_r0,

                test->N,
                test->Z,
                test->C,
                test->V,

                test->expected_N,
                test->expected_Z,
                test->expected_C,
                test->expected_V,

                got_N,
                got_Z,
                got_C,
                got_V
            );
        }


        // ----------------------------------------------------
        // SOURCE REGISTER CORRUPTION
        // ----------------------------------------------------

        if (!source_registers_ok) {

            printf(
                "    !!! SOURCE REGISTER ALTERADO !!!\n"
                "\n"
                "    R1 esperado: 0x%08X\n"
                "    R1 recebido: 0x%08X\n"
                "\n"
                "    R2 esperado: 0x%08X\n"
                "    R2 recebido: 0x%08X\n"
                "\n"
                "    R3 esperado: 0x%08X\n"
                "    R3 recebido: 0x%08X\n"
                "\n",

                test->r1,
                got_r1,

                test->r2,
                got_r2,

                test->r3,
                got_r3
            );
        }


        // ----------------------------------------------------
        // DETALHA O TIPO DE FALHA
        // ----------------------------------------------------

        if (!ok) {

            printf("    MOTIVO:");

            if (!result_ok) {
                printf(" [RESULT]");
            }

            if (!flags_ok) {
                printf(" [FLAGS]");
            }

            if (!source_registers_ok) {
                printf(" [SOURCE REGISTER]");
            }

            printf("\n\n");
            arm_test_pause_after_failure();
        }
    }


    // ========================================================
    // FINAL RESULT
    // ========================================================

    printf("=============================================================\n");
    printf("                   DATA PROCESSING TESTS\n");
    printf("=============================================================\n");
    printf("PASS:  %d |", passed);
    printf(" FAIL:  %d |", failed);
    printf(" TOTAL: %zu |\n", DP_TORTURE_TEST_COUNT);
    printf("=============================================================\n");
}



// ============================================================
//          CURRENT ARM IMPLEMENTATION TEST SUITE
//
// Cobertura SEMANTICA atual:
//   Data Processing:
//     AND EOR SUB RSB ADD ADC SBC RSC
//     TST TEQ CMP CMN ORR MOV BIC MVN
//
//   Multiply:
//     MUL MLA UMULL UMLAL SMULL SMLAL
//
// Todos os casos entram por instruction_processing(), portanto
// exercitam condition -> decoder -> handler -> resultado/flags.
//
// Para adicionar uma familia nova:
//   1) cria run_<familia>_tests()
//   2) adiciona uma chamada em run_arm_current_test_suite()
//
// PASS individual fica escondido por padrao.
// ============================================================


// ============================================================
// MULTIPLY ENCODERS
// ============================================================

#define ARM_TEST_MUL(COND, A, S, RD, RN, RS, RM) ( \
    (((word_type)(COND) & 0xFu) << 28) |            \
    (((word_type)(A)    & 0x1u) << 21) |            \
    (((word_type)(S)    & 0x1u) << 20) |            \
    (((word_type)(RD)   & 0xFu) << 16) |            \
    (((word_type)(RN)   & 0xFu) << 12) |            \
    (((word_type)(RS)   & 0xFu) << 8)  |            \
    0x00000090u |                                   \
    ((word_type)(RM) & 0xFu)                        \
)

#define ARM_TEST_MULL(COND, U, A, S, RDHI, RDLO, RS, RM) ( \
    (((word_type)(COND) & 0xFu) << 28) |                   \
    0x00800000u |                                          \
    (((word_type)(U)    & 0x1u) << 22) |                   \
    (((word_type)(A)    & 0x1u) << 21) |                   \
    (((word_type)(S)    & 0x1u) << 20) |                   \
    (((word_type)(RDHI) & 0xFu) << 16) |                   \
    (((word_type)(RDLO) & 0xFu) << 12) |                   \
    (((word_type)(RS)   & 0xFu) << 8)  |                   \
    0x00000090u |                                          \
    ((word_type)(RM) & 0xFu)                               \
)

typedef struct {
    int passed;
    int failed;
} arm_test_result_t;

static void arm_current_snapshot(word_type regs[15]) {
    for (byte_type i = 0; i < 15; i++) {
        regs[i] = read_register(i);
    }
}

static bool arm_current_other_regs_ok(
    const word_type before[15],
    const word_type after[15],
    int dst_a,
    int dst_b
) {
    bool ok = true;
    for (int i = 0; i < 15; i++) {
        if (i == dst_a || i == dst_b) continue;
        if (before[i] != after[i]) {
            printf("    R%d deveria permanecer 0x%08X | recebido: 0x%08X\n",
                   i, before[i], after[i]);
            ok = false;
        }
    }
    return ok;
}


// ============================================================
// MUL / MLA
// ============================================================

typedef struct {
    const char *name;
    word_type opcode;

    byte_type rd;
    byte_type rn;
    byte_type rs;
    byte_type rm;

    word_type rd_before;
    word_type rn_value;
    word_type rs_value;
    word_type rm_value;
    word_type expected_rd;

    bool N;
    bool Z;
    bool C;
    bool V;

    bool set_flags;
    bool should_execute;
} arm_mul_case_t;

static const arm_mul_case_t arm_mul_cases[] = {
    {
        "MUL basic 7*9",
        ARM_TEST_MUL(0xE, 0, 0, 4, 0, 2, 1),
        4, 0, 2, 1,
        0xDEADBEEF, 0, 9, 7,
        63,
        1, 0, 1, 1,
        0, 1
    },
    {
        "MUL truncation low32",
        ARM_TEST_MUL(0xE, 0, 0, 4, 0, 2, 1),
        4, 0, 2, 1,
        0xDEADBEEF, 0, 2, 0xFFFFFFFF,
        0xFFFFFFFE,
        0, 1, 0, 1,
        0, 1
    },
    {
        "MUL sem S preserves flags",
        ARM_TEST_MUL(0xE, 0, 0, 4, 0, 2, 1),
        4, 0, 2, 1,
        0xDEADBEEF, 0, 0, 0,
        0,
        1, 0, 1, 1,
        0, 1
    },
    {
        "MULS zero",
        ARM_TEST_MUL(0xE, 0, 1, 4, 0, 2, 1),
        4, 0, 2, 1,
        0xDEADBEEF, 0, 0x12345678, 0,
        0,
        1, 0, 0, 1,
        1, 1
    },
    {
        "MULS negative low32",
        ARM_TEST_MUL(0xE, 0, 1, 4, 0, 2, 1),
        4, 0, 2, 1,
        0xDEADBEEF, 0, 1, 0x80000000,
        0x80000000,
        0, 1, 1, 0,
        1, 1
    },
    {
        "MLA basic 7*9+5",
        ARM_TEST_MUL(0xE, 1, 0, 4, 3, 2, 1),
        4, 3, 2, 1,
        0xDEADBEEF, 5, 9, 7,
        68,
        1, 1, 0, 1,
        0, 1
    },
    {
        "MLA wraps to low32",
        ARM_TEST_MUL(0xE, 1, 0, 4, 3, 2, 1),
        4, 3, 2, 1,
        0xDEADBEEF, 5, 2, 0xFFFFFFFF,
        3,
        0, 1, 1, 0,
        0, 1
    },
    {
        "MLAS flags from final accumulated result",
        ARM_TEST_MUL(0xE, 1, 1, 4, 3, 2, 1),
        4, 3, 2, 1,
        0xDEADBEEF, 0xFFFFFFFE, 2, 1,
        0,
        1, 0, 0, 1,
        1, 1
    },
    {
        "MLA high register fields",
        ARM_TEST_MUL(0xE, 1, 0, 12, 10, 9, 7),
        12, 10, 9, 7,
        0xDEADBEEF, 5, 4, 3,
        17,
        0, 1, 1, 0,
        0, 1
    },
    {
        "MULEQ false condition changes nothing",
        ARM_TEST_MUL(0x0, 0, 0, 4, 0, 2, 1),
        4, 0, 2, 1,
        0xDEADBEEF, 0, 7, 6,
        0xDEADBEEF,
        1, 0, 1, 1,
        0, 0
    }
};

#define ARM_MUL_CASE_COUNT \
    (sizeof(arm_mul_cases) / sizeof(arm_mul_cases[0]))

static arm_test_result_t run_mul_mla_tests(void) {
    arm_test_result_t result = {0, 0};

    for (size_t i = 0; i < ARM_MUL_CASE_COUNT; i++) {
        const arm_mul_case_t *test = &arm_mul_cases[i];

        arm_test_reset_state();

        write_to_register(test->rd, test->rd_before);
        write_to_register(test->rm, test->rm_value);
        write_to_register(test->rs, test->rs_value);

        // Rn so e fonte real quando A=1. Os casos MLA usam R3/R10.
        if (test->rn != 0) {
            write_to_register(test->rn, test->rn_value);
        }

        arm_test_set_flags(test->N, test->Z, test->C, test->V);

        word_type before[15], after[15];
        arm_current_snapshot(before);

        instruction_processing(test->opcode);

        arm_current_snapshot(after);

        bool result_ok =
            after[test->rd] == test->expected_rd;

        bool other_regs_ok =
            arm_current_other_regs_ok(
                before,
                after,
                test->should_execute ? test->rd : -1,
                -1
            );

        bool got_N = is_flag_N_on();
        bool got_Z = is_flag_Z_on();
        bool got_C = is_flag_C_on();
        bool got_V = is_flag_V_on();

        bool flags_ok;

        if (!test->should_execute || !test->set_flags) {
            flags_ok =
                got_N == test->N &&
                got_Z == test->Z &&
                got_C == test->C &&
                got_V == test->V;
        }
        else {
            bool expected_N =
                (test->expected_rd & 0x80000000u) != 0;

            bool expected_Z =
                test->expected_rd == 0;

            // Em MULS/MLAS, o teste cobra N/Z.
            // C nao entra no criterio.
            // V deve permanecer preservado.
            flags_ok =
                got_N == expected_N &&
                got_Z == expected_Z &&
                got_V == test->V;
        }

        bool ok =
            result_ok &&
            other_regs_ok &&
            flags_ok;

        if (ok) result.passed++;
        else    result.failed++;

        if (!ok || ARM_TEST_PRINT_PASSES) {
            printf(
                "[%s][MUL/MLA] #%02zu - %s\n"
                "    opcode: 0x%08X\n"
                "    Rd esperado: 0x%08X\n"
                "    Rd recebido: 0x%08X\n"
                "    flags in:  N=%d Z=%d C=%d V=%d\n"
                "    flags out: N=%d Z=%d C=%d V=%d\n"
                "    outros registradores intactos: %s\n"
                "\n",
                ok ? "PASS" : "FAIL",
                i,
                test->name,
                test->opcode,
                test->expected_rd,
                after[test->rd],
                test->N, test->Z, test->C, test->V,
                got_N, got_Z, got_C, got_V,
                other_regs_ok ? "SIM" : "NAO"
            );
        }

        if (!ok) {
            arm_test_pause_after_failure();
        }
    }

    printf(
        "MUL/MLA: %d PASS | %d FAIL | %zu TOTAL\n",
        result.passed,
        result.failed,
        ARM_MUL_CASE_COUNT
    );

    return result;
}


// ============================================================
// UMULL / UMLAL / SMULL / SMLAL
// ============================================================

typedef struct {
    const char *name;
    word_type opcode;

    byte_type rd_hi;
    byte_type rd_lo;
    byte_type rs;
    byte_type rm;

    word_type hi_before;
    word_type lo_before;
    word_type rs_value;
    word_type rm_value;

    word_type expected_hi;
    word_type expected_lo;

    bool N;
    bool Z;
    bool C;
    bool V;

    bool set_flags;
    bool should_execute;
} arm_mull_case_t;

static const arm_mull_case_t arm_mull_cases[] = {
    {
        "UMULL FFFFFFFF*2",
        ARM_TEST_MULL(0xE, 0, 0, 0, 5, 4, 2, 1),
        5, 4, 2, 1,
        0, 0, 2, 0xFFFFFFFF,
        0x00000001, 0xFFFFFFFE,
        1, 0, 1, 1,
        0, 1
    },
    {
        "UMULL max*max",
        ARM_TEST_MULL(0xE, 0, 0, 0, 5, 4, 2, 1),
        5, 4, 2, 1,
        0, 0, 0xFFFFFFFF, 0xFFFFFFFF,
        0xFFFFFFFE, 0x00000001,
        0, 1, 0, 1,
        0, 1
    },
    {
        "UMULLS zero",
        ARM_TEST_MULL(0xE, 0, 0, 1, 5, 4, 2, 1),
        5, 4, 2, 1,
        0, 0, 0xFFFFFFFF, 0,
        0, 0,
        1, 0, 1, 0,
        1, 1
    },
    {
        "UMULLS bit63 set",
        ARM_TEST_MULL(0xE, 0, 0, 1, 5, 4, 2, 1),
        5, 4, 2, 1,
        0, 0, 0xFFFFFFFF, 0xFFFFFFFF,
        0xFFFFFFFE, 0x00000001,
        0, 1, 0, 1,
        1, 1
    },
    {
        "UMLAL carry low->high",
        ARM_TEST_MULL(0xE, 0, 1, 0, 5, 4, 2, 1),
        5, 4, 2, 1,
        0x00000000, 15, 1, 0xFFFFFFF1,
        0x00000001, 0x00000000,
        1, 1, 0, 1,
        0, 1
    },
    {
        "UMLAL keeps 64-bit accumulator",
        ARM_TEST_MULL(0xE, 0, 1, 0, 5, 4, 2, 1),
        5, 4, 2, 1,
        0x11223344, 2, 4, 3,
        0x11223344, 14,
        0, 1, 1, 0,
        0, 1
    },
    {
        "SMULL -1*2",
        ARM_TEST_MULL(0xE, 1, 0, 0, 5, 4, 2, 1),
        5, 4, 2, 1,
        0, 0, 2, 0xFFFFFFFF,
        0xFFFFFFFF, 0xFFFFFFFE,
        1, 0, 1, 1,
        0, 1
    },
    {
        "SMULL -1*-1",
        ARM_TEST_MULL(0xE, 1, 0, 0, 5, 4, 2, 1),
        5, 4, 2, 1,
        0, 0, 0xFFFFFFFF, 0xFFFFFFFF,
        0x00000000, 0x00000001,
        1, 1, 0, 0,
        0, 1
    },
    {
        "SMULL INT_MIN*2",
        ARM_TEST_MULL(0xE, 1, 0, 0, 5, 4, 2, 1),
        5, 4, 2, 1,
        0, 0, 2, 0x80000000,
        0xFFFFFFFF, 0x00000000,
        0, 1, 0, 1,
        0, 1
    },
    {
        "SMLAL signed accumulate",
        ARM_TEST_MULL(0xE, 1, 1, 0, 5, 4, 2, 1),
        5, 4, 2, 1,
        0, 10, 3, 0xFFFFFFFE,
        0x00000000, 4,
        1, 0, 1, 1,
        0, 1
    },
    {
        "SMLALS cancellation to zero",
        ARM_TEST_MULL(0xE, 1, 1, 1, 5, 4, 2, 1),
        5, 4, 2, 1,
        0, 1, 1, 0xFFFFFFFF,
        0, 0,
        1, 0, 0, 1,
        1, 1
    },
    {
        "SMULL high register fields",
        ARM_TEST_MULL(0xE, 1, 0, 0, 12, 10, 9, 7),
        12, 10, 9, 7,
        0, 0, 3, 0xFFFFFFFE,
        0xFFFFFFFF, 0xFFFFFFFA,
        0, 1, 1, 0,
        0, 1
    },
    {
        "UMULLEQ false condition changes nothing",
        ARM_TEST_MULL(0x0, 0, 0, 0, 5, 4, 2, 1),
        5, 4, 2, 1,
        0x11223344, 7, 6, 5,
        0x11223344, 7,
        1, 0, 1, 1,
        0, 0
    }
};

#define ARM_MULL_CASE_COUNT \
    (sizeof(arm_mull_cases) / sizeof(arm_mull_cases[0]))

static arm_test_result_t run_multiply_long_tests(void) {
    arm_test_result_t result = {0, 0};

    for (size_t i = 0; i < ARM_MULL_CASE_COUNT; i++) {
        const arm_mull_case_t *test = &arm_mull_cases[i];

        arm_test_reset_state();

        write_to_register(test->rd_hi, test->hi_before);
        write_to_register(test->rd_lo, test->lo_before);
        write_to_register(test->rs, test->rs_value);
        write_to_register(test->rm, test->rm_value);

        arm_test_set_flags(test->N, test->Z, test->C, test->V);

        word_type before[15], after[15];
        arm_current_snapshot(before);

        instruction_processing(test->opcode);

        arm_current_snapshot(after);

        bool result_ok =
            after[test->rd_hi] == test->expected_hi &&
            after[test->rd_lo] == test->expected_lo;

        bool other_regs_ok =
            arm_current_other_regs_ok(
                before,
                after,
                test->should_execute ? test->rd_hi : -1,
                test->should_execute ? test->rd_lo : -1
            );

        bool got_N = is_flag_N_on();
        bool got_Z = is_flag_Z_on();
        bool got_C = is_flag_C_on();
        bool got_V = is_flag_V_on();

        bool flags_ok;

        if (!test->should_execute || !test->set_flags) {
            flags_ok =
                got_N == test->N &&
                got_Z == test->Z &&
                got_C == test->C &&
                got_V == test->V;
        }
        else {
            bool expected_N =
                (test->expected_hi & 0x80000000u) != 0;

            bool expected_Z =
                test->expected_hi == 0 &&
                test->expected_lo == 0;

            // Long multiply com S: o teste cobra N/Z.
            // C/V nao entram no criterio.
            flags_ok =
                got_N == expected_N &&
                got_Z == expected_Z;
        }

        bool ok =
            result_ok &&
            other_regs_ok &&
            flags_ok;

        if (ok) result.passed++;
        else    result.failed++;

        if (!ok || ARM_TEST_PRINT_PASSES) {
            printf(
                "[%s][LONG MUL] #%02zu - %s\n"
                "    opcode: 0x%08X\n"
                "    esperado: 0x%08X%08X\n"
                "    recebido: 0x%08X%08X\n"
                "    flags in:  N=%d Z=%d C=%d V=%d\n"
                "    flags out: N=%d Z=%d C=%d V=%d\n"
                "    outros registradores intactos: %s\n"
                "\n",
                ok ? "PASS" : "FAIL",
                i,
                test->name,
                test->opcode,
                test->expected_hi,
                test->expected_lo,
                after[test->rd_hi],
                after[test->rd_lo],
                test->N, test->Z, test->C, test->V,
                got_N, got_Z, got_C, got_V,
                other_regs_ok ? "SIM" : "NAO"
            );
        }

        if (!ok) {
            arm_test_pause_after_failure();
        }
    }

    printf(
        "LONG MUL: %d PASS | %d FAIL | %zu TOTAL\n",
        result.passed,
        result.failed,
        ARM_MULL_CASE_COUNT
    );

    return result;
}


// ============================================================
// PUBLIC FAMILY RUNNERS
// ============================================================

void run_data_processing_tests(void) {
    run_data_processing_torture_tests();
}

void run_multiply_tests(void) {
    printf("\n");
    printf("=============================================================\n");
    printf("                      MULTIPLY TESTS\n");
    printf("=============================================================\n");

    arm_test_result_t common = run_mul_mla_tests();
    arm_test_result_t long_mul = run_multiply_long_tests();

    printf("-------------------------------------------------------------\n");
    printf(
        "MULTIPLY: %d PASS | %d FAIL | %d TOTAL\n",
        common.passed + long_mul.passed,
        common.failed + long_mul.failed,
        common.passed + common.failed +
        long_mul.passed + long_mul.failed
    );
    printf("=============================================================\n");
}


// ============================================================
//   MEMORY BUS TESTS (BYTE / HALFWORD / WORD - LITTLE ENDIAN)
// ============================================================

#define MEM_TEST_BASE         0x02020000u
#define MEM_TEST_GUARD_BEFORE 0xA5A5A5A5u
#define MEM_TEST_GUARD_AFTER  0x5A5A5A5Au

static void mem_test_report(
    int *passed,
    int *failed,
    unsigned *index,
    const char *name,
    bool ok,
    const char *detail
) {
    if (ok) (*passed)++;
    else    (*failed)++;

    if (!ok || ARM_TEST_PRINT_PASSES) {
        printf("[%s][MEM BUS] #%02u - %s\n", ok ? "PASS" : "FAIL", *index, name);
        if (!ok && detail != NULL && detail[0] != '\0') {
            printf("%s", detail);
        }
        printf("\n");
    }
    if (!ok) {
        arm_test_pause_after_failure();
    }
    (*index)++;
}

void run_memory_bus_tests(void) {
    int passed = 0;
    int failed = 0;
    unsigned idx = 0;
    char name[128];
    char detail[640];

    printf("\n");
    printf("=============================================================\n");
    printf("   MEMORY BUS TESTS (BYTE / HALFWORD / WORD - LITTLE ENDIAN)\n");
    printf("=============================================================\n");

    // 1. WORD write -> WORD, HALFWORD (+0/+2) e BYTE (+0..+3) em Little-Endian
    {
        const word_type anchor = MEM_TEST_BASE;
        const word_type value = 0x11223344u;
        write_to_memory_via_databus(anchor - 4u, MEM_TEST_GUARD_BEFORE, MEM_TEST_WORD);
        write_to_memory_via_databus(anchor,      value,                 MEM_TEST_WORD);
        write_to_memory_via_databus(anchor + 4u, MEM_TEST_GUARD_AFTER,  MEM_TEST_WORD);

        word_type got_word = read_from_memory_via_databus(anchor, MEM_TEST_WORD);
        word_type got_hw[2] = {0};
        word_type got_b[4] = {0};
        bool hw_ok = mem_test_word_halfwords_match(anchor, value, got_hw);
        bool bytes_ok = mem_test_word_bytes_match(anchor, value, got_b);
        word_type got_gb = read_from_memory_via_databus(anchor - 4u, MEM_TEST_WORD);
        word_type got_ga = read_from_memory_via_databus(anchor + 4u, MEM_TEST_WORD);
        bool guards_ok = (got_gb == MEM_TEST_GUARD_BEFORE) && (got_ga == MEM_TEST_GUARD_AFTER);
        bool ok = (got_word == value) && hw_ok && bytes_ok && guards_ok;

        snprintf(
            detail, sizeof(detail),
            "    addr: 0x%08X\n"
            "    WORD esperado: 0x%08X | recebido: 0x%08X\n"
            "    HW   esperado: +0=0x3344 +2=0x1122 | recebido: +0=0x%08X +2=0x%08X\n"
            "    BYTE esperado: 44 33 22 11 | recebido: %08X %08X %08X %08X\n"
            "    guards: before=0x%08X after=0x%08X\n",
            anchor, value, got_word, got_hw[0], got_hw[1],
            got_b[0], got_b[1], got_b[2], got_b[3], got_gb, got_ga
        );
        mem_test_report(&passed, &failed, &idx, "WORD write -> leituras WORD/HALFWORD/BYTE em Little-Endian", ok, detail);
    }

    // 2. 4 BYTE writes (com bits altos preenchidos) -> BYTE, HALFWORD e WORD
    {
        const word_type anchor = MEM_TEST_BASE + 0x100u;
        const word_type byte_inputs[4] = {0xABCDEF78u, 0x99887756u, 0xDEADBE34u, 0xCAFEBA12u};
        const word_type expected = 0x12345678u;
        write_to_memory_via_databus(anchor - 4u, MEM_TEST_GUARD_BEFORE, MEM_TEST_WORD);
        write_to_memory_via_databus(anchor,      0xFFFFFFFFu,           MEM_TEST_WORD);
        write_to_memory_via_databus(anchor + 4u, MEM_TEST_GUARD_AFTER,  MEM_TEST_WORD);

        for (unsigned lane = 0; lane < 4; lane++) {
            write_to_memory_via_databus(anchor + lane, byte_inputs[lane], MEM_TEST_BYTE);
        }

        word_type got_word = read_from_memory_via_databus(anchor, MEM_TEST_WORD);
        word_type got_hw[2] = {0};
        word_type got_b[4] = {0};
        bool hw_ok = mem_test_word_halfwords_match(anchor, expected, got_hw);
        bool bytes_ok = mem_test_word_bytes_match(anchor, expected, got_b);
        word_type got_gb = read_from_memory_via_databus(anchor - 4u, MEM_TEST_WORD);
        word_type got_ga = read_from_memory_via_databus(anchor + 4u, MEM_TEST_WORD);
        bool guards_ok = (got_gb == MEM_TEST_GUARD_BEFORE) && (got_ga == MEM_TEST_GUARD_AFTER);
        bool ok = (got_word == expected) && hw_ok && bytes_ok && guards_ok;

        snprintf(
            detail, sizeof(detail),
            "    addr: 0x%08X\n"
            "    WORD esperado: 0x%08X | recebido: 0x%08X\n"
            "    HW   esperado: +0=0x5678 +2=0x1234 | recebido: +0=0x%08X +2=0x%08X\n"
            "    BYTE esperado: 78 56 34 12 | recebido: %08X %08X %08X %08X\n"
            "    guards: before=0x%08X after=0x%08X\n",
            anchor, expected, got_word, got_hw[0], got_hw[1],
            got_b[0], got_b[1], got_b[2], got_b[3], got_gb, got_ga
        );
        mem_test_report(&passed, &failed, &idx, "4 BYTE writes (trunca bits altos) -> BYTE/HALFWORD/WORD", ok, detail);
    }

    // 3. BYTE write individual em cada lane (0..3) preserva os outros 3 bytes e guardas
    for (unsigned lane = 0; lane < 4; lane++) {
        const word_type anchor = MEM_TEST_BASE + 0x200u + ((word_type)lane * 0x10u);
        const word_type seed = 0xAABBCCDDu;
        const word_type bval = 0x11u * ((word_type)lane + 1u);
        const word_type expected = (seed & ~(0xFFu << (lane * 8u))) | (bval << (lane * 8u));

        write_to_memory_via_databus(anchor - 4u, MEM_TEST_GUARD_BEFORE, MEM_TEST_WORD);
        write_to_memory_via_databus(anchor,      seed,                  MEM_TEST_WORD);
        write_to_memory_via_databus(anchor + 4u, MEM_TEST_GUARD_AFTER,  MEM_TEST_WORD);

        write_to_memory_via_databus(anchor + lane, 0xFFFFFF00u | bval, MEM_TEST_BYTE);

        word_type got_word = read_from_memory_via_databus(anchor, MEM_TEST_WORD);
        word_type got_b[4] = {0};
        bool bytes_ok = mem_test_word_bytes_match(anchor, expected, got_b);
        word_type got_gb = read_from_memory_via_databus(anchor - 4u, MEM_TEST_WORD);
        word_type got_ga = read_from_memory_via_databus(anchor + 4u, MEM_TEST_WORD);
        bool guards_ok = (got_gb == MEM_TEST_GUARD_BEFORE) && (got_ga == MEM_TEST_GUARD_AFTER);
        bool ok = (got_word == expected) && bytes_ok && guards_ok;

        snprintf(name, sizeof(name), "BYTE write lane +%u preserva vizinhos e guardas", lane);
        snprintf(
            detail, sizeof(detail),
            "    addr: 0x%08X (write @ +0x%X = 0x%08X)\n"
            "    WORD esperado: 0x%08X | recebido: 0x%08X\n"
            "    BYTE recebido: %08X %08X %08X %08X\n"
            "    guards: before=0x%08X after=0x%08X\n",
            anchor, lane, 0xFFFFFF00u | bval, expected, got_word,
            got_b[0], got_b[1], got_b[2], got_b[3], got_gb, got_ga
        );
        mem_test_report(&passed, &failed, &idx, name, ok, detail);
    }

    // 4. HALFWORD write em +0 e +2 preserva metade vizinha e trunca bits 31..16
    {
        const word_type anchor = MEM_TEST_BASE + 0x300u;
        write_to_memory_via_databus(anchor - 4u, MEM_TEST_GUARD_BEFORE, MEM_TEST_WORD);
        write_to_memory_via_databus(anchor,      0xAABBCCDDu,           MEM_TEST_WORD);
        write_to_memory_via_databus(anchor + 4u, MEM_TEST_GUARD_AFTER,  MEM_TEST_WORD);

        write_to_memory_via_databus(anchor, 0xDEAD1357u, MEM_TEST_HALFWORD);
        word_type expected_a = 0xAABB1357u;
        word_type got_w = read_from_memory_via_databus(anchor, MEM_TEST_WORD);
        word_type got_hw[2] = {0};
        word_type got_b[4] = {0};
        bool hw_ok = mem_test_word_halfwords_match(anchor, expected_a, got_hw);
        bool bytes_ok = mem_test_word_bytes_match(anchor, expected_a, got_b);
        word_type got_gb = read_from_memory_via_databus(anchor - 4u, MEM_TEST_WORD);
        word_type got_ga = read_from_memory_via_databus(anchor + 4u, MEM_TEST_WORD);
        bool guards_ok = (got_gb == MEM_TEST_GUARD_BEFORE) && (got_ga == MEM_TEST_GUARD_AFTER);
        bool ok_a = (got_w == expected_a) && hw_ok && bytes_ok && guards_ok;

        snprintf(
            detail, sizeof(detail),
            "    addr: 0x%08X\n"
            "    WORD esperado: 0x%08X | recebido: 0x%08X\n"
            "    HW   esperado: +0=0x1357 +2=0xAABB | recebido: +0=0x%08X +2=0x%08X\n"
            "    BYTE esperado: 57 13 BB AA | recebido: %08X %08X %08X %08X\n"
            "    guards: before=0x%08X after=0x%08X\n",
            anchor, expected_a, got_w, got_hw[0], got_hw[1],
            got_b[0], got_b[1], got_b[2], got_b[3], got_gb, got_ga
        );
        mem_test_report(&passed, &failed, &idx, "HALFWORD write +0 preserva metade alta e trunca bits 31..16", ok_a, detail);

        write_to_memory_via_databus(anchor + 2u, 0xBEEF2468u, MEM_TEST_HALFWORD);
        word_type expected_b = 0x24681357u;
        got_w = read_from_memory_via_databus(anchor, MEM_TEST_WORD);
        hw_ok = mem_test_word_halfwords_match(anchor, expected_b, got_hw);
        bytes_ok = mem_test_word_bytes_match(anchor, expected_b, got_b);
        got_gb = read_from_memory_via_databus(anchor - 4u, MEM_TEST_WORD);
        got_ga = read_from_memory_via_databus(anchor + 4u, MEM_TEST_WORD);
        guards_ok = (got_gb == MEM_TEST_GUARD_BEFORE) && (got_ga == MEM_TEST_GUARD_AFTER);
        bool ok_b = (got_w == expected_b) && hw_ok && bytes_ok && guards_ok;

        snprintf(
            detail, sizeof(detail),
            "    addr: 0x%08X (+2)\n"
            "    WORD esperado: 0x%08X | recebido: 0x%08X\n"
            "    HW   esperado: +0=0x1357 +2=0x2468 | recebido: +0=0x%08X +2=0x%08X\n"
            "    BYTE esperado: 57 13 68 24 | recebido: %08X %08X %08X %08X\n"
            "    guards: before=0x%08X after=0x%08X\n",
            anchor, expected_b, got_w, got_hw[0], got_hw[1],
            got_b[0], got_b[1], got_b[2], got_b[3], got_gb, got_ga
        );
        mem_test_report(&passed, &failed, &idx, "HALFWORD write +2 preserva metade baixa e trunca bits 31..16", ok_b, detail);
    }

    // 5. Words consecutivas (+0, +4, +8) sem buracos nem sobreposicao
    {
        const word_type base = MEM_TEST_BASE + 0x400u;
        const word_type words[3] = {0x01020304u, 0x11223344u, 0xCAFEBABEu};
        for (unsigned w = 0; w < 3; w++) {
            write_to_memory_via_databus(base + (w * 4u), words[w], MEM_TEST_WORD);
        }

        bool ok = true;
        detail[0] = '\0';
        size_t off = 0;
        for (unsigned w = 0; w < 3; w++) {
            word_type addr = base + (w * 4u);
            word_type got_w = read_from_memory_via_databus(addr, MEM_TEST_WORD);
            word_type got_hw[2] = {0};
            word_type got_b[4] = {0};
            bool hw_ok = mem_test_word_halfwords_match(addr, words[w], got_hw);
            bool b_ok = mem_test_word_bytes_match(addr, words[w], got_b);
            if (got_w != words[w] || !hw_ok || !b_ok) {
                ok = false;
                if (off < sizeof(detail)) {
                    int n = snprintf(
                        detail + off, sizeof(detail) - off,
                        "    +%u (0x%08X): WORD esp=0x%08X rec=0x%08X | HW=%08X %08X | B=%08X %08X %08X %08X\n",
                        w * 4u, addr, words[w], got_w, got_hw[0], got_hw[1],
                        got_b[0], got_b[1], got_b[2], got_b[3]
                    );
                    if (n > 0) off += (size_t)n;
                }
            }
        }
        mem_test_report(&passed, &failed, &idx, "Words consecutivas (+0, +4, +8) sem buracos nem sobreposicao", ok, detail);
    }

    // 6. Isolamento e leitura/escrita (WORD, HALFWORD, BYTE) em todas as 11 regioes
    {
        typedef struct {
            const char *label;
            word_type base_addr;
        } mem_region_probe_t;

        static const mem_region_probe_t regions[11] = {
            {"BIOS",    0x00000100u},
            {"EWRAM",   0x02020500u},
            {"IWRAM",   0x03000100u},
            {"IO",      0x04000100u},
            {"PALETTE", 0x05000100u},
            {"VRAM",    0x06000100u},
            {"OAM",     0x07000100u},
            {"ROM WS0", 0x08000100u},
            {"ROM WS1", 0x0A000100u},
            {"ROM WS2", 0x0C000100u},
            {"SRAM",    0x0E000100u},
        };

        for (size_t k = 0; k < 11; k++) {
            word_type addr = regions[k].base_addr;
            word_type wval = 0x10203040u + ((word_type)(k + 1u) * 0x01010101u);
            word_type hval = 0xA0B0u + ((word_type)(k + 1u) * 0x0101u);
            word_type bval = 0xC1u + (word_type)k;
            write_to_memory_via_databus(addr,         wval, MEM_TEST_WORD);
            write_to_memory_via_databus(addr + 0x10u, hval, MEM_TEST_HALFWORD);
            write_to_memory_via_databus(addr + 0x20u, bval, MEM_TEST_BYTE);
        }

        for (size_t k = 0; k < 11; k++) {
            word_type addr = regions[k].base_addr;
            word_type wval = 0x10203040u + ((word_type)(k + 1u) * 0x01010101u);
            word_type hval = 0xA0B0u + ((word_type)(k + 1u) * 0x0101u);
            word_type bval = 0xC1u + (word_type)k;

            word_type got_w = read_from_memory_via_databus(addr, MEM_TEST_WORD);
            word_type got_wb[4] = {0};
            bool wb_ok = mem_test_word_bytes_match(addr, wval, got_wb);

            word_type got_h = read_from_memory_via_databus(addr + 0x10u, MEM_TEST_HALFWORD);
            word_type got_hb0 = read_from_memory_via_databus(addr + 0x10u, MEM_TEST_BYTE);
            word_type got_hb1 = read_from_memory_via_databus(addr + 0x11u, MEM_TEST_BYTE);
            bool hb_ok = (got_hb0 == (hval & 0xFFu)) && (got_hb1 == ((hval >> 8u) & 0xFFu));

            word_type got_b = read_from_memory_via_databus(addr + 0x20u, MEM_TEST_BYTE);

            bool ok = (got_w == wval) && wb_ok && (got_h == hval) && hb_ok && (got_b == bval);

            snprintf(name, sizeof(name), "Regiao %s: WORD/HALFWORD/BYTE e isolamento", regions[k].label);
            snprintf(
                detail, sizeof(detail),
                "    addr=0x%08X\n"
                "    WORD esp=0x%08X rec=0x%08X (bytes=%02X %02X %02X %02X)\n"
                "    HW   esp=0x%04X rec=0x%08X (bytes=%02X %02X)\n"
                "    BYTE esp=0x%02X rec=0x%08X\n",
                addr, wval, got_w,
                got_wb[0] & 0xFFu, got_wb[1] & 0xFFu, got_wb[2] & 0xFFu, got_wb[3] & 0xFFu,
                hval, got_h, got_hb0 & 0xFFu, got_hb1 & 0xFFu,
                bval, got_b
            );
            mem_test_report(&passed, &failed, &idx, name, ok, detail);
        }
    }

    // 7. Limites finais alinhados das regioes de RAM
    {
        typedef struct {
            const char *label;
            word_type end_addr;
        } mem_limit_probe_t;

        static const mem_limit_probe_t limits[6] = {
            {"EWRAM",   0x0203FFFFu},
            {"IWRAM",   0x03007FFFu},
            {"PALETTE", 0x050003FFu},
            {"VRAM",    0x06017FFFu},
            {"OAM",     0x070003FFu},
            {"SRAM",    0x0E00FFFFu},
        };

        for (size_t k = 0; k < 6; k++) {
            word_type end = limits[k].end_addr;

            write_to_memory_via_databus(end - 3u, 0xDECAFBADu, MEM_TEST_WORD);
            word_type w1 = read_from_memory_via_databus(end - 3u, MEM_TEST_WORD);
            word_type h1 = read_from_memory_via_databus(end - 1u, MEM_TEST_HALFWORD);
            word_type b1 = read_from_memory_via_databus(end,      MEM_TEST_BYTE);

            write_to_memory_via_databus(end - 1u, 0x7788u, MEM_TEST_HALFWORD);
            word_type w2 = read_from_memory_via_databus(end - 3u, MEM_TEST_WORD);
            word_type h2 = read_from_memory_via_databus(end - 1u, MEM_TEST_HALFWORD);
            word_type b2 = read_from_memory_via_databus(end,      MEM_TEST_BYTE);

            write_to_memory_via_databus(end, 0x99u, MEM_TEST_BYTE);
            word_type w3 = read_from_memory_via_databus(end - 3u, MEM_TEST_WORD);
            word_type b3 = read_from_memory_via_databus(end,      MEM_TEST_BYTE);

            bool ok =
                (w1 == 0xDECAFBADu) && (h1 == 0xDECAu) && (b1 == 0xDEu) &&
                (w2 == 0x7788FBADu) && (h2 == 0x7788u) && (b2 == 0x77u) &&
                (w3 == 0x9988FBADu) && (b3 == 0x99u);

            snprintf(name, sizeof(name), "Limite final %s (0x%08X)", limits[k].label, end);
            snprintf(
                detail, sizeof(detail),
                "    step1(W=DECAFBAD): W=0x%08X HW=0x%08X B=0x%08X\n"
                "    step2(H=7788):     W=0x%08X HW=0x%08X B=0x%08X\n"
                "    step3(B=99):       W=0x%08X B=0x%08X\n",
                w1, h1, b1, w2, h2, b2, w3, b3
            );
            mem_test_report(&passed, &failed, &idx, name, ok, detail);
        }
    }

    // 8. Enderecos fora do mapa retornam 0 sem crashar
    {
        static const word_type unmapped_addrs[2] = {0x01000000u, 0x10000000u};
        for (size_t k = 0; k < 2; k++) {
            word_type addr = unmapped_addrs[k];
            write_to_memory_via_databus(addr, 0x12345678u, MEM_TEST_WORD);
            word_type rb = read_from_memory_via_databus(addr, MEM_TEST_BYTE);
            word_type rh = read_from_memory_via_databus(addr, MEM_TEST_HALFWORD);
            word_type rw = read_from_memory_via_databus(addr, MEM_TEST_WORD);
            bool ok = (rb == 0u) && (rh == 0u) && (rw == 0u);

            snprintf(name, sizeof(name), "Endereco nao mapeado 0x%08X retorna 0", addr);
            snprintf(
                detail, sizeof(detail),
                "    esperado: B=0 H=0 W=0 | recebido: B=0x%08X H=0x%08X W=0x%08X\n",
                rb, rh, rw
            );
            mem_test_report(&passed, &failed, &idx, name, ok, detail);
        }
    }

    printf("-------------------------------------------------------------\n");
    printf("MEMORY BUS: %d PASS | %d FAIL | %d TOTAL\n", passed, failed, passed + failed);
    printf("=============================================================\n");
}


// ============================================================
//              SINGLE DATA TRANSFER TESTS
//
// IMPORTANTE SOBRE O HARNESS:
//   write_to_memory_via_databus(address, value, tipagem)
//   read_from_memory_via_databus(address, tipagem)
//
// O harness valida o próprio setup da memória ANTES de executar
// cada opcode. Se aparecer [SDT HARNESS] / [HSDT HARNESS],
// a instrução ARM nem chegou a rodar.
//
//
// Testa semanticamente:
//   STR / LDR / STRB / LDRB
//
// Caminho real:
//   instruction_processing()
//     -> arm_instruction_bus()
//     -> handler
//
// Cobre:
//   immediate offset12
//   register offset
//   LSL / LSR / ASR / ROR
//   pre-index / post-index
//   U add/sub
//   write-back
//   word / byte
//   load / store
//   flags preservadas
//   condição falsa
//   STRB = só low byte
//   LDRB = zero-extension
//
// Este bloco cobre a família SDT normal.
// Halfword/signed e word desalinhado são testados em blocos
// separados logo abaixo. R15 e SWP/SWPB ficam para depois.
// ============================================================

#define ARM_SDT_IMM(COND,P,U,B,W,L,RN,RD,IMM12) ( \
    (((word_type)(COND) & 0xFu) << 28) |           \
    0b00000100000000000000000000000000u |          \
    (((word_type)(P) & 1u) << 24) |                \
    (((word_type)(U) & 1u) << 23) |                \
    (((word_type)(B) & 1u) << 22) |                \
    (((word_type)(W) & 1u) << 21) |                \
    (((word_type)(L) & 1u) << 20) |                \
    (((word_type)(RN) & 0xFu) << 16) |             \
    (((word_type)(RD) & 0xFu) << 12) |             \
    ((word_type)(IMM12) & 0xFFFu)                  \
)

#define ARM_SDT_REG(COND,P,U,B,W,L,RN,RD,RM,TYPE,SHIFT) ( \
    (((word_type)(COND) & 0xFu) << 28) |                  \
    0b00000110000000000000000000000000u |                 \
    (((word_type)(P) & 1u) << 24) |                       \
    (((word_type)(U) & 1u) << 23) |                       \
    (((word_type)(B) & 1u) << 22) |                       \
    (((word_type)(W) & 1u) << 21) |                       \
    (((word_type)(L) & 1u) << 20) |                       \
    (((word_type)(RN) & 0xFu) << 16) |                    \
    (((word_type)(RD) & 0xFu) << 12) |                    \
    (((word_type)(SHIFT) & 0x1Fu) << 7) |                 \
    (((word_type)(TYPE) & 0x3u) << 5) |                   \
    ((word_type)(RM) & 0xFu)                              \
)

enum {
    SDT_LSL = 0b00,
    SDT_LSR = 0b01,
    SDT_ASR = 0b10,
    SDT_ROR = 0b11
};

#define SDT_TEST_BASE    0x02010000u
#define SDT_SLOT(N)      (SDT_TEST_BASE + ((word_type)(N) * 0x100u))
#define SDT_GUARD_BEFORE 0xA5A5A5A5u
#define SDT_GUARD_AFTER  0x5A5A5A5Au

typedef struct {
    const char *name;
    word_type opcode;

    // R0 = Rd, R1 = Rn, R2 = Rm
    word_type r0_before;
    word_type r1_before;
    word_type r2_before;

    word_type expected_r0;
    word_type expected_r1;
    word_type expected_r2;

    // Palavra alinhada usada para preparar/inspecionar memória.
    word_type memory_anchor;
    word_type memory_before;
    word_type memory_expected;

    bool condition_false;
} sdt_test_case_t;

static const sdt_test_case_t sdt_tests[] = {

    // ---------------- WORD / IMMEDIATE ----------------

    {
        "STR immediate offset 0",
        ARM_SDT_IMM(0xE,1,1,0,0,0,1,0,0x000),
        0x11223344, SDT_SLOT(0), 0,
        0x11223344, SDT_SLOT(0), 0,
        SDT_SLOT(0), 0xDEADBEEF, 0x11223344,
        false
    },

    {
        "LDR immediate offset 0",
        ARM_SDT_IMM(0xE,1,1,0,0,1,1,0,0x000),
        0xDEADBEEF, SDT_SLOT(1), 0,
        0x12345678, SDT_SLOT(1), 0,
        SDT_SLOT(1), 0x12345678, 0x12345678,
        false
    },

    {
        "STR pre +0x10 sem writeback",
        ARM_SDT_IMM(0xE,1,1,0,0,0,1,0,0x010),
        0xCAFEBABE, SDT_SLOT(2), 0,
        0xCAFEBABE, SDT_SLOT(2), 0,
        SDT_SLOT(2)+0x10, 0x0BADF00D, 0xCAFEBABE,
        false
    },

    {
        "LDR pre -0x20 sem writeback",
        ARM_SDT_IMM(0xE,1,0,0,0,1,1,0,0x020),
        0xDEADBEEF, SDT_SLOT(3)+0x20, 0,
        0x89ABCDEF, SDT_SLOT(3)+0x20, 0,
        SDT_SLOT(3), 0x89ABCDEF, 0x89ABCDEF,
        false
    },

    {
        "STR pre +0x10 com writeback",
        ARM_SDT_IMM(0xE,1,1,0,1,0,1,0,0x010),
        0x13579BDF, SDT_SLOT(4), 0,
        0x13579BDF, SDT_SLOT(4)+0x10, 0,
        SDT_SLOT(4)+0x10, 0xAAAAAAAA, 0x13579BDF,
        false
    },

    {
        "LDR pre -0x20 com writeback",
        ARM_SDT_IMM(0xE,1,0,0,1,1,1,0,0x020),
        0xDEADBEEF, SDT_SLOT(5)+0x20, 0,
        0x2468ACE0, SDT_SLOT(5), 0,
        SDT_SLOT(5), 0x2468ACE0, 0x2468ACE0,
        false
    },

    {
        "STR post +0x10 atualiza Rn",
        ARM_SDT_IMM(0xE,0,1,0,0,0,1,0,0x010),
        0x10203040, SDT_SLOT(6), 0,
        0x10203040, SDT_SLOT(6)+0x10, 0,
        SDT_SLOT(6), 0xFFFFFFFF, 0x10203040,
        false
    },

    {
        "LDR post -0x10 atualiza Rn",
        ARM_SDT_IMM(0xE,0,0,0,0,1,1,0,0x010),
        0xDEADBEEF, SDT_SLOT(7), 0,
        0x55667788, SDT_SLOT(7)-0x10, 0,
        SDT_SLOT(7), 0x55667788, 0x55667788,
        false
    },

    {
        "LDR usa os 12 bits do immediate",
        ARM_SDT_IMM(0xE,1,1,0,0,1,1,0,0xABC),
        0xDEADBEEF, SDT_SLOT(8), 0,
        0xA1B2C3D4, SDT_SLOT(8), 0,
        SDT_SLOT(8)+0xABC, 0xA1B2C3D4, 0xA1B2C3D4,
        false
    },

    {
        "STREQ false nao executa",
        ARM_SDT_IMM(0x0,1,1,0,1,0,1,0,0x010),
        0xFACEB00C, SDT_SLOT(9), 0,
        0xFACEB00C, SDT_SLOT(9), 0,
        SDT_SLOT(9)+0x10, 0x01020304, 0x01020304,
        true
    },

    // ---------------- WORD / REGISTER ----------------

    {
        "LDR register sem shift",
        ARM_SDT_REG(0xE,1,1,0,0,1,1,0,2,SDT_LSL,0),
        0xDEADBEEF, SDT_SLOT(10), 0x10,
        0x0F1E2D3C, SDT_SLOT(10), 0x10,
        SDT_SLOT(10)+0x10, 0x0F1E2D3C, 0x0F1E2D3C,
        false
    },

    {
        "STR register negativo sem shift",
        ARM_SDT_REG(0xE,1,0,0,0,0,1,0,2,SDT_LSL,0),
        0x76543210, SDT_SLOT(11)+0x20, 0x20,
        0x76543210, SDT_SLOT(11)+0x20, 0x20,
        SDT_SLOT(11), 0xDEADC0DE, 0x76543210,
        false
    },

    {
        "LDR register LSL #1 (bit7 variavel)",
        ARM_SDT_REG(0xE,1,1,0,0,1,1,0,2,SDT_LSL,1),
        0xDEADBEEF, SDT_SLOT(12), 0x08,
        0x1122AABB, SDT_SLOT(12), 0x08,
        SDT_SLOT(12)+0x10, 0x1122AABB, 0x1122AABB,
        false
    },

    {
        "STR register LSR #1",
        ARM_SDT_REG(0xE,1,1,0,0,0,1,0,2,SDT_LSR,1),
        0xABCDEF01, SDT_SLOT(13), 0x20,
        0xABCDEF01, SDT_SLOT(13), 0x20,
        SDT_SLOT(13)+0x10, 0x13572468, 0xABCDEF01,
        false
    },

    {
        "LDR register ASR #1",
        ARM_SDT_REG(0xE,1,1,0,0,1,1,0,2,SDT_ASR,1),
        0xDEADBEEF, SDT_SLOT(14), 0x20,
        0x31415926, SDT_SLOT(14), 0x20,
        SDT_SLOT(14)+0x10, 0x31415926, 0x31415926,
        false
    },

    {
        "STR register ROR #4",
        ARM_SDT_REG(0xE,1,1,0,0,0,1,0,2,SDT_ROR,4),
        0x27182818, SDT_SLOT(15), 0x00000100,
        0x27182818, SDT_SLOT(15), 0x00000100,
        SDT_SLOT(15)+0x10, 0xAAAAAAAA, 0x27182818,
        false
    },

    {
        "LDR register LSL #2 com writeback",
        ARM_SDT_REG(0xE,1,1,0,1,1,1,0,2,SDT_LSL,2),
        0xDEADBEEF, SDT_SLOT(16), 0x04,
        0xFEEDC0DE, SDT_SLOT(16)+0x10, 0x04,
        SDT_SLOT(16)+0x10, 0xFEEDC0DE, 0xFEEDC0DE,
        false
    },

    {
        "STR register post-index faz writeback",
        ARM_SDT_REG(0xE,0,1,0,0,0,1,0,2,SDT_LSL,0),
        0x44332211, SDT_SLOT(17), 0x10,
        0x44332211, SDT_SLOT(17)+0x10, 0x10,
        SDT_SLOT(17), 0x01010101, 0x44332211,
        false
    },

    // ---------------- BYTE / IMMEDIATE ----------------
    //
    // GBA little-endian:
    // AABBCCDD ->
    // +0 DD, +1 CC, +2 BB, +3 AA

    {
        "STRB grava somente low byte",
        ARM_SDT_IMM(0xE,1,1,1,0,0,1,0,0),
        0x12345678, SDT_SLOT(18), 0,
        0x12345678, SDT_SLOT(18), 0,
        SDT_SLOT(18), 0xAABBCCDD, 0xAABBCC78,
        false
    },

    {
        "LDRB zero-extend",
        ARM_SDT_IMM(0xE,1,1,1,0,1,1,0,0),
        0xDEADBEEF, SDT_SLOT(19), 0,
        0x000000DD, SDT_SLOT(19), 0,
        SDT_SLOT(19), 0xAABBCCDD, 0xAABBCCDD,
        false
    },

    {
        "STRB pre +1 preserva vizinhos",
        ARM_SDT_IMM(0xE,1,1,1,0,0,1,0,1),
        0x11223344, SDT_SLOT(20), 0,
        0x11223344, SDT_SLOT(20), 0,
        SDT_SLOT(20), 0xAABBCCDD, 0xAABB44DD,
        false
    },

    {
        "LDRB pre +2 pega terceiro byte",
        ARM_SDT_IMM(0xE,1,1,1,0,1,1,0,2),
        0xDEADBEEF, SDT_SLOT(21), 0,
        0x000000BB, SDT_SLOT(21), 0,
        SDT_SLOT(21), 0xAABBCCDD, 0xAABBCCDD,
        false
    },

    {
        "STRB pre +3 com writeback",
        ARM_SDT_IMM(0xE,1,1,1,1,0,1,0,3),
        0x00000011, SDT_SLOT(22), 0,
        0x00000011, SDT_SLOT(22)+3, 0,
        SDT_SLOT(22), 0xAABBCCDD, 0x11BBCCDD,
        false
    },

    {
        "LDRB post +1 atualiza Rn",
        ARM_SDT_IMM(0xE,0,1,1,0,1,1,0,1),
        0xDEADBEEF, SDT_SLOT(23), 0,
        0x000000DD, SDT_SLOT(23)+1, 0,
        SDT_SLOT(23), 0xAABBCCDD, 0xAABBCCDD,
        false
    },

    // ---------------- BYTE / REGISTER ----------------

    {
        "LDRB register LSL #1",
        ARM_SDT_REG(0xE,1,1,1,0,1,1,0,2,SDT_LSL,1),
        0xDEADBEEF, SDT_SLOT(24), 1,
        0x000000BB, SDT_SLOT(24), 1,
        SDT_SLOT(24), 0xAABBCCDD, 0xAABBCCDD,
        false
    },

    {
        "STRB register LSL #1",
        ARM_SDT_REG(0xE,1,1,1,0,0,1,0,2,SDT_LSL,1),
        0x00000066, SDT_SLOT(25), 1,
        0x00000066, SDT_SLOT(25), 1,
        SDT_SLOT(25), 0xAABBCCDD, 0xAA66CCDD,
        false
    },

    {
        "LDRBEQ false nao executa",
        ARM_SDT_IMM(0x0,1,1,1,1,1,1,0,1),
        0xDEADBEEF, SDT_SLOT(26), 0,
        0xDEADBEEF, SDT_SLOT(26), 0,
        SDT_SLOT(26), 0xAABBCCDD, 0xAABBCCDD,
        true
    }
};

#define SDT_TEST_COUNT (sizeof(sdt_tests) / sizeof(sdt_tests[0]))

void run_single_transfer_tests(void) {
    int passed = 0;
    int failed = 0;

    printf("\n");
    printf("=============================================================\n");
    printf("                SINGLE DATA TRANSFER TESTS\n");
    printf("=============================================================\n");

    for (size_t i = 0; i < SDT_TEST_COUNT; i++) {
        const sdt_test_case_t *test = &sdt_tests[i];

        arm_test_reset_state();

        bool input_N = (i & 0x1u) != 0;
        bool input_Z = (i & 0x2u) != 0;
        bool input_C = (i & 0x4u) != 0;
        bool input_V = (i & 0x8u) != 0;

        if (test->condition_false) {
            input_N = true;
            input_Z = false; // EQ deve falhar
            input_C = true;
            input_V = true;
        }

        arm_test_set_flags(input_N, input_Z, input_C, input_V);

        write_to_register(0, test->r0_before);
        write_to_register(1, test->r1_before);
        write_to_register(2, test->r2_before);

        /*
         * MEMORY SETUP DO HARNESS
         *
         * API do projeto:
         *   write_to_memory_via_databus(address, value, tipagem)
         *   read_from_memory_via_databus(address, tipagem)
         *
         * Antes de executar a instrução, o próprio harness confirma
         * que conseguiu preparar a memória (word + bytes LE). Assim um
         * problema no setup não aparece falsamente como bug de LDR/STR.
         */
        write_to_memory_via_databus(
            test->memory_anchor - 4,
            SDT_GUARD_BEFORE,
            MEM_TEST_WORD
        );

        write_to_memory_via_databus(
            test->memory_anchor,
            test->memory_before,
            MEM_TEST_WORD
        );

        write_to_memory_via_databus(
            test->memory_anchor + 4,
            SDT_GUARD_AFTER,
            MEM_TEST_WORD
        );

        word_type setup_bytes[4] = {0};
        bool setup_bytes_ok = mem_test_word_bytes_match(
            test->memory_anchor,
            test->memory_before,
            setup_bytes
        );

        bool memory_setup_ok =
            read_from_memory_via_databus(test->memory_anchor - 4, MEM_TEST_WORD) == SDT_GUARD_BEFORE &&
            read_from_memory_via_databus(test->memory_anchor,     MEM_TEST_WORD) == test->memory_before &&
            read_from_memory_via_databus(test->memory_anchor + 4, MEM_TEST_WORD) == SDT_GUARD_AFTER &&
            setup_bytes_ok;

        if (!memory_setup_ok) {
            failed++;

            printf(
                "[FAIL][SDT HARNESS] #%02zu - %s\n"
                "    O teste NAO executou a instrucao.\n"
                "    Falha preparando a memoria antes do opcode.\n"
                "    anchor: 0x%08X\n"
                "    esperado no anchor: 0x%08X\n"
                "    recebido no anchor: 0x%08X\n"
                "    bytes LE recebidos: %08X %08X %08X %08X\n\n",
                i,
                test->name,
                test->memory_anchor,
                test->memory_before,
                read_from_memory_via_databus(test->memory_anchor, MEM_TEST_WORD),
                setup_bytes[0], setup_bytes[1], setup_bytes[2], setup_bytes[3]
            );

            arm_test_pause_after_failure();
            continue;
        }

        instruction_processing(test->opcode);

        word_type got_r0 = read_register(0);
        word_type got_r1 = read_register(1);
        word_type got_r2 = read_register(2);

        word_type got_memory =
            read_from_memory_via_databus(test->memory_anchor, MEM_TEST_WORD);

        word_type got_bytes[4] = {0};
        bool memory_bytes_ok = mem_test_word_bytes_match(
            test->memory_anchor,
            test->memory_expected,
            got_bytes
        );

        word_type got_guard_before =
            read_from_memory_via_databus(test->memory_anchor - 4, MEM_TEST_WORD);

        word_type got_guard_after =
            read_from_memory_via_databus(test->memory_anchor + 4, MEM_TEST_WORD);

        bool got_N = is_flag_N_on();
        bool got_Z = is_flag_Z_on();
        bool got_C = is_flag_C_on();
        bool got_V = is_flag_V_on();

        bool rd_ok = got_r0 == test->expected_r0;
        bool rn_ok = got_r1 == test->expected_r1;
        bool rm_ok = got_r2 == test->expected_r2;
        bool memory_ok = (got_memory == test->memory_expected) && memory_bytes_ok;

        bool guards_ok =
            got_guard_before == SDT_GUARD_BEFORE &&
            got_guard_after == SDT_GUARD_AFTER;

        bool flags_ok =
            got_N == input_N &&
            got_Z == input_Z &&
            got_C == input_C &&
            got_V == input_V;

        bool ok =
            rd_ok &&
            rn_ok &&
            rm_ok &&
            memory_ok &&
            guards_ok &&
            flags_ok;

        if (ok) passed++;
        else failed++;

        if (!ok || ARM_TEST_PRINT_PASSES) {
            printf(
                "[%s][SDT] #%02zu - %s\n"
                "    opcode: 0x%08X\n"
                "\n"
                "    R0 esperado: 0x%08X | recebido: 0x%08X\n"
                "    R1 esperado: 0x%08X | recebido: 0x%08X\n"
                "    R2 esperado: 0x%08X | recebido: 0x%08X\n"
                "\n"
                "    memoria @ 0x%08X\n"
                "    esperado: 0x%08X | recebido: 0x%08X\n"
                "    bytes LE: esp=%02X %02X %02X %02X | rec=%08X %08X %08X %08X\n"
                "\n"
                "    flags entrada: N=%d Z=%d C=%d V=%d\n"
                "    flags saida:   N=%d Z=%d C=%d V=%d\n"
                "    guards: before=%s after=%s\n",
                ok ? "PASS" : "FAIL",
                i,
                test->name,
                test->opcode,
                test->expected_r0, got_r0,
                test->expected_r1, got_r1,
                test->expected_r2, got_r2,
                test->memory_anchor,
                test->memory_expected, got_memory,
                (test->memory_expected) & 0xFFu,
                (test->memory_expected >> 8u) & 0xFFu,
                (test->memory_expected >> 16u) & 0xFFu,
                (test->memory_expected >> 24u) & 0xFFu,
                got_bytes[0], got_bytes[1], got_bytes[2], got_bytes[3],
                input_N, input_Z, input_C, input_V,
                got_N, got_Z, got_C, got_V,
                got_guard_before == SDT_GUARD_BEFORE ? "OK" : "ALTERADO",
                got_guard_after == SDT_GUARD_AFTER ? "OK" : "ALTERADO"
            );

            if (!ok) {
                printf("    MOTIVO:");
                if (!rd_ok) printf(" [RD]");
                if (!rn_ok) printf(" [RN/WRITEBACK]");
                if (!rm_ok) printf(" [RM]");
                if (!memory_ok) printf(" [MEMORY]");
                if (!guards_ok) printf(" [MEMORY GUARD]");
                if (!flags_ok) printf(" [FLAGS]");
                printf("\n\n");
                arm_test_pause_after_failure();
            }
        }
    }

    printf("-------------------------------------------------------------\n");
    printf(
        "SINGLE DATA TRANSFER: %d PASS | %d FAIL | %zu TOTAL\n",
        passed,
        failed,
        SDT_TEST_COUNT
    );
    printf("=============================================================\n");
}




// ============================================================
//          HALFWORD + SIGNED TRANSFER TESTS
//
// Cobre:
//   STRH / LDRH
//   LDRSB
//   LDRSH
//
// Variantes:
//   - immediate offset de 8 bits (split 11:8 + 3:0)
//   - register offset
//   - P/U/W
//   - post-index write-back
//   - zero-extension de LDRH
//   - sign-extension de LDRSB/LDRSH
//   - condição falsa
//
// Não testa halfword desalinhado (bit0=1), porque no ARM7TDMI
// esse caso é arquiteturalmente UNPREDICTABLE.
// ============================================================


// ------------------------------------------------------------
// Halfword / signed transfer - REGISTER OFFSET
//
// Cond | 000 | P | U | 0 | W | L | Rn | Rd |
//        0000 | 1 | S | H | 1 | Rm
// ------------------------------------------------------------

#define ARM_HSDT_REG(COND, P, U, W, L, RN, RD, S, H, RM) ( \
    (((word_type)(COND) & 0xFu) << 28) |                    \
    (((word_type)(P)    & 0x1u) << 24) |                    \
    (((word_type)(U)    & 0x1u) << 23) |                    \
    (((word_type)(W)    & 0x1u) << 21) |                    \
    (((word_type)(L)    & 0x1u) << 20) |                    \
    (((word_type)(RN)   & 0xFu) << 16) |                    \
    (((word_type)(RD)   & 0xFu) << 12) |                    \
    (1u << 7) |                                             \
    (((word_type)(S)    & 0x1u) << 6) |                     \
    (((word_type)(H)    & 0x1u) << 5) |                     \
    (1u << 4) |                                             \
    ((word_type)(RM) & 0xFu)                                \
)


// ------------------------------------------------------------
// Halfword / signed transfer - IMMEDIATE OFFSET
//
// Cond | 000 | P | U | 1 | W | L | Rn | Rd |
//        offHi | 1 | S | H | 1 | offLo
//
// IMM8 é quebrado automaticamente entre 11:8 e 3:0.
// ------------------------------------------------------------

#define ARM_HSDT_IMM(COND, P, U, W, L, RN, RD, S, H, IMM8) ( \
    (((word_type)(COND) & 0xFu) << 28) |                      \
    (((word_type)(P)    & 0x1u) << 24) |                      \
    (((word_type)(U)    & 0x1u) << 23) |                      \
    (1u << 22) |                                              \
    (((word_type)(W)    & 0x1u) << 21) |                      \
    (((word_type)(L)    & 0x1u) << 20) |                      \
    (((word_type)(RN)   & 0xFu) << 16) |                      \
    (((word_type)(RD)   & 0xFu) << 12) |                      \
    ((((word_type)(IMM8) >> 4) & 0xFu) << 8) |                \
    (1u << 7) |                                               \
    (((word_type)(S)    & 0x1u) << 6) |                       \
    (((word_type)(H)    & 0x1u) << 5) |                       \
    (1u << 4) |                                               \
    ((word_type)(IMM8) & 0xFu)                                \
)


typedef struct {
    const char *name;
    word_type opcode;

    word_type r0_before;
    word_type r1_before;
    word_type r2_before;

    word_type expected_r0;
    word_type expected_r1;
    word_type expected_r2;

    /*
     * Sempre guardamos uma WORD alinhada como backing do teste.
     * Assim conseguimos conferir se STRH preservou os 16 bits
     * vizinhos e escolher bytes/halfwords específicos para loads.
     */
    word_type memory_anchor;
    word_type memory_before;
    word_type memory_expected;

    bool condition_false;

} hsdt_test_case_t;


static const hsdt_test_case_t hsdt_tests[] = {

    // ========================================================
    // UNSIGNED HALFWORD - IMMEDIATE
    // ========================================================

    {
        "STRH immediate offset 0 preserva halfword vizinho",
        ARM_HSDT_IMM(0xE, 1, 1, 0, 0, 1, 0, 0, 1, 0x00),

        0x12345678,
        SDT_SLOT(30),
        0,

        0x12345678,
        SDT_SLOT(30),
        0,

        SDT_SLOT(30),
        0xAABBCCDD,
        0xAABB5678,

        false
    },

    {
        "LDRH immediate offset 0 faz zero-extension",
        ARM_HSDT_IMM(0xE, 1, 1, 0, 1, 1, 0, 0, 1, 0x00),

        0xDEADBEEF,
        SDT_SLOT(31),
        0,

        0x0000CCDD,
        SDT_SLOT(31),
        0,

        SDT_SLOT(31),
        0xAABBCCDD,
        0xAABBCCDD,

        false
    },

    {
        "STRH immediate +2 escreve metade alta da word",
        ARM_HSDT_IMM(0xE, 1, 1, 0, 0, 1, 0, 0, 1, 0x02),

        0x12345678,
        SDT_SLOT(32),
        0,

        0x12345678,
        SDT_SLOT(32),
        0,

        SDT_SLOT(32),
        0xAABBCCDD,
        0x5678CCDD,

        false
    },

    {
        "LDRH immediate +2 seleciona metade alta",
        ARM_HSDT_IMM(0xE, 1, 1, 0, 1, 1, 0, 0, 1, 0x02),

        0xDEADBEEF,
        SDT_SLOT(33),
        0,

        0x0000AABB,
        SDT_SLOT(33),
        0,

        SDT_SLOT(33),
        0xAABBCCDD,
        0xAABBCCDD,

        false
    },

    {
        "LDRH immediate +0xA2 usa os 8 bits inteiros do offset",
        ARM_HSDT_IMM(0xE, 1, 1, 0, 1, 1, 0, 0, 1, 0xA2),

        0xDEADBEEF,
        SDT_SLOT(34),
        0,

        0x0000BEEF,
        SDT_SLOT(34),
        0,

        SDT_SLOT(34) + 0xA0,
        0xBEEF1234,
        0xBEEF1234,

        false
    },

    {
        "LDRH pre-index +2 com writeback",
        ARM_HSDT_IMM(0xE, 1, 1, 1, 1, 1, 0, 0, 1, 0x02),

        0xDEADBEEF,
        SDT_SLOT(35),
        0,

        0x0000CAFE,
        SDT_SLOT(35) + 2,
        0,

        SDT_SLOT(35),
        0xCAFE1234,
        0xCAFE1234,

        false
    },

    {
        "STRH post-index +2 sempre atualiza Rn",
        ARM_HSDT_IMM(0xE, 0, 1, 0, 0, 1, 0, 0, 1, 0x02),

        0x00001357,
        SDT_SLOT(36),
        0,

        0x00001357,
        SDT_SLOT(36) + 2,
        0,

        SDT_SLOT(36),
        0xAABBCCDD,
        0xAABB1357,

        false
    },


    // ========================================================
    // UNSIGNED HALFWORD - REGISTER OFFSET
    // ========================================================

    {
        "LDRH register offset +2",
        ARM_HSDT_REG(0xE, 1, 1, 0, 1, 1, 0, 0, 1, 2),

        0xDEADBEEF,
        SDT_SLOT(37),
        2,

        0x0000AABB,
        SDT_SLOT(37),
        2,

        SDT_SLOT(37),
        0xAABBCCDD,
        0xAABBCCDD,

        false
    },

    {
        "STRH register offset -2",
        ARM_HSDT_REG(0xE, 1, 0, 0, 0, 1, 0, 0, 1, 2),

        0x00002468,
        SDT_SLOT(38) + 2,
        2,

        0x00002468,
        SDT_SLOT(38) + 2,
        2,

        SDT_SLOT(38),
        0xAABBCCDD,
        0xAABB2468,

        false
    },


    // ========================================================
    // SIGNED BYTE
    // ========================================================

    {
        "LDRSB immediate positivo +0",
        ARM_HSDT_IMM(0xE, 1, 1, 0, 1, 1, 0, 1, 0, 0x00),

        0xDEADBEEF,
        SDT_SLOT(39),
        0,

        0x0000007F,
        SDT_SLOT(39),
        0,

        SDT_SLOT(39),
        0x1122337F,
        0x1122337F,

        false
    },

    {
        "LDRSB immediate negativo +1 faz sign-extension",
        ARM_HSDT_IMM(0xE, 1, 1, 0, 1, 1, 0, 1, 0, 0x01),

        0xDEADBEEF,
        SDT_SLOT(40),
        0,

        0xFFFFFF80,
        SDT_SLOT(40),
        0,

        SDT_SLOT(40),
        0x1122807F,
        0x1122807F,

        false
    },

    {
        "LDRSB immediate +0xA1 usa offset inteiro",
        ARM_HSDT_IMM(0xE, 1, 1, 0, 1, 1, 0, 1, 0, 0xA1),

        0xDEADBEEF,
        SDT_SLOT(41),
        0,

        0xFFFFFF80,
        SDT_SLOT(41),
        0,

        SDT_SLOT(41) + 0xA0,
        0x1122807F,
        0x1122807F,

        false
    },

    {
        "LDRSB register offset +3",
        ARM_HSDT_REG(0xE, 1, 1, 0, 1, 1, 0, 1, 0, 2),

        0xDEADBEEF,
        SDT_SLOT(42),
        3,

        0xFFFFFFAA,
        SDT_SLOT(42),
        3,

        SDT_SLOT(42),
        0xAABBCCDD,
        0xAABBCCDD,

        false
    },


    // ========================================================
    // SIGNED HALFWORD
    // ========================================================

    {
        "LDRSH immediate positivo +0",
        ARM_HSDT_IMM(0xE, 1, 1, 0, 1, 1, 0, 1, 1, 0x00),

        0xDEADBEEF,
        SDT_SLOT(43),
        0,

        0x00007FFF,
        SDT_SLOT(43),
        0,

        SDT_SLOT(43),
        0x80017FFF,
        0x80017FFF,

        false
    },

    {
        "LDRSH immediate negativo +2 faz sign-extension",
        ARM_HSDT_IMM(0xE, 1, 1, 0, 1, 1, 0, 1, 1, 0x02),

        0xDEADBEEF,
        SDT_SLOT(44),
        0,

        0xFFFF8001,
        SDT_SLOT(44),
        0,

        SDT_SLOT(44),
        0x80017FFF,
        0x80017FFF,

        false
    },

    {
        "LDRSH register offset +2",
        ARM_HSDT_REG(0xE, 1, 1, 0, 1, 1, 0, 1, 1, 2),

        0xDEADBEEF,
        SDT_SLOT(45),
        2,

        0xFFFF8001,
        SDT_SLOT(45),
        2,

        SDT_SLOT(45),
        0x80017FFF,
        0x80017FFF,

        false
    },

    {
        "LDRSBEQ false nao executa",
        ARM_HSDT_IMM(0x0, 1, 1, 0, 1, 1, 0, 1, 0, 0x01),

        0xDEADBEEF,
        SDT_SLOT(46),
        0,

        0xDEADBEEF,
        SDT_SLOT(46),
        0,

        SDT_SLOT(46),
        0x1122807F,
        0x1122807F,

        true
    }
};


#define HSDT_TEST_COUNT \
    (sizeof(hsdt_tests) / sizeof(hsdt_tests[0]))


void run_halfword_signed_transfer_tests(void) {

    int passed = 0;
    int failed = 0;

    printf("\n");
    printf("=============================================================\n");
    printf("              HALFWORD / SIGNED TRANSFER TESTS\n");
    printf("=============================================================\n");

    for (size_t i = 0; i < HSDT_TEST_COUNT; i++) {

        const hsdt_test_case_t *test = &hsdt_tests[i];

        arm_test_reset_state();

        bool input_N = (i & 0x1u) != 0;
        bool input_Z = (i & 0x2u) != 0;
        bool input_C = (i & 0x4u) != 0;
        bool input_V = (i & 0x8u) != 0;

        if (test->condition_false) {
            input_N = true;
            input_Z = false;
            input_C = true;
            input_V = true;
        }

        arm_test_set_flags(input_N, input_Z, input_C, input_V);

        write_to_register(0, test->r0_before);
        write_to_register(1, test->r1_before);
        write_to_register(2, test->r2_before);

        /*
         * Mesmo sanity-check do SDT:
         * primeiro prova que o harness preparou a memória (word + halfwords + bytes LE).
         */
        write_to_memory_via_databus(
            test->memory_anchor - 4,
            SDT_GUARD_BEFORE,
            MEM_TEST_WORD
        );

        write_to_memory_via_databus(
            test->memory_anchor,
            test->memory_before,
            MEM_TEST_WORD
        );

        write_to_memory_via_databus(
            test->memory_anchor + 4,
            SDT_GUARD_AFTER,
            MEM_TEST_WORD
        );

        word_type setup_bytes[4] = {0};
        word_type setup_hws[2] = {0};
        bool setup_bytes_ok = mem_test_word_bytes_match(
            test->memory_anchor,
            test->memory_before,
            setup_bytes
        );
        bool setup_hws_ok = mem_test_word_halfwords_match(
            test->memory_anchor,
            test->memory_before,
            setup_hws
        );

        bool memory_setup_ok =
            read_from_memory_via_databus(test->memory_anchor - 4, MEM_TEST_WORD) == SDT_GUARD_BEFORE &&
            read_from_memory_via_databus(test->memory_anchor,     MEM_TEST_WORD) == test->memory_before &&
            read_from_memory_via_databus(test->memory_anchor + 4, MEM_TEST_WORD) == SDT_GUARD_AFTER &&
            setup_bytes_ok &&
            setup_hws_ok;

        if (!memory_setup_ok) {
            failed++;

            printf(
                "[FAIL][HSDT HARNESS] #%02zu - %s\n"
                "    O teste NAO executou a instrucao.\n"
                "    Falha preparando a memoria antes do opcode.\n"
                "    anchor: 0x%08X\n"
                "    esperado no anchor: 0x%08X\n"
                "    recebido no anchor: 0x%08X\n"
                "    halfwords recebidos: +0=0x%08X +2=0x%08X\n"
                "    bytes LE recebidos:  %08X %08X %08X %08X\n\n",
                i,
                test->name,
                test->memory_anchor,
                test->memory_before,
                read_from_memory_via_databus(test->memory_anchor, MEM_TEST_WORD),
                setup_hws[0], setup_hws[1],
                setup_bytes[0], setup_bytes[1], setup_bytes[2], setup_bytes[3]
            );

            arm_test_pause_after_failure();
            continue;
        }

        instruction_processing(test->opcode);

        word_type got_r0 = read_register(0);
        word_type got_r1 = read_register(1);
        word_type got_r2 = read_register(2);

        word_type got_memory =
            read_from_memory_via_databus(test->memory_anchor, MEM_TEST_WORD);

        word_type got_hws[2] = {0};
        word_type got_bytes[4] = {0};
        bool memory_hws_ok = mem_test_word_halfwords_match(
            test->memory_anchor,
            test->memory_expected,
            got_hws
        );
        bool memory_bytes_ok = mem_test_word_bytes_match(
            test->memory_anchor,
            test->memory_expected,
            got_bytes
        );

        word_type got_guard_before =
            read_from_memory_via_databus(test->memory_anchor - 4, MEM_TEST_WORD);

        word_type got_guard_after =
            read_from_memory_via_databus(test->memory_anchor + 4, MEM_TEST_WORD);

        bool got_N = is_flag_N_on();
        bool got_Z = is_flag_Z_on();
        bool got_C = is_flag_C_on();
        bool got_V = is_flag_V_on();

        bool rd_ok = got_r0 == test->expected_r0;
        bool rn_ok = got_r1 == test->expected_r1;
        bool rm_ok = got_r2 == test->expected_r2;
        bool memory_ok = (got_memory == test->memory_expected) && memory_hws_ok && memory_bytes_ok;

        bool guards_ok =
            got_guard_before == SDT_GUARD_BEFORE &&
            got_guard_after == SDT_GUARD_AFTER;

        bool flags_ok =
            got_N == input_N &&
            got_Z == input_Z &&
            got_C == input_C &&
            got_V == input_V;

        bool ok =
            rd_ok &&
            rn_ok &&
            rm_ok &&
            memory_ok &&
            guards_ok &&
            flags_ok;

        if (ok) passed++;
        else    failed++;

        if (!ok || ARM_TEST_PRINT_PASSES) {

            printf(
                "[%s][HSDT] #%02zu - %s\n"
                "    opcode: 0x%08X\n"
                "\n"
                "    R0 esperado: 0x%08X\n"
                "    R0 recebido: 0x%08X\n"
                "\n"
                "    R1 esperado: 0x%08X\n"
                "    R1 recebido: 0x%08X\n"
                "\n"
                "    R2 esperado: 0x%08X\n"
                "    R2 recebido: 0x%08X\n"
                "\n"
                "    memoria @ 0x%08X\n"
                "    esperado: 0x%08X\n"
                "    recebido: 0x%08X\n"
                "    halfwords: esp=+0:0x%04X +2:0x%04X | rec=+0:0x%08X +2:0x%08X\n"
                "    bytes LE:  esp=%02X %02X %02X %02X | rec=%08X %08X %08X %08X\n"
                "\n"
                "    flags entrada: N=%d Z=%d C=%d V=%d\n"
                "    flags saida:   N=%d Z=%d C=%d V=%d\n"
                "\n"
                "    guard before: %s\n"
                "    guard after:  %s\n",

                ok ? "PASS" : "FAIL",
                i,
                test->name,
                test->opcode,

                test->expected_r0,
                got_r0,

                test->expected_r1,
                got_r1,

                test->expected_r2,
                got_r2,

                test->memory_anchor,
                test->memory_expected,
                got_memory,
                (test->memory_expected) & 0xFFFFu,
                (test->memory_expected >> 16u) & 0xFFFFu,
                got_hws[0],
                got_hws[1],
                (test->memory_expected) & 0xFFu,
                (test->memory_expected >> 8u) & 0xFFu,
                (test->memory_expected >> 16u) & 0xFFu,
                (test->memory_expected >> 24u) & 0xFFu,
                got_bytes[0], got_bytes[1], got_bytes[2], got_bytes[3],

                input_N, input_Z, input_C, input_V,
                got_N, got_Z, got_C, got_V,

                got_guard_before == SDT_GUARD_BEFORE
                    ? "OK"
                    : "ALTERADO",

                got_guard_after == SDT_GUARD_AFTER
                    ? "OK"
                    : "ALTERADO"
            );

            if (!ok) {

                printf("    MOTIVO:");

                if (!rd_ok)
                    printf(" [RD / EXTENSION]");

                if (!rn_ok)
                    printf(" [RN/WRITEBACK]");

                if (!rm_ok)
                    printf(" [RM]");

                if (!memory_ok)
                    printf(" [MEMORY / WIDTH]");

                if (!guards_ok)
                    printf(" [MEMORY GUARD]");

                if (!flags_ok)
                    printf(" [FLAGS]");

                printf("\n\n");

                arm_test_pause_after_failure();
            }
        }
    }

    printf("-------------------------------------------------------------\n");
    printf(
        "HALFWORD / SIGNED: %d PASS | %d FAIL | %zu TOTAL\n",
        passed,
        failed,
        HSDT_TEST_COUNT
    );
    printf("=============================================================\n");
}


// ============================================================
//            MISALIGNED WORD TRANSFER TESTS
//
// ARM7TDMI / GBA:
//   LDR word em endereço não múltiplo de 4 faz uma leitura
//   alinhada e rotaciona a word para que o byte endereçado
//   apareça em bits 7:0.
//
// Em little endian, para AABBCCDD:
//
//   [A+0] -> AABBCCDD
//   [A+1] -> DDAABBCC
//   [A+2] -> CCDDAABB
//   [A+3] -> BBCCDDAA
//
// STR word desalinhado é forçado para o endereço alinhado
// no comportamento esperado do GBA.
//
// Halfword desalinhado NÃO entra: é UNPREDICTABLE no ARM7TDMI.
// ============================================================

typedef struct {
    const char *name;
    word_type opcode;

    word_type r0_before;
    word_type r1_before;

    word_type expected_r0;
    word_type expected_r1;

    word_type memory_anchor;
    word_type memory_before;
    word_type memory_expected;

} unaligned_word_test_t;


static const unaligned_word_test_t unaligned_word_tests[] = {

    {
        "LDR word desalinhado +1 -> ROR 8",
        ARM_SDT_IMM(0xE, 1, 1, 0, 0, 1, 1, 0, 0),

        0xDEADBEEF,
        SDT_SLOT(50) + 1,

        0xDDAABBCC,
        SDT_SLOT(50) + 1,

        SDT_SLOT(50),
        0xAABBCCDD,
        0xAABBCCDD
    },

    {
        "LDR word desalinhado +2 -> ROR 16",
        ARM_SDT_IMM(0xE, 1, 1, 0, 0, 1, 1, 0, 0),

        0xDEADBEEF,
        SDT_SLOT(51) + 2,

        0xCCDDAABB,
        SDT_SLOT(51) + 2,

        SDT_SLOT(51),
        0xAABBCCDD,
        0xAABBCCDD
    },

    {
        "LDR word desalinhado +3 -> ROR 24",
        ARM_SDT_IMM(0xE, 1, 1, 0, 0, 1, 1, 0, 0),

        0xDEADBEEF,
        SDT_SLOT(52) + 3,

        0xBBCCDDAA,
        SDT_SLOT(52) + 3,

        SDT_SLOT(52),
        0xAABBCCDD,
        0xAABBCCDD
    },

    {
        "STR word desalinhado +1 -> escrita word-aligned",
        ARM_SDT_IMM(0xE, 1, 1, 0, 0, 0, 1, 0, 0),

        0x12345678,
        SDT_SLOT(53) + 1,

        0x12345678,
        SDT_SLOT(53) + 1,

        SDT_SLOT(53),
        0xAABBCCDD,
        0x12345678
    }
};


#define UNALIGNED_WORD_TEST_COUNT \
    (sizeof(unaligned_word_tests) / sizeof(unaligned_word_tests[0]))


void run_unaligned_word_transfer_tests(void) {

    int passed = 0;
    int failed = 0;

    printf("\n");
    printf("=============================================================\n");
    printf("                MISALIGNED WORD TESTS\n");
    printf("=============================================================\n");

    for (size_t i = 0; i < UNALIGNED_WORD_TEST_COUNT; i++) {

        const unaligned_word_test_t *test =
            &unaligned_word_tests[i];

        arm_test_reset_state();

        bool input_N = true;
        bool input_Z = false;
        bool input_C = true;
        bool input_V = false;

        arm_test_set_flags(
            input_N,
            input_Z,
            input_C,
            input_V
        );

        write_to_register(0, test->r0_before);
        write_to_register(1, test->r1_before);

        write_to_memory_via_databus(
            test->memory_anchor,
            test->memory_before,
            MEM_TEST_WORD
        );

        word_type setup_bytes[4] = {0};
        bool setup_bytes_ok = mem_test_word_bytes_match(
            test->memory_anchor,
            test->memory_before,
            setup_bytes
        );

        bool memory_setup_ok =
            read_from_memory_via_databus(test->memory_anchor, MEM_TEST_WORD) ==
            test->memory_before &&
            setup_bytes_ok;

        if (!memory_setup_ok) {
            failed++;

            printf(
                "[FAIL][MISALIGNED HARNESS] #%02zu - %s\n"
                "    O teste NAO executou a instrucao.\n"
                "    Falha preparando a memoria antes do opcode.\n"
                "    anchor: 0x%08X\n"
                "    esperado: 0x%08X\n"
                "    recebido: 0x%08X\n"
                "    bytes LE recebidos: %08X %08X %08X %08X\n\n",
                i,
                test->name,
                test->memory_anchor,
                test->memory_before,
                read_from_memory_via_databus(test->memory_anchor, MEM_TEST_WORD),
                setup_bytes[0], setup_bytes[1], setup_bytes[2], setup_bytes[3]
            );

            arm_test_pause_after_failure();
            continue;
        }

        instruction_processing(test->opcode);

        word_type got_r0 = read_register(0);
        word_type got_r1 = read_register(1);

        word_type got_memory =
            read_from_memory_via_databus(test->memory_anchor, MEM_TEST_WORD);

        word_type got_bytes[4] = {0};
        bool memory_bytes_ok = mem_test_word_bytes_match(
            test->memory_anchor,
            test->memory_expected,
            got_bytes
        );

        bool got_N = is_flag_N_on();
        bool got_Z = is_flag_Z_on();
        bool got_C = is_flag_C_on();
        bool got_V = is_flag_V_on();

        bool rd_ok =
            got_r0 == test->expected_r0;

        bool rn_ok =
            got_r1 == test->expected_r1;

        bool memory_ok =
            (got_memory == test->memory_expected) &&
            memory_bytes_ok;

        bool flags_ok =
            got_N == input_N &&
            got_Z == input_Z &&
            got_C == input_C &&
            got_V == input_V;

        bool ok =
            rd_ok &&
            rn_ok &&
            memory_ok &&
            flags_ok;

        if (ok) passed++;
        else    failed++;

        if (!ok || ARM_TEST_PRINT_PASSES) {

            printf(
                "[%s][MISALIGNED WORD] #%02zu - %s\n"
                "    opcode: 0x%08X\n"
                "    R0 esperado: 0x%08X | recebido: 0x%08X\n"
                "    R1 esperado: 0x%08X | recebido: 0x%08X\n"
                "    MEM esperado: 0x%08X | recebido: 0x%08X\n"
                "    bytes LE: esp=%02X %02X %02X %02X | rec=%08X %08X %08X %08X\n"
                "    flags in:  N=%d Z=%d C=%d V=%d\n"
                "    flags out: N=%d Z=%d C=%d V=%d\n",

                ok ? "PASS" : "FAIL",
                i,
                test->name,
                test->opcode,

                test->expected_r0,
                got_r0,

                test->expected_r1,
                got_r1,

                test->memory_expected,
                got_memory,
                (test->memory_expected) & 0xFFu,
                (test->memory_expected >> 8u) & 0xFFu,
                (test->memory_expected >> 16u) & 0xFFu,
                (test->memory_expected >> 24u) & 0xFFu,
                got_bytes[0], got_bytes[1], got_bytes[2], got_bytes[3],

                input_N, input_Z, input_C, input_V,
                got_N, got_Z, got_C, got_V
            );

            if (!ok) {
                printf("    [ENTER] depois de conferir o FAIL...\n\n");
                arm_test_pause_after_failure();
            }
        }
    }

    printf("-------------------------------------------------------------\n");
    printf(
        "MISALIGNED WORD: %d PASS | %d FAIL | %zu TOTAL\n",
        passed,
        failed,
        UNALIGNED_WORD_TEST_COUNT
    );
    printf("=============================================================\n");
}



// ============================================================
// SWP / SWPB TEST ECOSYSTEM
// ============================================================
// EWRAM, little-endian. Rn must differ from Rd and Rm (ARM7TDMI).
// Rd == Rm is allowed. PC and unpredictable encodings are excluded.
#define SWAP_ANCHOR 0x02010000u
#define SWAP_OLD    0xAABBCCDDu
#define SWAP_SRC    0x123456FEu
#define SWAP_OPCODE(cond, b, rn, rd, rm) \
    (((word_type)(cond) << 28) | 0x01000090u | ((word_type)(b) << 22) | \
     ((word_type)(rn) << 16) | ((word_type)(rd) << 12) | (word_type)(rm))

typedef struct {
    const char *name;
    word_type opcode;
    unsigned lane;
    unsigned rd;
    word_type expected_rd;
    word_type expected_memory;
} swap_test_t;

static const swap_test_t swap_tests[] = {
    {"SWP aligned",      SWAP_OPCODE(14,0,1,0,2), 0,0,0xAABBCCDDu,SWAP_SRC},
    {"SWP unaligned +1", SWAP_OPCODE(14,0,1,0,2), 1,0,0xDDAABBCCu,SWAP_SRC},
    {"SWP unaligned +2", SWAP_OPCODE(14,0,1,0,2), 2,0,0xCCDDAABBu,SWAP_SRC},
    {"SWP unaligned +3", SWAP_OPCODE(14,0,1,0,2), 3,0,0xBBCCDDAAu,SWAP_SRC},
    {"SWP Rd == Rm",     SWAP_OPCODE(14,0,1,2,2), 0,2,0xAABBCCDDu,SWAP_SRC},
    {"SWP EQ false",     SWAP_OPCODE(0,0,1,0,2),  0,0,0xDEADBEEFu,SWAP_OLD},
    {"SWP NE true",      SWAP_OPCODE(1,0,1,0,2),  0,0,0xAABBCCDDu,SWAP_SRC},
    {"SWPB lane 0",      SWAP_OPCODE(14,1,1,0,2), 0,0,0xDDu,0xAABBCCFEu},
    {"SWPB lane 1",      SWAP_OPCODE(14,1,1,0,2), 1,0,0xCCu,0xAABBFEDDu},
    {"SWPB lane 2",      SWAP_OPCODE(14,1,1,0,2), 2,0,0xBBu,0xAAFECCDDu},
    {"SWPB lane 3",      SWAP_OPCODE(14,1,1,0,2), 3,0,0xAAu,0xFEBBCCDDu},
    {"SWPB Rd == Rm",    SWAP_OPCODE(14,1,1,2,2), 2,2,0xBBu,0xAAFECCDDu},
    {"SWPB EQ false",    SWAP_OPCODE(0,1,1,0,2),  2,0,0xDEADBEEFu,SWAP_OLD},
    {"SWPB NE true",     SWAP_OPCODE(1,1,1,0,2),  1,0,0xCCu,0xAABBFEDDu},
};
#define SWAP_TEST_COUNT (sizeof(swap_tests) / sizeof(swap_tests[0]))

void run_swap_tests(void) {
    int passed[2] = {0,0}, failed[2] = {0,0};
    printf("\n=============================================================\n");
    printf("                      SWAP TESTS\n");
    printf("=============================================================\n");
    for (size_t i = 0; i < SWAP_TEST_COUNT; i++) {
        const swap_test_t *test = &swap_tests[i];
        unsigned b = (test->opcode >> 22) & 1u;
        arm_test_reset_state();
        arm_test_set_flags(true, false, true, false);
        write_to_register(0, 0xDEADBEEFu);
        write_to_register(1, SWAP_ANCHOR + test->lane);
        write_to_register(2, SWAP_SRC);
        word_type expected_regs[16];
        for (unsigned r = 0; r < 16; r++)
            expected_regs[r] = read_register(r);
        expected_regs[test->rd] = test->expected_rd;
        word_type before[2] = {0x13579BDFu, 0x2468ACE0u};
        write_to_memory_via_databus(SWAP_ANCHOR - 4, before[0], MEM_TEST_WORD);
        write_to_memory_via_databus(SWAP_ANCHOR, SWAP_OLD, MEM_TEST_WORD);
        write_to_memory_via_databus(SWAP_ANCHOR + 4, before[1], MEM_TEST_WORD);
        // Do not seed overlapping byte addresses: validate both aligned word
        // and individual little-endian bytes on SWAP_ANCHOR.
        word_type setup_bytes[4] = {0};
        bool setup_bytes_ok = mem_test_word_bytes_match(SWAP_ANCHOR, SWAP_OLD, setup_bytes);
        bool setup_ok = read_from_memory_via_databus(SWAP_ANCHOR, MEM_TEST_WORD) == SWAP_OLD &&
            read_from_memory_via_databus(SWAP_ANCHOR - 4, MEM_TEST_WORD) == before[0] &&
            read_from_memory_via_databus(SWAP_ANCHOR + 4, MEM_TEST_WORD) == before[1] &&
            setup_bytes_ok;
        if (!setup_ok) {
            failed[b]++;
            printf("[FAIL][SWAP HARNESS] #%02zu - %s: memory setup (W=0x%08X bytes=%08X %08X %08X %08X)\n",
                   i, test->name,
                   read_from_memory_via_databus(SWAP_ANCHOR, MEM_TEST_WORD),
                   setup_bytes[0], setup_bytes[1], setup_bytes[2], setup_bytes[3]);
            arm_test_pause_after_failure();
            continue;
        }
        instruction_processing(test->opcode);
        bool regs_ok = true;
        for (unsigned r = 0; r < 16; r++) {
            word_type got = read_register(r);
            if (got != expected_regs[r]) {
                regs_ok = false;
                printf("    R%u esperado: 0x%08X | recebido: 0x%08X\n", r, expected_regs[r], got);
            }
        }
        word_type got_mem = read_from_memory_via_databus(SWAP_ANCHOR, MEM_TEST_WORD);
        word_type got_bytes[4] = {0};
        bool mem_bytes_ok = mem_test_word_bytes_match(SWAP_ANCHOR, test->expected_memory, got_bytes);
        bool guards_ok = read_from_memory_via_databus(SWAP_ANCHOR - 4, MEM_TEST_WORD) == before[0] &&
            read_from_memory_via_databus(SWAP_ANCHOR + 4, MEM_TEST_WORD) == before[1];
        bool flags_ok = is_flag_N_on() && !is_flag_Z_on() && is_flag_C_on() && !is_flag_V_on();
        bool ok = regs_ok && (got_mem == test->expected_memory) && mem_bytes_ok && guards_ok && flags_ok;
        if (ok) passed[b]++; else failed[b]++;
        if (!ok || ARM_TEST_PRINT_PASSES) {
            printf("[%s][SWAP] #%02zu - %s\n"
                   "    opcode: 0x%08X | address: 0x%08X\n"
                   "    MEM esperado: 0x%08X | recebido: 0x%08X\n"
                   "    bytes LE: esp=%02X %02X %02X %02X | rec=%08X %08X %08X %08X\n"
                   "    flags: %s | guards: %s\n",
                   ok ? "PASS" : "FAIL", i, test->name, test->opcode,
                   SWAP_ANCHOR + test->lane, test->expected_memory, got_mem,
                   (test->expected_memory) & 0xFFu,
                   (test->expected_memory >> 8u) & 0xFFu,
                   (test->expected_memory >> 16u) & 0xFFu,
                   (test->expected_memory >> 24u) & 0xFFu,
                   got_bytes[0], got_bytes[1], got_bytes[2], got_bytes[3],
                   flags_ok ? "OK" : "FAIL", guards_ok ? "OK" : "FAIL");
            if (!ok) arm_test_pause_after_failure();
        }
    }
    printf("-------------------------------------------------------------\n");
    printf("SWP:  %d PASS | %d FAIL | %d TOTAL\n", passed[0], failed[0], passed[0]+failed[0]);
    printf("SWPB: %d PASS | %d FAIL | %d TOTAL\n", passed[1], failed[1], passed[1]+failed[1]);
    printf("SWAP: %d PASS | %d FAIL | %zu TOTAL\n", passed[0]+passed[1], failed[0]+failed[1], SWAP_TEST_COUNT);
    printf("=============================================================\n");
}

// ============================================================
// CPU BASE / BANKED REGISTERS TESTS
// ============================================================
// Os testes de banking selecionam o modo diretamente no fixture para
// separar bugs de read/write_register() dos bugs da troca de modo.
// A troca real e testada separadamente pela API existente.
// Nao emula uma entrada/retorno de excecao nem efeitos de pipeline.

typedef struct {
    byte_type id;
    word_type cpsr_bits;
    const char *name;
} cpu_test_mode_t;

static const cpu_test_mode_t cpu_test_modes[] = {
#ifdef USER
    {CPU_TEST_MODE_SYS, 0x10u, "USER"},
#else
    {CPU_TEST_MODE_SYS, 0x1Fu, "SYS"},
#endif
    {CPU_TEST_MODE_FIQ, 0x11u, "FIQ"},
    {CPU_TEST_MODE_SVC, 0x13u, "SVC"},
    {CPU_TEST_MODE_ABT, 0x17u, "ABT"},
    {CPU_TEST_MODE_IRQ, 0x12u, "IRQ"},
    {CPU_TEST_MODE_UND, 0x1Bu, "UND"},
#if defined(USER) && defined(SYSTEM)
    {CPU_TEST_MODE_SYS, 0x1Fu, "SYS"},
#endif
};
#define CPU_TEST_MODE_COUNT (sizeof(cpu_test_modes) / sizeof(cpu_test_modes[0]))
#define CPU_TEST_ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))

static void cpu_test_select_mode(size_t mode) {
    // Exclusivo do harness; nao testa nem implementa a API de troca.
    cpu.CPSR = (cpu.CPSR & ~0x1Fu) | cpu_test_modes[mode].cpsr_bits;
}

static word_type *cpu_test_spsr(byte_type mode) {
    switch (mode) {
        case CPU_TEST_MODE_FIQ: return &cpu.fiq_registers.SPSR;
        case CPU_TEST_MODE_SVC: return &cpu.svc_registers.SPSR;
        case CPU_TEST_MODE_ABT: return &cpu.abt_registers.SPSR;
        case CPU_TEST_MODE_IRQ: return &cpu.irq_registers.SPSR;
        case CPU_TEST_MODE_UND: return &cpu.und_registers.SPSR;
        default:                return NULL;
    }
}

static bool cpu_test_user_bank(byte_type mode) {
    return mode == CPU_TEST_MODE_SYS;
}

static bool cpu_test_eq(const char *what, word_type expected, word_type got) {
    if (expected == got) return true;
    printf("    %s | esperado: 0x%08X | recebido: 0x%08X\n", what, expected, got);
    return false;
}

static bool cpu_test_reg(size_t mode, unsigned reg, word_type expected) {
    char label[64];
    snprintf(label, sizeof(label), "%s R%u", cpu_test_modes[mode].name, reg);
    return cpu_test_eq(label, expected, read_register((byte_type)reg));
}

static void cpu_test_finish(arm_test_result_t *result, const char *name, bool ok) {
    unsigned index = (unsigned)(result->passed + result->failed);
    if (ok) result->passed++;
    else result->failed++;
    if (!ok || ARM_TEST_PRINT_PASSES)
        printf("[%s][CPU BASE] #%02u - %s\n\n", ok ? "PASS" : "FAIL", index, name);
    if (!ok) arm_test_pause_after_failure();
}

static void cpu_test_seed_spsrs(void) {
    for (size_t i = 0; i < CPU_TEST_MODE_COUNT; i++) {
        word_type *spsr = cpu_test_spsr(cpu_test_modes[i].id);
        if (spsr) *spsr = 0x00000010u | ((word_type)(i + 1u) << 28);
    }
}

static bool cpu_test_check_spsrs(void) {
    bool ok = true;
    for (size_t i = 0; i < CPU_TEST_MODE_COUNT; i++) {
        word_type *spsr = cpu_test_spsr(cpu_test_modes[i].id);
        if (spsr) {
            char label[32];
            snprintf(label, sizeof(label), "SPSR_%s", cpu_test_modes[i].name);
            ok &= cpu_test_eq(label, 0x00000010u | ((word_type)(i + 1u) << 28), *spsr);
        }
    }
    return ok;
}

static word_type cpu_test_bank_value(size_t mode, unsigned reg) {
    // USER e SYSTEM possuem o mesmo banco de SP/LR.
    if (cpu_test_user_bank(cpu_test_modes[mode].id)) mode = 0;
    return 0xA0000000u | ((word_type)(mode + 1u) << 16) | (word_type)reg;
}

void run_cpu_base_tests(void) {
    CPU_Agregator saved = cpu;
    arm_test_result_t result = {0, 0};
    char name[100];
    bool ok;

    printf("\n=============================================================\n");
    printf("               CPU BASE / BANKED REGISTERS TESTS\n");
    printf("=============================================================\n");

    // Capacidades minimas exigidas pelo layout atual (nao testa padding).
    // Sao verificacoes separadas: um array curto nao pode passar por acaso
    // apenas porque o endereco fora dele cai em outro membro da struct.
#define CPU_TEST_CAPACITY(member, required, label) do { \
    const size_t count = CPU_TEST_ARRAY_COUNT(cpu.member); \
    ok = count >= (required); \
    if (!ok) printf("    %s: minimo %u elementos | possui %zu\n", \
                    label, (unsigned)(required), count); \
    cpu_test_finish(&result, label, ok); \
} while (0)
    CPU_TEST_CAPACITY(reg_0_to_14_user, 15, "Capacidade banco USER/SYS R0-R14");
    CPU_TEST_CAPACITY(fiq_registers.reg_8_to_14, 7, "Capacidade banco FIQ R8-R14");
    CPU_TEST_CAPACITY(svc_registers.reg_13_14, 2, "Capacidade banco SVC SP/LR");
    CPU_TEST_CAPACITY(abt_registers.reg_13_14, 2, "Capacidade banco ABT SP/LR");
    CPU_TEST_CAPACITY(irq_registers.reg_13_14, 2, "Capacidade banco IRQ SP/LR");
    CPU_TEST_CAPACITY(und_registers.reg_13_14, 2, "Capacidade banco UND SP/LR");
#undef CPU_TEST_CAPACITY

    // R0-R7: escrever a partir de cada modo, ler em todos os outros.
    for (size_t writer = 0; writer < CPU_TEST_MODE_COUNT; writer++) {
        arm_test_reset_state();
        cpu_test_select_mode(writer);
        for (unsigned r = 0; r < 8; r++)
            write_to_register(r, cpu_test_bank_value(writer, r));
        ok = true;
        for (size_t reader = 0; reader < CPU_TEST_MODE_COUNT; reader++) {
            cpu_test_select_mode(reader);
            for (unsigned r = 0; r < 8; r++)
                ok &= cpu_test_reg(reader, r, cpu_test_bank_value(writer, r));
        }
        snprintf(name, sizeof(name), "R0-R7 compartilhados: escrita em %s", cpu_test_modes[writer].name);
        cpu_test_finish(&result, name, ok);
    }

    // R8-R12: todos os modos nao-FIQ compartilham a mesma storage.
    // A leitura FIQ deve continuar zero, e o banco FIQ nao pode vazar.
    for (size_t writer = 0; writer < CPU_TEST_MODE_COUNT; writer++) {
        if (cpu_test_modes[writer].id == CPU_TEST_MODE_FIQ) continue;
        arm_test_reset_state();
        cpu_test_seed_spsrs();
        cpu_test_select_mode(writer);
        for (unsigned r = 8; r <= 12; r++)
            write_to_register(r, cpu_test_bank_value(writer, r));
        ok = true;
        for (size_t reader = 0; reader < CPU_TEST_MODE_COUNT; reader++) {
            cpu_test_select_mode(reader);
            for (unsigned r = 8; r <= 12; r++)
                ok &= cpu_test_reg(reader, r, cpu_test_modes[reader].id == CPU_TEST_MODE_FIQ ? 0u : cpu_test_bank_value(writer, r));
        }
        ok &= cpu_test_check_spsrs();
        snprintf(name, sizeof(name), "R8-R12 compartilhados sem FIQ: escrita em %s", cpu_test_modes[writer].name);
        cpu_test_finish(&result, name, ok);
    }

    // FIQ: escrever valores diferentes nos dois bancos, alternar modos,
    // e verificar tanto o valor visivel quanto o membro fisico correto.
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    cpu_test_select_mode(0);
    for (unsigned r = 8; r <= 12; r++) write_to_register(r, 0x11110000u + r);
    cpu_test_select_mode(1);
    for (unsigned r = 8; r <= 12; r++) write_to_register(r, 0xF1F10000u + r);
    ok = true;
    for (size_t reader = 0; reader < CPU_TEST_MODE_COUNT; reader++) {
        cpu_test_select_mode(reader);
        for (unsigned r = 8; r <= 12; r++)
            ok &= cpu_test_reg(reader, r, (cpu_test_modes[reader].id == CPU_TEST_MODE_FIQ ? 0xF1F10000u : 0x11110000u) + r);
    }
    for (unsigned r = 8; r <= 12; r++) {
        snprintf(name, sizeof(name), "storage FIQ R%u", r);
        if (r - 8 < CPU_TEST_ARRAY_COUNT(cpu.fiq_registers.reg_8_to_14))
            ok &= cpu_test_eq(name, 0xF1F10000u + r, cpu.fiq_registers.reg_8_to_14[r - 8]);
    }
    ok &= cpu_test_check_spsrs();
    cpu_test_finish(&result, "FIQ R8-R12: isolamento e mapeamento fisico", ok);

    // SP/LR: testar cada banco com sentinelas distintas, ler
    // todos e garantir que nao houve corrupcao de CPSR, PC ou SPSR.
    // Cada caso comeca limpo e altera apenas um banco de SP/LR.
    for (size_t writer = 0; writer < CPU_TEST_MODE_COUNT; writer++) {
        arm_test_reset_state();
        cpu_test_seed_spsrs();
        cpu.curr_PC = 0x02001000u;
        cpu_test_select_mode(writer);
        cpu.CPSR |= 0xA0000000u;
        write_to_register(REG_SP, cpu_test_bank_value(writer, REG_SP));
        write_to_register(REG_LR, cpu_test_bank_value(writer, REG_LR));
        ok = true;
        ok &= cpu_test_eq("CPSR apos escrita SP/LR", 0xA0000000u | cpu_test_modes[writer].cpsr_bits, cpu.CPSR);
        ok &= cpu_test_eq("PC preservado", 0x02001000u, cpu.curr_PC);
        ok &= cpu_test_check_spsrs();
        for (size_t reader = 0; reader < CPU_TEST_MODE_COUNT; reader++) {
            cpu_test_select_mode(reader);
            bool same_bank = reader == writer ||
                (cpu_test_user_bank(cpu_test_modes[reader].id) && cpu_test_user_bank(cpu_test_modes[writer].id));
            ok &= cpu_test_reg(reader, REG_SP, same_bank ? cpu_test_bank_value(writer, REG_SP) : 0u);
            ok &= cpu_test_reg(reader, REG_LR, same_bank ? cpu_test_bank_value(writer, REG_LR) : 0u);
            for (unsigned r = 0; r < 13; r++) ok &= cpu_test_reg(reader, r, 0u);
        }
        snprintf(name, sizeof(name), "SP/LR privados: escrita em %s", cpu_test_modes[writer].name);
        cpu_test_finish(&result, name, ok);
    }

    // PC compartilhado. Este teste verifica apenas a storage/API de R15,
    // nao o valor arquitetural PC+8/PC+12 durante uma instrucao ARM.
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    ok = true;
    for (size_t writer = 0; writer < CPU_TEST_MODE_COUNT; writer++) {
        word_type address = 0x02002000u + (word_type)(writer * 4u);
        cpu_test_select_mode(writer);
        write_to_register(REG_PC, address);
        ok &= cpu_test_eq("curr_PC", address, cpu.curr_PC);
        for (size_t reader = 0; reader < CPU_TEST_MODE_COUNT; reader++) {
            cpu_test_select_mode(reader);
            ok &= cpu_test_reg(reader, REG_PC, address);
        }
    }
    ok &= cpu_test_check_spsrs();
    cpu_test_finish(&result, "R15/PC compartilhado entre todos os modos (sem pipeline)", ok);

    // CPSR unico: as flags alteradas de um modo sao visiveis nos outros.
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    ok = true;
    for (size_t writer = 0; writer < CPU_TEST_MODE_COUNT; writer++) {
        cpu_test_select_mode(writer);
        bool n = (writer & 1u) != 0;
        bool z = (writer & 2u) != 0;
        bool c = (writer & 4u) != 0;
        bool v = !n;
        arm_test_set_flags(n, z, c, v);
        word_type flags = (n ? 0x80000000u : 0u) | (z ? 0x40000000u : 0u) |
                          (c ? 0x20000000u : 0u) | (v ? 0x10000000u : 0u);
        for (size_t reader = 0; reader < CPU_TEST_MODE_COUNT; reader++) {
            cpu_test_select_mode(reader);
            ok &= cpu_test_eq("CPSR", flags | cpu_test_modes[reader].cpsr_bits, cpu.CPSR);
            ok &= cpu_test_eq("NZCV leitura", (flags >> 28),
                 ((word_type)is_flag_N_on() << 3) | ((word_type)is_flag_Z_on() << 2) |
                 ((word_type)is_flag_C_on() << 1) | (word_type)is_flag_V_on());
        }
    }
    ok &= cpu_test_check_spsrs();
    cpu_test_finish(&result, "CPSR/NZCV compartilhado; SPSRs preservados", ok);

    // SPSR: selecionar cada modo de excecao, restaurar o CPSR a partir
    // exclusivamente de seu SPSR. Nao exige retorno de excecao completo.
    for (size_t m = 0; m < CPU_TEST_MODE_COUNT; m++) {
        if (cpu_test_user_bank(cpu_test_modes[m].id)) continue;
        arm_test_reset_state();
        cpu_test_seed_spsrs();
        cpu_test_select_mode(m);
        word_type expected = *cpu_test_spsr(cpu_test_modes[m].id);
        write_SPSR_to_CPSR();
        ok = cpu_test_eq("CPSR restaurado", expected, cpu.CPSR);
        ok &= cpu_test_check_spsrs();
        snprintf(name, sizeof(name), "SPSR_%s -> CPSR; demais SPSRs intactos", cpu_test_modes[m].name);
        cpu_test_finish(&result, name, ok);
    }

    // Integracao com o decoder ARM ja existente: MOV R8,R0 em cada modo.
    // Sem S: CPSR nao deve mudar. Em FIQ, o R8 normal fica intacto.
    for (size_t m = 0; m < CPU_TEST_MODE_COUNT; m++) {
        arm_test_reset_state();
        cpu_test_select_mode(0);
        write_to_register(8, 0x01020304u);
        cpu_test_select_mode(m);
        write_to_register(0, 0x87654321u);
        arm_test_set_flags(true, false, true, false);
        word_type cpsr_before = cpu.CPSR;
        instruction_processing(ARM_DP_REG(DP_OP_MOV, 0, 0, 8, 0));
        ok = cpu_test_reg(m, 8, 0x87654321u);
        ok &= cpu_test_eq("CPSR preservado", cpsr_before, cpu.CPSR);
        cpu_test_select_mode(0);
        ok &= cpu_test_reg(0, 8, cpu_test_modes[m].id == CPU_TEST_MODE_FIQ ? 0x01020304u : 0x87654321u);
        snprintf(name, sizeof(name), "Integracao ARM MOV R8,R0 em %s", cpu_test_modes[m].name);
        cpu_test_finish(&result, name, ok);
    }

    cpu = saved;
    printf("-------------------------------------------------------------\n");
    printf("CPU BASE: %d PASS | %d FAIL | %d TOTAL\n", result.passed, result.failed, result.passed + result.failed);
#ifndef SYSTEM
    printf("[PENDENTE][CPU BASE] SYS: modo ainda nao exposto em glossary.h.\n");
#endif
    printf("=============================================================\n");
}


// ============================================================
//           PSR TESTS (MRS / MSR REGISTER / MSR IMMEDIATE)
// ============================================================

#define PSR_MASK_C   0x1u
#define PSR_MASK_X   0x2u
#define PSR_MASK_S   0x4u
#define PSR_MASK_F   0x8u
#define PSR_MASK_FC  0x9u
#define PSR_MASK_ALL 0xFu

#define ARM_MRS(COND, R, RD) ( \
    (((word_type)(COND) & 0xFu) << 28) | \
    0x010F0000u |                        \
    (((word_type)(R) & 0x1u) << 22) |    \
    (((word_type)(RD) & 0xFu) << 12)     \
)

#define ARM_MSR_REG(COND, R, MASK, RM) ( \
    (((word_type)(COND) & 0xFu) << 28) | \
    0x0120F000u |                        \
    (((word_type)(R) & 0x1u) << 22) |    \
    (((word_type)(MASK) & 0xFu) << 16) | \
    ((word_type)(RM) & 0xFu)             \
)

#define ARM_MSR_IMM(COND, R, MASK, ROT, IMM8) ( \
    (((word_type)(COND) & 0xFu) << 28) |        \
    0x0320F000u |                               \
    (((word_type)(R) & 0x1u) << 22) |           \
    (((word_type)(MASK) & 0xFu) << 16) |        \
    (((word_type)(ROT) & 0xFu) << 8) |          \
    ((word_type)(IMM8) & 0xFFu)                 \
)

static void psr_test_select_mode_id(byte_type mode_id) {
    for (size_t i = 0; i < CPU_TEST_MODE_COUNT; i++) {
        if (cpu_test_modes[i].id == mode_id) {
            cpu_test_select_mode(i);
            return;
        }
    }
}

static bool psr_test_check_other_spsrs(byte_type modified_mode) {
    bool ok = true;
    for (size_t i = 0; i < CPU_TEST_MODE_COUNT; i++) {
        byte_type id = cpu_test_modes[i].id;
        if (id == modified_mode) continue;
        word_type *spsr = cpu_test_spsr(id);
        if (spsr) {
            char label[32];
            snprintf(label, sizeof(label), "SPSR_%s", cpu_test_modes[i].name);
            ok &= cpu_test_eq(label, 0x00000010u | ((word_type)(i + 1u) << 28), *spsr);
        }
    }
    return ok;
}

static void psr_test_finish(arm_test_result_t *result, const char *name, word_type opcode, bool ok) {
    unsigned index = (unsigned)(result->passed + result->failed);
    if (ok) result->passed++;
    else    result->failed++;
    if (!ok || ARM_TEST_PRINT_PASSES)
        printf("[%s][PSR] #%02u - %s (opcode: 0x%08X)\n\n",
               ok ? "PASS" : "FAIL", index, name, opcode);
    if (!ok) arm_test_pause_after_failure();
}

void run_psr_tests(void) {
    CPU_Agregator saved = cpu;
    arm_test_result_t result = {0, 0};
    char name[128];
    word_type op;
    bool ok;

    printf("\n=============================================================\n");
    printf("          PSR TESTS (MRS / MSR REGISTER / MSR IMM)\n");
    printf("=============================================================\n");

    // 1. MRS R0, CPSR em SYS
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SYS);
    cpu.CPSR = 0xA00000DFu;
    write_to_register(0, 0xDEADBEEFu);
    op = ARM_MRS(0xE, 0, 0);
    instruction_processing(op);
    ok = cpu_test_eq("R0", 0xA00000DFu, read_register(0));
    ok &= cpu_test_eq("CPSR", 0xA00000DFu, cpu.CPSR);
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MRS R0, CPSR em SYS", op, ok);

    // 2. MRS R0, SPSR em cada modo de excecao (FIQ, SVC, ABT, IRQ, UND)
    for (size_t m = 0; m < CPU_TEST_MODE_COUNT; m++) {
        byte_type id = cpu_test_modes[m].id;
        if (cpu_test_user_bank(id)) continue;
        arm_test_reset_state();
        cpu_test_seed_spsrs();
        cpu_test_select_mode(m);
        word_type expected_cpsr = 0x80000000u | cpu_test_modes[m].cpsr_bits;
        cpu.CPSR = expected_cpsr;
        word_type expected_spsr = *cpu_test_spsr(id);
        write_to_register(0, 0xDEADBEEFu);
        op = ARM_MRS(0xE, 1, 0);
        instruction_processing(op);
        ok = cpu_test_eq("R0", expected_spsr, read_register(0));
        ok &= cpu_test_eq("CPSR", expected_cpsr, cpu.CPSR);
        ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
        snprintf(name, sizeof(name), "MRS R0, SPSR em %s", cpu_test_modes[m].name);
        psr_test_finish(&result, name, op, ok);
    }

    // 3. MRSEQ R0, CPSR com condicao falsa (Z=0)
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SYS);
    cpu.CPSR = 0x8000001Fu;
    write_to_register(0, 0xDEADBEEFu);
    op = ARM_MRS(0x0, 0, 0);
    instruction_processing(op);
    ok = cpu_test_eq("R0 preservado", 0xDEADBEEFu, read_register(0));
    ok &= cpu_test_eq("CPSR preservado", 0x8000001Fu, cpu.CPSR);
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MRSEQ R0, CPSR condicao falsa nao executa", op, ok);

    // 4. MSR CPSR_f, R1 (flags atualizadas, controle preservado, reservados 27..8 ignorados)
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SYS);
    cpu.CPSR = 0x200000DFu;
    write_to_register(1, 0x9ABCDEF0u);
    op = ARM_MSR_REG(0xE, 0, PSR_MASK_F, 1);
    instruction_processing(op);
    ok = cpu_test_eq("CPSR", 0x900000DFu, cpu.CPSR);
    ok &= cpu_test_eq("R1 preservado", 0x9ABCDEF0u, read_register(1));
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MSR CPSR_f, R1 atualiza flags e ignora bits reservados", op, ok);

    // 5. MSR CPSR_f, R1 zerando todas as flags
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SYS);
    cpu.CPSR = 0xF00000DFu;
    write_to_register(1, 0x0FFFFFFFu);
    op = ARM_MSR_REG(0xE, 0, PSR_MASK_F, 1);
    instruction_processing(op);
    ok = cpu_test_eq("CPSR", 0x000000DFu, cpu.CPSR);
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MSR CPSR_f, R1 zera todas as flags", op, ok);

    // 6. MSR CPSR_c, R1 (mesmo modo SYS, preserva flags e protege bit T 0->0)
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SYS);
    cpu.CPSR = 0xA000001Fu;
    write_to_register(1, 0x500000FFu);
    op = ARM_MSR_REG(0xE, 0, PSR_MASK_C, 1);
    instruction_processing(op);
    ok = cpu_test_eq("CPSR", 0xA00000DFu, cpu.CPSR);
    ok &= cpu_test_eq("get_curr_mode()", CPU_TEST_MODE_SYS, get_curr_mode());
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MSR CPSR_c, R1 preserva flags e protege bit T (0->0)", op, ok);

    // 7. MSR CPSR_c, R1 (preserva bit T 1->1 no CPSR)
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SYS);
    cpu.CPSR = 0x5000003Fu;
    write_to_register(1, 0x000000DFu);
    op = ARM_MSR_REG(0xE, 0, PSR_MASK_C, 1);
    instruction_processing(op);
    ok = cpu_test_eq("CPSR", 0x500000FFu, cpu.CPSR);
    ok &= cpu_test_eq("get_curr_mode()", CPU_TEST_MODE_SYS, get_curr_mode());
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MSR CPSR_c, R1 protege bit T (1->1)", op, ok);

    // 8. MSR CPSR_fc, R1 (flags + controle juntos, ignora reservados 27..8)
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SYS);
    cpu.CPSR = 0xC00000DFu;
    write_to_register(1, 0x5ABCDE1Fu);
    op = ARM_MSR_REG(0xE, 0, PSR_MASK_FC, 1);
    instruction_processing(op);
    ok = cpu_test_eq("CPSR", 0x5000001Fu, cpu.CPSR);
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MSR CPSR_fc, R1 altera flags+controle e ignora reservados", op, ok);

    // 9. MSR CPSR_sx, R1 (somente campos reservados s e x -> nada muda)
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SYS);
    cpu.CPSR = 0xA000009Fu;
    write_to_register(1, 0xFFFFFFFFu);
    op = ARM_MSR_REG(0xE, 0, PSR_MASK_S | PSR_MASK_X, 1);
    instruction_processing(op);
    ok = cpu_test_eq("CPSR", 0xA000009Fu, cpu.CPSR);
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MSR CPSR_sx, R1 campos reservados nao alteram CPSR", op, ok);

    // 10. MSR CPSR_cxsf, R1 (todos os 4 campos, ignora reservados)
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SYS);
    cpu.CPSR = 0x1000001Fu;
    write_to_register(1, 0xE76543DFu);
    op = ARM_MSR_REG(0xE, 0, PSR_MASK_ALL, 1);
    instruction_processing(op);
    ok = cpu_test_eq("CPSR", 0xE00000DFu, cpu.CPSR);
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MSR CPSR_cxsf, R1 altera flags+controle e ignora reservados", op, ok);

    // 11. MSRNE CPSR_fc, R1 com condicao falsa (Z=1)
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SYS);
    cpu.CPSR = 0x4000001Fu;
    write_to_register(1, 0xF00000DFu);
    op = ARM_MSR_REG(0x1, 0, PSR_MASK_FC, 1);
    instruction_processing(op);
    ok = cpu_test_eq("CPSR preservado", 0x4000001Fu, cpu.CPSR);
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MSRNE CPSR_fc, R1 condicao falsa nao executa", op, ok);

    // 12. MSR SPSR_f, R1 em IRQ
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_IRQ);
    cpu.CPSR = 0x80000092u;
    cpu.irq_registers.SPSR = 0x1000003Fu;
    write_to_register(1, 0x60000000u);
    op = ARM_MSR_REG(0xE, 1, PSR_MASK_F, 1);
    instruction_processing(op);
    ok = cpu_test_eq("SPSR_irq", 0x6000003Fu, cpu.irq_registers.SPSR);
    ok &= cpu_test_eq("CPSR preservado", 0x80000092u, cpu.CPSR);
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_IRQ);
    psr_test_finish(&result, "MSR SPSR_f, R1 em IRQ", op, ok);

    // 13. MSR SPSR_c, R1 em SVC ligando bit T (0->1)
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SVC);
    cpu.CPSR = 0x20000013u;
    cpu.svc_registers.SPSR = 0xA000001Fu;
    write_to_register(1, 0xF00000BFu);
    op = ARM_MSR_REG(0xE, 1, PSR_MASK_C, 1);
    instruction_processing(op);
    ok = cpu_test_eq("SPSR_svc", 0xA00000BFu, cpu.svc_registers.SPSR);
    ok &= cpu_test_eq("CPSR preservado", 0x20000013u, cpu.CPSR);
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SVC);
    psr_test_finish(&result, "MSR SPSR_c, R1 em SVC liga bit T (0->1)", op, ok);

    // 14. MSR SPSR_c, R1 em FIQ desligando bit T (1->0) sem mudar modo atual
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_FIQ);
    cpu.CPSR = 0x100000D1u;
    cpu.fiq_registers.SPSR = 0x5000003Fu;
    write_to_register(1, 0x00000092u);
    op = ARM_MSR_REG(0xE, 1, PSR_MASK_C, 1);
    instruction_processing(op);
    ok = cpu_test_eq("SPSR_fiq", 0x50000092u, cpu.fiq_registers.SPSR);
    ok &= cpu_test_eq("CPSR preservado", 0x100000D1u, cpu.CPSR);
    ok &= cpu_test_eq("get_curr_mode()", CPU_TEST_MODE_FIQ, get_curr_mode());
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_FIQ);
    psr_test_finish(&result, "MSR SPSR_c, R1 em FIQ desliga bit T sem mudar modo", op, ok);

    // 15a. MSR SPSR_cxsf, R1 em ABT
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_ABT);
    cpu.CPSR = 0x40000017u;
    cpu.abt_registers.SPSR = 0x00000010u;
    write_to_register(1, 0xB12345FFu);
    op = ARM_MSR_REG(0xE, 1, PSR_MASK_ALL, 1);
    instruction_processing(op);
    ok = cpu_test_eq("SPSR_abt", 0xB00000FFu, cpu.abt_registers.SPSR);
    ok &= cpu_test_eq("CPSR preservado", 0x40000017u, cpu.CPSR);
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_ABT);
    psr_test_finish(&result, "MSR SPSR_cxsf, R1 em ABT", op, ok);

    // 15b. MSR SPSR_cxsf, R1 em UND
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_UND);
    cpu.CPSR = 0x2000001Bu;
    cpu.und_registers.SPSR = 0xF00000FFu;
    write_to_register(1, 0x3555551Fu);
    op = ARM_MSR_REG(0xE, 1, PSR_MASK_ALL, 1);
    instruction_processing(op);
    ok = cpu_test_eq("SPSR_und", 0x3000001Fu, cpu.und_registers.SPSR);
    ok &= cpu_test_eq("CPSR preservado", 0x2000001Bu, cpu.CPSR);
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_UND);
    psr_test_finish(&result, "MSR SPSR_cxsf, R1 em UND", op, ok);

    // 16. MSR CPSR_f, #(0x0A ROR 4) -> 0xA0000000
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SYS);
    cpu.CPSR = 0x500000DFu;
    op = ARM_MSR_IMM(0xE, 0, PSR_MASK_F, 2, 0x0Au);
    instruction_processing(op);
    ok = cpu_test_eq("CPSR", 0xA00000DFu, cpu.CPSR);
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MSR CPSR_f, #(0x0A ROR 4) imediato rotacionado", op, ok);

    // 17. MSR CPSR_f, #(0x60 ROR 8) -> 0x60000000
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SYS);
    cpu.CPSR = 0x9000001Fu;
    op = ARM_MSR_IMM(0xE, 0, PSR_MASK_F, 4, 0x60u);
    instruction_processing(op);
    ok = cpu_test_eq("CPSR", 0x6000001Fu, cpu.CPSR);
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MSR CPSR_f, #(0x60 ROR 8) imediato rotacionado", op, ok);

    // 18. MSR CPSR_c, #0xFF (protege bit T no CPSR)
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SYS);
    cpu.CPSR = 0xA000001Fu;
    op = ARM_MSR_IMM(0xE, 0, PSR_MASK_C, 0, 0xFFu);
    instruction_processing(op);
    ok = cpu_test_eq("CPSR", 0xA00000DFu, cpu.CPSR);
    ok &= cpu_test_eq("get_curr_mode()", CPU_TEST_MODE_SYS, get_curr_mode());
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MSR CPSR_c, #0xFF imediato protege bit T", op, ok);

    // 19. MSR CPSR_fc, #(0x7E ROR 2) -> 0x8000001F
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SYS);
    cpu.CPSR = 0x500000DFu;
    op = ARM_MSR_IMM(0xE, 0, PSR_MASK_FC, 1, 0x7Eu);
    instruction_processing(op);
    ok = cpu_test_eq("CPSR", 0x8000001Fu, cpu.CPSR);
    ok &= cpu_test_eq("get_curr_mode()", CPU_TEST_MODE_SYS, get_curr_mode());
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MSR CPSR_fc, #(0x7E ROR 2) altera flags e controle", op, ok);

    // 20. MSR SPSR_c, #0xBF em IRQ (imediato liga bit T no SPSR_irq)
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_IRQ);
    cpu.CPSR = 0x30000012u;
    cpu.irq_registers.SPSR = 0xC000001Fu;
    op = ARM_MSR_IMM(0xE, 1, PSR_MASK_C, 0, 0xBFu);
    instruction_processing(op);
    ok = cpu_test_eq("SPSR_irq", 0xC00000BFu, cpu.irq_registers.SPSR);
    ok &= cpu_test_eq("CPSR preservado", 0x30000012u, cpu.CPSR);
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_IRQ);
    psr_test_finish(&result, "MSR SPSR_c, #0xBF em IRQ liga bit T no SPSR", op, ok);

    // 21. MSR SPSR_f, #(0x05 ROR 4) em SVC
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SVC);
    cpu.CPSR = 0xA0000013u;
    cpu.svc_registers.SPSR = 0x800000FFu;
    op = ARM_MSR_IMM(0xE, 1, PSR_MASK_F, 2, 0x05u);
    instruction_processing(op);
    ok = cpu_test_eq("SPSR_svc", 0x500000FFu, cpu.svc_registers.SPSR);
    ok &= cpu_test_eq("CPSR preservado", 0xA0000013u, cpu.CPSR);
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SVC);
    psr_test_finish(&result, "MSR SPSR_f, #(0x05 ROR 4) em SVC", op, ok);

    // 22. MSREQ CPSR_f, #(0x0F ROR 4) com condicao falsa (Z=0)
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SYS);
    cpu.CPSR = 0x8000001Fu;
    op = ARM_MSR_IMM(0x0, 0, PSR_MASK_F, 2, 0x0Fu);
    instruction_processing(op);
    ok = cpu_test_eq("CPSR preservado", 0x8000001Fu, cpu.CPSR);
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MSREQ CPSR_f, #imm condicao falsa nao executa", op, ok);

    // 23. MSR CPSR_c, #0xD2 (troca SYS -> IRQ via Immediate + banking de SP)
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SYS);
    cpu.CPSR = 0xA000001Fu;
    cpu.reg_0_to_14_user[REG_SP] = 0x03007F00u;
    cpu.irq_registers.reg_13_14[0] = 0x03007FA0u;
    op = ARM_MSR_IMM(0xE, 0, PSR_MASK_C, 0, 0xD2u);
    instruction_processing(op);
    ok = cpu_test_eq("CPSR", 0xA00000D2u, cpu.CPSR);
    ok &= cpu_test_eq("get_curr_mode()", CPU_TEST_MODE_IRQ, get_curr_mode());
    ok &= cpu_test_eq("SP_irq ativo", 0x03007FA0u, read_register(REG_SP));
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MSR CPSR_c, #0xD2 troca SYS -> IRQ e chaveia SP", op, ok);

    // 24. MSR CPSR_c, R1 (troca IRQ -> SVC via Register + banking de SP)
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_IRQ);
    cpu.CPSR = 0x500000D2u;
    cpu.svc_registers.reg_13_14[0] = 0x03007FE0u;
    write_to_register(1, 0x00000013u);
    op = ARM_MSR_REG(0xE, 0, PSR_MASK_C, 1);
    instruction_processing(op);
    ok = cpu_test_eq("CPSR", 0x50000013u, cpu.CPSR);
    ok &= cpu_test_eq("get_curr_mode()", CPU_TEST_MODE_SVC, get_curr_mode());
    ok &= cpu_test_eq("SP_svc ativo", 0x03007FE0u, read_register(REG_SP));
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MSR CPSR_c, R1 troca IRQ -> SVC e chaveia SP", op, ok);

    // 25. MSR CPSR_c, #0x1F (troca FIQ -> SYS via Immediate + banking de R8)
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_FIQ);
    cpu.CPSR = 0x300000D1u;
    cpu.reg_0_to_14_user[8] = 0x11223344u;
    cpu.fiq_registers.reg_8_to_14[0] = 0xF1F1F1F1u;
    op = ARM_MSR_IMM(0xE, 0, PSR_MASK_C, 0, 0x1Fu);
    instruction_processing(op);
    ok = cpu_test_eq("CPSR", 0x3000001Fu, cpu.CPSR);
    ok &= cpu_test_eq("get_curr_mode()", CPU_TEST_MODE_SYS, get_curr_mode());
    ok &= cpu_test_eq("R8 normal ativo", 0x11223344u, read_register(8));
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "MSR CPSR_c, #0x1F troca FIQ -> SYS e chaveia R8", op, ok);

    // 26. Round-trip MRS -> MSR_imm -> MSR_reg
    arm_test_reset_state();
    cpu_test_seed_spsrs();
    psr_test_select_mode_id(CPU_TEST_MODE_SYS);
    cpu.CPSR = 0x9000009Fu;
    write_to_register(0, 0xDEADBEEFu);
    word_type op_mrs = ARM_MRS(0xE, 0, 0);
    instruction_processing(op_mrs);
    ok = cpu_test_eq("MRS R0", 0x9000009Fu, read_register(0));
    word_type op_imm = ARM_MSR_IMM(0xE, 0, PSR_MASK_F, 2, 0x06u);
    instruction_processing(op_imm);
    ok &= cpu_test_eq("CPSR apos MSR imm", 0x6000009Fu, cpu.CPSR);
    word_type op_reg = ARM_MSR_REG(0xE, 0, PSR_MASK_FC, 0);
    instruction_processing(op_reg);
    ok &= cpu_test_eq("CPSR restaurado", 0x9000009Fu, cpu.CPSR);
    ok &= psr_test_check_other_spsrs(CPU_TEST_MODE_SYS);
    psr_test_finish(&result, "Round-trip MRS R0, CPSR -> MSR imm -> MSR reg", op_reg, ok);

    cpu = saved;
    printf("-------------------------------------------------------------\n");
    printf("PSR: %d PASS | %d FAIL | %d TOTAL\n", result.passed, result.failed, result.passed + result.failed);
    printf("=============================================================\n");
}

// ============================================================
// MASTER - ADICIONA AS PROXIMAS FAMILIAS AQUI
// ============================================================

void run_arm_current_test_suite(void) {
    run_data_processing_tests();
    run_multiply_tests();

    // Memoria e Load/store implementado ate aqui:
    run_memory_bus_tests();
    run_single_transfer_tests();
    run_halfword_signed_transfer_tests();
    run_unaligned_word_transfer_tests();
    run_swap_tests();
    run_cpu_base_tests();
    run_psr_tests();

    // futuro:
    // run_bx_tests();

    // run_block_transfer_tests();
    // run_branch_tests();
    // run_swi_tests();
}


// ============================================================
// DEMO TEMPORARIO
// ============================================================
