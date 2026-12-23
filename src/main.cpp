#include "chip8.hpp"
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "raylib.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"
#include "style_dark.h"

namespace fs = std::filesystem;

// Game Screen
constexpr int SCALE = 12;
constexpr int SCREEN_W = 64;
constexpr int SCREEN_H = 32;
constexpr int GAME_W = SCREEN_W * SCALE;
constexpr int GAME_H = SCREEN_H * SCALE;
constexpr int CYCLES_PER_FRAME = 10;
constexpr float TIMER_STEP = 1.0f / 60.0f;

// Menu Screen
constexpr int MENU_W = 960;
constexpr int MENU_H = 600;
constexpr int COLS = 3;
constexpr int CARD_W = 270;
constexpr int CARD_H = 130;
constexpr int GAP = 24;
constexpr int GRID_X = (MENU_W - (COLS * CARD_W + (COLS - 1) * GAP)) / 2;
constexpr int GRID_Y = 130;
constexpr int GRID_VIEW_H = MENU_H - GRID_Y - 60;

struct KeyMap {
    int raylibKey;
    uint8_t chipKey;
};

const Color ACCENTS[4] = {
    Color{99, 179, 237, 255},
    Color{246, 135, 179, 255},
    Color{154, 230, 180, 255},
    Color{251, 211, 141, 255},
};

struct Card {
    fs::path path;
    std::string name;
    std::string size;
    float hover = 0.0f;
};

enum class Screen { Menu, Game };

float LerpF(float a, float b, float t){
    return a + (b - a) * t;
}

std::string ToLower(std::string s){
    for (char& c : s){
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
}

std::string Fit(const std::string& text, int size, int maxWidth){
    if (MeasureText(text.c_str(), size) <= maxWidth) return text;

    std::string s = text;
    while (!s.empty() && MeasureText((s + "...").c_str(), size) > maxWidth) s.pop_back();
    return s + "...";
}

std::string FormatSize(uintmax_t bytes){
    if (bytes < 1024) return std::to_string(bytes) + " B";
    return std::to_string(bytes / 1024) + " KB";
}

std::vector<Card> LoadCards(const fs::path& dir){
    std::vector<Card> cards;
    std::error_code ec;

    if (!fs::exists(dir, ec)) return cards;

    for (const auto& entry : fs::directory_iterator(dir, ec)){
        if (entry.is_regular_file() && entry.path().extension() == ".ch8"){
            Card c;
            c.path = entry.path();
            c.name = entry.path().stem().string();
            c.size = FormatSize(fs::file_size(entry.path(), ec));
            cards.push_back(c);
        }
    }

    std::sort(cards.begin(), cards.end(), [](const Card& a, const Card& b){ return a.name < b.name; });
    return cards;
}

Rectangle SearchRect() { return Rectangle{520, 30, 280, 36}; }
Rectangle RealoadRect() { return Rectangle{812, 30, 100, 36}; }
Rectangle GridRect() { return Rectangle(0, static_cast<float>(GRID_Y), MENU_W, static_cast<float>(GRID_VIEW_H));}

Rectangle CardRect(int position , float scroll){
    const int col = position % COLS;
    const int row = position / COLS;
    return Rectangle{
        static_cast<float>(GRID_X + col * (CARD_W + GAP)),
        static_cast<float>(GRID_Y + row * (CARD_H + GAP)) - scroll,
        static_cast<float>(CARD_W),
        static_cast<float>(CARD_H)
    };
}

void DrawCard(const Card& card, int accentIndex, int position, float scroll){
    const Rectangle r = CardRect(position, scroll);

    // Grows when mouse hovers
    const float s = 1.0f + 0.0f * card.hover;
    const Rectangle d{
        r.x - r.width * (s - 1.0f) / 2.0f,
        r.y - r.height * (s - 1.0f) / 2.0f,
        r.width * s,
        r.height * s
    };

    const Color accent = ACCENTS[accentIndex % 4];
    const Color bg{
        static_cast<unsigned char>(LerpF(28, 40, card.hover)),
        static_cast<unsigned char>(LerpF(30, 44, card.hover)),
        static_cast<unsigned char>(LerpF(42, 62, card.hover)),
        255
    }

    DrawRectangleRounded(d, 0.14f, 12, bg);

    const Rectangle icon { d.x + 18, d.y + 18, 44, 44 };
    DrawRectangleRounded(icon, 0.3f, 8, accent);

    const std::string initial = card.name.substr(0, 1);
    const int initialSize = 22;
    const int initialWidth = MeasureText(initial.c_str(), initialSize);
    DrawText(initial.c_str(),
        static_cast<int>(icon.x + (icon.width - initalWidth) / 2),
        static_cast<int>(icon.y + 10),
        initalSize,
        Color{14, 16, 24, 255}
    );
    DrawText(Fit(card.name, 20, static_cast<int>(d.width) - 90).c_str(),
        static_cast<int>(d.x) + 74, 
        static_cast<int>(d.y) + 22,
        20,
        RAYWHITE
    );
    DrawText(card.size.c_str(),
        static_cast<int>(d.x) + 18, 
        static_cast<int>(d.y + d.height) - 30,
        14,
        GRAY
    );
    if (card.hover > 0.5f) DrawRectangleRoundedLines(d, 0.14f, 12, 2.0f, accent);
}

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
