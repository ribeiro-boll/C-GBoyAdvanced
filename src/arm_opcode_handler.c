// byte_type get_bits_0_to_3(word_type instrucao) {
//
// Created by bolota on 27/08/2026.
//
#include "include/arm_opcode_handler.h"
#include "include/headers.h"
#include "include/tests_suit.h"
double_word_type cflag_verifier_left = 0x100000000;
double_word_type cflag_verifier_right = 0xfffffffff;


bool is_bit4_up(word_type instrucao) {
    return (instrucao & 0b00000000000000000000000000010000)? true : false;
}

bool is_bit7_up(word_type instrucao) {
    return (instrucao & 0b00000000000000000000000010000000)? true : false;
}

// STR & LDR: true = LDR | false = STR
bool is_bit_20_up(word_type instrucao) {
    return (instrucao & 0b00000000000100000000000000000000)? true : false;
}
bool is_bit_19_up(word_type instrucao) {
    return (instrucao & 0b00000000000010000000000000000000)? true : false;
}
bool is_bit_16_up(word_type instrucao) {
    return (instrucao & 0b00000000000000010000000000000000)? true : false;
}
// STR & LDR: true = write new address to base | false = no write back
bool is_bit_21_up(word_type instrucao) {
    return (instrucao & 0b00000000001000000000000000000000)? true : false;
}
bool is_bit_22_up(word_type instrucao) {
    return (instrucao & 0b00000000010000000000000000000000)? true : false;
}
// STR & LDR: true = add offset to base | false = subtract offset from base
bool is_bit_23_up(word_type instrucao) {
    return (instrucao & 0b00000000100000000000000000000000)? true : false;
}
// STR & LDR: true = add offset to base | false = subtract offset from base
bool is_bit_24_up(word_type instrucao) {
        return (instrucao & 0b00000001000000000000000000000000)? true : false;
}
bool is_bit_25_up(word_type instrucao) {
    return (instrucao & 0b00000010000000000000000000000000)? true : false;
}
byte_type get_cond_value(word_type instrucao) {
    return (instrucao & 0b11110000000000000000000000000000) >> 28;
}



byte_type get_DataProcessing_operand2(word_type instrucao) {
    return (instrucao & 0b00000000000000000000111111111111);
}
byte_type get_DataProcessing_2d_operand_register(word_type instrucao) {
    return (instrucao & 0b00000000000000000000000000001111);
}
byte_type get_DataProcessing_2d_operand_register_shift(word_type instrucao) {
    return (instrucao & 0b00000000000000000000111111110000) >> 4;
}
byte_type get_DataProcessing_2d_operand_register_shift_immediate_value(word_type instrucao) {
    return (instrucao & 0b00000000000000000000111110000000) >> 7;
}
byte_type get_DataProcessing_2d_operand_register_shift_register_value(word_type instrucao) {
    return (instrucao & 0b00000000000000000000111100000000) >> 8;
}

byte_type get_DataProcessing_2d_operand_immediate(word_type instrucao) {
    return (instrucao & 0b00000000000000000000000011111111);
}
byte_type get_DataProcessing_2d_operand_immediate_rotate_value(word_type instrucao) {
    return (instrucao & 0b00000000000000000000111100000000) >> 8;
}

byte_type get_DataProcessing_2d_operand_shift_type(word_type instrucao){
    return (instrucao & 0b00000000000000000000000001100000)>>5;
}

byte_type get_DataProcessing_RD(word_type instrucao) {
    return (instrucao & 0b00000000000000001111000000000000) >> 12;
}
byte_type get_DataProcessing_RN(word_type instrucao) {
    return (instrucao & 0b00000000000011110000000000000000) >> 16;
}
byte_type get_DataProcessing_opcode(word_type instrucao) {
    return (instrucao & 0b00000001111000000000000000000000) >> 21;
}

/*

0000 EQ Z set equal
0001 NE Z clear not equal
0010 CS C set unsigned higher or same
0011 CC C clear unsigned lower
0100 MI N set negative
0101 PL N clear positive or zero
0110 VS V set overflow
0111 VC V clear no overflow
1000 HI C set and Z clear unsigned higher
1001 LS C clear or Z set unsigned lower or same
1010 GE N equals V greater or equal
1011 LT N not equal to V less than
1100 GT Z clear AND (N equals V) greater than
1101 LE Z set OR (N not equal to V) less than or equal
1110 AL (ignored) always

*/
// se a condição for verdade, manda um true, se não false
bool instruction_condition_verifier(word_type instrucao) {
    switch (get_cond_value(instrucao)) {
        case 0b0000: //EQ Z set equal
            return (is_flag_Z_on());
        case 0b0001: //NE Z clear not equal
            return (!is_flag_Z_on());
        case 0b0010: //CS C set unsigned higher or same
            return (is_flag_C_on());
        case 0b0011: //CC C clear unsigned lower
            return (!is_flag_C_on());
        case 0b0100: //MI N set negative
            return (is_flag_N_on());
        case 0b0101: //PL N clear positive or zero
            return (!is_flag_N_on());
        case 0b0110: //VS V set overflow
            return (is_flag_V_on());
        case 0b0111: //VC V clear no overflow
            return (!is_flag_V_on());
        case 0b1000: //HI C set and Z clear unsigned higher
            return (is_flag_C_on() == true && is_flag_Z_on() == false)? true : false;
        case 0b1001: //LS C clear or Z set unsigned lower or same
            return (is_flag_C_on() == false || is_flag_Z_on() == true)? true : false;
        case 0b1010: //GE N equals V greater or equal
            return (is_flag_N_on() == is_flag_V_on())? true : false;
        case 0b1011: //LT N not equal to V less than
            return (is_flag_N_on() != is_flag_V_on())? true : false;
        case 0b1100: //GT Z clear AND (N equals V) greater than
            return (!is_flag_Z_on() && (is_flag_N_on()==is_flag_V_on()))? true : false;
        case 0b1101: //LE Z set OR (N not equal to V) less than or equal
            return (is_flag_Z_on() || (is_flag_N_on()!=is_flag_V_on()))? true : false;
        case 0b1110: //AL (ignored) always
            return true;
        default:
            return false;
    }
}


