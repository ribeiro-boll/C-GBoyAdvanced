#include "include/core_cpu.h"

//CPU_bus cpu;
CPU_Agregator cpu;
void startup_sequence_cpu() {
    cpu.curr_mode=0;
    cpu.CPSR = 0;
//    cpu.curr_func_conditon = 0;
    cpu.curr_PC = 0;
    cpu.is_in_thumb_mode = false;

    cpu.abt_registers.SPSR = 0;

    cpu.svc_registers.SPSR = 0;

    cpu.abt_registers.SPSR = 0;

    cpu.und_registers.SPSR = 0;

    cpu.irq_registers.SPSR = 0;

    cpu.fiq_registers.SPSR= 0;
}
void set_current_condition(byte_type cond) {
    //cpu.curr_func_conditon = cond;
}
byte_type get_current_condition() {
    //return cpu.curr_func_conditon;
}
/*
*--------------------------------------------------------------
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

0- user | 1-FIQ | 2- supervisor | 3- abort | 4- IRQ | 5- undefined

*/
void write_to_register(byte_type nbr_reg, word_type variable) {
    switch (cpu.curr_mode) {
        case 0:
            if (nbr_reg == 15)
                cpu.curr_PC = variable;
            else
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            break;
        case 1:
            if (nbr_reg<8)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.fiq_registers.reg_8_to_14[nbr_reg-8] = variable;
            else
                cpu.curr_PC = variable;
            break;
        case 2:
            if (nbr_reg<13)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.svc_registers.reg_13_14[nbr_reg-13] = variable;
            else
                cpu.curr_PC = variable;
            break;
        case 3:
            if (nbr_reg<13)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.abt_registers.reg_13_14[nbr_reg-13] = variable;
            else
                cpu.curr_PC = variable;
            break;
        case 4:
            if (nbr_reg<13)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.irq_registers.reg_13_14[nbr_reg-13] = variable;
            else
                cpu.curr_PC = variable;
            break;
        case 5:
            if (nbr_reg<13)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.und_registers.reg_13_14[nbr_reg-13] = variable;
            else
                cpu.curr_PC = variable;
            break;
    }
}
word_type read_register(byte_type nbr_reg) {
    switch (cpu.curr_mode) {
        case 0:
            if (nbr_reg == 15)
                return (cpu.curr_PC);
            return cpu.reg_0_to_14_user[nbr_reg];
        case 1:
            if (nbr_reg<8)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.fiq_registers.reg_8_to_14[nbr_reg-8];
            return (cpu.curr_PC);
        case 2:
            if (nbr_reg<13)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.svc_registers.reg_13_14[nbr_reg-13];
            return (cpu.curr_PC);
        case 3:
            if (nbr_reg<13)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.abt_registers.reg_13_14[nbr_reg-13];
            return (cpu.curr_PC);
        case 4:
            if (nbr_reg<13)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.irq_registers.reg_13_14[nbr_reg-13];
            return (cpu.curr_PC);
        case 5:
            if (nbr_reg<13)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.und_registers.reg_13_14[nbr_reg-13];
            return (cpu.curr_PC);
    }
}
// TODO: Antes do THUMB, ajustar write_to_register_thumb e read_register_thumb para 32 bits (word_type) — em THUMB apenas os opcodes tem 16 bits, os registradores continuam sendo 32 bits.
void write_to_register_thumb(byte_type nbr_reg, half_word_type variable) {
    switch (cpu.curr_mode) {
        case 0:
            if (nbr_reg == 15)
                cpu.curr_PC = variable;
            else
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            break;
        case 1:
            if (nbr_reg<8)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.fiq_registers.reg_8_to_14[nbr_reg-8] = variable;
            else
                cpu.curr_PC = variable;
            break;
        case 2:
            if (nbr_reg<13)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.svc_registers.reg_13_14[nbr_reg-13] = variable;
            else
                cpu.curr_PC = variable;
            break;
        case 3:
            if (nbr_reg<13)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.abt_registers.reg_13_14[nbr_reg-13] = variable;
            else
                cpu.curr_PC = variable;
            break;
        case 4:
            if (nbr_reg<13)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.irq_registers.reg_13_14[nbr_reg-13] = variable;
            else
                cpu.curr_PC = variable;
            break;
        case 5:
            if (nbr_reg<13)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.und_registers.reg_13_14[nbr_reg-13] = variable;
            else
                cpu.curr_PC = variable;
            break;
    }
}
half_word_type read_register_thumb(byte_type nbr_reg) {
    switch (cpu.curr_mode) {
        case 0:
            if (nbr_reg == 15)
                return ((half_word_type)(cpu.curr_PC));
            return cpu.reg_0_to_14_user[nbr_reg];
        case 1:
            if (nbr_reg<8)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.fiq_registers.reg_8_to_14[nbr_reg-8];
            return ((half_word_type)(cpu.curr_PC));
        case 2:
            if (nbr_reg<13)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.svc_registers.reg_13_14[nbr_reg-13];
            return ((half_word_type)(cpu.curr_PC));
        case 3:
            if (nbr_reg<13)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.abt_registers.reg_13_14[nbr_reg-13];
            return ((half_word_type)(cpu.curr_PC));
        case 4:
            if (nbr_reg<13)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.irq_registers.reg_13_14[nbr_reg-13];
            return ((half_word_type)(cpu.curr_PC));
        case 5:
            if (nbr_reg<13)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.und_registers.reg_13_14[nbr_reg-13];
            return ((half_word_type)(cpu.curr_PC));
    }
}

