#include "raylib.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#include <cstdio>
#include <string>
#include <vector>

#include "Dictionary.hpp"
#include "EasterEgg.hpp"

namespace {

constexpr int kWidth = 640;
constexpr int kHeight = 520;
constexpr float kRowHeight = 20.0f;
constexpr float kFontSize = 15.0f;

// Warna ala aplikasi kamus klasik
const Color kBg{236, 241, 249, 255};
const Color kPanel{255, 255, 255, 255};
const Color kBorder{123, 160, 200, 255};
const Color kSelected{200, 220, 245, 255};
const Color kText{0, 0, 0, 255};
const Color kWord{0, 0, 200, 255};

std::string trimCopy(const std::string& s) {
    const std::size_t b = s.find_first_not_of(" \t");
    if (b == std::string::npos) return "";
    return s.substr(b, s.find_last_not_of(" \t") - b + 1);
}

} // namespace

class App {
public:
    App() {
        loaded = dict.load(easteregg::findAsset("kamus.txt"));
        status = loaded < 0 ? "Gagal membuka assets/kamus.txt. Jalankan dari root folder project."
                            : "English word (" + std::to_string(loaded) + " entri)";
        refreshList();
    }

    void run() {
        InitWindow(kWidth, kHeight, "Kamus");
        SetTargetFPS(60);
        loadFont();
        GuiSetStyle(DEFAULT, TEXT_SIZE, 15);

        while (!WindowShouldClose()) {
            BeginDrawing();
            ClearBackground(kBg);
            drawTopBar();
            drawWordList();
            drawResultPanel();
            drawStatusBar();
            EndDrawing();
        }
        UnloadFont(font);
        CloseWindow();
    }

private:
    Dictionary dict;
    Direction dir = Direction::EnToId;
    int loaded = 0;
    int modeIndex = 0;

    Font font{};
    std::vector<const Dictionary::Node*> words;

    char searchInput[128] = "";
    std::string lastFilter;
    bool editing = false;
    Vector2 scroll{0, 0};

    bool hasResult = false;
    bool found = false;
    std::string curWord;
    std::string curMeaning;
    WordType curType = WordType::Normal;
    std::string status;

    // Pakai font sistem (mirip Tahoma/Verdana). Kalau tidak ada, pakai font bawaan raylib.
    void loadFont() {
        const char* candidates[] = {
            "C:/Windows/Fonts/tahoma.ttf",
            "C:/Windows/Fonts/segoeui.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/TTF/DejaVuSans.ttf",
            "/System/Library/Fonts/Supplemental/Verdana.ttf",
        };
        font = GetFontDefault();
        for (const char* path : candidates) {
            if (FileExists(path)) {
                font = LoadFontEx(path, 15, nullptr, 0);
                SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
                GuiSetFont(font);
                break;
            }
        }
    }

    void drawText(const std::string& text, float x, float y, float size, Color color) {
        DrawTextEx(font, text.c_str(), {x, y}, size, 1, color);
    }

    const char* dirLabel() const { return dir == Direction::EnToId ? "EN -> ID" : "ID -> EN"; }

    void refreshList() {
        words = dict.list(dir, searchInput);
        lastFilter = searchInput;
    }

    void lookup(const std::string& raw) {
        const std::string query = trimCopy(raw);
        if (query.empty()) {
            status = "Masukkan kata yang ingin dicari.";
            return;
        }

        hasResult = true;
        const Dictionary::Node* node = dict.find(dir, query);
        if (!node) {
            found = false;
            curWord = query;
            curMeaning.clear();
            curType = WordType::Normal;
            status = "Kata \"" + query + "\" tidak ditemukan.";
            return;
        }

        found = true;
        curWord = node->key;
        curMeaning = node->value.meaning;
        curType = node->value.type;
        status = "Kata ditemukan.";

        if (curType == WordType::EasterEgg) {
            status = easteregg::playKwitang() ? "Easter egg! Video diputar."
                                              : "Easter egg terpicu, tetapi assets/kwitang.mp4 tidak ditemukan.";
        }
    }

