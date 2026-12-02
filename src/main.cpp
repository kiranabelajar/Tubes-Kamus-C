#include "raylib.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "Dictionary.hpp"
#include "EasterEgg.hpp"
#include "Widgets.hpp"

namespace {

constexpr int kWidth = 1120;
constexpr int kHeight = 740;
constexpr float kRowHeight = 34.0f;

const Color kInk{15, 23, 42, 255};
const Color kMuted{100, 116, 139, 255};
const Color kBorder{203, 213, 225, 255};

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
                            : "Berhasil memuat " + std::to_string(loaded) + " entri.";
        for (WordType t : {WordType::FlipCoin, WordType::RollDice, WordType::Spinner,
                           WordType::Stopwatch, WordType::Calculator}) {
            widgets[t] = makeWidget(t);
        }
        refreshList();
    }

    void run() {
        InitWindow(kWidth, kHeight, "Kamus English-Indonesia | C++ + Red-Black Tree");
        SetTargetFPS(60);
        GuiSetStyle(DEFAULT, TEXT_SIZE, 15);

        while (!WindowShouldClose()) {
            BeginDrawing();
            ClearBackground({241, 245, 249, 255});
            drawHeader();
            drawSearchBar();
            drawWordList();
            drawResultCard();
            drawWidgetPanel();
            EndDrawing();
        }
        CloseWindow();
    }

