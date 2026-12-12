#include "include/memory.h"
MemoryGroup memory_bus;
/* TODO: Decodificar a regiao pelos bits 31..24 com switch (address >> 24):
 *      0x00        -> BIOS (16 KB)
 *      0x02        -> EWRAM - On-board Work RAM (256 KB)
 *      0x03        -> IWRAM - On-chip Work RAM (32 KB)
 *      0x04        -> I/O Registers
 *      0x05        -> BG/OBJ Palette RAM (1 KB)
 *      0x06        -> VRAM (96 KB)
 *      0x07        -> OAM (1 KB)
 *      0x08..0x0D  -> Game Pak ROM (Wait States 0, 1 e 2 - espelhos do mesmo cartucho)
 *      0x0E        -> Game Pak SRAM (64 KB)
 *      default     -> Unused / Open bus
 */

void write_to_memory_byte(word_type address, byte_type value) {

    if (address<=0x00003FFF) {
        // WRAM - BIOS - System ROM
        memory_bus.general_internal_memory.SystemROM[address] = value;
    }
    else if (0x02000000 <= address && address<=0x0203FFFF) {
        // WRAM - WRAM - On-board Work RAM
        memory_bus.general_internal_memory.WorkRAM_on_board[address-0x02000000] = value;
    }
    else if (0x03000000 <= address && address<=0x03007FFF) {
        // WRAM - On-chip Work RAM
        memory_bus.general_internal_memory.WorkRAM_on_chip[address-0x03000000] = value;
    }
    else if (0x04000000 <= address && address<=0x040003FE) {
        // I/O Registers
        memory_bus.general_internal_memory.IO_Registers[address-0x04000000] = value;
    }
    else if (0x05000000 <= address && address<=0x050003FF) {
        // BG/OBJ Palette RAM
        memory_bus.internal_display_memory.BG_OBJ_Pallete[address-0x05000000] = value;
    }
    else if (0x06000000 <= address && address<=0x06017FFF) {
        // VRAM - Video RAM
        memory_bus.internal_display_memory.VRAM[address-0x06000000] = value;
    }
    else if (0x07000000 <= address && address<=0x070003FF) {
        // OAM - OBJ Attributes
        memory_bus.internal_display_memory.OAM_obj_attributes[address-0x07000000] = value;
    }
    else if (0x08000000 <= address && address<=0x09FFFFFF) {
        // Game Pak ROM/FlashROM wait state 0
        memory_bus.game_pak_memory.game_pak_ROM_slot0[address-0x08000000] = value;
    }
    else if (0x0A000000 <= address && address<=0x0BFFFFFF) {
        // Game Pak ROM/FlashROM wait state 1
        memory_bus.game_pak_memory.game_pak_ROM_slot1[address-0x0A000000] = value;
    }
    else if (0x0C000000 <= address && address<=0x0DFFFFFF) {
        // Game Pak ROM/FlashROM wait state 2
        memory_bus.game_pak_memory.game_pak_ROM_slot2[address-0x0C000000] = value;
    }
    else if (0x0E000000 <= address && address<=0x0E00FFFF) {
        // Game Pak SRAM
        memory_bus.game_pak_memory.game_pak_SRAM[address-0x0E000000] = value;
    }
}