word_type handle_sencond_opperand_register(word_type instrucao) {
    byte_type reg_destination = get_DataProcessing_RD(instrucao), first_operand_register = get_DataProcessing_RN(instrucao);
    byte_type second_operand_register_shift, second_operand_immediate_rotate, rotate_value;
    byte_type second_register_shift_type = get_DataProcessing_2d_operand_shift_type(instrucao);
    word_type second_operand;
    bool is_bigger_than_31;
    bool is_register = false;
    byte_type second_operand_shift_ammount;
    word_type second_operand_after_shift;
    second_operand = read_register(get_DataProcessing_2d_operand_register(instrucao));
    if (is_bit4_up(instrucao) && !is_bit7_up(instrucao)) {
        second_operand_shift_ammount = read_register(get_DataProcessing_2d_operand_register_shift_register_value(instrucao));
        is_register = true;
    }
    else {
        second_operand_shift_ammount = get_DataProcessing_2d_operand_register_shift_immediate_value(instrucao);
    }
    switch (second_register_shift_type) {
        case 0b00:
            is_bigger_than_31 = (second_operand_shift_ammount>31);
            second_operand_after_shift = second_operand;
            if (is_bigger_than_31) {
                second_operand_after_shift = 0;
                // if (is_bit_20_up(instrucao))
                //     ((second_operand_shift_ammount == 32) && (second_operand & 1) )? flip_flag_C(true) : flip_flag_C(false);
            }
            else {
                __asm("SHL %b[input], %k[result]"
                    : [result] "+r" (second_operand_after_shift)
                    : [input] "c" (second_operand_shift_ammount));
                // if (is_bit_20_up(instrucao))
                //     if (second_operand_shift_ammount != 0 && second_operand_shift_ammount!=0)(second_operand  & (0x80000000 >> (second_operand_shift_ammount - 1)))? flip_flag_C(true) : flip_flag_C(false);

            }
            break;
            //printf("teste: 0x%x\n", second_operand_after_shift);

            // 0b00010 & 100000000
            // LEVANTA FLAG C APENAS SE TIVER O SUFIXO 'S'
            //logical left
        case 0b01:
            second_operand_after_shift = second_operand;
            //printf("numero antes: %x | nmr_shift: %d | ",second_operand_after_shift, second_operand_shift_ammount);
            if (second_operand_shift_ammount == 0 && !is_register) {
                // if (is_bit_20_up(instrucao)) {
                //     (second_operand&0x80000000)? flip_flag_C(true) : flip_flag_C(false);
                // }
                second_operand_after_shift = 0;
            }
            else {
                is_bigger_than_31 = (second_operand_shift_ammount>31);
                if (is_bigger_than_31) {
                    second_operand_after_shift = 0;
                    // if (is_bit_20_up(instrucao))
                    //     ((second_operand_shift_ammount == 32) && (second_operand & 0x80000000) )? flip_flag_C(true) : flip_flag_C(false);
                }
                else {
                    __asm("SHR %b[inputi], %k[result]"
                    : [result] "+r" (second_operand_after_shift)
                    : [inputi] "c" (second_operand_shift_ammount));
                    //printf("numero dps %x\n",second_operand_after_shift);
                    // if (is_bit_20_up(instrucao)) {
                    //     if (second_operand_shift_ammount != 0)(second_operand  & (1 << (second_operand_shift_ammount - 1)))? flip_flag_C(true) : flip_flag_C(false);
                    // }
                }
            }
            break;
            //logical right
        case 0b10:
            second_operand_after_shift = second_operand;
            if (second_operand_shift_ammount == 0 && !is_register) {
                // if (is_bit_20_up(instrucao)) {
                //     (second_operand&0x80000000)? flip_flag_C(true) : flip_flag_C(false);
                // }
                second_operand_after_shift = (second_operand&0x80000000)? 0xFFFFFFFF : 0;
            }
            else {
                is_bigger_than_31 = (second_operand_shift_ammount>31);
                if (is_bigger_than_31) {
                    second_operand_after_shift = (second_operand&0x80000000)? 0xFFFFFFFF : 0;
                    // if (is_bit_20_up(instrucao))
                    //     (((second_operand_shift_ammount == 32) && (second_operand & 0x80000000) || second_operand_after_shift == 0xFFFFFFFF))? flip_flag_C(true) : flip_flag_C(false);
                }
                else {
                    __asm ("SAR %b[inputii], %k[result]"
                    : [result] "+r" (second_operand_after_shift)
                    : [inputii] "c" (second_operand_shift_ammount));
                    // if (is_bit_20_up(instrucao)) {
                    //     if (second_operand_shift_ammount != 0)(second_operand  & (1 << (second_operand_shift_ammount - 1)))? flip_flag_C(true) : flip_flag_C(false);
                    // }
                }
            }
            break;
            //arithmetic right
        case 0b11:
            second_operand_after_shift = second_operand;
            if (second_operand_shift_ammount == 0 && !is_register) {
                second_operand_after_shift >>= 1;
                if (is_flag_C_on()) {
                     second_operand_after_shift |= 0x80000000;
                //     //if (is_bit_20_up(instrucao))flip_flag_C(false);
                }
               // if ((second_operand & 1) && is_bit_20_up(instrucao)) flip_flag_C(true);
            }
            else {
                is_bigger_than_31 = (second_operand_shift_ammount>31);
                __asm ("ROR %b[inputiii], %k[result]"
                : [result] "+r" (second_operand_after_shift)
                : [inputiii] "c" (second_operand_shift_ammount));
                    // if (is_bit_20_up(instrucao)) {
                    //     if (second_operand_shift_ammount!= 0) (second_operand  & (1 << (second_operand_shift_ammount - 1)))? flip_flag_C(true) : flip_flag_C(false);
                    // }
            }
            break;
            //rotate
    }
    // if (is_bit_20_up(instrucao)) {
    //     (second_operand_after_shift == 0)? flip_flag_Z(true) : flip_flag_Z(false);
    //     (second_operand_after_shift & 0x80000000)? flip_flag_N(true) : flip_flag_N(false);
    // }
    return second_operand_after_shift;
}

// : Avaliar retornar valor + carry do barrel shifter sem alterar N/Z aqui dentro (deixar a instrucao controlar as flags finais) e trocar __asm x86 por C puro.
word_type handle_sencond_opperand(word_type instrucao) {
    byte_type reg_destination = get_DataProcessing_RD(instrucao), first_operand_register = get_DataProcessing_RN(instrucao);
    byte_type second_operand_register_shift, second_operand_immediate_rotate, rotate_value;
    byte_type second_register_shift_type = get_DataProcessing_2d_operand_shift_type(instrucao);
    word_type second_operand;
    bool is_bigger_than_31;
    bool is_register = false;
    byte_type second_operand_shift_ammount;
    word_type second_operand_after_shift;
    if (is_bit_25_up(instrucao)) {
        second_operand = get_DataProcessing_2d_operand_immediate(instrucao);
        rotate_value = get_DataProcessing_2d_operand_immediate_rotate_value(instrucao);
        word_type second_operand_after_shift_immediate = second_operand;
        __asm ("ROR %b[inputiiii], %k[result]"
            : [result] "+r" (second_operand_after_shift_immediate)
            : [inputiiii] "c" (rotate_value*2));

        if (is_bit_20_up(instrucao)) {
            if (rotate_value!=0)(second_operand  & (1 << (rotate_value*2 - 1)))? flip_flag_C(true) : flip_flag_C(false);
            (second_operand_after_shift_immediate == 0)? flip_flag_Z(true) : flip_flag_Z(false);
            (second_operand_after_shift_immediate & 0x80000000)? flip_flag_N(true): flip_flag_N(false);
        }
        return second_operand_after_shift_immediate;
    }
    else {
        second_operand = read_register(get_DataProcessing_2d_operand_register(instrucao));
        if (is_bit4_up(instrucao) && !is_bit7_up(instrucao)) {
            second_operand_shift_ammount = read_register(get_DataProcessing_2d_operand_register_shift_register_value(instrucao));
            is_register = true;
        }
        else {
            second_operand_shift_ammount = get_DataProcessing_2d_operand_register_shift_immediate_value(instrucao);
        }
        switch (second_register_shift_type) {
            case 0b00:
                is_bigger_than_31 = (second_operand_shift_ammount>31);
                second_operand_after_shift = second_operand;
                if (is_bigger_than_31) {
                    second_operand_after_shift = 0;
                    if (is_bit_20_up(instrucao))
                        ((second_operand_shift_ammount == 32) && (second_operand & 1) )? flip_flag_C(true) : flip_flag_C(false);
                }
                else {
                    __asm("SHL %b[input], %k[result]"
                        : [result] "+r" (second_operand_after_shift)
                        : [input] "c" (second_operand_shift_ammount));
                    if (is_bit_20_up(instrucao))
                        if (second_operand_shift_ammount != 0 && second_operand_shift_ammount!=0)(second_operand  & (0x80000000 >> (second_operand_shift_ammount - 1)))? flip_flag_C(true) : flip_flag_C(false);

                }
                break;
                //printf("teste: 0x%x\n", second_operand_after_shift);

                // 0b00010 & 100000000
                // LEVANTA FLAG C APENAS SE TIVER O SUFIXO 'S'
                //logical left
            case 0b01:
                second_operand_after_shift = second_operand;
                //printf("numero antes: %x | nmr_shift: %d | ",second_operand_after_shift, second_operand_shift_ammount);
                if (second_operand_shift_ammount == 0 && !is_register) {
                    if (is_bit_20_up(instrucao)) {
                        (second_operand&0x80000000)? flip_flag_C(true) : flip_flag_C(false);
                    }
                    second_operand_after_shift = 0;
                }
                else {
                    is_bigger_than_31 = (second_operand_shift_ammount>31);
                    if (is_bigger_than_31) {
                        second_operand_after_shift = 0;
                        if (is_bit_20_up(instrucao))
                            ((second_operand_shift_ammount == 32) && (second_operand & 0x80000000) )? flip_flag_C(true) : flip_flag_C(false);
                    }
                    else {
                        __asm("SHR %b[inputi], %k[result]"
                        : [result] "+r" (second_operand_after_shift)
                        : [inputi] "c" (second_operand_shift_ammount));
                        //printf("numero dps %x\n",second_operand_after_shift);
                        if (is_bit_20_up(instrucao)) {
                            if (second_operand_shift_ammount != 0)(second_operand  & (1 << (second_operand_shift_ammount - 1)))? flip_flag_C(true) : flip_flag_C(false);
                        }
                    }
                }
                break;
                //logical right
            case 0b10:
                second_operand_after_shift = second_operand;
                if (second_operand_shift_ammount == 0 && !is_register) {
                    if (is_bit_20_up(instrucao)) {
                        (second_operand&0x80000000)? flip_flag_C(true) : flip_flag_C(false);
                    }
                    second_operand_after_shift = (second_operand&0x80000000)? 0xFFFFFFFF : 0;
                }
                else {
                    is_bigger_than_31 = (second_operand_shift_ammount>31);
                    if (is_bigger_than_31) {
                        second_operand_after_shift = (second_operand&0x80000000)? 0xFFFFFFFF : 0;
                        if (is_bit_20_up(instrucao))
                            (((second_operand_shift_ammount == 32) && (second_operand & 0x80000000) || second_operand_after_shift == 0xFFFFFFFF))? flip_flag_C(true) : flip_flag_C(false);
                    }
                    else {
                        __asm ("SAR %b[inputii], %k[result]"
                        : [result] "+r" (second_operand_after_shift)
                        : [inputii] "c" (second_operand_shift_ammount));
                        if (is_bit_20_up(instrucao)) {
                            if (second_operand_shift_ammount != 0)(second_operand  & (1 << (second_operand_shift_ammount - 1)))? flip_flag_C(true) : flip_flag_C(false);
                        }
                    }
                }
                break;
                //arithmetic right
            case 0b11:
                second_operand_after_shift = second_operand;
                if (second_operand_shift_ammount == 0 && !is_register) {
                    second_operand_after_shift >>= 1;
                    if (is_flag_C_on()) {
                        second_operand_after_shift |= 0x80000000;
                        if (is_bit_20_up(instrucao))flip_flag_C(false);
                    }
                    if ((second_operand & 1) && is_bit_20_up(instrucao)) flip_flag_C(true);
                }
                else {
                    is_bigger_than_31 = (second_operand_shift_ammount>31);
                    __asm ("ROR %b[inputiii], %k[result]"
                    : [result] "+r" (second_operand_after_shift)
                    : [inputiii] "c" (second_operand_shift_ammount));
                    if (is_bit_20_up(instrucao)) {
                        if (second_operand_shift_ammount!= 0) (second_operand  & (1 << (second_operand_shift_ammount - 1)))? flip_flag_C(true) : flip_flag_C(false);
                    }
                }
                break;
                //rotate
        }
    }
    if (is_bit_20_up(instrucao)) {
        (second_operand_after_shift == 0)? flip_flag_Z(true) : flip_flag_Z(false);
        (second_operand_after_shift & 0x80000000)? flip_flag_N(true) : flip_flag_N(false);
    }
    return second_operand_after_shift;
}

