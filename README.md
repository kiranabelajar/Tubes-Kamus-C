# Kamus Bilingual C++ (Red-Black Tree)

Kamus English <-> Indonesia berbasis GUI (C++17, raylib, raygui). Seluruh pencarian memakai Red-Black Tree yang ditulis sendiri sesuai materi kuliah, tanpa `std::map` atau struktur data bawaan lain untuk indeks kata.

## Struktur Folder

```text
Tubes-Kamus-Cpp/
├── assets/
│   ├── kamus.txt          # dataset: english|indonesia|TIPE
│   ├── kwitang.mp4        # video easter egg
│   └── kwitang.mp3
├── include/
│   ├── RedBlackTree.hpp   # Red-Black Tree (template, header-only)
│   ├── Dictionary.hpp     # dua RBT: EN->ID dan ID->EN + loader dataset
│   ├── EasterEgg.hpp      # pemutar video easter egg
│   └── Widgets.hpp        # prosedur dan aplikasi tertanam
├── src/
│   ├── main.cpp           # jendela dan antarmuka
│   ├── Dictionary.cpp
│   ├── EasterEgg.cpp
│   └── Widgets.cpp
├── tests/
│   └── test_rbt.cpp       # uji aturan RBT dan dictionary
├── Makefile
└── README.md
```

## Red-Black Tree

`RedBlackTree.hpp` mengikuti materi: node berisi `parent`, `isRed`, `key`, `left`, `right` (ditambah `value`), anak NIL memakai satu node sentinel hitam, dan node baru selalu merah.

- `insert`: penyeimbangan dengan recoloring dan `rotateToLeft` / `rotateToRight`.
- `remove`: node diganti dengan node paling kiri bawah dari anak kanan, lalu `fixDelete`.
- `search` dan `inorder` (urut A-Z).
- `height()` ditampilkan di aplikasi dan dibandingkan dengan batas `2 . log2(n + 1)`.
- `isValid()` memeriksa semua aturan RBT, dipakai oleh `tests/test_rbt.cpp`.

## Fitur Tantangan

Kata-kata pemicu disimpan di dalam RBT yang sama (kolom `TIPE` di `kamus.txt`), jadi mencarinya lewat RBT langsung menjalankan fiturnya.

| Jenis | Kata (EN / ID) | Hasil |
| :--- | :--- | :--- |
| Easter egg | `book` / `buku` | memutar `assets/kwitang.mp4` |
| Prosedur | `coin` / `koin` | lempar koin (flip a coin) |
| Prosedur | `dice` / `dadu` | lempar dua dadu (roll two dice) |
| Prosedur | `spinner` / `pemutar` | roda spinner |
| Aplikasi tertanam | `stopwatch` | stopwatch (start, stop, lap, reset) |
| Aplikasi tertanam | `calculator` / `kalkulator` | kalkulator |

Prosedur dan aplikasi tampil di panel bawah jendela kamus.

## Format Dataset

```text
english|indonesia|TIPE
```

`TIPE`: `NORMAL`, `EASTER_EGG_KWITANG`, `FLIP_COIN`, `ROLL_DICE`, `SPINNER`, `STOPWATCH`, `CALCULATOR`. Baris kosong dan baris berawalan `#` diabaikan. Key yang sama otomatis digabung artinya (misal `bulan` menjadi `moon, month`).

## Build dan Jalankan

Butuh compiler C++17, raylib, dan `raygui.h`.

Windows (raylib di `C:\raylib\include` dan `C:\raylib\lib`):

```bash
g++ -std=c++17 -Iinclude -IC:/raylib/include src/*.cpp -o kamus_app.exe -LC:/raylib/lib -lraylib -lopengl32 -lgdi32 -lwinmm
```

Linux:

```bash
g++ -std=c++17 -Iinclude src/*.cpp -o kamus_app -lraylib -lm -lpthread -ldl -lrt -lX11
```

Atau pakai `make` (`make run`, `make test`, `make clean`). Jalankan dari root folder project agar `assets/` terbaca.
