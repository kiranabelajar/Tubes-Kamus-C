#include "Widgets.hpp"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

#include "raygui.h"

namespace {

int randomInt(int lo, int hi) {
    static std::mt19937 gen(std::random_device{}() ^
                            static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
    return std::uniform_int_distribution<int>(lo, hi)(gen);
}

void drawCentered(const std::string& text, float cx, float cy, int size, Color color) {
    DrawText(text.c_str(), static_cast<int>(cx - MeasureText(text.c_str(), size) / 2.0f),
             static_cast<int>(cy - size / 2.0f), size, color);
}

bool button(Rectangle bounds, const char* label, bool enabled = true) {
    if (!enabled) GuiSetState(STATE_DISABLED);
    const bool clicked = GuiButton(bounds, label);
    if (!enabled) GuiSetState(STATE_NORMAL);
    return enabled && clicked;
}

const Color kInk{15, 23, 42, 255};

// Prosedur: lempar koin.
class CoinFlip : public Widget {
public:
    const char* title() const override { return "Prosedur: Lempar Koin (Flip a Coin)"; }
    void onOpen() override { flip(); }

    void draw(Rectangle a) override {
        const float cx = a.x + a.width / 2;
        const float cy = a.y + 100;
        bool showHeads = heads;
        float squash = 1.0f;

        if (spinning) {
            const float t = static_cast<float>(GetTime() - startTime);
            if (t >= 0.8f) {
                spinning = false;
            } else {
                squash = std::fabs(std::cos(t * 14.0f));
                showHeads = (static_cast<int>(t * 14.0f / 3.14159f) % 2) == 0;
            }
        }

        const float rx = 80.0f * (squash < 0.05f ? 0.05f : squash);
        DrawEllipse(static_cast<int>(cx), static_cast<int>(cy), rx, 80, showHeads ? GOLD : ORANGE);
        DrawEllipseLines(static_cast<int>(cx), static_cast<int>(cy), rx, 80, DARKBROWN);
        if (squash > 0.6f) drawCentered(showHeads ? "GAMBAR" : "ANGKA", cx, cy, 24, DARKBROWN);

        drawCentered(spinning ? "Melempar..." : (heads ? "Hasil: GAMBAR" : "Hasil: ANGKA"),
                     cx, a.y + 205, 22, kInk);
        if (button({cx - 70, a.y + 230, 140, 34}, "Lempar Lagi", !spinning)) flip();
    }

private:
    bool heads = true;
    bool spinning = false;
    double startTime = 0;

    void flip() {
        heads = randomInt(0, 1) == 0;
        spinning = true;
        startTime = GetTime();
    }
};

// Prosedur: lempar dua dadu.
class TwoDice : public Widget {
public:
    const char* title() const override { return "Prosedur: Lempar Dua Dadu (Roll Two Dice)"; }
    void onOpen() override { roll(); }

    void draw(Rectangle a) override {
        const float cx = a.x + a.width / 2;
        const float top = a.y + 40;
        bool animating = false;
        int shown[2] = {value[0], value[1]};

        if (rolling) {
            if (GetTime() - startTime >= 0.6) {
                rolling = false;
            } else {
                animating = true;
                if (static_cast<int>(GetTime() * 20) != lastTick) {
                    lastTick = static_cast<int>(GetTime() * 20);
                    face[0] = randomInt(1, 6);
                    face[1] = randomInt(1, 6);
                }
                shown[0] = face[0];
                shown[1] = face[1];
            }
        }

        drawDie(cx - 110, top, 90, shown[0]);
        drawDie(cx + 20, top, 90, shown[1]);
        drawCentered(animating ? "Mengocok..." : "Total: " + std::to_string(value[0] + value[1]),
                     cx, a.y + 175, 24, kInk);
        if (button({cx - 70, a.y + 210, 140, 34}, "Lempar Lagi", !animating)) roll();
    }

private:
    int value[2] = {1, 1};
    int face[2] = {1, 1};
    int lastTick = -1;
    bool rolling = false;
    double startTime = 0;

    void roll() {
        value[0] = randomInt(1, 6);
        value[1] = randomInt(1, 6);
        rolling = true;
        startTime = GetTime();
    }

    static void drawDie(float x, float y, float size, int v) {
        static const int masks[7] = {0, 0x010, 0x101, 0x111, 0x145, 0x155, 0x16D};
        DrawRectangleRounded({x - 2, y - 2, size + 4, size + 4}, 0.2f, 8, kInk);
        DrawRectangleRounded({x, y, size, size}, 0.2f, 8, RAYWHITE);
        for (int cell = 0; cell < 9; cell++) {
            if (!(masks[v] & (1 << cell))) continue;
            const float px = x + size * (0.25f + 0.25f * (cell % 3));
            const float py = y + size * (0.25f + 0.25f * (cell / 3));
            DrawCircle(static_cast<int>(px), static_cast<int>(py), size * 0.08f, kInk);
        }
    }
};

// Prosedur: spinner (roda berputar, penunjuk di atas).
class Spinner : public Widget {
public:
    const char* title() const override { return "Prosedur: Spinner"; }
    void onOpen() override { spin(); }

    void draw(Rectangle a) override {
        const Vector2 c{a.x + a.width / 2, a.y + 130};
        const float radius = 105.0f;
        const float seg = 360.0f / kSegments;

        if (spinning) {
            const float dt = GetFrameTime();
            rotation += speed * dt;
            speed *= std::exp(-1.1f * dt);
            if (speed < 8.0f) {
                spinning = false;
                float rel = std::fmod(270.0f - rotation, 360.0f);
                if (rel < 0) rel += 360.0f;
                result = static_cast<int>(rel / seg) + 1;
            }
        }

        static const Color palette[kSegments] = {SKYBLUE, ORANGE, LIME, PINK, GOLD, VIOLET, GREEN, RED};
        for (int i = 0; i < kSegments; i++) {
            const float start = rotation + i * seg;
            DrawCircleSector(c, radius, start, start + seg, 0, palette[i]);
            const float mid = (start + seg / 2) * 3.14159f / 180.0f;
            drawCentered(std::to_string(i + 1), c.x + std::cos(mid) * radius * 0.68f,
                         c.y + std::sin(mid) * radius * 0.68f, 22, kInk);
        }
        DrawCircleLines(static_cast<int>(c.x), static_cast<int>(c.y), radius, kInk);
        DrawTriangle({c.x, c.y - radius + 8}, {c.x + 12, c.y - radius - 14}, {c.x - 12, c.y - radius - 14}, MAROON);

        drawCentered(spinning ? "Berputar..." : "Hasil: " + std::to_string(result),
                     c.x, a.y + 262, 22, kInk);
        if (button({a.x + a.width - 170, a.y + 130, 140, 34}, "Putar Lagi", !spinning)) spin();
    }

private:
    static constexpr int kSegments = 8;
    float rotation = 0;
    float speed = 0;
    bool spinning = false;
    int result = 1;

    void spin() {
        speed = static_cast<float>(randomInt(700, 1100));
        spinning = true;
    }
};

// Aplikasi tertanam: stopwatch.
class Stopwatch : public Widget {
public:
    const char* title() const override { return "Aplikasi: Stopwatch"; }
    void onOpen() override { reset(); }

    void draw(Rectangle a) override {
        const float cx = a.x + a.width / 2;
        drawCentered(format(elapsed()), cx, a.y + 70, 56, kInk);

        if (button({cx - 165, a.y + 130, 100, 38}, running ? "Stop" : "Start")) {
            if (running) base = elapsed();
            else startStamp = GetTime();
            running = !running;
        }
        if (button({cx - 50, a.y + 130, 100, 38}, "Lap", running)) laps.push_back(elapsed());
        if (button({cx + 65, a.y + 130, 100, 38}, "Reset")) reset();

        const int first = laps.size() > 4 ? static_cast<int>(laps.size()) - 4 : 0;
        for (int i = first; i < static_cast<int>(laps.size()); i++) {
            drawCentered("Lap " + std::to_string(i + 1) + "   " + format(laps[i]), cx,
                         a.y + 195 + (i - first) * 24, 18, DARKGRAY);
        }
    }

private:
    bool running = false;
    double base = 0;
    double startStamp = 0;
    std::vector<double> laps;

    double elapsed() const { return running ? base + (GetTime() - startStamp) : base; }

    void reset() {
        running = false;
        base = 0;
        laps.clear();
    }

    static std::string format(double t) {
        const int cs = static_cast<int>(t * 100) % 100;
        const int s = static_cast<int>(t) % 60;
        const int m = static_cast<int>(t) / 60;
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%02d:%02d.%02d", m, s, cs);
        return buf;
    }
};

// Aplikasi tertanam: kalkulator.
class Calculator : public Widget {
public:
    const char* title() const override { return "Aplikasi: Kalkulator"; }
    void onOpen() override { clear(); }

    void draw(Rectangle a) override {
        const float w = 84.0f, h = 40.0f;
        const float x0 = a.x + (a.width - 4 * w) / 2;
        const float y0 = a.y + 4;

        DrawRectangleRec({x0, y0, 4 * w - 4, 46}, RAYWHITE);
        DrawRectangleLinesEx({x0, y0, 4 * w - 4, 46}, 1.5f, GRAY);
        const int size = 28;
        DrawText(display.c_str(), static_cast<int>(x0 + 4 * w - 16 - MeasureText(display.c_str(), size)),
                 static_cast<int>(y0 + 9), size, kInk);

        static const char* keys[5][4] = {
            {"C", "<", "/", "x"}, {"7", "8", "9", "-"}, {"4", "5", "6", "+"},
            {"1", "2", "3", "="}, {"0", "", ".", ""}};
        for (int r = 0; r < 5; r++) {
            for (int col = 0; col < 4; col++) {
                const std::string key = keys[r][col];
                if (key.empty()) continue;
                const float bw = (key == "0") ? 2 * w - 4 : w - 4;
                if (GuiButton({x0 + col * w, y0 + 56 + r * (h + 4), bw, h}, key.c_str())) press(key);
            }
        }
    }

private:
    std::string display = "0";
    double acc = 0;
    char op = 0;
    bool fresh = true;

    double current() const { return std::strtod(display.c_str(), nullptr); }

    void clear() {
        display = "0";
        acc = 0;
        op = 0;
        fresh = true;
    }

    void show(double v) {
        char buf[48];
        std::snprintf(buf, sizeof(buf), "%.10g", v);
        display = buf;
    }

    bool applyPending() {
        const double b = current();
        switch (op) {
            case '+': acc += b; break;
            case '-': acc -= b; break;
            case 'x': acc *= b; break;
            case '/':
                if (b == 0) {
                    display = "Error";
                    return false;
                }
                acc /= b;
                break;
            default: acc = b; break;
        }
        show(acc);
        return true;
    }

    void press(const std::string& key) {
        if (display == "Error" && key != "C") clear();

        if (key == "C") {
            clear();
        } else if (key == "<") {
            if (!fresh && display.size() > 1) display.pop_back();
            else display = "0";
        } else if (key == ".") {
            if (fresh) display = "0.";
            else if (display.find('.') == std::string::npos) display += ".";
            fresh = false;
        } else if (key == "+" || key == "-" || key == "x" || key == "/") {
            if (op && !fresh) {
                if (!applyPending()) return;
            } else {
                acc = current();
            }
            op = key[0];
            fresh = true;
        } else if (key == "=") {
            if (op && !fresh) {
                if (!applyPending()) return;
                op = 0;
                fresh = true;
            }
        } else {
            if (fresh || display == "0") display = key;
            else if (display.size() < 14) display += key;
            fresh = false;
        }
    }
};

} // namespace

std::unique_ptr<Widget> makeWidget(WordType type) {
    switch (type) {
        case WordType::FlipCoin: return std::unique_ptr<Widget>(new CoinFlip());
        case WordType::RollDice: return std::unique_ptr<Widget>(new TwoDice());
        case WordType::Spinner: return std::unique_ptr<Widget>(new Spinner());
        case WordType::Stopwatch: return std::unique_ptr<Widget>(new Stopwatch());
        case WordType::Calculator: return std::unique_ptr<Widget>(new Calculator());
        default: return nullptr;
    }
}