// TODO: Trocar retorno de byte_type para void nos handlers de Data Processing que nao retornam valor (evitar Undefined Behavior) e checar S=1 com Rd==PC nas demais instrucoes alem de AND.
byte_type handle_AND(word_type instrucao) {
    word_type RN = read_register(get_DataProcessing_RN(instrucao)) & handle_sencond_opperand(instrucao), RD = get_DataProcessing_RD(instrucao);
    if (is_bit_20_up(instrucao)) {
        (RN == 0)? flip_flag_Z(true) : flip_flag_Z(false);
        (RN & 0x80000000)? flip_flag_N(true) : flip_flag_N(false);
        if(RD == REG_PC) write_SPSR_to_CPSR();
    }
    write_to_register(RD, RN);
}

byte_type handle_EOR(word_type instrucao) {
    word_type RN = read_register(get_DataProcessing_RN(instrucao)) ^ (handle_sencond_opperand(instrucao));
    if (is_bit_20_up(instrucao)) {
        (RN == 0)? flip_flag_Z(true) : flip_flag_Z(false);
        (RN & 0x80000000)? flip_flag_N(true) : flip_flag_N(false);
    }
    write_to_register(get_DataProcessing_RD(instrucao), RN);
}

byte_type handle_SUB(word_type instrucao) {
    word_type RN = read_register(get_DataProcessing_RN(instrucao)), sec_operand = (handle_sencond_opperand(instrucao));
    word_type RN_signed, sec_operand_signed,return_value_signed;
    if (is_bit_20_up(instrucao)) {
        RN_signed = (signed_word_type) RN;
        sec_operand_signed = (signed_word_type) sec_operand;
        return_value_signed = RN_signed - sec_operand_signed;
        ((sec_operand_signed & 0x80000000) != (RN_signed & 0x80000000)) & ((return_value_signed & 0x80000000)!=(RN_signed & 0x80000000))? flip_flag_V(true) : flip_flag_V(false);
        (return_value_signed == 0)? flip_flag_Z(true) : flip_flag_Z(false);
        ((return_value_signed & 0x80000000))? flip_flag_N(true) : flip_flag_N(false);
        (RN_signed>=sec_operand_signed)? flip_flag_C(true) : flip_flag_C(false);
        write_to_register(get_DataProcessing_RD(instrucao), return_value_signed);
        return 0;
    }
    write_to_register(get_DataProcessing_RD(instrucao), RN - sec_operand);
}

byte_type handle_RSB(word_type instrucao) {

    word_type RN = read_register(get_DataProcessing_RN(instrucao)), sec_operand = (handle_sencond_opperand(instrucao));
    word_type RN_signed, sec_operand_signed,return_value_signed;

    if (is_bit_20_up(instrucao)) {
        RN_signed = (signed_word_type) RN;
        sec_operand_signed = (signed_word_type) sec_operand;
        return_value_signed =  sec_operand_signed - RN_signed;
        ((sec_operand_signed & 0x80000000) != (RN_signed & 0x80000000)) & ((return_value_signed & 0x80000000)!=(sec_operand_signed & 0x80000000))? flip_flag_V(true) : flip_flag_V(false);
        (return_value_signed == 0)? flip_flag_Z(true) : flip_flag_Z(false);
        ((return_value_signed & 0x80000000))? flip_flag_N(true) : flip_flag_N(false);
        ((RN_signed)<sec_operand_signed)? flip_flag_C(true) : flip_flag_C(false);
        write_to_register(get_DataProcessing_RD(instrucao), return_value_signed);
        return 0;
    }
    write_to_register(get_DataProcessing_RD(instrucao), sec_operand - RN);
}

byte_type handle_ADD(word_type instrucao) {
    word_type RN = read_register(get_DataProcessing_RN(instrucao)), sec_operand = (handle_sencond_opperand(instrucao));
    word_type RN_signed, sec_operand_signed,return_value_signed;
    double_word_type tst = RN + sec_operand;
    //printf("tst: 0x%lx", tst);
    if (is_bit_20_up(instrucao)) {
        RN_signed = RN;
        sec_operand_signed = sec_operand;
        return_value_signed =  sec_operand_signed + RN_signed;
        (((sec_operand_signed & 0x80000000) != (return_value_signed & 0x80000000)) && ((RN_signed & 0x80000000) != (return_value_signed & 0x80000000)))? flip_flag_V(true) : flip_flag_V(false);
        (return_value_signed == 0)? flip_flag_Z(true) : flip_flag_Z(false);
        (return_value_signed & 0x80000000)? flip_flag_N(true) : flip_flag_N(false);
        (((uint64_t)RN_signed + (uint64_t)sec_operand_signed) > 0xFFFFFFFF)? flip_flag_C(true) : flip_flag_C(false);
        write_to_register(get_DataProcessing_RD(instrucao), return_value_signed);
        return 0;
    }
    write_to_register(get_DataProcessing_RD(instrucao), sec_operand + RN);
}

byte_type handle_ADC(word_type instrucao) {
    bool old_Cflag = is_flag_C_on();
    word_type RN = read_register(get_DataProcessing_RN(instrucao)), sec_operand = (handle_sencond_opperand(instrucao));
    word_type RN_signed, sec_operand_signed,return_value_signed;
    if (is_bit_20_up(instrucao)) {
        RN_signed = RN;
        sec_operand_signed = sec_operand;
        return_value_signed =  sec_operand_signed + RN_signed + old_Cflag;
        (((sec_operand_signed & 0x80000000) != (return_value_signed & 0x80000000)) && ((RN_signed & 0x80000000) != (return_value_signed & 0x80000000)))? flip_flag_V(true) : flip_flag_V(false);
        (return_value_signed == 0)? flip_flag_Z(true) : flip_flag_Z(false);
        ((return_value_signed & 0x80000000))? flip_flag_N(true) : flip_flag_N(false);
        (((int64_t)RN_signed + sec_operand_signed + old_Cflag) > 0xFFFFFFFF)? flip_flag_C(true) : flip_flag_C(false);
        write_to_register(get_DataProcessing_RD(instrucao), return_value_signed);
        return 0;
    }
    write_to_register(get_DataProcessing_RD(instrucao), sec_operand + RN + old_Cflag);
}

