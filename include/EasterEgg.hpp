#pragma once

#include <string>

namespace easteregg {

// Mencari file di assets/ (dari root project atau dari folder di dalamnya). Kosong jika tidak ada.
std::string findAsset(const std::string& name);

// Memutar assets/kwitang.mp4 lewat pemutar bawaan sistem. false jika file tidak ditemukan.
bool playKwitang();

} // namespace easteregg
