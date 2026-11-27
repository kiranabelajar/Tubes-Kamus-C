# Kamus Bilingual C (Pure C + Raylib)

Aplikasi kamus bilingual **English ↔ Indonesia** berbasis GUI desktop yang dibangun sepenuhnya menggunakan bahasa **C**, **Raylib**, dan **Raygui**. Proyek ini dibuat untuk mengimplementasikan berbagai struktur data dan algoritma klasik secara langsung tanpa library struktur data eksternal.

---

## Fitur Utama

- **Pencarian Dua Arah (`EN -> ID` & `ID -> EN`)**  
  Ubah arah terjemahan dengan tombol mode di header (`Mode: EN -> ID` / `Mode: ID -> EN`).
- **Filter & Pencarian Real-Time**  
  Kolom pencarian memfilter daftar kosakata secara langsung (*case-insensitive substring match*), mendukung klik item pada daftar maupun pencarian langsung dengan tombol **Cari Kata** atau `Enter`.
- **4 Mode Pengurutan Kosakata**  
  - `A-Z (BST In-Order)`
  - `Z-A (Merge Sort)`
  - `Terpendek (Merge Sort)`
  - `Terpanjang (Merge Sort)`
- **Navigasi Mundur (`< Back`) dengan Stack**  
  Menyimpan riwayat kata beserta mode bahasanya sehingga pengguna dapat kembali ke hasil pencarian sebelumnya.
- **Pencarian Terakhir dengan Doubly Linked-List Queue**  
  Menampilkan hingga 8 pencarian terakhir secara *recent-first*, dapat diklik untuk membuka kembali terjemahan atau dibersihkan melalui tombol **Hapus Riwayat**. Pencarian kata yang sama akan memindahkan entri ke posisi terbaru.
- **Penggabungan Arti untuk Key Duplikat**  
  Jika satu kata memiliki lebih dari satu padanan arti pada dataset, terjemahan otomatis digabungkan (dipisahkan koma).
- **Easter Egg Kwitang**  
  Mencari kata **`book`** (pada mode `EN -> ID`) atau **`buku`** (pada mode `ID -> EN`) akan memicu pemutaran video `assets/kwitang.mp4` di jendela pop-up (`360x640`) menggunakan `ffplay` (dengan fallback `xdg-open`).

---

## Struktur Data & Algoritma

| Modul | File | Implementasi & Fungsi |
| :--- | :--- | :--- |
| **Red-Black Tree Hashmap** | [`rb_hashmap.h`](src/structures/rb_hashmap.h), [`rb_hashmap.c`](src/structures/rb_hashmap.c) | Self-balancing BST (rotasi kiri/kanan + *recoloring* `insert_fixup`) untuk indeks terpisah `dictEnToId` dan `dictIdToEn`, pencarian *case-insensitive*, serta *BST In-Order Traversal* terurut A–Z. |
| **History Stack** | [`stack.h`](src/structures/stack.h), [`stack.c`](src/structures/stack.c) | *Singly Linked-List Stack* (`stack_push`, `stack_pop`, `stack_peek`, `stack_clear`) untuk fitur navigasi `< Back`. |
| **Recent Queue** | [`queue.h`](src/structures/queue.h), [`queue.c`](src/structures/queue.c) | *Doubly Linked-List Bounded Queue* (kapasitas default `8`) yang otomatis mengeluarkan elemen terlama (`front`) saat penuh dan memindahkan entri duplikat ke posisi terbaru (`rear`). |
| **Merge Sort** | [`sorting.h`](src/structures/sorting.h), [`sorting.c`](src/structures/sorting.c) | Algoritma *Merge Sort* untuk mengurutkan array pointer `RBNode` secara `Z-A`, panjang kata terpendek, dan panjang kata terpanjang. |

---

## Struktur Proyek

```text
Tubes-Kamus-C/
├── assets/
│   ├── kamus.txt              # Dataset kosakata (100 entri, format pipe-delimited)
│   ├── kwitang.mp4            # Video Easter Egg Kwitang
│   └── kwitang.mp3            # Audio aset pendukung
├── src/
│   ├── main.c                 # Entry point & antarmuka Raylib + Raygui (1120x740 @ 60 FPS)
│   ├── dictionary/
│   │   ├── txt_loader.h
│   │   └── txt_loader.c       # Parser dataset assets/kamus.txt ke dua RBHashMap
│   ├── structures/
│   │   ├── rb_hashmap.h / .c  # Red-Black Tree Hashmap
│   │   ├── stack.h / .c       # History Stack
│   │   ├── queue.h / .c       # Recent Search Queue
│   │   └── sorting.h / .c     # Merge Sort
│   └── easteregg/
│       ├── gimmick.h
│       └── gimmick.c          # Trigger & pemutar video Easter Egg Kwitang
└── kamus_app                  # Binary executable (Linux x86_64)
```

---

## Format Dataset (`assets/kamus.txt`)

Setiap baris pada [`assets/kamus.txt`](assets/kamus.txt) menggunakan format pemisah pipe (`|`):

```text
english|indonesia|TIPE
```

Contoh:

```text
apple|apel|NORMAL
water|air|NORMAL
book|buku|EASTER_EGG_KWITANG
```

- Baris kosong dan baris yang diawali tanda `#` akan diabaikan oleh loader.
- Nilai `TIPE` yang dikenali: `NORMAL` dan `EASTER_EGG_KWITANG`.
- Kapasitas daftar tampilan kosakata pada UI saat ini diatur maksimal `1024` entri (`MAX_WORDS` di [`src/main.c`](src/main.c)).

---

## Prasyarat & Cara Menjalankan (Linux)

### Prasyarat
- **GCC** (atau compiler C standar lainnya)
- **Raylib** (`raylib.h`, `libraylib`) dan **Raygui** (`raygui.h`) terpasang (misalnya di `/usr/local/include` dan `/usr/local/lib`)
- Library sistem Linux untuk Raylib (`X11`, `m`, `pthread`, `dl`, `rt`)
- *(Opsional)* **`ffplay`** (bagian dari `ffmpeg`) atau **`xdg-open`** untuk memutar video Easter Egg Kwitang

### Clone & Kompilasi

```bash
git clone https://github.com/kiranabelajar/Tubes-Kamus-C.git
cd Tubes-Kamus-C

gcc src/main.c \
    src/dictionary/txt_loader.c \
    src/structures/rb_hashmap.c \
    src/structures/stack.c \
    src/structures/queue.c \
    src/structures/sorting.c \
    src/easteregg/gimmick.c \
    -o kamus_app \
    -I/usr/local/include -L/usr/local/lib \
    -lraylib -lm -lpthread -ldl -lrt -lX11
```

### Menjalankan Aplikasi

Pastikan menjalankan binary dari **root folder proyek** agar path relatif `assets/kamus.txt` dan `assets/kwitang.mp4` dapat ditemukan:

```bash
./kamus_app
```