byte_type handle_SBC(word_type instrucao) {
    bool old_Cflag = is_flag_C_on();
    word_type RN = read_register(get_DataProcessing_RN(instrucao)), sec_operand = (handle_sencond_opperand(instrucao));
    word_type RN_signed, sec_operand_signed,return_value_signed;
    if (is_bit_20_up(instrucao)) {
        RN_signed = (signed_word_type) RN;
        sec_operand_signed = (signed_word_type) sec_operand;
        return_value_signed = RN_signed - sec_operand_signed - !old_Cflag;
        ((sec_operand_signed & 0x80000000) != (RN_signed & 0x80000000)) & ((return_value_signed & 0x80000000)!=(RN_signed & 0x80000000))? flip_flag_V(true) : flip_flag_V(false);
        (return_value_signed == 0)? flip_flag_Z(true) : flip_flag_Z(false);
        (return_value_signed & 0x80000000)? flip_flag_N(true) : flip_flag_N(false);
        (((old_Cflag) & (RN_signed >= sec_operand_signed)) | ((!old_Cflag) & (RN_signed > sec_operand_signed)))? flip_flag_C(true) : flip_flag_C(false);
        write_to_register(get_DataProcessing_RD(instrucao), return_value_signed);
        return 0;
    }
    write_to_register(get_DataProcessing_RD(instrucao), RN - sec_operand + (old_Cflag - 1));
}

byte_type handle_RSC(word_type instrucao) {
    bool old_Cflag = is_flag_C_on();
    word_type RN = read_register(get_DataProcessing_RN(instrucao)), sec_operand = (handle_sencond_opperand(instrucao));
    word_type RN_signed, sec_operand_signed,return_value_signed;
    if (is_bit_20_up(instrucao)) {
        RN_signed = (signed_word_type) RN;
        sec_operand_signed = (signed_word_type) sec_operand;
        return_value_signed = sec_operand_signed - RN_signed + (old_Cflag - 1);
        ((sec_operand_signed & 0x80000000) != (RN_signed & 0x80000000)) & ((return_value_signed & 0x80000000)!=(sec_operand_signed & 0x80000000))? flip_flag_V(true) : flip_flag_V(false);
        ((return_value_signed & 0x80000000))? flip_flag_N(true) : flip_flag_N(false);
        (return_value_signed == 0)? flip_flag_Z(true) : flip_flag_Z(false);
        (((old_Cflag) & (RN_signed <= sec_operand_signed)) | ((!old_Cflag) & (RN_signed < sec_operand_signed)) )? flip_flag_C(true) : flip_flag_C(false);
        write_to_register(get_DataProcessing_RD(instrucao), return_value_signed);
        return 0;
    }
    write_to_register(get_DataProcessing_RD(instrucao), sec_operand - RN + (old_Cflag - 1));
}

byte_type handle_TST(word_type instrucao) {
    word_type RN = read_register(get_DataProcessing_RN(instrucao)) & handle_sencond_opperand(instrucao);
    if (is_bit_20_up(instrucao)) {
        (RN == 0)? flip_flag_Z(true) : flip_flag_Z(false);
        (RN & 0x80000000)? flip_flag_N(true) : flip_flag_N(false);
    }
}

byte_type handle_TEQ(word_type instrucao) {
    word_type RN = read_register(get_DataProcessing_RN(instrucao)) ^ (handle_sencond_opperand(instrucao));
    if (is_bit_20_up(instrucao)) {
        (RN == 0)? flip_flag_Z(true) : flip_flag_Z(false);
        (RN & 0x80000000)? flip_flag_N(true) : flip_flag_N(false);
    }
}

byte_type handle_CMP(word_type instrucao) {
    //bool old_Cflag = is_flag_C_on();
    word_type RN = read_register(get_DataProcessing_RN(instrucao)), sec_operand = (handle_sencond_opperand(instrucao));
    word_type RN_signed, sec_operand_signed,return_value_signed;
    if (is_bit_20_up(instrucao)) {
        RN_signed = (signed_word_type) RN;
        sec_operand_signed = (signed_word_type) sec_operand;
        return_value_signed = RN_signed - sec_operand_signed;
        ((sec_operand_signed & 0x80000000) != (RN_signed & 0x80000000)) & ((return_value_signed & 0x80000000)!=(RN_signed & 0x80000000))? flip_flag_V(true) : flip_flag_V(false);
        (return_value_signed == 0)? flip_flag_Z(true) : flip_flag_Z(false);
        (return_value_signed & 0x80000000)? flip_flag_N(true) : flip_flag_N(false);
        (RN_signed>=sec_operand_signed)? flip_flag_C(true) : flip_flag_C(false);
    }
}

byte_type handle_CMN(word_type instrucao) {
    word_type RN = read_register(get_DataProcessing_RN(instrucao)), sec_operand = (handle_sencond_opperand(instrucao));
    word_type RN_signed, sec_operand_signed,return_value_signed;
    double_word_type tst = RN + sec_operand;
    if (is_bit_20_up(instrucao)) {
        RN_signed = RN;
        sec_operand_signed = sec_operand;
        return_value_signed =  sec_operand_signed + RN_signed;
        (((sec_operand_signed & 0x80000000) != (return_value_signed & 0x80000000)) && ((RN_signed & 0x80000000) != (return_value_signed & 0x80000000)))? flip_flag_V(true) : flip_flag_V(false);
        (return_value_signed == 0)? flip_flag_Z(true) : flip_flag_Z(false);
        (return_value_signed & 0x80000000)? flip_flag_N(true) : flip_flag_N(false);
        (((uint64_t)RN_signed + (uint64_t)sec_operand_signed) > 0xFFFFFFFF)? flip_flag_C(true) : flip_flag_C(false);
    }
}

byte_type handle_ORR(word_type instrucao) {
    //printf("ORR\n");
    //write_to_register();
    word_type RN = read_register(get_DataProcessing_RN(instrucao));
    RN |= (handle_sencond_opperand(instrucao));
    if (is_bit_20_up(instrucao)) {
        (RN == 0)? flip_flag_Z(true) : flip_flag_Z(false);
        (RN & 0x80000000)? flip_flag_N(true) : flip_flag_N(false);
    }
    write_to_register(get_DataProcessing_RD(instrucao), RN);

}

byte_type handle_MOV(word_type instrucao) {
    write_to_register(get_DataProcessing_RD(instrucao), handle_sencond_opperand(instrucao));
    //printf("opcode passou por aqui: 0x%x\n\n\n", instrucao);
}
byte_type handle_BIC(word_type instrucao) {
    word_type RN = read_register((get_DataProcessing_RN(instrucao)));
    RN &= (~handle_sencond_opperand(instrucao));
    if (is_bit_20_up(instrucao)) {
        (RN == 0)? flip_flag_Z(true) : flip_flag_Z(false);
        (RN & 0x80000000)? flip_flag_N(true) : flip_flag_N(false);
    }
    write_to_register(get_DataProcessing_RD(instrucao), RN);
    //printf("BIC\n");
}

byte_type handle_MVN(word_type instrucao) {
    //printf("MVN\n");
    word_type value =  ~handle_sencond_opperand(instrucao);
    if (is_bit_20_up(instrucao)) {
        (value == 0)? flip_flag_Z(true) : flip_flag_Z(false);
        (value & 0x80000000)? flip_flag_N(true) : flip_flag_N(false);
    }
    write_to_register(get_DataProcessing_RD(instrucao), value);
}

// other encodings
byte_type handle_PSR_Immediate(word_type instrucao) {
    printf("PSR Immediate\n");
}

byte_type handle_PSR_Register(word_type instrucao) {
    printf("PSR Register\n");
}

byte_type handle_BranchEx(word_type instrucao) {
    printf("Branch Exchange\n");
}

byte_type handle_Data_Transfer_Unsigned_Halfword_Register(word_type instrucao) {
    printf("Data Transfer Unsigned Halfword Register\n");
}

byte_type handle_Data_Transfer_Signed_Byte_Register(word_type instrucao) {
    printf("Data Transfer Signed Byte Register\n");
}

byte_type handle_Data_Transfer_Signed_Halfword_Register(word_type instrucao) {
    printf("Data Transfer Signed Halfword Register\n");
}

byte_type handle_Load_Word_Register(word_type instrucao) {
    printf("Load Word Register\n");
}

byte_type handle_Load_Byte_Register(word_type instrucao) {
    printf("Load Byte Register\n");
}

byte_type handle_Load_Word_Immediate(word_type instrucao) {
    printf("Load Word Immediate\n");
}

byte_type handle_Load_Byte_Immediate(word_type instrucao) {
    printf("Load Byte Immediate\n");
}

byte_type handle_Immediate_Unsigned_Halfword_Data_Transfer(word_type instrucao) {
    printf("Immediate Unsigned Halfword Data Transfer\n");
}

byte_type handle_Immediate_Signed_Byte_Data_Transfer(word_type instrucao) {
    printf("Immediate Signed Byte Data Transfer\n");
}

