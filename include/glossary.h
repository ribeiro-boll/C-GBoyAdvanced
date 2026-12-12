#ifndef C_GBOYADVANCED_GLOSSARY_H
#define C_GBOYADVANCED_GLOSSARY_H
#include <stdint.h>
#include <stdbool.h>

// GENERAL DEFINITIONS

#define byte_type uint8_t
#define signed_byte_type int8_t
#define half_word_type uint16_t
#define signed_half_word_type int16_t
#define word_type uint32_t
#define signed_word_type int32_t
#define double_word_type uint64_t
#define signed_double_word_type int64_t
#define bytes_nmbr 8
#define kbytes_nmbr 1024

// CPU MODES
#define SYSTEM 0x1F
#define FIQ 0x11
#define SUPERVISOR 0x13
#define ABORT 0x17
#define IRQ 0x12
#define UNDEFINED 0x1B

#define SYSTEM_internal_order 0
#define FIQ_internal_order 1
#define SUPERVISOR_internal_order 0x13
#define ABORT_internal_order 0x17
#define IRQ_internal_order 0x12
#define UNDEFINED_internal_order 0x1B

// REGISTERS DEFINITIONS

#define REG_SP 13
#define REG_LR 14
#define REG_PC 15
#define REG_CPSR 16
#define REG_SPSR 17

#endif //C_GBOYADVANCED_GLOSSARY_H
