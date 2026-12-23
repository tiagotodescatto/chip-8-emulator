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

const KeyMap KEYMAP[16] = {
    {KEY_ONE,   0x1}, {KEY_TWO,  0x2}, {KEY_THREE, 0x3}, {KEY_FOUR, 0xC},
    {KEY_Q,     0x4}, {KEY_W,    0x5}, {KEY_E,     0x6}, {KEY_R,    0xD},
    {KEY_A,     0x7}, {KEY_S,    0x8}, {KEY_D,     0x9}, {KEY_F,    0xE},
    {KEY_Z,     0xA}, {KEY_X,    0x0}, {KEY_C,     0xB}, {KEY_V,    0xF},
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

float LerpF(float a, float b, float t)
{
    return a + (b - a) * t;
}

std::string ToLower(std::string s)
{
    for (char& c : s)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string Fit(const std::string& text, int size, int maxWidth)
{
    if (MeasureText(text.c_str(), size) <= maxWidth)
        return text;

    std::string s = text;
    while (!s.empty() && MeasureText((s + "...").c_str(), size) > maxWidth)
        s.pop_back();
    return s + "...";
}

std::string FormatSize(uintmax_t bytes)
{
    if (bytes < 1024)
        return std::to_string(bytes) + " B";
    return std::to_string(bytes / 1024) + " KB";
}

std::vector<Card> LoadCards(const fs::path& dir)
{
    std::vector<Card> cards;
    std::error_code ec;

    if (!fs::exists(dir, ec))
        return cards;

    for (const auto& entry : fs::directory_iterator(dir, ec)) {
        if (entry.is_regular_file() && entry.path().extension() == ".ch8") {
            Card c;
            c.path = entry.path();
            c.name = entry.path().stem().string();
            c.size = FormatSize(fs::file_size(entry.path(), ec));
            cards.push_back(c);
        }
    }

    std::sort(cards.begin(), cards.end(),
              [](const Card& a, const Card& b) { return a.name < b.name; });
    return cards;
}

// Rectangles on top
Rectangle SearchRect() { return Rectangle{520, 30, 280, 36}; }
Rectangle ReloadRect() { return Rectangle{812, 30, 100, 36}; }
Rectangle GridRect()   { return Rectangle{0, static_cast<float>(GRID_Y), MENU_W, static_cast<float>(GRID_VIEW_H)}; }

// Card pos
Rectangle CardRect(int position, float scroll)
{
    const int col = position % COLS;
    const int row = position / COLS;
    return Rectangle{
        static_cast<float>(GRID_X + col * (CARD_W + GAP)),
        static_cast<float>(GRID_Y + row * (CARD_H + GAP)) - scroll,
        static_cast<float>(CARD_W),
        static_cast<float>(CARD_H)
    };
}

void DrawCard(const Card& card, int accentIndex, int position, float scroll)
{
    const Rectangle r = CardRect(position, scroll);

    // Grows when the mouse hovers it
    const float s = 1.0f + 0.04f * card.hover;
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
    };

    DrawRectangleRounded(d, 0.14f, 12, bg);

    // Squared icon with the name's initial letter
    const Rectangle icon{ d.x + 18, d.y + 18, 44, 44 };
    DrawRectangleRounded(icon, 0.3f, 8, accent);

    const std::string initial = card.name.substr(0, 1);
    const int initialSize = 22;
    const int initialWidth = MeasureText(initial.c_str(), initialSize);
    DrawText(initial.c_str(),
             static_cast<int>(icon.x + (icon.width - initialWidth) / 2),
             static_cast<int>(icon.y + 10),
             initialSize, Color{14, 16, 24, 255});

    DrawText(Fit(card.name, 20, static_cast<int>(d.width) - 90).c_str(),
             static_cast<int>(d.x) + 74, static_cast<int>(d.y) + 22,
             20, RAYWHITE);

    DrawText(card.size.c_str(),
             static_cast<int>(d.x) + 18, static_cast<int>(d.y + d.height) - 30,
             14, GRAY);

    if (card.hover > 0.5f)
        DrawRectangleRoundedLines(d, 0.14f, 12, accent);
}

int main()
{
    InitWindow(MENU_W, MENU_H, "CHIP-8");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    GuiLoadStyleDark();
    GuiSetStyle(DEFAULT, TEXT_SIZE, 18);

    const fs::path romDir = fs::path(GetApplicationDirectory()) / "roms";
    std::vector<Card> cards = LoadCards(romDir);

    char searchText[64] = "";
    bool searchEdit = false;

    float scroll = 0.0f;
    float scrollTarget = 0.0f;

    Screen screen = Screen::Menu;
    std::unique_ptr<Chip8> chip;
    float timerAccumulator = 0.0f;

    auto startGame = [&](int index) {
        chip = std::make_unique<Chip8>();
        chip->LoadROM(cards[index].path.string().c_str());
        timerAccumulator = 0.0f;
        SetWindowSize(GAME_W, GAME_H);
        SetWindowTitle(("Texu CHIP-8 Emulator - " + cards[index].name).c_str());
        screen = Screen::Game;
    };

    auto backToMenu = [&]() {
        chip.reset();
        SetWindowSize(MENU_W, MENU_H);
        SetWindowTitle("Texu CHIP-8 Emulator");
        screen = Screen::Menu;
    };

    while (!WindowShouldClose()) {
        if (screen == Screen::Menu) {
            if (IsKeyPressed(KEY_ESCAPE)) {
                if (searchEdit) searchEdit = false;
                else break;
            }

            const Vector2 mouse = GetMousePosition();
            const bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

            // Click into the search and it activates, click outside and it deactivates
            if (clicked)
                searchEdit = CheckCollisionPointRec(mouse, SearchRect());

            // Filters the cards based on the search
            const std::string query = ToLower(searchText);
            std::vector<int> visible;
            for (int i = 0; i < static_cast<int>(cards.size()); ++i) {
                if (ToLower(cards[i].name).find(query) != std::string::npos)
                    visible.push_back(i);
            }

            const int n = static_cast<int>(visible.size());
            const int rows = (n + COLS - 1) / COLS;
            const float contentH = rows > 0 ? static_cast<float>(rows * (CARD_H + GAP) - GAP) : 0.0f;
            const float maxScroll = std::max(0.0f, contentH - GRID_VIEW_H);

            // Mouse Scrolling
            scrollTarget -= GetMouseWheelMove() * 60.0f;
            scrollTarget = std::clamp(scrollTarget, 0.0f, maxScroll);
            scroll = LerpF(scroll, scrollTarget, 0.25f);

            int hoveredCard = -1;
            if (CheckCollisionPointRec(mouse, GridRect())) {
                for (int j = 0; j < n; ++j) {
                    if (CheckCollisionPointRec(mouse, CardRect(j, scroll))) {
                        hoveredCard = visible[j];
                        if (clicked) {
                            startGame(hoveredCard);
                        }
                        break;
                    }
                }
            }
            if (screen == Screen::Game)
                continue;

            // Hover animation
            for (int i = 0; i < static_cast<int>(cards.size()); ++i) {
                const float target = (i == hoveredCard) ? 1.0f : 0.0f;
                cards[i].hover = LerpF(cards[i].hover, target, 0.2f);
            }

            // Drawing
            BeginDrawing();
            DrawRectangleGradientV(0, 0, MENU_W, MENU_H,
                                   Color{14, 16, 24, 255}, Color{34, 22, 48, 255});

            DrawText("Texu CHIP-8 Emulator", 48, 28, 40, RAYWHITE);
            DrawText(TextFormat("%d out of %d games", n, static_cast<int>(cards.size())),
                     48, 88, 18, GRAY);

            // Busca e botão de recarregar (raygui)
            GuiTextBox(SearchRect(), searchText, sizeof(searchText), searchEdit);
            if (!searchEdit && searchText[0] == '\0')
                DrawText("Search Game...", 532, 40, 18, GRAY);

            if (GuiButton(ReloadRect(), "Update")) {
                cards = LoadCards(romDir);
                scrollTarget = 0.0f;
            }

            // Grade de cards, recortada para não vazar por cima do cabeçalho
            BeginScissorMode(0, GRID_Y, MENU_W, GRID_VIEW_H);
            for (int j = 0; j < n; ++j)
                DrawCard(cards[visible[j]], visible[j], j, scroll);
            EndScissorMode();

            if (cards.empty()) {
                const std::string msg = "No .ch8 ROM was found in: " + romDir.string();
                DrawText(msg.c_str(), 48, GRID_Y + 40, 18, ORANGE);
            }
            else if (n == 0) {
                const std::string msg = "Neither game was found with \"" + std::string(searchText) + "\"";
                DrawText(msg.c_str(), 48, GRID_Y + 40, 18, GRAY);
            }

            DrawText("Click to play    Esc: exit", 48, MENU_H - 34, 16, GRAY);
            EndDrawing();
        }
        else {
            if (IsKeyPressed(KEY_ESCAPE)) {
                backToMenu();
                continue;
            }

            for (const KeyMap& k : KEYMAP)
                chip->SetKey(k.chipKey, IsKeyDown(k.raylibKey));

            for (int i = 0; i < CYCLES_PER_FRAME; ++i)
                chip->Cycle();

            timerAccumulator += GetFrameTime();
            while (timerAccumulator >= TIMER_STEP) {
                chip->UpdateTimers();
                timerAccumulator -= TIMER_STEP;
            }

            BeginDrawing();
            ClearBackground(BLACK);

            const uint32_t* video = chip->GetVideo();
            for (int y = 0; y < SCREEN_H; ++y) {
                for (int x = 0; x < SCREEN_W; ++x) {
                    if (video[y * SCREEN_W + x] != 0)
                        DrawRectangle(x * SCALE, y * SCALE, SCALE, SCALE, WHITE);
                }
            }
            EndDrawing();
        }
    }

    CloseWindow();
    return 0;
}