byte_type handle_Immediate_Signed_Halfword_Data_Transfer(word_type instrucao) {
    printf("Immediate Signed Halfword Data Transfer\n");
}

byte_type handle_Swap_Byte(word_type instrucao) {
    printf("Swap Byte\n");
}

byte_type handle_Swap_Word(word_type instrucao) {
    printf("Swap Word\n");
}

byte_type handle_Undefined(word_type instrucao) {
    printf("Undefined\n");
}

byte_type handle_Block_Transfer(word_type instrucao) {
    printf("Block Transfer\n");
}

byte_type handle_Branch_Link(word_type instrucao) {
    printf("Branch Link\n");
}

byte_type handle_Sys_Interrupt(word_type instrucao) {
    printf("System Interrupt\n");
}
/*

0000 = AND - Rd:= Op1 AND Op2
0001 = EOR - Rd:= Op1 EOR Op2
0010 = SUB - Rd:= Op1 - Op2
0011 = RSB - Rd:= Op2 - Op1
0100 = ADD - Rd:= Op1 + Op2
0101 = ADC - Rd:= Op1 + Op2 + C
0110 = SBC - Rd:= Op1 - Op2 + C
0111 = RSC - Rd:= Op2 - Op1 + C
1000 = TST - set condition codes on Op1 AND Op2
1001 = TEQ - set condition codes on Op1 EOR Op2
1010 = CMP - set condition codes on Op1 - Op2
1011 = CMN - set condition codes on Op1 + Op2
1100 = ORR - Rd:= Op1 OR Op2
1101 = MOV - Rd:= Op2
1110 = BIC - Rd:= Op1 AND NOT Op2
1111 = MVN - Rd:= NOT Op2

*/

byte_type arm_instruction_data_processing_opcodes_bus(word_type instrucao) {
    switch (get_DataProcessing_opcode(instrucao)) {
        case 0b0000: //AND - Rd:= Op1 AND Op2
            return handle_AND(instrucao);
        case 0b0001: //EOR - Rd:= Op1 EOR Op2
            return handle_EOR(instrucao);
        case 0b0010: //SUB - Rd:= Op1 - Op2
            return handle_SUB(instrucao);
        case 0b0011: //RSB - Rd:= Op2 - Op1
            return handle_RSB(instrucao);
        case 0b0100: //ADD - Rd:= Op1 + Op2
            return handle_ADD(instrucao);
        case 0b0101: //ADC - Rd:= Op1 + Op2 + C
            return handle_ADC(instrucao);
        case 0b0110: //SBC - Rd:= Op1 - Op2 + C
            return handle_SBC(instrucao);
        case 0b0111: //RSC - Rd:= Op2 - Op1 + C
            return handle_RSC(instrucao);
        case 0b1000: //TST - set condition codes on Op1 AND Op2
            return handle_TST(instrucao);
        case 0b1001: //TEQ - set condition codes on Op1 EOR Op2
            return handle_TEQ(instrucao);
        case 0b1010: //CMP - set condition codes on Op1 - Op2
            return handle_CMP(instrucao);
        case 0b1011: //CMN - set condition codes on Op1 + Op2
            return handle_CMN(instrucao);
        case 0b1100: //ORR - Rd:= Op1 OR Op2
            return handle_ORR(instrucao);
        case 0b1101: //MOV - Rd:= Op2
            return handle_MOV(instrucao);
        case 0b1110: //BIC - Rd:= Op1 AND NOT Op2
            return handle_BIC(instrucao);
        case 0b1111: //MVN - Rd:= NOT Op2
            return handle_MVN(instrucao);
    }
}

void handle_multiply_common(word_type instrucao) {
    word_type RD = get_DataProcessing_RN(instrucao), RN = read_register(get_DataProcessing_RD(instrucao)), RS = read_register(get_DataProcessing_2d_operand_immediate_rotate_value(instrucao)), RM = read_register(get_DataProcessing_2d_operand_register(instrucao));
    double_word_type temporary = RM * RS;
    word_type return_value = temporary & 0xFFFFFFFF;
    if (is_bit_21_up(instrucao)) return_value+=RN;
    if (is_bit_20_up(instrucao)) {
        (return_value == 0)? flip_flag_Z(true) : flip_flag_Z(false);
        (return_value & 0x80000000)? flip_flag_N(true) : flip_flag_N(false);
    }
    write_to_register(RD, return_value);
}

void handle_multiply_long(word_type instrucao) {
    byte_type reg_high = get_DataProcessing_RN(instrucao), reg_low = get_DataProcessing_RD(instrucao);
    word_type RD_high = read_register(reg_high), RD_low = read_register(reg_low), RS = read_register(get_DataProcessing_2d_operand_immediate_rotate_value(instrucao)), RM = read_register(get_DataProcessing_2d_operand_register(instrucao));
    double_word_type unsigned_answer;
    signed_double_word_type signed_answer;
    double_word_type high_and_low= (((double_word_type)RD_high) << 32) | (RD_low);
    if (is_bit_22_up(instrucao)) {
        signed_answer = (signed_word_type)RM;
        signed_answer*= (signed_word_type)RS;
        if (is_bit_21_up(instrucao)) signed_answer += (unsigned) high_and_low;
        if (is_bit_20_up(instrucao)) {
            (signed_answer == 0)? flip_flag_Z(true) : flip_flag_Z(false);
            (signed_answer < 0)? flip_flag_N(true) : flip_flag_N(false);
        }
        //printf("\n\nsigned!!! -> RS: 0x%x | RM: 0x%x | rtrn_value: 0x%lx | high: 0x%x | low: 0x%x\n",RS, RM, signed_answer,(signed_answer & 0xFFFFFFFF00000000)>>32, signed_answer & 0xFFFFFFFF);
        write_to_register(reg_low,  (signed_answer  & 0x00000000FFFFFFFF));
        write_to_register(reg_high, ((signed_answer & 0xFFFFFFFF00000000) >> 32));

    }
    else {
        unsigned_answer = RS;
        unsigned_answer *=RM;
        if (is_bit_21_up(instrucao)) unsigned_answer+= high_and_low;
        if (is_bit_20_up(instrucao)) {
            (unsigned_answer == 0)? flip_flag_Z(true) : flip_flag_Z(false);
            (unsigned_answer & 0x8000000000000000)? flip_flag_N(true) : flip_flag_N(false);
        }
        //'printf("\n\nrtrn_value: 0x%lx | high: 0x%x | low: 0x%x\n", unsigned_answer,(unsigned_answer & 0xFFFFFFFF00000000)>>32, unsigned_answer & 0xFFFFFFFF);
        write_to_register(reg_low,  (unsigned_answer  & 0x00000000FFFFFFFF));
        write_to_register(reg_high, ((unsigned_answer & 0xFFFFFFFF00000000) >> 32));
    }
}

word_type align_word(word_type value, word_type address) {
    byte_type rotate_value = (address & 0b11)*8;
    word_type result = value;
    __asm ("ROR %b[rot], %[result]"
            : [result] "+r" (result)
            : [rot] "c" (rotate_value));
    return result;
}

void handle_STR(word_type instrucao) {
    word_type offset = (!is_bit_25_up(instrucao))? (instrucao & 0b00000000000000000000111111111111) : (handle_sencond_opperand_register(instrucao));
    word_type RN_base_register_value = read_register(get_DataProcessing_RN(instrucao)),
    RD_destination_register = read_register(get_DataProcessing_RD(instrucao)),
    address_com_offset;

    bool is_write_back = is_bit_21_up(instrucao),
    is_up = is_bit_23_up(instrucao),
    is_pre_indexing = is_bit_24_up(instrucao);
    address_com_offset = (is_up)? RN_base_register_value + offset : RN_base_register_value - offset;
    //printf("RN: 0x%x| RD: 0x%x | Offset: 0x%x| RN + Offset: : 0x%x|\n", RN_base_register_value,RD_destination_register, offset, address_com_offset);
    if (is_pre_indexing)
        RN_base_register_value = address_com_offset;

    word_type effective_base = (RN_base_register_value) - ((RN_base_register_value) % 4);
    (get_DataProcessing_RD(instrucao) == REG_PC)?  write_to_memory_via_databus(effective_base, RD_destination_register + 12,2) : write_to_memory_via_databus(effective_base, RD_destination_register,2);
    RN_base_register_value = address_com_offset;
    if (is_write_back | !is_pre_indexing) {
        //printf("passei aq");
        write_to_register(get_DataProcessing_RN(instrucao), RN_base_register_value);
    }

    //if (is)
}

