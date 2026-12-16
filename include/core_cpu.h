#ifndef C_GBOYADVANCED_CPU_H
#define C_GBOYADVANCED_CPU_H
#include <stdbool.h>
#include "glossary.h"

/*

// CPU MODES

#define USER 0
#define FIQ 1
#define SUPERVISOR 2
#define ABORT 3
#define IRQ 4
#define UNDEFINED 5

// REGISTERS DEFINITIONS

#define REG_SP 13
#define REG_LR 14
#define REG_PC 15
#define REG_CPSR 16
#define REG_SPSR 17


//
--------------------------------------------------------------
System/User FIQ       Supervisor Abort     IRQ       Undefined
--------------------------------------------------------------
  R0          R0        R0         R0        R0        R0
  R1          R1        R1         R1        R1        R1
  R2          R2        R2         R2        R2        R2
  R3          R3        R3         R3        R3        R3
  R4          R4        R4         R4        R4        R4
  R5          R5        R5         R5        R5        R5
  R6          R6        R6         R6        R6        R6
  R7          R7        R7         R7        R7        R7
--------------------------------------------------------------
  R8          R8_fiq    R8         R8        R8        R8
  R9          R9_fiq    R9         R9        R9        R9
  R10         R10_fiq   R10        R10       R10       R10
  R11         R11_fiq   R11        R11       R11       R11
  R12         R12_fiq   R12        R12       R12       R12
  R13 (SP)    R13_fiq   R13_svc    R13_abt   R13_irq   R13_und
  R14 (LR)    R14_fiq   R14_svc    R14_abt   R14_irq   R14_und
  R15 (PC)    R15       R15        R15       R15       R15
--------------------------------------------------------------
  CPSR        CPSR      CPSR       CPSR      CPSR      CPSR
  --          SPSR_fiq  SPSR_svc   SPSR_abt  SPSR_irq  SPSR_und

*/

typedef struct FIQ_registers{
    word_type reg_8_to_14[7];
    word_type SPSR;
}FIQ_registers;

typedef struct SVC_registers{
    word_type reg_13_14[2];
    word_type SPSR;
}SVC_registers;

typedef struct ABT_registers{
    word_type reg_13_14[2];
    word_type SPSR;
}ABT_registers;

typedef struct IRQ_registers{
    word_type reg_13_14[2];
    word_type SPSR;
}IRQ_registers;

typedef struct UND_registers{
    word_type reg_13_14[2];
    word_type SPSR;
}UND_registers;

typedef struct CPU_Agregator{
    FIQ_registers fiq_registers;
    SVC_registers svc_registers;
    ABT_registers abt_registers;
    IRQ_registers irq_registers;
    UND_registers und_registers;
    word_type reg_0_to_14_user[15];
    word_type CPSR;
    word_type curr_PC;
    byte_type curr_mode; // 0- user | 1-FIQ | 2- supervisor | 3- abort | 4- IRQ | 5- undefined
    bool is_in_thumb_mode;
}CPU_Agregator;

typedef struct CPU_bus {
    bool thumb_mode; //inicia falso
    byte_type curr_mode; // 0- user | 1-FIQ | 2- supervisor | 3- abort | 4- IRQ | 5- undefined
    word_type CPSR;
    word_type curr_PC;
    word_type registradores[6][18];
    word_type SPSR[6];
}CPU_bus;

void startup_sequence_cpu();
void write_to_register(uint8_t nbr_reg, word_type variable);
void write_to_register_thumb(uint8_t nbr_reg, half_word_type variable);
byte_type get_current_condition();
void set_current_condition(byte_type cond);
word_type read_register(uint8_t nbr_reg);
half_word_type read_register_thumb(uint8_t nbr_reg);

//  on -> true | off -> false
void flip_flag_N(bool on_or_off);
void flip_flag_Z(bool on_or_off);
void flip_flag_C(bool on_or_off);
void flip_flag_V(bool on_or_off);

void write_SPSR_to_CPSR();
byte_type get_curr_mode();
word_type get_curr_SPSR();
word_type get_CPSR();
void write_to_CPSR(word_type new_CPSR);
void write_to_SPSR(word_type new_SPSR);

bool is_flag_N_on();
bool is_flag_Z_on();
bool is_flag_C_on();
bool is_flag_V_on();

//CPU_bus cpu;
#endif //C_GBOYADVANCED_CPU_H
