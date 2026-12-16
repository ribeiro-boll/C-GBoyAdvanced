# C-GBoyAdvanced

![C11](https://img.shields.io/badge/C-11-00599C?style=flat&logo=c&logoColor=white)
![License: GPL-3.0](https://img.shields.io/badge/License-GPLv3-blue.svg)
![Architecture: ARM7TDMI / GBA](https://img.shields.io/badge/Architecture-ARM7TDMI%20%2F%20GBA-5C2D91)
![Status: In Development](https://img.shields.io/badge/Status-In%20Development-yellow)

**Language / Idioma:** [English](#lang-en) | [Português](#lang-pt)

---

<a id="lang-en"></a>

## English

Game Boy Advance (**ARM7TDMI**) emulator written in **C11**, focused on the practical study of computer architecture, 32-bit ARM instruction decoding, and GBA memory bus organization. In its current stage, the executable initializes CPU and memory state via `startup_sequence()` and executes the internal C test suite (`run_arm_current_test_suite()`).

> [!NOTE]
> **AI Usage:** AI tools in this repository are used strictly for conceptual Q&A/review support and technical documentation automation (Notion Technical Wiki and maintenance of this `README.md`), without automatic generation of emulator source code. All C source code is written manually by the author.

> [!IMPORTANT]
> **Educational & Legal Disclaimer:** This project is for strictly educational purposes. This repository does not contain or distribute ROMs, BIOS files, or any copyrighted material, and has no affiliation with or endorsement by Nintendo. **Game Boy Advance** is a registered trademark of Nintendo.

### Table of Contents

- [Overview and About the Project](#overview-and-about-the-project)
- [Core Modules and Subsystem Status](#core-modules-and-subsystem-status)
- [Repository Structure](#repository-structure)
- [How to Build and Run](#how-to-build-and-run)
- [Summary Roadmap](#summary-roadmap)
- [Inner Workings](#inner-workings)
  - [End-to-End Execution Flow](#end-to-end-execution-flow)
  - [ARM7TDMI CPU and Register Banks](#arm7tdmi-cpu-and-register-banks)
  - [ARM Decode Pipeline, Condition Checking, and Barrel Shifter](#arm-decode-pipeline-condition-checking-and-barrel-shifter)
  - [GBA Memory Bus and Address Map](#gba-memory-bus-and-address-map)
  - [Test Suite Architecture](#test-suite-architecture)
  - [Current Design Decisions and Known Limitations](#current-design-decisions-and-known-limitations)
- [License](#license)

---

### Overview and About the Project

**C-GBoyAdvanced** separates processor state, instruction decoding, memory bus routing, and automated verification into distinct C11 modules:

- **CPU Core (`core_cpu`):** ARM7TDMI register banks across operating modes, status registers (`CPSR`/`SPSR`), and condition flags (`N`, `Z`, `C`, `V`).
- **ARM Decoder (`arm_opcode_handler`):** condition verification, cascading opcode decoding, barrel shifter, and execution of implemented 32-bit ARM instruction families (`Data Processing`, `Multiply`, `Single/Halfword/Signed Transfer`, `Swap`).
- **Memory Bus (`memory`):** byte-addressable little-endian GBA physical address-range mapping (`byte`, `halfword`, `word`) from BIOS (`0x00000000`) through Game Pak SRAM (`0x0E00FFFF`).
- **Test Suite (`tests_suit`):** 8 active unit and integration test groups validating the memory bus, ARM instructions, and CPU register banking.
- **Headers & Glossary (`headers`, `glossary`):** shared fixed-width types, CPU mode/register constants, and system startup orchestration.

---

### Core Modules and Subsystem Status

| Subsystem | Current Status | Key Files |
| --- | --- | --- |
| **CPU (ARM7TDMI)** | In progress (`CPU_Agregator`, banked registers per mode, `N`/`Z`/`C`/`V` flags, `CPSR`/`SPSR`) | `include/core_cpu.h`, `src/core_cpu.c` |
| **ARM Decoder (32-bit)** | Partial (Data Processing 16 opcodes, Multiply/Long, Single/Halfword/Signed Transfer, Swap; remaining families stubbed) | `include/arm_opcode_handler.h`, `src/arm_opcode_handler.c` |
| **Memory Bus & Map** | In progress (11 byte-addressable little-endian GBA regions in `MemoryGroup`; byte/halfword/word databus API) | `include/memory.h`, `src/memory.c` |
| **Test Suite** | Active (8 unit/integration test groups in C, including `run_memory_bus_tests()`) | `include/tests_suit.h`, `src/tests_suit.c` |
| **THUMB / Fetch Loop / PPU / ROM Loader** | Not started (`binaries/` empty) | — |

---

### Repository Structure

```text
C-GBoyAdvanced/
├── binaries/                  # Reserved for local BIOS/ROM binaries (empty in repository)
├── include/
│   ├── arm_opcode_handler.h   # ARM 32-bit decoder and demo() prototypes
│   ├── core_cpu.h             # ARM7TDMI structs, register banks, CPSR/SPSR & flag APIs
│   ├── glossary.h             # Fixed-width typedefs, CPU mode & register constants
│   ├── headers.h              # Aggregator header and startup_sequence() prototype
│   ├── memory.h               # GBA memory structs and databus read/write declarations
│   └── tests_suit.h           # ARM & CPU base test suite interface
├── src/
│   ├── arm_opcode_handler.c   # Condition checker, barrel shifter, ARM opcode handlers & demo()
│   ├── core_cpu.c             # CPU initialization, register banking, mode & flag logic
│   ├── headers.c              # startup_sequence() invoking CPU and memory init
│   ├── main.c                 # Entry point calling startup_sequence() and demo()
│   ├── memory.c               # GBA address-range routing and memory_bus initialization
│   └── tests_suit.c           # Active test runners executed via run_arm_current_test_suite()
├── CMakeLists.txt             # Optional local CMake 4.2 / C11 build configuration
├── LICENSE                    # GNU General Public License v3.0 (GPL-3.0)
└── README.md                  # Bilingual repository documentation
```

---

### How to Build and Run

#### Requirements
- C11-compatible compiler (`gcc` or `clang`).
- **x86 / x86_64 host:** `src/arm_opcode_handler.c` currently uses GCC/Clang x86 inline assembly (`SHL`, `SHR`, `SAR`, `ROR`) in barrel shifter operations and unaligned word rotation (`align_word()`, `handle_SWP()`).

#### Direct GCC Build
```bash
gcc -std=c11 -I. src/main.c src/headers.c src/core_cpu.c src/memory.c src/arm_opcode_handler.c src/tests_suit.c -o C_GBoyAdvanced
./C_GBoyAdvanced
```

#### Via CMake (optional, using local `CMakeLists.txt`)
```bash
cmake -S . -B build
cmake --build build
./build/C_GBoyAdvanced
```

On execution, `main()` runs `startup_sequence()` followed by `demo()`, which invokes `run_arm_current_test_suite()`.

---

### Summary Roadmap

- **CPU & Memory:** complete `startup_sequence_cpu()` bank zeroing and `CPSR` mode sync, change THUMB register accessors to 32-bit `word_type`, fix `transfer_registers_on_mode_change()`, refactor `memory.c` region decoding (`switch (address >> 24)`), tighten halfword/word region end-bounds checks, and add fast `memset`-style reset in `startup_sequence_memory()`.
- **32-bit ARM Set:** implement stubbed families (`MRS`/`MSR`, `BX`, `LDM`/`STM`, `B`/`BL`, `SWI`), fix post-indexing `effective_base` in `handle_LDRB_signed()` (and `REG_PC` offset handling in `handle_STRB()`/`handle_STRHW()`), replace x86 inline assembly with portable C11, and enable the remaining test groups in `tests_suit.c`.
- **Execution & Emulation:** implement the 16-bit **THUMB** decoder, continuous fetch/decode/execute loop with pipeline `PC` offset, BIOS/ROM loader, and GBA peripherals (PPU, DMA, Timers, APU, Input, Interrupts).

---

### Inner Workings

#### End-to-End Execution Flow

```text
main() [src/main.c]
  ├── startup_sequence() [src/headers.c]
  │     ├── startup_sequence_cpu()    -> resets CPU mode, CPSR, PC, Thumb flag, SPSRs
  │     └── startup_sequence_memory() -> currently no-op (relies on static zero-init of memory_bus)
  └── demo() [src/arm_opcode_handler.c]
        └── run_arm_current_test_suite() [src/tests_suit.c]
              └── instruction_processing(word_type instruction)
                    ├── instruction_condition_verifier() -> evaluates bits [31:28] vs CPSR
                    └── arm_instruction_bus()            -> cascading mask decode -> handler
                          ├── core_cpu (read/write registers, flags, SPSR/CPSR)
                          └── memory_bus (read/write via databus)
```

`include/glossary.h` defines the shared base types (`byte_type` = `uint8_t`, `half_word_type` = `uint16_t`, `word_type` = `uint32_t`, `double_word_type` = `uint64_t`, and signed equivalents), register indices (`REG_SP`=13, `REG_LR`=14, `REG_PC`=15, `REG_CPSR`=16, `REG_SPSR`=17), and ARM mode encodings (`SYSTEM` `0x1F`, `FIQ` `0x11`, `SUPERVISOR` `0x13`, `ABORT` `0x17`, `IRQ` `0x12`, `UNDEFINED` `0x1B`).

#### ARM7TDMI CPU and Register Banks

The active processor state lives in `CPU_Agregator cpu;` (`src/core_cpu.c`), while an older `CPU_bus` struct remains declared in `include/core_cpu.h` (commented out in `src/core_cpu.c`).

| Mode | `curr_mode` Index | `R0..R7` | `R8..R12` | `R13 (SP)` / `R14 (LR)` | `R15 (PC)` | `SPSR` |
| --- | --- | --- | --- | --- | --- | --- |
| User / System | `0` | Shared | Shared | `reg_0_to_14_user[13..14]` | `curr_PC` | — |
| FIQ | `1` | Shared | `fiq_registers.reg_8_to_14[0..4]` | `fiq_registers.reg_8_to_14[5..6]` | `curr_PC` | `fiq_registers.SPSR` |
| Supervisor | `2` | Shared | Shared | `svc_registers.reg_13_14[0..1]` | `curr_PC` | `svc_registers.SPSR` |
| Abort | `3` | Shared | Shared | `abt_registers.reg_13_14[0..1]` | `curr_PC` | `abt_registers.SPSR` |
| IRQ | `4` | Shared | Shared | `irq_registers.reg_13_14[0..1]` | `curr_PC` | `irq_registers.SPSR` |
| Undefined | `5` | Shared | Shared | `und_registers.reg_13_14[0..1]` | `curr_PC` | `und_registers.SPSR` |

- **Status Flags (`CPSR`):** `N` (bit 31), `Z` (bit 30), `C` (bit 29), and `V` (bit 28) are toggled via `flip_flag_N/Z/C/V(bool)` and queried via `is_flag_N/Z/C/V_on()`.
- **Public Register & Status API:** `startup_sequence_cpu()`, `write_to_register()`, `read_register()`, `write_to_register_thumb()`, `read_register_thumb()`, `write_SPSR_to_CPSR()`, and `transfer_registers_on_mode_change()`.

#### ARM Decode Pipeline, Condition Checking, and Barrel Shifter

1. **Condition Verification:** `instruction_condition_verifier()` extracts bits `31..28` via `get_cond_value()` and evaluates all 15 valid ARM condition codes (`0000 EQ` through `1110 AL`) against `CPSR` flags (`N`, `Z`, `C`, `V`).
2. **Cascading Opcode Dispatch:** When the condition passes, `arm_instruction_bus()` evaluates bit masks **from most restrictive to most general** so narrower encodings (`MRS`/`MSR`, `BX`, `MUL`/`MLA`, Multiply Long, Halfword/Signed Transfer, `SWP`/`SWPB`) match before the broader `Data Processing` (`00xx`) mask at the end.
3. **Barrel Shifter & Unaligned Word Rotation:**
   - `handle_sencond_opperand()` decodes Data Processing `Operand2`: bit 25 = `1` rotates an 8-bit immediate right by `rotate * 2`; bit 25 = `0` reads `Rm` and applies immediate or register `Rs` shift (`00 LSL`, `01 LSR`, `10 ASR`, `11 ROR`/`RRX`), updating `N`/`Z`/`C` when `S=1`.
   - `handle_sencond_opperand_register()` performs register-offset shifts for load/store instructions without modifying `CPSR` flags.
   - `align_word()` rotates unaligned 32-bit word loads right by `(address & 3) * 8` bits.

| ARM Family | Status | Main Handlers | Notes |
| --- | --- | --- | --- |
| Data Processing (16 opcodes) | Implemented | `arm_instruction_data_processing_opcodes_bus`, `handle_AND`..`handle_MVN` | Covers `AND`, `EOR`, `SUB`, `RSB`, `ADD`, `ADC`, `SBC`, `RSC`, `TST`, `TEQ`, `CMP`, `CMN`, `ORR`, `MOV`, `BIC`, `MVN` |
| Multiply & Multiply Long | Implemented | `handle_multiply_common`, `handle_multiply_long` | `MUL`, `MLA`, `UMULL`, `UMLAL`, `SMULL`, `SMLAL` |
| Single Data Transfer | Implemented | `handle_STR`, `handle_LDR`, `handle_STRB`, `handle_LDRB`, `align_word` | Pre/post-indexing, up/down, write-back, unaligned word rotation |
| Halfword & Signed Transfer | Implemented | `handle_STRHW`, `handle_LDRHW`, `handle_LDR_HW_signed`, `handle_LDRB_signed` | Immediate and register offset variants |
| Single Data Swap | Implemented | `handle_SWP`, `handle_SWPB` | Word and byte memory-register swap |
| `MRS`/`MSR`, `BX`, `LDM`/`STM`, `B`/`BL`, `SWI` | Stub (`printf`) | `arm_instruction_bus`, `handle_PSR_*`, `handle_BranchEx`, `handle_Block_Transfer`, `handle_Branch_Link`, `handle_Sys_Interrupt` | Log mnemonic name and return `0` |
| Coprocessor / Undefined | Logged | `arm_instruction_bus` | Logs undefined status (coprocessors are undefined on GBA) |

#### GBA Memory Bus and Address Map

`MemoryGroup memory_bus;` (`src/memory.c`) groups `GeneralInternalMemory`, `InternalDisplayMemory`, and `GamePakMemory` using `byte_type` arrays stored in little-endian order. Access goes through `write_to_memory_via_databus(address, value, tipagem_da_variavel)` and `read_from_memory_via_databus(address, tipagem_da_variavel)` (`0` = byte, `1` = halfword, `2` = word; unmapped reads return `0`):

| Address Range | GBA Region | `MemoryGroup` Field | Declared Capacity |
| --- | --- | --- | --- |
| `0x00000000`–`0x00003FFF` | BIOS — System ROM | `general_internal_memory.SystemROM` | `16 * 1024` bytes |
| `0x02000000`–`0x0203FFFF` | WRAM — On-board (EWRAM) | `general_internal_memory.WorkRAM_on_board` | `256 * 1024` bytes |
| `0x03000000`–`0x03007FFF` | WRAM — On-chip (IWRAM) | `general_internal_memory.WorkRAM_on_chip` | `32 * 1024` bytes |
| `0x04000000`–`0x040003FE` | I/O Registers | `general_internal_memory.IO_Registers` | `0x400` bytes |
| `0x05000000`–`0x050003FF` | BG/OBJ Palette RAM | `internal_display_memory.BG_OBJ_Pallete` | `1024` bytes |
| `0x06000000`–`0x06017FFF` | VRAM — Video RAM | `internal_display_memory.VRAM` | `96 * 1024` bytes |
| `0x07000000`–`0x070003FF` | OAM — OBJ Attributes | `internal_display_memory.OAM_obj_attributes` | `1024` bytes |
| `0x08000000`–`0x09FFFFFF` | Game Pak ROM (Wait State 0) | `game_pak_memory.game_pak_ROM_slot0` | `0x02000000` bytes |
| `0x0A000000`–`0x0BFFFFFF` | Game Pak ROM (Wait State 1) | `game_pak_memory.game_pak_ROM_slot1` | `0x02000000` bytes |
| `0x0C000000`–`0x0DFFFFFF` | Game Pak ROM (Wait State 2) | `game_pak_memory.game_pak_ROM_slot2` | `0x02000000` bytes |
| `0x0E000000`–`0x0E00FFFF` | Game Pak SRAM | `game_pak_memory.game_pak_SRAM` | `0x10000` bytes |

#### Test Suite Architecture

`run_arm_current_test_suite()` (`src/tests_suit.c`) runs 8 active C test suites directly against `instruction_processing()` and `core_cpu` / `memory_bus` state, controlled by `ARM_TEST_PRINT_PASSES` and `ARM_TEST_PAUSE_ON_FAIL` (currently `1`):

- **Active suites:** `run_data_processing_tests()` (`run_data_processing_torture_tests()`), `run_multiply_tests()`, `run_memory_bus_tests()`, `run_single_transfer_tests()`, `run_halfword_signed_transfer_tests()`, `run_unaligned_word_transfer_tests()`, `run_swap_tests()`, and `run_cpu_base_tests()`.
- **Commented future suites:** `run_psr_tests()`, `run_bx_tests()`, `run_block_transfer_tests()`, `run_branch_tests()`, and `run_swi_tests()`.

#### Current Design Decisions and Known Limitations

- **x86 Inline Assembly:** `handle_sencond_opperand_register()`, `handle_sencond_opperand()`, `align_word()`, and `handle_SWP()` use GCC/Clang x86 inline assembly (`SHL`, `SHR`, `SAR`, `ROR`), restricting host builds to x86/x86_64 until replaced with portable C11.
- **Barrel Shifter Side Effects & DP Handlers:** `handle_sencond_opperand()` mutates `N`/`Z`/`C` directly when `S=1` instead of returning a value + carry pair; `handle_AND`..`handle_MVN` are typed as `byte_type` without `return` on every path, and `write_SPSR_to_CPSR()` on `S=1` with `RD == REG_PC` is only checked in `handle_AND()`.
- **Post-Indexing & `PC` Store Edge Cases:** `handle_LDRB_signed()` still reads via `effective_base` (computed from `address_com_offset`) before checking `is_pre_indexing`; `handle_STRB()` and `handle_STRHW()` add `+ 12` after truncating `RD` to `byte_type`/`half_word_type` when `RD == REG_PC`.
- **CPU Pending Items (`src/core_cpu.c`, `include/glossary.h`):** `startup_sequence_cpu()` does not zero register arrays, does not sync `CPSR` mode bits, and duplicates `abt_registers.SPSR = 0`; `write_to_register_thumb()`/`read_register_thumb()` use 16-bit `half_word_type` instead of 32-bit `word_type`; `transfer_registers_on_mode_change()` ignores `new_selected_mode` and compares `curr_mode` (`0..5`) against `SYSTEM` (`0x1F`); `*_internal_order` constants (`SUPERVISOR_internal_order`, `ABORT_internal_order`, `IRQ_internal_order`, `UNDEFINED_internal_order`) hold hex `CPSR` bits instead of indices `2..5`.
- **Memory Bus Pending Items (`include/memory.h`, `src/memory.c`):** `memory.c` still dispatches regions via repeated `if` chains (marked `TODO` for `switch (address >> 24)`), lacks a `default` return in `read_from_memory_via_databus()`, has asymmetric end-bounds checks on halfword/word access near region boundaries, and comments out the body of `startup_sequence_memory()`.
- **Unimplemented Emulation Layers:** no continuous fetch/decode/execute loop, 3-stage pipeline `PC` offset (`PC+8`), THUMB decoder, BIOS/ROM loader, or hardware peripherals (PPU, APU, DMA, Timers, Interrupts).

---

<a id="lang-pt"></a>

## Português

Emulador de **Game Boy Advance (ARM7TDMI)** escrito em **C11**, focado no estudo prático de arquitetura de computadores, decodificação de instruções ARM de 32 bits e organização do barramento de memória do GBA. No estágio atual, o executável inicializa a CPU e a memória via `startup_sequence()` e executa a suíte interna de testes em C (`run_arm_current_test_suite()`).

> [!NOTE]
> **Uso de IA:** neste repositório, ferramentas de IA são utilizadas estritamente como apoio conceitual/tira-dúvidas e na automação da documentação técnica (Wiki no Notion e manutenção deste `README.md`), sem geração automática do código-fonte do emulador. Todo o código-fonte em C é escrito manualmente pelo autor.

> [!IMPORTANT]
> **Aviso Educacional e Legal:** este projeto tem fins estritamente educacionais. O repositório não contém nem distribui ROMs, BIOS ou qualquer material protegido por direitos autorais, e não possui afiliação ou vínculo com a Nintendo. **Game Boy Advance** é marca registrada da Nintendo.

### Índice

- [Visão Geral e Sobre o Projeto](#visão-geral-e-sobre-o-projeto)
- [Núcleos e Status dos Subsistemas](#núcleos-e-status-dos-subsistemas)
- [Estrutura do Repositório](#estrutura-do-repositório)
- [Como Compilar e Executar](#como-compilar-e-executar)
- [Roadmap Resumido](#roadmap-resumido)
- [Funcionamento Interno](#funcionamento-interno)
  - [Fluxo de Execução Ponta a Ponta](#fluxo-de-execução-ponta-a-ponta)
  - [CPU ARM7TDMI e Bancos de Registradores](#cpu-arm7tdmi-e-bancos-de-registradores)
  - [Pipeline de Decodificação ARM, Verificação de Condições e Barrel Shifter](#pipeline-de-decodificação-arm-verificação-de-condições-e-barrel-shifter)
  - [Barramento e Mapa de Memória do GBA](#barramento-e-mapa-de-memória-do-gba)
  - [Arquitetura da Suíte de Testes](#arquitetura-da-suíte-de-testes)
  - [Decisões Atuais e Limitações Conhecidas](#decisões-atuais-e-limitações-conhecidas)
- [Licença](#license)

---

### Visão Geral e Sobre o Projeto

O **C-GBoyAdvanced** separa o estado do processador, a decodificação de instruções, o roteamento do barramento de memória e a suíte de verificação em módulos C11 independentes:

- **Núcleo da CPU (`core_cpu`):** bancos de registradores da ARM7TDMI por modo de operação, registradores de status (`CPSR`/`SPSR`) e flags de condição (`N`, `Z`, `C`, `V`).
- **Decodificador ARM (`arm_opcode_handler`):** avaliação de condições, decodificação em cascata de instruções ARM de 32 bits, barrel shifter e handlers das famílias já implementadas (`Data Processing`, `Multiply`, `Single/Halfword/Signed Transfer`, `Swap`).
- **Barramento & Memória (`memory`):** mapeamento endereçável a byte em Little-Endian (`byte`, `halfword`, `word`) das regiões físicas do GBA, da BIOS (`0x00000000`) à SRAM do Game Pak (`0x0E00FFFF`).
- **Suíte de Testes (`tests_suit`):** 8 grupos ativos de testes unitários e integrados em C para validar o barramento de memória, instruções ARM e bancos de registradores da CPU.
- **Headers & Glossário (`headers`, `glossary`):** tipos de largura fixa compartilhados, constantes de modos/registradores e orquestração da sequência de arranque.

---

### Núcleos e Status dos Subsistemas

| Subsistema | Estado Atual | Arquivos Principais |
| --- | --- | --- |
| **CPU (ARM7TDMI)** | Em evolução (`CPU_Agregator`, bancos por modo, flags `N`/`Z`/`C`/`V`, `CPSR`/`SPSR`) | `include/core_cpu.h`, `src/core_cpu.c` |
| **Decoder ARM (32-bit)** | Parcial (Data Processing 16 opcodes, Multiply/Long, Single/Halfword/Signed Transfer, Swap; demais famílias em stub) | `include/arm_opcode_handler.h`, `src/arm_opcode_handler.c` |
| **Barramento & Memória** | Em evolução (11 regiões em Little-Endian endereçáveis a byte em `MemoryGroup`; API `byte`/`halfword`/`word`) | `include/memory.h`, `src/memory.c` |
| **Suíte de Testes** | Ativa (8 grupos de teste unitários/integrados em C, incluindo `run_memory_bus_tests()`) | `include/tests_suit.h`, `src/tests_suit.c` |
| **THUMB / Fetch Loop / PPU / ROM Loader** | Não iniciado (`binaries/` vazio) | — |

---

### Estrutura do Repositório

```text
C-GBoyAdvanced/
├── binaries/                  # Reservado para BIOS/ROMs locais (vazio no repositório)
├── include/
│   ├── arm_opcode_handler.h   # Protótipos do decodificador ARM 32-bit e demo()
│   ├── core_cpu.h             # Structs da ARM7TDMI, bancos, CPSR/SPSR e API de flags
│   ├── glossary.h             # Typedefs de largura fixa, constantes de modos e registradores
│   ├── headers.h              # Header agregador e protótipo de startup_sequence()
│   ├── memory.h               # Structs do mapa de memória e interface do barramento
│   └── tests_suit.h           # Interface da suíte de testes ARM e CPU Base
├── src/
│   ├── arm_opcode_handler.c   # Verificador de condição, barrel shifter, handlers ARM e demo()
│   ├── core_cpu.c             # Inicialização da CPU, banking de registradores, modos e flags
│   ├── headers.c              # startup_sequence() inicializando CPU e memória
│   ├── main.c                 # Ponto de entrada chamando startup_sequence() e demo()
│   ├── memory.c               # Roteamento por faixa de endereço e startup_sequence_memory()
│   └── tests_suit.c           # Runners ativos executados por run_arm_current_test_suite()
├── CMakeLists.txt             # Configuração opcional de build local (CMake 4.2 / C11)
├── LICENSE                    # Texto completo da licença GNU GPL v3.0
└── README.md                  # Documentação bilíngue do repositório
```

---

### Como Compilar e Executar

#### Requisitos
- Compilador C com suporte a **C11** (`gcc` ou `clang`).
- **Host x86 / x86_64:** `src/arm_opcode_handler.c` utiliza atualmente inline assembly x86 no padrão GCC/Clang (`SHL`, `SHR`, `SAR`, `ROR`) nas operações do barrel shifter e na rotação de leitura desalinhada (`align_word()`, `handle_SWP()`).

#### Compilação direta (GCC)
```bash
gcc -std=c11 -I. src/main.c src/headers.c src/core_cpu.c src/memory.c src/arm_opcode_handler.c src/tests_suit.c -o C_GBoyAdvanced
./C_GBoyAdvanced
```

#### Via CMake (opcional, usando `CMakeLists.txt` local)
```bash
cmake -S . -B build
cmake --build build
./build/C_GBoyAdvanced
```

Ao executar, `main()` chama `startup_sequence()` e em seguida `demo()`, que dispara `run_arm_current_test_suite()`.

---

### Roadmap Resumido

- **CPU & Memória:** concluir o zeramento dos bancos e a coerência dos bits de modo do `CPSR` em `startup_sequence_cpu()`, ajustar os acessadores THUMB para 32 bits (`word_type`), corrigir `transfer_registers_on_mode_change()`, refatorar a decodificação de faixas em `memory.c` (`switch (address >> 24)`), ajustar checagens de limite superior para `halfword`/`word` e implementar zeramento rápido (`memset`) em `startup_sequence_memory()`.
- **Conjunto ARM (32-bit):** implementar as famílias em stub (`MRS`/`MSR`, `BX`, `LDM`/`STM`, `B`/`BL`, `SWI`), revisar o cálculo de `effective_base` em post-indexing em `handle_LDRB_signed()` (e a soma `+ 12` com `REG_PC` em `handle_STRB()`/`handle_STRHW()`), migrar o inline assembly x86 para C11 portável e ativar as suítes comentadas em `tests_suit.c`.
- **Execução & Emulação:** iniciar o decoder **THUMB (16-bit)**, implementar o loop contínuo de fetch/decode/execute com avanço de `PC` do pipeline, adicionar carregamento de BIOS/ROM e avançar para periféricos do GBA (PPU, DMA, Timers, APU, Input, Interrupções).

---

### Funcionamento Interno

#### Fluxo de Execução Ponta a Ponta

```text
main() [src/main.c]
  ├── startup_sequence() [src/headers.c]
  │     ├── startup_sequence_cpu()    -> zera modo, CPSR, PC, flag Thumb e SPSRs
  │     └── startup_sequence_memory() -> atualmente no-op (depende do zeramento estático de memory_bus)
  └── demo() [src/arm_opcode_handler.c]
        └── run_arm_current_test_suite() [src/tests_suit.c]
              └── instruction_processing(word_type instruction)
                    ├── instruction_condition_verifier() -> avalia bits [31:28] vs CPSR
                    └── arm_instruction_bus()            -> cascata de máscaras -> handler
                          ├── core_cpu (leitura/escrita de registradores, flags, SPSR/CPSR)
                          └── memory_bus (leitura/escrita via barramento)
```

O arquivo `include/glossary.h` define os tipos base compartilhados (`byte_type` = `uint8_t`, `half_word_type` = `uint16_t`, `word_type` = `uint32_t`, `double_word_type` = `uint64_t` e variantes com sinal), índices de registradores especiais (`REG_SP`=13, `REG_LR`=14, `REG_PC`=15, `REG_CPSR`=16, `REG_SPSR`=17) e constantes dos modos ARM (`SYSTEM` `0x1F`, `FIQ` `0x11`, `SUPERVISOR` `0x13`, `ABORT` `0x17`, `IRQ` `0x12`, `UNDEFINED` `0x1B`).

#### CPU ARM7TDMI e Bancos de Registradores

O estado ativo do processador reside em `CPU_Agregator cpu;` (`src/core_cpu.c`), enquanto a struct legada `CPU_bus` ainda permanece declarada em `include/core_cpu.h` (comentada em `src/core_cpu.c`).

| Modo | Índice `curr_mode` | `R0..R7` | `R8..R12` | `R13 (SP)` / `R14 (LR)` | `R15 (PC)` | `SPSR` |
| --- | --- | --- | --- | --- | --- | --- |
| User / System | `0` | Compartilhado | Compartilhado | `reg_0_to_14_user[13..14]` | `curr_PC` | — |
| FIQ | `1` | Compartilhado | `fiq_registers.reg_8_to_14[0..4]` | `fiq_registers.reg_8_to_14[5..6]` | `curr_PC` | `fiq_registers.SPSR` |
| Supervisor | `2` | Compartilhado | Compartilhado | `svc_registers.reg_13_14[0..1]` | `curr_PC` | `svc_registers.SPSR` |
| Abort | `3` | Compartilhado | Compartilhado | `abt_registers.reg_13_14[0..1]` | `curr_PC` | `abt_registers.SPSR` |
| IRQ | `4` | Compartilhado | Compartilhado | `irq_registers.reg_13_14[0..1]` | `curr_PC` | `irq_registers.SPSR` |
| Undefined | `5` | Compartilhado | Compartilhado | `und_registers.reg_13_14[0..1]` | `curr_PC` | `und_registers.SPSR` |

- **Flags de Status (`CPSR`):** `N` (bit 31), `Z` (bit 30), `C` (bit 29) e `V` (bit 28) são manipuladas por `flip_flag_N/Z/C/V(bool)` e lidas por `is_flag_N/Z/C/V_on()`.
- **API Pública:** `startup_sequence_cpu()`, `write_to_register()`, `read_register()`, `write_to_register_thumb()`, `read_register_thumb()`, `write_SPSR_to_CPSR()` e `transfer_registers_on_mode_change()`.

#### Pipeline de Decodificação ARM, Verificação de Condições e Barrel Shifter

1. **Verificação de Condição:** `instruction_condition_verifier()` extrai os bits `31..28` via `get_cond_value()` e testa todas as 15 condições válidas (`0000 EQ` até `1110 AL`) contra as flags `N`, `Z`, `C`, `V` do `CPSR`.
2. **Despacho em Cascata:** quando a condição é verdadeira, `arm_instruction_bus()` avalia máscaras **da família mais restrita para a mais genérica**, evitando que codificações sobrepostas (`MRS`/`MSR`, `BX`, `MUL`/`MLA`, Multiply Long, Halfword/Signed Transfer, `SWP`/`SWPB`) caiam na máscara ampla de `Data Processing` (`00xx`).
3. **Barrel Shifter e Alinhamento:**
   - `handle_sencond_opperand()` decodifica o `Operand2` de Data Processing: com bit 25 = `1`, rotaciona o imediato de 8 bits à direita por `rotate * 2`; com bit 25 = `0`, lê `Rm` e aplica shift por imediato de 5 bits ou por registrador `Rs` (`00 LSL`, `01 LSR`, `10 ASR`, `11 ROR`/`RRX`), atualizando `N`/`Z`/`C` quando `S=1`.
   - `handle_sencond_opperand_register()` executa o deslocamento de offset por registrador para instruções de transferência sem alterar flags do `CPSR`.
   - `align_word()` rotaciona leituras desalinhadas de 32 bits à direita em `(address & 3) * 8` bits.

| Família ARM | Estado | Handlers Principais | Observações |
| --- | --- | --- | --- |
| Data Processing (16 opcodes) | Implementado | `arm_instruction_data_processing_opcodes_bus`, `handle_AND`..`handle_MVN` | Cobre `AND`, `EOR`, `SUB`, `RSB`, `ADD`, `ADC`, `SBC`, `RSC`, `TST`, `TEQ`, `CMP`, `CMN`, `ORR`, `MOV`, `BIC`, `MVN` |
| Multiply & Multiply Long | Implementado | `handle_multiply_common`, `handle_multiply_long` | `MUL`, `MLA`, `UMULL`, `UMLAL`, `SMULL`, `SMLAL` |
| Single Data Transfer | Implementado | `handle_STR`, `handle_LDR`, `handle_STRB`, `handle_LDRB`, `align_word` | Pre/post-indexing, up/down, write-back e rotação de leitura desalinhada |
| Halfword & Signed Transfer | Implementado | `handle_STRHW`, `handle_LDRHW`, `handle_LDR_HW_signed`, `handle_LDRB_signed` | Variantes com offset imediato e por registrador |
| Single Data Swap | Implementado | `handle_SWP`, `handle_SWPB` | Troca word e byte entre registrador e memória |
| `MRS`/`MSR`, `BX`, `LDM`/`STM`, `B`/`BL`, `SWI` | Stub (`printf`) | `arm_instruction_bus`, `handle_PSR_*`, `handle_BranchEx`, `handle_Block_Transfer`, `handle_Branch_Link`, `handle_Sys_Interrupt` | Imprimem o mnemônico no console e retornam `0` |
| Coprocessor / Undefined | Logado | `arm_instruction_bus` | Registrados como indefinidos no GBA |

#### Barramento e Mapa de Memória do GBA

`MemoryGroup memory_bus;` (`src/memory.c`) agrupa `GeneralInternalMemory`, `InternalDisplayMemory` e `GamePakMemory` usando arrays de `byte_type` em ordem Little-Endian. Os acessos passam por `write_to_memory_via_databus(address, value, tipagem_da_variavel)` e `read_from_memory_via_databus(address, tipagem_da_variavel)` (`0` = byte, `1` = halfword, `2` = word; endereços fora das faixas mapeadas retornam `0`):

| Faixa de Endereços | Região GBA | Campo em `MemoryGroup` | Capacidade Declarada |
| --- | --- | --- | --- |
| `0x00000000`–`0x00003FFF` | BIOS — System ROM | `general_internal_memory.SystemROM` | `16 * 1024` bytes |
| `0x02000000`–`0x0203FFFF` | WRAM — On-board (EWRAM) | `general_internal_memory.WorkRAM_on_board` | `256 * 1024` bytes |
| `0x03000000`–`0x03007FFF` | WRAM — On-chip (IWRAM) | `general_internal_memory.WorkRAM_on_chip` | `32 * 1024` bytes |
| `0x04000000`–`0x040003FE` | I/O Registers | `general_internal_memory.IO_Registers` | `0x400` bytes |
| `0x05000000`–`0x050003FF` | BG/OBJ Palette RAM | `internal_display_memory.BG_OBJ_Pallete` | `1024` bytes |
| `0x06000000`–`0x06017FFF` | VRAM — Video RAM | `internal_display_memory.VRAM` | `96 * 1024` bytes |
| `0x07000000`–`0x070003FF` | OAM — OBJ Attributes | `internal_display_memory.OAM_obj_attributes` | `1024` bytes |
| `0x08000000`–`0x09FFFFFF` | Game Pak ROM (Wait State 0) | `game_pak_memory.game_pak_ROM_slot0` | `0x02000000` bytes |
| `0x0A000000`–`0x0BFFFFFF` | Game Pak ROM (Wait State 1) | `game_pak_memory.game_pak_ROM_slot1` | `0x02000000` bytes |
| `0x0C000000`–`0x0DFFFFFF` | Game Pak ROM (Wait State 2) | `game_pak_memory.game_pak_ROM_slot2` | `0x02000000` bytes |
| `0x0E000000`–`0x0E00FFFF` | Game Pak SRAM | `game_pak_memory.game_pak_SRAM` | `0x10000` bytes |

#### Arquitetura da Suíte de Testes

`run_arm_current_test_suite()` (`src/tests_suit.c`) executa 8 suítes ativas em C diretamente contra `instruction_processing()` e o estado de `core_cpu` / `memory_bus`, com flags de compilação `ARM_TEST_PRINT_PASSES` e `ARM_TEST_PAUSE_ON_FAIL` (atualmente `1`):

- **Suítes ativas:** `run_data_processing_tests()` (`run_data_processing_torture_tests()`), `run_multiply_tests()`, `run_memory_bus_tests()`, `run_single_transfer_tests()`, `run_halfword_signed_transfer_tests()`, `run_unaligned_word_transfer_tests()`, `run_swap_tests()` e `run_cpu_base_tests()`.
- **Suítes futuras comentadas:** `run_psr_tests()`, `run_bx_tests()`, `run_block_transfer_tests()`, `run_branch_tests()` e `run_swi_tests()`.

#### Decisões Atuais e Limitações Conhecidas

- **Inline Assembly x86:** `handle_sencond_opperand_register()`, `handle_sencond_opperand()`, `align_word()` e `handle_SWP()` usam inline assembly x86 (`SHL`, `SHR`, `SAR`, `ROR`), limitando a compilação a hosts x86/x86_64 até a migração para C11 portável.
- **Efeitos Colaterais no Barrel Shifter e Handlers DP:** `handle_sencond_opperand()` altera `N`/`Z`/`C` diretamente quando `S=1` em vez de retornar valor + carry; `handle_AND`..`handle_MVN` têm retorno `byte_type` sem `return` em todos os caminhos, e `write_SPSR_to_CPSR()` com `S=1` e `RD == REG_PC` só está presente em `handle_AND()`.
- **Post-Indexing e `PC` em Transferências:** `handle_LDRB_signed()` ainda lê via `effective_base` (calculado com `address_com_offset`) antes de checar `is_pre_indexing`; `handle_STRB()` e `handle_STRHW()` somam `+ 12` após truncar `RD` para `byte_type`/`half_word_type` quando `RD == REG_PC`.
- **Pendências na CPU (`src/core_cpu.c`, `include/glossary.h`):** `startup_sequence_cpu()` não zera os arrays dos bancos, não mantém os bits de modo do `CPSR` sincronizados e duplica `abt_registers.SPSR = 0`; `write_to_register_thumb()`/`read_register_thumb()` usam `half_word_type` (16 bits) em vez de 32 bits (`word_type`); `transfer_registers_on_mode_change()` ignora `new_selected_mode` e compara `curr_mode` (`0..5`) com `SYSTEM` (`0x1F`); as constantes `*_internal_order` (`SUPERVISOR_internal_order`, `ABORT_internal_order`, `IRQ_internal_order`, `UNDEFINED_internal_order`) guardam valores hex do `CPSR` em vez de índices `2..5`.
- **Pendências no Barramento de Memória (`include/memory.h`, `src/memory.c`):** `memory.c` ainda decodifica regiões com cadeias de `if` (com `TODO` para `switch (address >> 24)`), não possui `default` em `read_from_memory_via_databus()`, apresenta checagens assimétricas de limite superior para `halfword`/`word` nas bordas das regiões e mantém comentado o corpo de `startup_sequence_memory()`.
- **Camadas Ainda Não Implementadas:** loop contínuo de fetch/decode/execute, avanço de `PC` do pipeline de 3 estágios (`PC+8`), decoder THUMB, loader de BIOS/ROM e periféricos (PPU, APU, DMA, Timers, Interrupções).

---

<a id="license"></a>

## License / Licença

This project is distributed under the terms of the **GNU General Public License v3.0 (GPL-3.0)**. See [LICENSE](LICENSE) for details.

Este projeto é distribuído sob os termos da licença **GNU General Public License v3.0 (GPL-3.0)**. Consulte o arquivo [LICENSE](LICENSE) para mais detalhes.

---

Último commit sincronizado: 2ed6526
