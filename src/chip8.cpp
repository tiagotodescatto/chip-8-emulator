#include "chip8.hpp"
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <fstream>
#include <random>

const unsigned int START_ADDRESS = 0x200;
    const unsigned int FONTSET_START_ADDRESS = 0x50;
    // An 80-bytes array for the fonts (16 characters with 5 bytes each)
    const unsigned int FONTSET_SIZE = 80;
    /* The letter F, for example, the 1's are the pixels that must be on, the 0's are the ones that must be off
    1. 11110000
    2. 10000000
    3. 11110000
    4. 10000000
    5. 10000000
    */

    uint8_t fontset[FONTSET_SIZE] = {
        0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
        0x20, 0x60, 0x20, 0x20, 0x70, // 1
        0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
        0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
        0x90, 0x90, 0xF0, 0x10, 0x10, // 4
        0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
        0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
        0xF0, 0x10, 0x20, 0x40, 0x40, // 7
        0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
        0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
        0xF0, 0x90, 0xF0, 0x90, 0x90, // A
        0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
        0xF0, 0x80, 0x80, 0x80, 0xF0, // C
        0xE0, 0x90, 0x90, 0x90, 0xE0, // D
        0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
        0xF0, 0x80, 0xF0, 0x80, 0x80  // F
    };

Chip8::Chip8() : randGen(static_cast<unsigned int>(std::chrono::system_clock::now().time_since_epoch().count())), randByte(0, 255)
{
    // Initializes the PC
    pc = START_ADDRESS;

    // Load fonts into memory
    for (unsigned int i = 0; i < FONTSET_SIZE; ++i){
        memory[FONTSET_START_ADDRESS + i] = fontset[i];
    }
}

void Chip8::LoadROM(const char* filename){
    std::ifstream file(filename, std::ios::binary | std::ios::ate);

    if (!file.is_open()){
        std::cerr << "Error: failed to load file: " << filename << "\n";
        return;
    }

    std::streampos size = file.tellg();
    std::cerr << "ROM with " << size << " bytes\n";

    const std::streampos maxSize = sizeof(memory) - START_ADDRESS;
    if (size <= 0 || size > maxSize){
        std::cerr << "Error: ROM is empty or too big\n";
        return;
    }

    char* buffer = new char[size];

    file.seekg(0, std::ios::beg);
    file.read(buffer, size);
    file.close();

    for (long i = 0; i < size; ++i){
        memory[START_ADDRESS + i] = buffer[i];
    }

    delete[] buffer;
}

