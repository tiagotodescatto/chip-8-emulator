#include <iostream>
#include <cstdint>
#include "chip8.hpp"
#include "raylib.h"

constexpr int SCALE = 12;
constexpr int SCREEN_W = 64;
constexpr int SCREEN_H = 32;
constexpr int CYCLES_PER_FRAME = 10;
constexpr float TIMER_STEP = 1.0f / 60.0f;

struct KeyMap {
    int raylibKey;
    uint8_t chipKey;
};

using namespace std;

int main() {
    Chip8 chip;
    for (int i = 0; i < 60; ++i) chip.UpdateTimers();
    chip.Cycle();

    std::cout << std::hex << "opcode: 0x" << chip.getOpcode() << "\n";
    std::cout << "PC: 0x" << chip.getPC() << "\n";

    return 0;
}