//              0x1122
//         0x22         0x11
//          ^             ^
//       byte_0        byte_1
void write_to_memory_halfword(word_type address, half_word_type value) {
    byte_type byte_0 = value & 0x00FF;
    byte_type byte_1 = (value & 0xFF00)>>8;
    if (address<0x00003FFF) {
        // WRAM - BIOS - System ROM
        memory_bus.general_internal_memory.SystemROM[address] = byte_0;
        memory_bus.general_internal_memory.SystemROM[1+address] = byte_1;
    }
    else if (0x02000000 <= address && address<0x0203FFFF) {
        // WRAM - WRAM - On-board Work RAM
        memory_bus.general_internal_memory.WorkRAM_on_board[address-0x02000000] = byte_0;
        memory_bus.general_internal_memory.WorkRAM_on_board[1+address-0x02000000] = byte_1;
    }
    else if (0x03000000 <= address && address<0x03007FFF) {
        // WRAM - On-chip Work RAM
        memory_bus.general_internal_memory.WorkRAM_on_chip[address-0x03000000] = byte_0;
        memory_bus.general_internal_memory.WorkRAM_on_chip[1+address-0x03000000] = byte_1;
    }
    else if (0x04000000 <= address && address<0x040003FE) {
        // I/O Registers
        memory_bus.general_internal_memory.IO_Registers[address-0x04000000] = byte_0;
        memory_bus.general_internal_memory.IO_Registers[1+address-0x04000000] = byte_1;
    }
    else if (0x05000000 <= address && address<0x050003FF) {
        // BG/OBJ Palette RAM
        memory_bus.internal_display_memory.BG_OBJ_Pallete[address-0x05000000] = byte_0;
        memory_bus.internal_display_memory.BG_OBJ_Pallete[1+address-0x05000000] = byte_1;
    }
    else if (0x06000000 <= address && address<0x06017FFF) {
        // VRAM - Video RAM
        memory_bus.internal_display_memory.VRAM[address-0x06000000] = byte_0;
        memory_bus.internal_display_memory.VRAM[1+address-0x06000000] = byte_1;
    }
    else if (0x07000000 <= address && address<0x070003FF) {
        // OAM - OBJ Attributes
        memory_bus.internal_display_memory.OAM_obj_attributes[address-0x07000000] = byte_0;
        memory_bus.internal_display_memory.OAM_obj_attributes[1+address-0x07000000] = byte_1;
    }
    else if (0x08000000 <= address && address<=0x09FFFFFF) {
        // Game Pak ROM/FlashROM wait state 0
        memory_bus.game_pak_memory.game_pak_ROM_slot0[address-0x08000000] = byte_0;
        memory_bus.game_pak_memory.game_pak_ROM_slot0[1+address-0x08000000] = byte_1;
    }
    else if (0x0A000000 <= address && address<=0x0BFFFFFF) {
        // Game Pak ROM/FlashROM wait state 1
        memory_bus.game_pak_memory.game_pak_ROM_slot1[address-0x0A000000] = byte_0;
        memory_bus.game_pak_memory.game_pak_ROM_slot1[1+address-0x0A000000] = byte_1;
    }
    else if (0x0C000000 <= address && address<=0x0DFFFFFF) {
        // Game Pak ROM/FlashROM wait state 2
        memory_bus.game_pak_memory.game_pak_ROM_slot2[address-0x0C000000] = byte_0;
        memory_bus.game_pak_memory.game_pak_ROM_slot2[1+address-0x0C000000] = byte_1;
    }
    else if (0x0E000000 <= address && address<=0x0E00FFFF) {
        // Game Pak SRAM
        memory_bus.game_pak_memory.game_pak_SRAM[address-0x0E000000] = byte_0;
        memory_bus.game_pak_memory.game_pak_SRAM[1+address-0x0E000000] = byte_1;
    }
}