void Chip8::Cycle(){
    // Merges the 2 bytes of the instruction
    opcode = (memory[pc] << 8) | memory[pc + 1];

    // Goes to the next instruction 2 bytes ahead
    pc += 2;

    // Decode
    uint8_t x = (opcode & 0x0F00u) >> 8u;
    uint8_t y = (opcode & 0x00F0u) >> 4u;
    uint8_t nn = opcode & 0x00FFu;
    uint16_t nnn = opcode & 0x0FFFu;

    // Execute
    switch (opcode & 0xF000u){
        case 0x0000:
            if (opcode == 0x00E0) {                      // CLS
                for (unsigned int i = 0; i < 64 * 32; ++i)
                    video[i] = 0x00000000;
            }
            else if (opcode == 0x00EE) {                 // RET
                --sp;
                pc = stack[sp];
            }
        break;

        case 0x1000:
            pc = nnn;
        break;

        case 0x2000:                                     // 2NNN: CALL NNN
            stack[sp] = pc;
            ++sp;
            pc = nnn;
        break;

        case 0x3000:                                     // 3XNN: jumps if VX == NN
            if (registers[x] == nn) pc += 2;
        break;

        case 0x4000:                                     // 4XNN: jumps if VX != NN
            if (registers[x] != nn) pc += 2;
        break;

        case 0x5000:                                     // 5XY0: jumps if VX == VY
            if (registers[x] == registers[y]) pc += 2;
        break;

        case 0x6000:
            registers[x] = nn;
        break;

        case 0x7000:
            registers[x] += nn;
        break;

        case 0x8000:                             // 8XYN family: operations between registrators
            switch (opcode & 0x000Fu)
            {
                case 0x0:                        // 8XY0: VX = VY
                    registers[x] = registers[y];
                    break;

                case 0x1:                        // 8XY1: VX |= VY
                    registers[x] |= registers[y];
                    break;

                case 0x2:                        // 8XY2: VX &= VY
                    registers[x] &= registers[y];
                    break;

                case 0x3:                        // 8XY3: VX ^= VY
                    registers[x] ^= registers[y];
                    break;

                case 0x4: {                      // 8XY4: VX += VY, VF = carry
                    uint16_t sum = registers[x] + registers[y];
                    registers[0xF] = (sum > 0xFF) ? 1 : 0;
                    registers[x] = sum & 0xFF;
                    break;
                }

                case 0x5: {                      // 8XY5: VX -= VY, VF = no borrow
                    uint8_t noBorrow = (registers[x] >= registers[y]) ? 1 : 0;
                    registers[x] -= registers[y];
                    registers[0xF] = noBorrow;
                    break;
                }

                case 0x6: {                      // 8XY6: VX >>= 1, VF = bit that exited
                    uint8_t lsb = registers[x] & 0x1;
                    registers[x] >>= 1;
                    registers[0xF] = lsb;
                    break;
                }

                case 0x7: {                      // 8XY7: VX = VY - VX, VF = no borrow
                    uint8_t noBorrow = (registers[y] >= registers[x]) ? 1 : 0;
                    registers[x] = registers[y] - registers[x];
                    registers[0xF] = noBorrow;
                    break;
                }

                case 0xE: {                      // 8XYE: VX <<= 1, VF = bit that exited
                    uint8_t msb = (registers[x] & 0x80) >> 7;
                    registers[x] <<= 1;
                    registers[0xF] = msb;
                    break;
                }

                default:
                    break;
            }
        break;

        case 0x9000:                             // 9XY0: jumps if VX != VY
            if (registers[x] != registers[y])
                pc += 2;
        break;

        case 0xA000:
            index = nnn;
        break;

        case 0xB000:                                     // BNNN: jumps to NNN + V0
            pc = nnn + registers[0];
        break;

        case 0xC000:                                     // CXNN: VX = random & NN
            registers[x] = static_cast<uint8_t>(randByte(randGen)) & nn;
        break;

        case 0xD000: {
            uint8_t xPos = registers[x] % 64;
            uint8_t yPos = registers[y] % 32;
            uint8_t height = opcode & 0x000Fu;

            registers[0xF] = 0;

            for (unsigned int row = 0; row < height; ++row){
                if (yPos + row >= 32) break;
                uint8_t spriteByte = memory[index + row];
                for (unsigned int col = 0; col < 8; ++col){
                    if (xPos + col >= 64) break;

                    uint8_t spritePixel = spriteByte & (0x80u >> col);
                    uint32_t* screenPixel = &video[(yPos + row) * 64 + (xPos + col)];

                    if (spritePixel){
                        if (*screenPixel == 0xFFFFFFFFu) registers[0xF] = 1;

                        *screenPixel ^= 0xFFFFFFFFu;
                    }
                }
            }
        break;
        }

        case 0xE000:
            switch (nn){
                case 0x9E:
                    if (keypad[registers[x]]) pc += 2;
                break;

                case 0xA1:
                    if (!keypad[registers[x]]) pc += 2;
                break;

                default:
                break;
            }
        break;

        case 0xF000:
            switch (nn){
                case 0x07:
                    registers[x] = delayTimer;
                break;

                case 0x0A: {
                    bool pressed = false;
                    for (uint8_t k = 0; k < 16; ++k){
                        if(keypad[k]){
                            registers[x] = k;
                            pressed = true;
                            break;
                        }
                    }

                    if (!pressed) pc -= 2;
                break;
                }

                case 0x15:                                   // FX15: delayTimer = VX
                delayTimer = registers[x];
                break;

                case 0x18:                                   // FX18: soundTimer = VX
                    soundTimer = registers[x];
                    break;

                case 0x1E:                                   // FX1E: I += VX
                    index += registers[x];
                    break;

                case 0x29:                                   // FX29: I aponta para o sprite do dígito VX
                    index = FONTSET_START_ADDRESS + 5 * registers[x];
                    break;

                case 0x33: {                                 // FX33: guarda o BCD de VX em I, I+1 e I+2
                    uint8_t value = registers[x];
                    memory[index]     = value / 100;
                    memory[index + 1] = (value / 10) % 10;
                    memory[index + 2] = value % 10;
                    break;
                }

                case 0x55:                                   // FX55: guarda V0 até VX na memória a partir de I
                    for (uint8_t i = 0; i <= x; ++i)
                        memory[index + i] = registers[i];
                    break;

                case 0x65:                                   // FX65: carrega V0 até VX da memória a partir de I
                    for (uint8_t i = 0; i <= x; ++i)
                        registers[i] = memory[index + i];
                    break;

                default:
                break;
            }
        break;

        default:
        break;
    }
}

void Chip8::UpdateTimers(){
    if (delayTimer > 0) --delayTimer;
    if (soundTimer > 0) --soundTimer;
}

void Chip8::SetKey(uint8_t key, bool pressed){
    keypad[key & 0xF] = pressed ? 1 : 0;
}