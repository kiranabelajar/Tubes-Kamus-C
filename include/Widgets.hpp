#pragma once

#include <memory>

#include "Dictionary.hpp"
#include "raylib.h"

// Prosedur (lempar koin, dua dadu, spinner) dan aplikasi tertanam (stopwatch, kalkulator)
// yang muncul di dalam jendela kamus saat kata pemicunya dicari.
class Widget {
public:
    virtual ~Widget() = default;
    virtual const char* title() const = 0;
    virtual void onOpen() {}
    virtual void draw(Rectangle area) = 0;
};

// nullptr jika tipe kata tidak punya widget.
std::unique_ptr<Widget> makeWidget(WordType type);