//                      0x11223344
//         0x22      0x11      0x33      0x44
//           ^         ^         ^         ^
//        byte_0     byte_1    byte_2    byte_3
void write_to_memory_word(word_type address, word_type value) {
    byte_type byte_0 =  value & 0x000000FF;
    byte_type byte_1 = (value & 0x0000FF00)>>8;
    byte_type byte_2 = (value & 0x00FF0000)>>16;
    byte_type byte_3 = (value & 0xFF000000)>>24;

    if (address<0x00003FFF) {
        // WRAM - BIOS - System ROM
        memory_bus.general_internal_memory.SystemROM[address] = byte_0;
        memory_bus.general_internal_memory.SystemROM[1+address] = byte_1;
        memory_bus.general_internal_memory.SystemROM[2+address] = byte_2;
        memory_bus.general_internal_memory.SystemROM[3+address] = byte_3;
    }
    else if (0x02000000 <= address && address<0x0203FFFF) {
        // WRAM - WRAM - On-board Work RAM
        memory_bus.general_internal_memory.WorkRAM_on_board[address-0x02000000] = byte_0;
        memory_bus.general_internal_memory.WorkRAM_on_board[1+address-0x02000000] = byte_1;
        memory_bus.general_internal_memory.WorkRAM_on_board[2+address-0x02000000] = byte_2;
        memory_bus.general_internal_memory.WorkRAM_on_board[3+address-0x02000000] = byte_3;
    }
    else if (0x03000000 <= address && address<0x03007FFF) {
        // WRAM - On-chip Work RAM
        memory_bus.general_internal_memory.WorkRAM_on_chip[address-0x03000000] = byte_0;
        memory_bus.general_internal_memory.WorkRAM_on_chip[1+address-0x03000000] = byte_1;
        memory_bus.general_internal_memory.WorkRAM_on_chip[2+address-0x03000000] = byte_2;
        memory_bus.general_internal_memory.WorkRAM_on_chip[3+address-0x03000000] = byte_3;
    }
    else if (0x04000000 <= address && address<0x040003FE) {
        // I/O Registers
        memory_bus.general_internal_memory.IO_Registers[address-0x04000000] = byte_0;
        memory_bus.general_internal_memory.IO_Registers[1+address-0x04000000] = byte_1;
        memory_bus.general_internal_memory.IO_Registers[2+address-0x04000000] = byte_2;
        memory_bus.general_internal_memory.IO_Registers[3+address-0x04000000] = byte_3;
    }
    else if (0x05000000 <= address && address<0x050003FF) {
        // BG/OBJ Palette RAM
        memory_bus.internal_display_memory.BG_OBJ_Pallete[address-0x05000000] = byte_0;
        memory_bus.internal_display_memory.BG_OBJ_Pallete[1+address-0x05000000] = byte_1;
        memory_bus.internal_display_memory.BG_OBJ_Pallete[2+address-0x05000000] = byte_2;
        memory_bus.internal_display_memory.BG_OBJ_Pallete[3+address-0x05000000] = byte_3;
    }
    else if (0x06000000 <= address && address<0x06017FFF) {
        // VRAM - Video RAM
        memory_bus.internal_display_memory.VRAM[address-0x06000000] = byte_0;
        memory_bus.internal_display_memory.VRAM[1+address-0x06000000] = byte_1;
        memory_bus.internal_display_memory.VRAM[2+address-0x06000000] = byte_2;
        memory_bus.internal_display_memory.VRAM[3+address-0x06000000] = byte_3;
    }
    else if (0x07000000 <= address && address<0x070003FF) {
        // OAM - OBJ Attributes
        memory_bus.internal_display_memory.OAM_obj_attributes[address-0x07000000] = byte_0;
        memory_bus.internal_display_memory.OAM_obj_attributes[1+address-0x07000000] = byte_1;
        memory_bus.internal_display_memory.OAM_obj_attributes[2+address-0x07000000] = byte_2;
        memory_bus.internal_display_memory.OAM_obj_attributes[3+address-0x07000000] = byte_3;
    }
    else if (0x08000000 <= address && address<=0x09FFFFFF) {
        // Game Pak ROM/FlashROM wait state 0
        memory_bus.game_pak_memory.game_pak_ROM_slot0[address-0x08000000] = byte_0;
        memory_bus.game_pak_memory.game_pak_ROM_slot0[1+address-0x08000000] = byte_1;
        memory_bus.game_pak_memory.game_pak_ROM_slot0[2+address-0x08000000] = byte_2;
        memory_bus.game_pak_memory.game_pak_ROM_slot0[3+address-0x08000000] = byte_3;
    }
    else if (0x0A000000 <= address && address<=0x0BFFFFFF) {
        // Game Pak ROM/FlashROM wait state 1
        memory_bus.game_pak_memory.game_pak_ROM_slot1[address-0x0A000000] = byte_0;
        memory_bus.game_pak_memory.game_pak_ROM_slot1[1+address-0x0A000000] = byte_1;
        memory_bus.game_pak_memory.game_pak_ROM_slot1[2+address-0x0A000000] = byte_2;
        memory_bus.game_pak_memory.game_pak_ROM_slot1[3+address-0x0A000000] = byte_3;

    }
    else if (0x0C000000 <= address && address<=0x0DFFFFFF) {
        // Game Pak ROM/FlashROM wait state 2
        memory_bus.game_pak_memory.game_pak_ROM_slot2[address-0x0C000000] = byte_0;
        memory_bus.game_pak_memory.game_pak_ROM_slot2[1+address-0x0C000000] = byte_1;
        memory_bus.game_pak_memory.game_pak_ROM_slot2[2+address-0x0C000000] = byte_2;
        memory_bus.game_pak_memory.game_pak_ROM_slot2[3+address-0x0C000000] = byte_3;
    }
    else if (0x0E000000 <= address && address<=0x0E00FFFF) {
        // Game Pak SRAM
        memory_bus.game_pak_memory.game_pak_SRAM[address-0x0E000000] = byte_0;
        memory_bus.game_pak_memory.game_pak_SRAM[1+address-0x0E000000] = byte_1;
        memory_bus.game_pak_memory.game_pak_SRAM[2+address-0x0E000000] = byte_2;
        memory_bus.game_pak_memory.game_pak_SRAM[3+address-0x0E000000] = byte_3;
    }
}