void handle_LDR(word_type instrucao) {
    half_word_type offset = (!is_bit_25_up(instrucao))? (half_word_type)(instrucao & 0b00000000000000000000111111111111) : (half_word_type)(handle_sencond_opperand_register(instrucao));
    word_type RN_base_register_value = read_register(get_DataProcessing_RN(instrucao)),
    RD_destination_register = read_register(get_DataProcessing_RD(instrucao)),
    address_com_offset;
    bool is_write_back = is_bit_21_up(instrucao),
    is_up = is_bit_23_up(instrucao),
    is_pre_indexing = is_bit_24_up(instrucao);
    address_com_offset = (is_up)? RN_base_register_value + offset : RN_base_register_value - offset;

    //printf("RN: 0x%x| RD: 0x%x | Offset: 0x%x| RN + Offset: : 0x%x|\n", RN_base_register_value,RD_destination_register, offset, address_com_offset);
    if (is_pre_indexing)
        RN_base_register_value = address_com_offset;
    word_type effective_base = RN_base_register_value - (RN_base_register_value % 4);
    write_to_register(get_DataProcessing_RD(instrucao),align_word(read_from_memory_via_databus(effective_base, 2), RN_base_register_value));
    RD_destination_register = read_register(get_DataProcessing_RD(instrucao));
    //printf("| RD: 0x%x |\n",RD_destination_register);
    RN_base_register_value = address_com_offset;
    if (is_write_back | !is_pre_indexing)
        write_to_register(get_DataProcessing_RN(instrucao), RN_base_register_value);
}

void handle_STRB(word_type instrucao) {
    half_word_type offset = (!is_bit_25_up(instrucao))? instrucao & 0b00000000000000000000111111111111 : handle_sencond_opperand_register(instrucao);

    word_type RN_base_register_value = read_register(get_DataProcessing_RN(instrucao)),
    address_com_offset;
    //effective_base;
    //old_base = RN_base_register_value;

    byte_type RD_destination_register = (byte_type)(read_register(get_DataProcessing_RD(instrucao)) & 0x000000FF);
    bool is_write_back = is_bit_21_up(instrucao),
    is_up = is_bit_23_up(instrucao),
    is_pre_indexing = is_bit_24_up(instrucao);
    address_com_offset = (is_up)? RN_base_register_value + offset : RN_base_register_value - offset;
    //effective_base = address_com_offset - (address_com_offset % 4);
    //printf("RN: 0x%x| RD: 0x%x | Offset: 0x%x| RN + Offset: : 0x%x|\n", RN_base_register_value,RD_destination_register, offset, address_com_offset);
    //word_type old_memory_value = (get_DataProcessing_RD(instrucao) == REG_PC)? read_from_memory_via_databus(RN_base_register_value + 12) : read_from_memory_via_databus(RN_base_register_value);
    if (is_pre_indexing)
        RN_base_register_value = address_com_offset;
    word_type store_value = RD_destination_register;
    //printf("RD_destination_register & 0b00000000000000000000000000000011: 0x%2x", RD_destination_register & 0b00000000000000000000000000000011);
    (get_DataProcessing_RD(instrucao) == REG_PC)? write_to_memory_via_databus(RN_base_register_value, (byte_type)store_value+ 12, 0) : write_to_memory_via_databus(RN_base_register_value, (byte_type)store_value, 0);
    RN_base_register_value = address_com_offset;
    //printf("RN_base value: 0x%x | RN_after_value: 0x%x\n",read_register(get_DataProcessing_RN(instrucao)),RN_base_register_value);
    if (is_write_back | !is_pre_indexing) {
        write_to_register(get_DataProcessing_RN(instrucao), RN_base_register_value);
        //printf("oi : 0x%x\n\n\n\n",RN_base_register_value);
    }
}

void handle_LDRB(word_type instrucao) {
    half_word_type offset = (!is_bit_25_up(instrucao))? instrucao & 0b00000000000000000000111111111111 : handle_sencond_opperand_register(instrucao);
    word_type address_com_offset;
    word_type RN_base_register_value = read_register(get_DataProcessing_RN(instrucao)), old_base = RN_base_register_value;
    bool is_write_back = is_bit_21_up(instrucao),
    is_up = is_bit_23_up(instrucao),
    is_pre_indexing = is_bit_24_up(instrucao);
    address_com_offset = (is_up)? RN_base_register_value + offset : RN_base_register_value - offset;
    word_type effective_base = address_com_offset;
    //printf("RN: 0x%x| Offset: 0x%x| RN + Offset: : 0x%x| mem value: 0x%x\n\n", RN_base_register_value, offset, address_com_offset,read_from_memory_via_databus(address_com_offset));
    if (is_pre_indexing)
        RN_base_register_value = address_com_offset;
    word_type shift_value = (RN_base_register_value & 0b00000000000000000000000000000011) * 8;
    //printf("curr_shift_val: 0x%x | other: 0%x\n",shift_value, address_com_offset & 0x3);
    word_type used_value = ((read_from_memory_via_databus(RN_base_register_value, 0)));
    //printf("used base: 0x%x | effective base: 0x%x\n",used_value, read_from_memory_via_databus(RN_base_register_value, 0));
    write_to_register(get_DataProcessing_RD(instrucao),used_value);
    RN_base_register_value = address_com_offset;
    if (is_write_back | !is_pre_indexing)
        write_to_register(get_DataProcessing_RN(instrucao), RN_base_register_value);
}
void handle_STRHW(word_type instrucao) {
    byte_type offset = (!is_bit_25_up(instrucao))? (((instrucao & 0b00000000000000000000111100000000) >> 4) | (instrucao & 0b00000000000000000000000000001111)): handle_sencond_opperand_register(instrucao);
    word_type RN_base_register_value = read_register(get_DataProcessing_RN(instrucao)),
    address_com_offset,
    effective_base,
    old_base = RN_base_register_value;

    half_word_type RD_destination_register = (half_word_type)(read_register(get_DataProcessing_RD(instrucao)) & 0x0000FFFF);
    bool is_write_back = is_bit_21_up(instrucao),
    is_up = is_bit_23_up(instrucao),
    is_pre_indexing = is_bit_24_up(instrucao);
    address_com_offset = (is_up)? RN_base_register_value + offset : RN_base_register_value - offset;
    effective_base = RN_base_register_value;


    //printf("RN: 0x%x| RD: 0x%x | Offset: 0x%x| RN + Offset: : 0x%x| old_mem_val: 0x%x| RN+offset val: 0x%x\n", RN_base_register_value,RD_destination_register, offset, address_com_offset, 1,read_from_memory_via_databus(address_com_offset));
    if (is_pre_indexing) {
        RN_base_register_value = address_com_offset;
        effective_base = address_com_offset - (address_com_offset % 4);
    }
    //printf("RD_destination_register & 0b00000000000000000000000000000011: 0x%2x", RD_destination_register & 0b00000000000000000000000000000011);

    //printf("Store value: 0x%x\n",store_value);
    word_type OG_RN = RN_base_register_value;
    (get_DataProcessing_RD(instrucao) == REG_PC)? write_to_memory_via_databus(OG_RN - (OG_RN %2), (half_word_type)RD_destination_register + 12,1) : write_to_memory_via_databus(OG_RN - (OG_RN %2), (half_word_type)RD_destination_register,1);
    RN_base_register_value = address_com_offset;
    if (is_write_back | !is_pre_indexing)
        write_to_register(get_DataProcessing_RN(instrucao), RN_base_register_value);
}

void handle_LDRHW(word_type instrucao) {
    byte_type offset = (!is_bit_25_up(instrucao))? (((instrucao & 0b00000000000000000000111100000000) >> 4) | (instrucao & 0b00000000000000000000000000001111)): handle_sencond_opperand_register(instrucao);
    word_type address_com_offset;
    word_type RN_base_register_value = read_register(get_DataProcessing_RN(instrucao)), old_base = RN_base_register_value;
    bool is_write_back = is_bit_21_up(instrucao),
    is_up = is_bit_23_up(instrucao),
    is_pre_indexing = is_bit_24_up(instrucao);
    address_com_offset = (is_up)? RN_base_register_value + offset : RN_base_register_value - offset;
    word_type effective_base = address_com_offset - (address_com_offset % 2);
    if (is_pre_indexing)
        RN_base_register_value = address_com_offset;
    //printf("RN: 0x%x| Offset: 0x%x| RN + Offset: : 0x%x| mem value: 0x%x | res value: 0x%x\n", RN_base_register_value, offset, address_com_offset,read_from_memory_via_databus(address_com_offset),;// arrumar um jeito de tranformar 0-1 em 0 e 2-3 em 1 // usar AND pra verificar a 2 casa de bit
    word_type valor_magico = ((((RN_base_register_value & 0x00000003) & 2)>>1))*4*4;
    //printf("valor_magicor value: 0x%x\n",valor_magico);
    write_to_register(get_DataProcessing_RD(instrucao),(read_from_memory_via_databus(RN_base_register_value,1)));
    RN_base_register_value = address_com_offset;
    if (is_write_back | !is_pre_indexing)
        write_to_register(get_DataProcessing_RN(instrucao), RN_base_register_value);
}