private:
    Dictionary dict;
    Direction dir = Direction::EnToId;
    int loaded = 0;

    std::vector<const Dictionary::Node*> words;
    std::map<WordType, std::unique_ptr<Widget>> widgets;
    Widget* activeWidget = nullptr;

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

    const char* dirLabel() const { return dir == Direction::EnToId ? "EN -> ID" : "ID -> EN"; }

    void refreshList() {
        words = dict.list(dir, searchInput);
        lastFilter = searchInput;
    }

    void lookup(const std::string& raw) {
        const std::string query = trimCopy(raw);
        if (query.empty()) {
            status = "Masukkan kata yang ingin dicari terlebih dahulu.";
            return;
        }

        hasResult = true;
        activeWidget = nullptr;
        const Dictionary::Node* node = dict.find(dir, query);
        if (!node) {
            found = false;
            curWord = query;
            curMeaning.clear();
            curType = WordType::Normal;
            status = "Kata \"" + query + "\" tidak ditemukan pada mode " + dirLabel() + ".";
            return;
        }

        found = true;
        curWord = node->key;
        curMeaning = node->value.meaning;
        curType = node->value.type;
        status = "Kata ditemukan lewat pencarian Red-Black Tree.";

        if (curType == WordType::EasterEgg) {
            status = easteregg::playKwitang() ? "EASTER EGG KWITANG! Video diputar."
                                              : "EASTER EGG KWITANG terpicu, tetapi assets/kwitang.mp4 tidak ditemukan.";
        } else if (curType != WordType::Normal) {
            activeWidget = widgets[curType].get();
            if (activeWidget) {
                activeWidget->onOpen();
                status = std::string("Membuka: ") + activeWidget->title();
            }
        }
    }

    void switchDirection() {
        dir = (dir == Direction::EnToId) ? Direction::IdToEn : Direction::EnToId;
        scroll = {0, 0};
        hasResult = false;
        activeWidget = nullptr;
        refreshList();
        status = std::string("Mode kamus diubah ke ") + dirLabel() + ".";
    }

    void drawHeader() {
        DrawRectangle(0, 0, kWidth, 70, {24, 34, 56, 255});
        DrawText("KAMUS BILINGUAL C++ (RED-BLACK TREE)", 24, 14, 22, RAYWHITE);
        DrawText("Pencarian dengan Red-Black Tree | Easter egg | Prosedur | Aplikasi tertanam",
                 24, 42, 13, {176, 196, 222, 255});

        const std::string label = std::string("Mode: ") + dirLabel();
        if (GuiButton({920, 16, 175, 38}, label.c_str())) switchDirection();
    }

    void drawSearchBar() {
        const Rectangle box{24, 86, 760, 40};
        bool trigger = false;
        const bool wasEditing = editing;

        if (GuiTextBox(box, searchInput, sizeof(searchInput), editing)) {
            editing = !editing;
            if (wasEditing && IsKeyPressed(KEY_ENTER)) trigger = true;
        }
        if (searchInput[0] == '\0' && !editing) {
            DrawText("Ketik kata (contoh: book, coin, dice, spinner, stopwatch, calculator)...",
                     static_cast<int>(box.x) + 12, static_cast<int>(box.y) + 12, 15, GRAY);
        }
        if (lastFilter != searchInput) {
            scroll = {0, 0};
            refreshList();
        }

        if (GuiButton({796, 86, 145, 40}, "Cari Kata") || trigger) lookup(searchInput);
        if (GuiButton({953, 86, 142, 40}, "Reset Filter")) {
            searchInput[0] = '\0';
            editing = false;
            scroll = {0, 0};
            refreshList();
            status = "Filter direset. Menampilkan " + std::to_string(words.size()) + " kosakata.";
        }
    }

    void drawWordList() {
        const Rectangle panel{24, 142, 360, 574};
        const Rectangle bounds{36, 182, 336, 522};
        const Vector2 mouse = GetMousePosition();
        Rectangle view{0, 0, 0, 0};

        DrawRectangleRounded(panel, 0.02f, 8, WHITE);
        DrawRectangleLinesEx(panel, 1.5f, kBorder);

        const std::string title = "Daftar Kosakata A-Z (" + std::to_string(words.size()) + " kata)";
        DrawText(title.c_str(), 38, 156, 16, kInk);

        const Rectangle content{0, 0, bounds.width - 16,
                                words.empty() ? kRowHeight : static_cast<float>(words.size()) * kRowHeight};
        GuiScrollPanel(bounds, nullptr, content, &scroll, &view);

        BeginScissorMode(static_cast<int>(view.x), static_cast<int>(view.y),
                         static_cast<int>(view.width), static_cast<int>(view.height));
        if (words.empty()) {
            DrawText("Tidak ada kata yang cocok.", static_cast<int>(view.x) + 12, static_cast<int>(view.y) + 14, 15, GRAY);
        }
        for (std::size_t i = 0; i < words.size(); i++) {
            const Dictionary::Node* node = words[i];
            const Rectangle row{view.x + 4, view.y + scroll.y + i * kRowHeight + 2, view.width - 8, kRowHeight - 4};
            if (row.y + row.height < view.y || row.y > view.y + view.height) continue;

            const bool selected = hasResult && found && curWord == node->key;
            const bool hovered = CheckCollisionPointRec(mouse, view) && CheckCollisionPointRec(mouse, row);
            Color bg = (i % 2 == 0) ? WHITE : Color{248, 250, 252, 255};
            if (selected) bg = {219, 234, 254, 255};
            else if (hovered) bg = {241, 245, 249, 255};
            DrawRectangleRounded(row, 0.15f, 4, bg);

            std::string text = std::to_string(i + 1) + ". " + node->key;
            Color color = kInk;
            if (node->value.type != WordType::Normal) {
                text += (node->value.type == WordType::EasterEgg) ? "  [EASTER EGG]" : "  [FITUR]";
                color = {190, 24, 93, 255};
            }
            DrawText(text.c_str(), static_cast<int>(row.x) + 10, static_cast<int>(row.y) + 7, 15, color);

            if (hovered && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) lookup(node->key);
        }
        EndScissorMode();
    }

    void drawResultCard() {
        const Rectangle card{402, 142, 693, 200};
        const Rectangle badge{424, 156, 180, 26};

        DrawRectangleRounded(card, 0.02f, 8, WHITE);
        DrawRectangleLinesEx(card, 1.5f, kBorder);
        DrawRectangleRounded(badge, 0.3f, 6,
                             dir == Direction::EnToId ? Color{37, 99, 235, 255} : Color{5, 150, 105, 255});
        DrawText(dir == Direction::EnToId ? "ENGLISH -> INDONESIA" : "INDONESIA -> ENGLISH",
                 static_cast<int>(badge.x) + 12, static_cast<int>(badge.y) + 7, 13, RAYWHITE);

        if (!hasResult) {
            DrawText("Selamat datang di Kamus Red-Black Tree!", 424, 196, 24, kInk);
            DrawText("Pilih kata di daftar kiri atau ketik di kolom pencarian.", 424, 232, 16, {71, 85, 105, 255});
            DrawText("Coba: book/buku, coin/koin, dice/dadu, spinner, stopwatch, calculator/kalkulator", 424, 258, 15,
                     {190, 24, 93, 255});
        } else if (found) {
            DrawText(curWord.c_str(), 424, 194, 34, kInk);
            DrawLine(424, 238, 1070, 238, {226, 232, 240, 255});
            DrawText("Terjemahan:", 424, 248, 15, kMuted);
            DrawText(curMeaning.c_str(), 424, 270, 26, {30, 64, 175, 255});
        } else {
            DrawText("Kata Tidak Ditemukan", 424, 200, 28, {185, 28, 28, 255});
        }

        const double n = static_cast<double>(dict.size(dir));
        char stats[192];
        std::snprintf(stats, sizeof(stats), "RBT %s: %d node | tinggi %d | batas 2.log2(n+1) = %.1f",
                      dirLabel(), static_cast<int>(dict.size(dir)), dict.height(dir), 2.0 * std::log2(n + 1.0));
        DrawText(stats, 424, 304, 13, kMuted);
        DrawText(status.c_str(), 424, 322, 13, {51, 65, 85, 255});
    }

    void drawWidgetPanel() {
        const Rectangle panel{402, 358, 693, 358};
        DrawRectangleRounded(panel, 0.02f, 8, WHITE);
        DrawRectangleLinesEx(panel, 1.5f, kBorder);

        if (!activeWidget) {
            DrawText("Panel Fitur", 424, 376, 18, kInk);
            DrawText("Cari kata pemicu untuk membuka prosedur atau aplikasi di sini.", 424, 410, 15, kMuted);
            DrawText("Prosedur: coin (koin), dice (dadu), spinner (pemutar)", 424, 442, 15, kMuted);
            DrawText("Aplikasi: stopwatch, calculator (kalkulator)", 424, 466, 15, kMuted);
            DrawText("Easter egg: book (buku)", 424, 490, 15, kMuted);
            return;
        }

        DrawText(activeWidget->title(), 424, 372, 18, kInk);
        DrawLine(424, 400, 1070, 400, {226, 232, 240, 255});
        activeWidget->draw({414, 408, 671, 300});
    }
};

int main() {
    App app;
    app.run();
    return 0;
}