/*
Tipagem Variavel:

    byte     = 0
    halfword = 1
    word     = 2
*/
void write_to_memory_via_databus(word_type address, word_type value, byte_type tipagem_da_variavel) {
    switch (tipagem_da_variavel) {
        case 0:
            write_to_memory_byte(address,(byte_type)(value & 0x000000FF));
            break;
        case 1:
            write_to_memory_halfword(address, (half_word_type)(value & 0x0000FFFF));
            break;
        case 2:
            write_to_memory_word(address, value);
            break;
    }
}

word_type read_from_memory_via_databus_byte(word_type address) {
    if (address<=0x00003FFF) {
        // WRAM - BIOS - System ROM
        return memory_bus.general_internal_memory.SystemROM[address];
    }
    if (0x02000000 <= address && address<=0x0203FFFF) {
        // WRAM - WRAM - On-board Work RAM
        return memory_bus.general_internal_memory.WorkRAM_on_board[address-0x02000000];
    }
    if (0x03000000 <= address && address<=0x03007FFF) {
        // WRAM - On-chip Work RAM
        return memory_bus.general_internal_memory.WorkRAM_on_chip[address-0x03000000];
    }
    if (0x04000000 <= address && address<=0x040003FE) {
        // I/O Registers
        return memory_bus.general_internal_memory.IO_Registers[address-0x04000000];
    }
    if (0x05000000 <= address && address<=0x050003FF) {
        // BG/OBJ Palette RAM
        return memory_bus.internal_display_memory.BG_OBJ_Pallete[address-0x05000000];
    }
    if (0x06000000 <= address && address<=0x06017FFF) {
        // VRAM - Video RAM
        return memory_bus.internal_display_memory.VRAM[address-0x06000000];
    }
    if (0x07000000 <= address && address<=0x070003FF) {
        // OAM - OBJ Attributes
        return memory_bus.internal_display_memory.OAM_obj_attributes[address-0x07000000];
    }
    if (0x08000000 <= address && address<=0x09FFFFFF) {
        // Game Pak ROM/FlashROM wait state 0
        return memory_bus.game_pak_memory.game_pak_ROM_slot0[address-0x08000000];
    }
    if (0x0A000000 <= address && address<=0x0BFFFFFF) {
        // Game Pak ROM/FlashROM wait state 1
        return memory_bus.game_pak_memory.game_pak_ROM_slot1[address-0x0A000000];
    }
    if (0x0C000000 <= address && address<=0x0DFFFFFF) {
        // Game Pak ROM/FlashROM wait state 2
        return memory_bus.game_pak_memory.game_pak_ROM_slot2[address-0x0C000000];
    }
    if (0x0E000000 <= address && address<=0x0E00FFFF) {
        // Game Pak SRAM
        return memory_bus.game_pak_memory.game_pak_SRAM[address-0x0E000000];
    }
    return  0;
}