void handle_LDR_HW_signed(word_type instrucao) {
/*
    half_word_type offset = (is_bit_25_up(instrucao))? (instrucao & 0b00000000000000000000111100000000>>4)|(instrucao & 0b00000000000000000000000000001111) : handle_sencond_opperand_register(instrucao);
    signed_half_word_type address_com_offset;
    word_type RN_base_register_value = read_register(get_DataProcessing_RN(instrucao));
    signed_half_word_type RN_base_signed = (RN_base_register_value & 0x80000000)? (signed_half_word_type)((signed_word_type)(RN_base_register_value & 0x7FFFFFFF)) * -1: (signed_half_word_type)RN_base_register_value;
    bool is_write_back = is_bit_21_up(instrucao),
    is_up = is_bit_23_up(instrucao),
    is_pre_indexing = is_bit_24_up(instrucao);
    address_com_offset = (is_up)? RN_base_signed + offset : RN_base_signed - offset;
    if (is_pre_indexing)
        RN_base_signed = address_com_offset;
    write_to_register(get_DataProcessing_RD(instrucao),read_from_memory_via_databus(RN_base_signed));
    RN_base_signed = address_com_offset;
    if (is_write_back | !is_pre_indexing)
        write_to_register(get_DataProcessing_RN(instrucao), RN_base_signed);
*/
    byte_type offset = (is_bit_22_up(instrucao))? (((instrucao & 0b00000000000000000000111100000000) >> 4) | (instrucao & 0b00000000000000000000000000001111)): read_register(instrucao & 0b1111) & 0xFF;
    //half_word_type offset = (!is_bit_25_up(instrucao))? (((instrucao & 0b00000000000000000000111100000000) >> 4) | (instrucao & 0b00000000000000000000000000001111)): handle_sencond_opperand_register(instrucao);
    word_type address_com_offset;
    word_type RN_base_register_value = read_register(get_DataProcessing_RN(instrucao)), old_base = RN_base_register_value;
    bool is_write_back = is_bit_21_up(instrucao),
    is_up = is_bit_23_up(instrucao),
    is_pre_indexing = is_bit_24_up(instrucao);
    address_com_offset = (is_up)? RN_base_register_value + offset : RN_base_register_value - offset;
    word_type effective_base = address_com_offset - (address_com_offset % 2);
    if (is_pre_indexing)
        RN_base_register_value = address_com_offset;
    //printf("RN: 0x%x| Offset: 0x%x| RN + Offset: : 0x%x| mem value: 0x%x | res value: 0x%x\n", RN_base_register_value, offset, address_com_offset,read_from_memory_via_databus(address_com_offset),;// arrumar um jeito de tranformar 0-1 em 0 e 2-3 em 1 // usar AND pra verificar a 2 casa de bit
    //word_type valor_magico = ((((RN_base_register_value & 0x00000003) & 2)>>1))*4*4;
    //printf("valor_magicor value: 0x%x\n",valor_magico);
    word_type valor_a_ser_escrito = (read_from_memory_via_databus(RN_base_register_value,1));
    if (valor_a_ser_escrito&0x8000)
        valor_a_ser_escrito|= 0xFFFF0000;
    write_to_register(get_DataProcessing_RD(instrucao),valor_a_ser_escrito);
    RN_base_register_value = address_com_offset;
    if (is_write_back | !is_pre_indexing)
        write_to_register(get_DataProcessing_RN(instrucao), RN_base_register_value);
}
void handle_LDRB_signed(word_type instrucao) {
/*
    half_word_type offset = (is_bit_25_up(instrucao))? (instrucao & 0b00000000000000000000111100000000>>4)|(instrucao & 0b00000000000000000000000000001111) : handle_sencond_opperand_register(instrucao);
    signed_byte_type address_com_offset;
    word_type RN_base_register_value = read_register(get_DataProcessing_RN(instrucao));
    signed_byte_type RN_base_signed = (RN_base_register_value & 0x80000000)? (signed_byte_type)((signed_word_type)(RN_base_register_value & 0x7FFFFFFF)) * -1: (signed_byte_type)RN_base_register_value;
    bool is_write_back = is_bit_21_up(instrucao),
    is_up = is_bit_23_up(instrucao),
    is_pre_indexing = is_bit_24_up(instrucao);
    address_com_offset = (is_up)? RN_base_signed + offset : RN_base_signed - offset;
    if (is_pre_indexing)
        RN_base_signed = address_com_offset;
    write_to_register(get_DataProcessing_RD(instrucao),read_from_memory_via_databus(RN_base_signed));
    RN_base_signed = address_com_offset;
    if (is_write_back | !is_pre_indexing)
    write_to_register(get_DataProcessing_RN(instrucao), RN_base_signed);

*/
    byte_type offset = (is_bit_22_up(instrucao))? (((instrucao & 0b00000000000000000000111100000000) >> 4) | (instrucao & 0b00000000000000000000000000001111)): read_register(instrucao & 0b1111) & 0xFF;
    //printf("\n aqui: %d | offset: %d | bit25: %x", read_register(instrucao & 0b1111) & 0xFF, offset,is_bit_25_up(instrucao));
    word_type address_com_offset;
    word_type RN_base_register_value = read_register(get_DataProcessing_RN(instrucao)), old_base = RN_base_register_value;
    bool is_write_back = is_bit_21_up(instrucao),
    is_up = is_bit_23_up(instrucao),
    is_pre_indexing = is_bit_24_up(instrucao);
    address_com_offset = (is_up)? RN_base_register_value + offset : RN_base_register_value - offset;
    word_type effective_base = address_com_offset;
    //printf("\nRN: 0x%x| RD: 0x%x | Offset: 0x%x| RN + Offset: : 0x%x| old_mem_val: 0x%x| RN+offset val: 0x%x | effective base: 0x%x | effective val: 0x%x|\n", RN_base_register_value,0, offset, address_com_offset, 1,read_from_memory_via_databus(address_com_offset), effective_base, read_from_memory_via_databus(effective_base));
    if (is_pre_indexing)
        RN_base_register_value = address_com_offset;
    word_type valor_a_ser_escrito = ((read_from_memory_via_databus(effective_base,0)));
    //word_type used_value = ((read_from_memory_via_databus(RN_base_register_value, 0)));
    //printf("val: %x\n",valor_a_ser_escrito);
    if (valor_a_ser_escrito&0b10000000)
        valor_a_ser_escrito|= 0xFFFFFF00;
    write_to_register(get_DataProcessing_RD(instrucao),valor_a_ser_escrito);
    RN_base_register_value = address_com_offset;
    if (is_write_back | !is_pre_indexing)
        write_to_register(get_DataProcessing_RN(instrucao), RN_base_register_value);
}

void handle_SWP(word_type instrucao) {
    word_type RN_endereco = read_register(get_DataProcessing_RN(instrucao));
    word_type RD = read_register(get_DataProcessing_RD(instrucao));
    word_type RM = read_register(get_DataProcessing_2d_operand_register(instrucao));
    byte_type offset = (RN_endereco % 4);
    word_type temp_RN = RN_endereco - offset;
    word_type temporary_RN_value = read_from_memory_via_databus(temp_RN,2);
    __asm ("ROR %b[inputiii], %k[result]"
              : [result] "+r" (temporary_RN_value)
              : [inputiii] "c" (offset*8));
    write_to_register(get_DataProcessing_RD(instrucao), temporary_RN_value);
    write_to_memory_via_databus(RN_endereco - (RN_endereco%4),RM, 2);
}
void handle_SWPB(word_type instrucao) {
    word_type RN_endereco = read_register(get_DataProcessing_RN(instrucao));
    word_type RD = read_register(get_DataProcessing_RD(instrucao));
    word_type RM = read_register(get_DataProcessing_2d_operand_register(instrucao));
    byte_type offset = (RN_endereco % 4);
    word_type temp_RN = RN_endereco - offset;
    word_type temporary_RN_value = read_from_memory_via_databus(temp_RN,2);

    byte_type valor_RN = ((temporary_RN_value & ((0x000000FF)<<(offset*8)))>>((offset*8)));
    //printf("off: 0x%x\n",RM);
    switch (offset) {
        case 0:
            temporary_RN_value &= 0xFFFFFF00;
            break;
        case 1:
            temporary_RN_value &= 0xFFFF00FF;
            break;
        case 2:
            temporary_RN_value &= 0xFF00FFFF;
            break;
        case 3:
            temporary_RN_value &= 0x00FFFFFF;
            break;
    }

    word_type new_RN_value = (temporary_RN_value | ((RM & 0x000000FF)<<(offset*8)));
    //printf("new_RN: 0x%x\n", new_RN_value);
    write_to_register(get_DataProcessing_RD(instrucao), valor_RN);
    write_to_memory_via_databus(RN_endereco, (byte_type)((((RM & 0x000000FF)<<(offset*8)))>>(offset*8)), 0);
}

