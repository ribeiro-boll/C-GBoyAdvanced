#include "include/core_cpu.h"

//CPU_bus cpu;
CPU_Agregator cpu;
void startup_sequence_cpu() {
    cpu.curr_mode=0;
    cpu.CPSR = 0;
//    cpu.curr_func_conditon = 0;
    cpu.curr_PC = 0;
    cpu.reg_0_to_14_user[0] = 0;
    cpu.reg_0_to_14_user[1] = 0;
    cpu.reg_0_to_14_user[2] = 0;
    cpu.reg_0_to_14_user[3] = 0;
    cpu.reg_0_to_14_user[4] = 0;
    cpu.reg_0_to_14_user[5] = 0;
    cpu.reg_0_to_14_user[6] = 0;
    cpu.reg_0_to_14_user[7] = 0;
    cpu.reg_0_to_14_user[8] = 0;
    cpu.reg_0_to_14_user[9] = 0;
    cpu.reg_0_to_14_user[10] = 0;
    cpu.reg_0_to_14_user[11] = 0;
    cpu.reg_0_to_14_user[12] = 0;
    cpu.reg_0_to_14_user[13] = 0;
    cpu.reg_0_to_14_user[14] = 0;

    cpu.is_in_thumb_mode = false;

    cpu.svc_registers.SPSR = 0;
    cpu.svc_registers.reg_13_14[0] = 0;
    cpu.svc_registers.reg_13_14[1] = 0;

    cpu.abt_registers.SPSR = 0;
    cpu.abt_registers.reg_13_14[0] = 0;
    cpu.abt_registers.reg_13_14[1] = 0;

    cpu.und_registers.SPSR = 0;
    cpu.und_registers.reg_13_14[0] = 0;
    cpu.und_registers.reg_13_14[1] = 0;

    cpu.irq_registers.SPSR = 0;
    cpu.irq_registers.reg_13_14[0] = 0;
    cpu.irq_registers.reg_13_14[1] = 0;

    cpu.fiq_registers.SPSR= 0;
    cpu.fiq_registers.reg_8_to_14[0] = 0;
    cpu.fiq_registers.reg_8_to_14[1] = 0;
    cpu.fiq_registers.reg_8_to_14[2] = 0;
    cpu.fiq_registers.reg_8_to_14[3] = 0;
    cpu.fiq_registers.reg_8_to_14[4] = 0;
    cpu.fiq_registers.reg_8_to_14[5] = 0;
    cpu.fiq_registers.reg_8_to_14[6] = 0;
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

// CPU MODES
#define SYSTEM 0x1F
#define FIQ 0x11
#define SUPERVISOR 0x13
#define ABORT 0x17
#define IRQ 0x12
#define UNDEFINED 0x1B


*/
void write_to_register(byte_type nbr_reg, word_type variable) {
    switch (cpu.CPSR & 0b11111) {
        case SYSTEM:
            if (nbr_reg == 15)
                cpu.curr_PC = variable;
            else
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            break;
        case FIQ:
            if (nbr_reg<8)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.fiq_registers.reg_8_to_14[nbr_reg-8] = variable;
            else
                cpu.curr_PC = variable;
            break;
        case SUPERVISOR:
            if (nbr_reg<13)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.svc_registers.reg_13_14[nbr_reg-13] = variable;
            else
                cpu.curr_PC = variable;
            break;
        case ABORT:
            if (nbr_reg<13)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.abt_registers.reg_13_14[nbr_reg-13] = variable;
            else
                cpu.curr_PC = variable;
            break;
        case IRQ:
            if (nbr_reg<13)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.irq_registers.reg_13_14[nbr_reg-13] = variable;
            else
                cpu.curr_PC = variable;
            break;
        case UNDEFINED:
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
    switch (cpu.CPSR & 0b11111) {
        case SYSTEM:
            if (nbr_reg == 15)
                return (cpu.curr_PC);
            return cpu.reg_0_to_14_user[nbr_reg];
        case FIQ:
            if (nbr_reg<8)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.fiq_registers.reg_8_to_14[nbr_reg-8];
            return (cpu.curr_PC);
        case SUPERVISOR:
            if (nbr_reg<13)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.svc_registers.reg_13_14[nbr_reg-13];
            return (cpu.curr_PC);
        case ABORT:
            if (nbr_reg<13)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.abt_registers.reg_13_14[nbr_reg-13];
            return (cpu.curr_PC);
        case IRQ:
            if (nbr_reg<13)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.irq_registers.reg_13_14[nbr_reg-13];
            return (cpu.curr_PC);
        case UNDEFINED:
            if (nbr_reg<13)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.und_registers.reg_13_14[nbr_reg-13];
            return (cpu.curr_PC);
    }
}
// TODO: Antes do THUMB, ajustar write_to_register_thumb e read_register_thumb para 32 bits (word_type) — em THUMB apenas os opcodes tem 16 bits, os registradores continuam sendo 32 bits.
void write_to_register_thumb(byte_type nbr_reg, half_word_type variable) {
    switch (cpu.CPSR & 0b11111) {
        case SYSTEM:
            if (nbr_reg == 15)
                cpu.curr_PC = variable;
            else
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            break;
        case FIQ:
            if (nbr_reg<8)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.fiq_registers.reg_8_to_14[nbr_reg-8] = variable;
            else
                cpu.curr_PC = variable;
            break;
        case SUPERVISOR:
            if (nbr_reg<13)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.svc_registers.reg_13_14[nbr_reg-13] = variable;
            else
                cpu.curr_PC = variable;
            break;
        case ABORT:
            if (nbr_reg<13)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.abt_registers.reg_13_14[nbr_reg-13] = variable;
            else
                cpu.curr_PC = variable;
            break;
        case IRQ:
            if (nbr_reg<13)
                cpu.reg_0_to_14_user[nbr_reg] = variable;
            else if (nbr_reg<15)
                cpu.irq_registers.reg_13_14[nbr_reg-13] = variable;
            else
                cpu.curr_PC = variable;
            break;
        case UNDEFINED:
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
    switch (cpu.CPSR & 0b11111) {
        case SYSTEM:
            if (nbr_reg == 15)
                return ((half_word_type)(cpu.curr_PC));
            return cpu.reg_0_to_14_user[nbr_reg];
        case FIQ:
            if (nbr_reg<8)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.fiq_registers.reg_8_to_14[nbr_reg-8];
            return ((half_word_type)(cpu.curr_PC));
        case SUPERVISOR:
            if (nbr_reg<13)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.svc_registers.reg_13_14[nbr_reg-13];
            return ((half_word_type)(cpu.curr_PC));
        case ABORT:
            if (nbr_reg<13)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.abt_registers.reg_13_14[nbr_reg-13];
            return ((half_word_type)(cpu.curr_PC));
        case IRQ:
            if (nbr_reg<13)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.irq_registers.reg_13_14[nbr_reg-13];
            return ((half_word_type)(cpu.curr_PC));
        case UNDEFINED:
            if (nbr_reg<13)
                return cpu.reg_0_to_14_user[nbr_reg];
            if (nbr_reg<15)
                return cpu.und_registers.reg_13_14[nbr_reg-13];
            return ((half_word_type)(cpu.curr_PC));
    }
}

word_type get_curr_SPSR() {
    switch (cpu.CPSR & 0b11111) {
        case FIQ:
            return cpu.fiq_registers.SPSR;
        case SUPERVISOR:
            return cpu.svc_registers.SPSR;
        case ABORT:
            return cpu.abt_registers.SPSR;
        case IRQ:
            return cpu.irq_registers.SPSR;
        case UNDEFINED:
            return cpu.und_registers.SPSR;;
    }
}
word_type get_CPSR() {
    return cpu.CPSR;
}

byte_type get_curr_mode() {
    return cpu.CPSR & 0b11111;
}
void write_to_CPSR(word_type new_CPSR) {
    cpu.CPSR = new_CPSR;
}
void write_to_SPSR(word_type new_SPSR) {
    switch (cpu.CPSR & 0b11111) {
        case FIQ:
            cpu.fiq_registers.SPSR = new_SPSR; break;
        case SUPERVISOR:
            cpu.svc_registers.SPSR = new_SPSR; break;
        case ABORT:
            cpu.abt_registers.SPSR = new_SPSR; break;
        case IRQ:
            cpu.irq_registers.SPSR = new_SPSR; break;
        case UNDEFINED:
            cpu.und_registers.SPSR = new_SPSR; break;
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
void write_CPSR_to_SPSR() {
    switch (cpu.CPSR & 0b11111) {
        case FIQ:
            cpu.fiq_registers.SPSR = cpu.CPSR;
            break;
        case SUPERVISOR:
            cpu.svc_registers.SPSR = cpu.CPSR;
            break;
        case ABORT:
            cpu.abt_registers.SPSR = cpu.CPSR;
            break;
        case IRQ:
            cpu.irq_registers.SPSR = cpu.CPSR;
            break;
        case UNDEFINED:
            cpu.und_registers.SPSR = cpu.CPSR;
            break;
    }
}
// 0-user | 1-FIQ | 2-supervisor | 3-abort | 4-IRQ | 5-undefined
void write_SPSR_to_CPSR() {
    switch (cpu.CPSR & 0b11111) {
        case FIQ:
            cpu.CPSR = cpu.fiq_registers.SPSR;
            break;
        case SUPERVISOR:
            cpu.CPSR = cpu.svc_registers.SPSR;
            break;
        case ABORT:
            cpu.CPSR = cpu.abt_registers.SPSR;
            break;
        case IRQ:
            cpu.CPSR = cpu.irq_registers.SPSR;
            break;
        case UNDEFINED:
            cpu.CPSR = cpu.und_registers.SPSR;
            break;
    }
}