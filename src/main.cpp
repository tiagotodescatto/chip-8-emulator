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

const KeyMap KEYMAP[16] = {
    {KEY_ONE,   0x1}, {KEY_TWO,  0x2}, {KEY_THREE, 0x3}, {KEY_FOUR, 0xC},
    {KEY_Q,     0x4}, {KEY_W,    0x5}, {KEY_E,     0x6}, {KEY_R,    0xD},
    {KEY_A,     0x7}, {KEY_S,    0x8}, {KEY_D,     0x9}, {KEY_F,    0xE},
    {KEY_Z,     0xA}, {KEY_X,    0x0}, {KEY_C,     0xB}, {KEY_V,    0xF},
};

using namespace std;

int main(int argc, char** argv) {
    if (argc < 2){
        std::cerr << "Usage: chip8_text.exe <file.ch8>\n";
        return 1;
    }

    Chip8 chip;
    chip.LoadROM(argv[1]);
    InitWindow(SCREEN_W * SCALE, SCREEN_H * SCALE, "CHIP-8");
    SetTargetFPS(60);

    float timerAccumulator = 0.0f;

    while (!WindowShouldClose()){
        for (const KeyMap& k : KEYMAP) chip.SetKey(k.chipKey, IsKeyDown(k.raylibKey));

        for (int i = 0; i < CYCLES_PER_FRAME; ++i) chip.Cycle();

        timerAccumulator += GetFrameTime();
        while (timerAccumulator >= TIMER_STEP){
            chip.UpdateTimers();
            timerAccumulator -= TIMER_STEP;
        }

        BeginDrawing();
        ClearBackground(BLACK);

        const uint32_t* video = chip.GetVideo();
        for (int y = 0; y < SCREEN_H; y++){
            for (int x = 0; x < SCREEN_W; x++){
                if (video[y * SCREEN_W + x] != 0){
                    DrawRectangle(x * SCALE, y * SCALE, SCALE, SCALE, WHITE);
                }
            }
        }
        EndDrawing();
    }
    
    CloseWindow();
    return 0;
}