void handle_MRS(word_type instrucao) {
    byte_type register_nbr= get_DataProcessing_RD(instrucao);
    (is_bit_22_up(instrucao))? write_to_register(register_nbr,get_curr_SPSR() ) : write_to_register(register_nbr,get_CPSR());
}

/*

 Bits 21–12:

 10 1000 1111  -> Flags
 10 1001 1111  -> Flags + Control
 10 0001 1111  -> Control
 10 1111 1111  -> Todos os campos

 */
void handle_MSR_register(word_type instrucao) {
    word_type mascara = 0;
    word_type register_nbr = read_register(get_DataProcessing_2d_operand_register(instrucao));
    word_type old_reg_value = (is_bit_22_up(instrucao))?  get_curr_SPSR() : get_CPSR();
    if (is_bit_19_up(instrucao)) mascara |= 0xF0000000;
    if (is_bit_16_up(instrucao)) mascara |= (is_bit_22_up(instrucao))? 0x000000FF : 0x000000DF;

    old_reg_value = (old_reg_value & ~mascara) | (register_nbr & mascara);
    (is_bit_22_up(instrucao))? write_to_SPSR(old_reg_value) : write_to_CPSR(old_reg_value);
}

void handle_MRS_immediate(word_type instrucao) {
    word_type mascara = 0;
    word_type immediate = get_DataProcessing_2d_operand_immediate(instrucao);
    byte_type rot_value = get_DataProcessing_2d_operand_immediate_rotate_value(instrucao);
    __asm ("ROR %b[inputiiii], %k[result]"
        : [result] "+r" (immediate)
        : [inputiiii] "c" (rot_value*2));
    word_type old_reg_value = (is_bit_22_up(instrucao))?  get_curr_SPSR() : get_CPSR();
    if (is_bit_19_up(instrucao)) mascara |= 0xF0000000;
    if (is_bit_16_up(instrucao)) mascara |= (is_bit_22_up(instrucao))? 0x000000FF : 0x000000DF;
    old_reg_value = (old_reg_value & ~mascara) | (immediate & mascara);
    (is_bit_22_up(instrucao))? write_to_SPSR(old_reg_value) : write_to_CPSR(old_reg_value);
}

// TODO: Implementar os stubs restantes para fechar o ARM antes do THUMB: MRS/MSR, BX, LDM/STM, B/BL e SWI.
byte_type arm_instruction_bus(word_type instrucao) {
    // MRS
    if ((instrucao & 0b00001111101111110000111111111111) == 0b00000001000011110000000000000000) {
        handle_MRS(instrucao);
        return 0;
    }

    // MSR register
    if ((instrucao & 0b00001111101100001111111111110000) == 0b00000001001000001111000000000000) {
        handle_MSR_register(instrucao);
        return 0;
    }

    // MSR immediate
    if ((instrucao & 0b00001111101100001111000000000000) == 0b00000011001000001111000000000000) {
        handle_MRS_immediate(instrucao);
        return 0;
    }

    // BX
    if ((instrucao & 0b00001111111111111111111111110000) == 0b00000001001011111111111100010000) {
        printf("BX\n");
        return 0;
    }

    // MUL / MLA
    if ((instrucao & 0b00001111110000000000000011110000) == 0b00000000000000000000000010010000) {
        handle_multiply_common(instrucao);
        return 0;
    }

    // UMULL / UMLAL / SMULL / SMLAL
    if ((instrucao & 0b00001111100000000000000011110000) == 0b00000000100000000000000010010000) {
        handle_multiply_long(instrucao);
        return 0;
    }

    // STRH / LDRH - register offset
    if ((instrucao & 0b00001110010000000000111111110000) == 0b00000000000000000000000010110000) {
        (is_bit_20_up(instrucao))? handle_LDRHW(instrucao) : handle_STRHW(instrucao);
        return 0;
    }
    // LDRSB - register offset
    if ((instrucao & 0b00001110010100000000111111110000) == 0b00000000000100000000000011010000) {
        handle_LDRB_signed(instrucao);
        return 0;
    }

    // LDRSH - register offset
    if ((instrucao & 0b00001110010100000000111111110000) == 0b00000000000100000000000011110000) {
        handle_LDR_HW_signed(instrucao);
        return 0;
    }

    // STR / LDR - register offset
    if ((instrucao & 0b00001110010000000000000000010000) == 0b00000110000000000000000000000000) {
        (is_bit_20_up(instrucao))? handle_LDR(instrucao) : handle_STR(instrucao);
        return 0;
    }

    // STRB / LDRB - register offset
    if ((instrucao & 0b00001110010000000000000000010000) == 0b00000110010000000000000000000000) {
        (is_bit_20_up(instrucao))? handle_LDRB(instrucao) : handle_STRB(instrucao);
        return 0;
    }

    // STR / LDR - immediate offset
    if ((instrucao & 0b00001110010000000000000000000000) == 0b00000100000000000000000000000000) {
        (is_bit_20_up(instrucao))? handle_LDR(instrucao) : handle_STR(instrucao);
        return 0;
    }

    // STRB / LDRB - immediate offset
    if ((instrucao & 0b00001110010000000000000000000000) == 0b00000100010000000000000000000000) {
        (is_bit_20_up(instrucao))? handle_LDRB(instrucao) : handle_STRB(instrucao);
        return 0;
    }

    // STRH / LDRH - immediate offset
    if ((instrucao & 0b00001110010000000000000011110000) == 0b00000000010000000000000010110000) {
        (is_bit_20_up(instrucao))? handle_LDRHW(instrucao) : handle_STRHW(instrucao);
        return 0;
    }

    // LDRSB - immediate offset
    if ((instrucao & 0b00001110010100000000000011110000) == 0b00000000010100000000000011010000) {
        handle_LDRB_signed(instrucao);
        return 0;
    }

    // LDRSH - immediate offset
    if ((instrucao & 0b00001110010100000000000011110000) == 0b00000000010100000000000011110000) {
        handle_LDR_HW_signed(instrucao);
        return 0;
    }

    // SWP
    if ((instrucao & 0b00001111111100000000111111110000) == 0b00000001010000000000000010010000) {
        handle_SWPB(instrucao);
        return 0;
    }

    // SWP
    if (
        (instrucao & 0b00001111111100000000111111110000) == 0b00000001000000000000000010010000) {
        handle_SWP(instrucao);
        return 0;
    }

    // Undefined: classe 011 com bit4 = 1
    if ((instrucao & 0b00001110000000000000000000010000) == 0b00000110000000000000000000010000) {
        printf("undefined\n");
        return 0;
    }

    // STM / LDM
    if ((instrucao & 0b00001110000000000000000000000000) == 0b00001000000000000000000000000000) {
        printf("block transfer - STM/LDM\n");
        return 0;
    }

    // B / BL
    if ((instrucao & 0b00001110000000000000000000000000) == 0b00001010000000000000000000000000) {
        printf("branch - B/BL\n");
        return 0;
    }

    // LDC / STC
    if ((instrucao & 0b00001110000000000000000000000000) == 0b00001100000000000000000000000000) {
        printf("coprocessor data transfer -> undefined on GBA\n");
        return 0;
    }

    // CDP / MRC / MCR
    if ((instrucao & 0b00001111000000000000000000000000) == 0b00001110000000000000000000000000) {
        printf("coprocessor instruction -> undefined on GBA\n");
        return 0;
    }

    // SWI
    if ((instrucao & 0b00001111000000000000000000000000) == 0b00001111000000000000000000000000) {
        printf("SWI\n");
        return 0;
    }

    // Data Processing restante
    if ((instrucao & 0b00001100000000000000000000000000) == 0b00000000000000000000000000000000) {
        return arm_instruction_data_processing_opcodes_bus(instrucao);
    }

    printf("undefined / unhandled instruction: 0x%08X\n", instrucao);
    return 0;
}
void instruction_processing(word_type instruction) {
    if (instruction_condition_verifier(instruction)) {
        arm_instruction_bus(instruction);
    }
}

void demo(void) {

    run_arm_current_test_suite();

}


// --------------- debug end ---------------
// TODO: implementar o Data Processing, item: 4.5       '       '