//              0x1122
//         0x22         0x11
//          ^             ^
//       byte_0        byte_1
word_type read_from_memory_via_databus_halfword(word_type address) {
    byte_type byte_0 = 0, byte_1 = 0;
    word_type return_value;
    if (address<=0x00003FFF) {
    // WRAM - BIOS - System ROM
        byte_0 = memory_bus.general_internal_memory.SystemROM[address];
        byte_1 = memory_bus.general_internal_memory.SystemROM[address + 1];
    }
    if (0x02000000 <= address && address<=0x0203FFFF) {
        // WRAM - WRAM - On-board Work RAM
        byte_0 = memory_bus.general_internal_memory.WorkRAM_on_board[address-0x02000000];
        byte_1 = memory_bus.general_internal_memory.WorkRAM_on_board[address-0x02000000 + 1];
    }
    if (0x03000000 <= address && address<=0x03007FFF) {
        // WRAM - On-chip Work RAM
        byte_0 = memory_bus.general_internal_memory.WorkRAM_on_chip[address-0x03000000];
        byte_1 = memory_bus.general_internal_memory.WorkRAM_on_chip[address-0x03000000 + 1];
    }
    if (0x04000000 <= address && address<=0x040003FE) {
        // I/O Registers
        byte_0 = memory_bus.general_internal_memory.IO_Registers[address-0x04000000];
        byte_1 = memory_bus.general_internal_memory.IO_Registers[address-0x04000000 + 1];
    }
    if (0x05000000 <= address && address<=0x050003FF) {
        // BG/OBJ Palette RAM
        byte_0 = memory_bus.internal_display_memory.BG_OBJ_Pallete[address-0x05000000];
        byte_1 = memory_bus.internal_display_memory.BG_OBJ_Pallete[address-0x05000000 + 1];
    }
    if (0x06000000 <= address && address<=0x06017FFF) {
        // VRAM - Video RAM
        byte_0 = memory_bus.internal_display_memory.VRAM[address-0x06000000];
        byte_1 = memory_bus.internal_display_memory.VRAM[address-0x06000000 + 1];
    }
    if (0x07000000 <= address && address<=0x070003FF) {
        // OAM - OBJ Attributes
        byte_0 = memory_bus.internal_display_memory.OAM_obj_attributes[address-0x07000000];
        byte_1 = memory_bus.internal_display_memory.OAM_obj_attributes[address-0x07000000 + 1];
    }
    if (0x08000000 <= address && address<=0x09FFFFFF) {
        // Game Pak ROM/FlashROM wait state 0
        byte_0 = memory_bus.game_pak_memory.game_pak_ROM_slot0[address-0x08000000];
        byte_1 = memory_bus.game_pak_memory.game_pak_ROM_slot0[address-0x08000000 + 1];
    }
    if (0x0A000000 <= address && address<=0x0BFFFFFF) {
        // Game Pak ROM/FlashROM wait state 1
        byte_0 = memory_bus.game_pak_memory.game_pak_ROM_slot1[address-0x0A000000];
        byte_1 = memory_bus.game_pak_memory.game_pak_ROM_slot1[address-0x0A000000 + 1];
    }
    if (0x0C000000 <= address && address<=0x0DFFFFFF) {
        // Game Pak ROM/FlashROM wait state 2
        byte_0 = memory_bus.game_pak_memory.game_pak_ROM_slot2[address-0x0C000000];
        byte_1 = memory_bus.game_pak_memory.game_pak_ROM_slot2[address-0x0C000000 + 1];
    }
    if (0x0E000000 <= address && address<=0x0E00FFFF) {
        // Game Pak SRAM
        byte_0 = memory_bus.game_pak_memory.game_pak_SRAM[address-0x0E000000];
        byte_1 = memory_bus.game_pak_memory.game_pak_SRAM[address-0x0E000000 + 1];
    }
    return_value = ((word_type)(byte_1<<8) | (word_type)byte_0);
    return  return_value;
}

