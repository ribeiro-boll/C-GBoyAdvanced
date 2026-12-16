//
// Created by bolota on 14/12/2026.
//

#ifndef C_GBOYADVANCED_ROM_HANDLER_H
#define C_GBOYADVANCED_ROM_HANDLER_H
#include <memory.h>
#include <stdio.h>
void read_rom(char* path);

// .gbaTest test file
void read_test_rom(char* path);

// raw text test file
void read_string_test_rom(char* binaries);
#endif //C_GBOYADVANCED_ROM_HANDLER_H