// TODO: Usar new_selected_mode para atualizar cpu.curr_mode e os bits M[4:0] do CPSR, sem misturar troca normal de modo com copia/restauracao de SPSR.
void transfer_registers_on_mode_change(byte_type new_selected_mode) {
    if (cpu.curr_mode != SYSTEM

    ) {
        switch (cpu.curr_mode) {
            case 1:
                cpu.CPSR = cpu.fiq_registers.SPSR;
                break;
            case 2:
                cpu.CPSR = cpu.svc_registers.SPSR;
                break;
            case 3:
                cpu.CPSR = cpu.abt_registers.SPSR;
                break;
            case 4:
                cpu.CPSR = cpu.irq_registers.SPSR;
                break;
            case 5:
                cpu.CPSR = cpu.und_registers.SPSR;
                break;
        }
    }
    else {
        switch (cpu.curr_mode) {
            case 1:
                cpu.fiq_registers.SPSR = cpu.CPSR;
                break;
            case 2:
                cpu.svc_registers.SPSR = cpu.CPSR;;
                break;
            case 3:
                cpu.abt_registers.SPSR = cpu.CPSR;;
                break;
            case 4:
                cpu.irq_registers.SPSR = cpu.CPSR;;
                break;
            case 5:
                cpu.und_registers.SPSR = cpu.CPSR;;
                break;
        }
    }
}

void flip_flag_N(bool on_or_off) {
    //0x      ff       ff        ff       ff
    //0b   10000000  00000000  00000000  00000000
    word_type temp = cpu.CPSR;
    cpu.CPSR = (on_or_off)? temp | 0b10000000000000000000000000000000 : temp & 0b01111111111111111111111111111111;
}
void flip_flag_Z(bool on_or_off) {
    word_type temp = cpu.CPSR;
    cpu.CPSR = (on_or_off)? temp | 0b01000000000000000000000000000000 : temp & 0b10111111111111111111111111111111;
}
void flip_flag_C(bool on_or_off) {
    word_type temp = cpu.CPSR;
    cpu.CPSR = (on_or_off)? temp | 0b00100000000000000000000000000000 : temp & 0b11011111111111111111111111111111;
}
void flip_flag_V(bool on_or_off) {
    word_type temp = cpu.CPSR;
    cpu.CPSR = (on_or_off)? temp | 0b00010000000000000000000000000000 : temp & 0b11101111111111111111111111111111;
}

bool is_flag_N_on() {
    return (cpu.CPSR & 0b10000000000000000000000000000000)? true : false;
}
bool is_flag_Z_on() {
    return (cpu.CPSR & 0b01000000000000000000000000000000)? true : false;
}
bool is_flag_C_on() {
    return (cpu.CPSR & 0b00100000000000000000000000000000)? true : false;
}
bool is_flag_V_on() {
    return (cpu.CPSR & 0b00010000000000000000000000000000)? true : false;
}
// 0-user | 1-FIQ | 2-supervisor | 3-abort | 4-IRQ | 5-undefined
void write_SPSR_to_CPSR() {
    switch (cpu.curr_mode) {
        case 1:
            cpu.CPSR = cpu.fiq_registers.SPSR;
            break;
        case 2:
            cpu.CPSR = cpu.svc_registers.SPSR;
            break;
        case 3:
            cpu.CPSR = cpu.abt_registers.SPSR;
            break;
        case 4:
            cpu.CPSR = cpu.irq_registers.SPSR;
            break;
        case 5:
            cpu.CPSR = cpu.und_registers.SPSR;
            break;
    }
}