word_type read_from_memory_via_databus_word(word_type address) {
    byte_type byte_0 = 0, byte_1 = 0, byte_2 = 0, byte_3 = 0;
    word_type return_value;
    if (address<=0x00003FFF) {
    // WRAM - BIOS - System ROM
        byte_0 = memory_bus.general_internal_memory.SystemROM[address];
        byte_1 = memory_bus.general_internal_memory.SystemROM[address + 1];
        byte_2 = memory_bus.general_internal_memory.SystemROM[address + 2];
        byte_3 = memory_bus.general_internal_memory.SystemROM[address + 3];
    }
    if (0x02000000 <= address && address<=0x0203FFFF) {
        // WRAM - WRAM - On-board Work RAM
        byte_0 = memory_bus.general_internal_memory.WorkRAM_on_board[address-0x02000000];
        byte_1 = memory_bus.general_internal_memory.WorkRAM_on_board[address-0x02000000 + 1];
        byte_2 = memory_bus.general_internal_memory.WorkRAM_on_board[address-0x02000000 + 2];
        byte_3 = memory_bus.general_internal_memory.WorkRAM_on_board[address-0x02000000 + 3];
    }
    if (0x03000000 <= address && address<=0x03007FFF) {
        // WRAM - On-chip Work RAM
        byte_0 = memory_bus.general_internal_memory.WorkRAM_on_chip[address-0x03000000];
        byte_1 = memory_bus.general_internal_memory.WorkRAM_on_chip[address-0x03000000 + 1];
        byte_2 = memory_bus.general_internal_memory.WorkRAM_on_chip[address-0x03000000 + 2];
        byte_3 = memory_bus.general_internal_memory.WorkRAM_on_chip[address-0x03000000 + 3];
    }
    if (0x04000000 <= address && address<=0x040003FE) {
        // I/O Registers
        byte_0 = memory_bus.general_internal_memory.IO_Registers[address-0x04000000];
        byte_1 = memory_bus.general_internal_memory.IO_Registers[address-0x04000000 + 1];
        byte_2 = memory_bus.general_internal_memory.IO_Registers[address-0x04000000 + 2];
        byte_3 = memory_bus.general_internal_memory.IO_Registers[address-0x04000000 + 3];
    }
    if (0x05000000 <= address && address<=0x050003FF) {
        // BG/OBJ Palette RAM
        byte_0 = memory_bus.internal_display_memory.BG_OBJ_Pallete[address-0x05000000];
        byte_1 = memory_bus.internal_display_memory.BG_OBJ_Pallete[address-0x05000000 + 1];
        byte_2 = memory_bus.internal_display_memory.BG_OBJ_Pallete[address-0x05000000 + 2];
        byte_3 = memory_bus.internal_display_memory.BG_OBJ_Pallete[address-0x05000000 + 3];
    }
    if (0x06000000 <= address && address<=0x06017FFF) {
        // VRAM - Video RAM
        byte_0 = memory_bus.internal_display_memory.VRAM[address-0x06000000];
        byte_1 = memory_bus.internal_display_memory.VRAM[address-0x06000000 + 1];
        byte_2 = memory_bus.internal_display_memory.VRAM[address-0x06000000 + 2];
        byte_3 = memory_bus.internal_display_memory.VRAM[address-0x06000000 + 3];
    }
    if (0x07000000 <= address && address<=0x070003FF) {
        // OAM - OBJ Attributes
        byte_0 = memory_bus.internal_display_memory.OAM_obj_attributes[address-0x07000000];
        byte_1 = memory_bus.internal_display_memory.OAM_obj_attributes[address-0x07000000 + 1];
        byte_2 = memory_bus.internal_display_memory.OAM_obj_attributes[address-0x07000000 + 2];
        byte_3 = memory_bus.internal_display_memory.OAM_obj_attributes[address-0x07000000 + 3];
    }
    if (0x08000000 <= address && address<=0x09FFFFFF) {
        // Game Pak ROM/FlashROM wait state 0
        byte_0 = memory_bus.game_pak_memory.game_pak_ROM_slot0[address-0x08000000];
        byte_1 = memory_bus.game_pak_memory.game_pak_ROM_slot0[address-0x08000000 + 1];
        byte_2 = memory_bus.game_pak_memory.game_pak_ROM_slot0[address-0x08000000 + 2];
        byte_3 = memory_bus.game_pak_memory.game_pak_ROM_slot0[address-0x08000000 + 3];
    }
    if (0x0A000000 <= address && address<=0x0BFFFFFF) {
        // Game Pak ROM/FlashROM wait state 1
        byte_0 = memory_bus.game_pak_memory.game_pak_ROM_slot1[address-0x0A000000];
        byte_1 = memory_bus.game_pak_memory.game_pak_ROM_slot1[address-0x0A000000 + 1];
        byte_2 = memory_bus.game_pak_memory.game_pak_ROM_slot1[address-0x0A000000 + 2];
        byte_3 = memory_bus.game_pak_memory.game_pak_ROM_slot1[address-0x0A000000 + 3];
    }
    if (0x0C000000 <= address && address<=0x0DFFFFFF) {
        // Game Pak ROM/FlashROM wait state 2
        byte_0 = memory_bus.game_pak_memory.game_pak_ROM_slot2[address-0x0C000000];
        byte_1 = memory_bus.game_pak_memory.game_pak_ROM_slot2[address-0x0C000000 + 1];
        byte_2 = memory_bus.game_pak_memory.game_pak_ROM_slot2[address-0x0C000000 + 2];
        byte_3 = memory_bus.game_pak_memory.game_pak_ROM_slot2[address-0x0C000000 + 3];
    }
    if (0x0E000000 <= address && address<=0x0E00FFFF) {
        // Game Pak SRAM
        byte_0 = memory_bus.game_pak_memory.game_pak_SRAM[address-0x0E000000];
        byte_1 = memory_bus.game_pak_memory.game_pak_SRAM[address-0x0E000000 + 1];
        byte_2 = memory_bus.game_pak_memory.game_pak_SRAM[address-0x0E000000 + 2];
        byte_3 = memory_bus.game_pak_memory.game_pak_SRAM[address-0x0E000000 + 3];
    }
    return_value = (((word_type)(byte_3)<<24) | ((word_type)(byte_2)<<16) | (word_type)((byte_1)<<8) |(word_type) byte_0);
    return  return_value;
}

word_type read_from_memory_via_databus(word_type address, byte_type tipagem_da_variavel) {
    switch (tipagem_da_variavel) {
        case 0:
            return read_from_memory_via_databus_byte(address);
        case 1:
            return read_from_memory_via_databus_halfword(address);
        case 2:
            return read_from_memory_via_databus_word(address);
    }
}
// TODO: Evitar loop de ~234M iteracoes; zerar a struct memory_bus diretamente.
void startup_sequence_memory() {
    for (int i = 0; i < 0x0E00FFFF; i++) write_to_memory_via_databus(i,0, 0);
}