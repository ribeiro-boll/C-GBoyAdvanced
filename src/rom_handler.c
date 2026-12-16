// Created by bolota on 14/12/2026.

#include <stdio.h>

#include "include/memory.h"
// .gba file
void read_rom(char* path) {
    printf("path: %s\n",path);
    FILE *fl_ptr = fopen(path, "rb");
    if (fl_ptr == NULL) return;
    int game_rom_lenght = 0;
    int curr_variable = getc(fl_ptr);
    word_type start_addr = 0x08000000;
    while (curr_variable != EOF) {
        game_rom_lenght++;
        write_to_memory_via_databus(start_addr,curr_variable,0);
        curr_variable = getc(fl_ptr);
        start_addr++;
    }
    printf("curr last addr: 0x%x | Game lenght in bytes: %d\n",start_addr, game_rom_lenght);
}

// .gbaTest test file
void read_test_rom(char* path) {
    for (int i = 0x08000000;i < 0x09000000; i++)write_to_memory_via_databus(i,0,0);
    printf("path: %s\n",path);
    FILE *fl_ptr = fopen(path, "rb");
    if (fl_ptr == NULL) return;
    int game_rom_lenght = 0;
    int curr_variable = getc(fl_ptr);
    word_type start_addr = 0x08000000;
    while (curr_variable != EOF) {
        game_rom_lenght++;
        write_to_memory_via_databus(start_addr,curr_variable,0);
        curr_variable = getc(fl_ptr);
        start_addr++;
    }
    printf("curr last addr: 0x%x | Game lenght in bytes: %d\n",start_addr, game_rom_lenght);
}

// raw text test file
void read_string_test_rom(char* binaries, int size) {
    for (int i = 0x08000000; i < 0x09000000; i++) write_to_memory_via_databus(i,0,0);
    int game_rom_lenght = 0;
    word_type start_addr = 0x08000000;
    for (int i = 0; i < size; i++) write_to_memory_via_databus(0x08000000 + i, binaries[i], 0);
    printf("curr last addr: 0x%x | Game lenght in bytes: %d\n",start_addr, game_rom_lenght);
}