    void switchDirection(int index) {
        dir = (index == 0) ? Direction::EnToId : Direction::IdToEn;
        scroll = {0, 0};
        hasResult = false;
        refreshList();
        status = std::string("Mode: ") + dirLabel();
    }

    void drawTopBar() {
        // Pilihan arah kamus
        const int before = modeIndex;
        GuiToggleGroup({10, 10, 170, 26}, "English - Indonesia;Indonesia - English", &modeIndex);
        if (modeIndex != before) switchDirection(modeIndex);

        // Kolom cari
        const Rectangle box{10, 46, 330, 28};
        bool trigger = false;
        const bool wasEditing = editing;

        if (GuiTextBox(box, searchInput, sizeof(searchInput), editing)) {
            editing = !editing;
            if (wasEditing && IsKeyPressed(KEY_ENTER)) trigger = true;
        }
        if (lastFilter != searchInput) {
            scroll = {0, 0};
            refreshList();
        }

        if (GuiButton({348, 46, 70, 28}, "Cari") || trigger) lookup(searchInput);
        if (GuiButton({426, 46, 70, 28}, "Reset")) {
            searchInput[0] = '\0';
            editing = false;
            scroll = {0, 0};
            refreshList();
            status = "Menampilkan " + std::to_string(words.size()) + " kata.";
        }
    }

    void drawWordList() {
        const Rectangle panel{10, 84, 200, 386};
        const Vector2 mouse = GetMousePosition();
        Rectangle view{0, 0, 0, 0};

        const Rectangle content{0, 0, panel.width - 16,
                                words.empty() ? kRowHeight : static_cast<float>(words.size()) * kRowHeight};
        DrawRectangleRec(panel, kPanel);
        GuiScrollPanel(panel, nullptr, content, &scroll, &view);

        BeginScissorMode(static_cast<int>(view.x), static_cast<int>(view.y),
                         static_cast<int>(view.width), static_cast<int>(view.height));
        if (words.empty()) drawText("Tidak ada kata.", view.x + 8, view.y + 4, kFontSize, GRAY);

        for (std::size_t i = 0; i < words.size(); i++) {
            const Dictionary::Node* node = words[i];
            const Rectangle row{view.x, view.y + scroll.y + i * kRowHeight, view.width, kRowHeight};
            if (row.y + row.height < view.y || row.y > view.y + view.height) continue;

            const bool selected = hasResult && found && curWord == node->key;
            const bool hovered = CheckCollisionPointRec(mouse, view) && CheckCollisionPointRec(mouse, row);
            if (selected) DrawRectangleRec(row, kSelected);
            else if (hovered) DrawRectangleRec(row, kBg);

            drawText(node->key, row.x + 8, row.y + 2, kFontSize, kText);

            if (hovered && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) lookup(node->key);
        }
        EndScissorMode();
    }

    void drawResultPanel() {
        const Rectangle panel{218, 84, 412, 386};
        DrawRectangleRec(panel, kPanel);
        DrawRectangleLinesEx(panel, 1, kBorder);

        if (!hasResult) {
            drawText("Pilih kata di daftar atau ketik di kolom cari.", 232, 98, kFontSize, kText);
        } else if (found) {
            drawText(curWord, 232, 98, 17, kWord);
            drawText(curMeaning, 232, 124, kFontSize, kText);
        } else {
            drawText("Kata tidak ditemukan.", 232, 98, kFontSize, kText);
        }
    }

    void drawStatusBar() {
        DrawRectangle(10, 480, 620, 26, kBg);
        DrawRectangleLinesEx({10, 480, 620, 26}, 1, kBorder);

        const std::string info = std::to_string(dict.size(dir)) + " kata";
        drawText(status, 18, 485, 14, kText);
        drawText(info, 560, 485, 14, kText);
    }
};

int main() {
    App app;
    app.run();
    return 0;
}