#ifndef TXT_LOADER_H
#define TXT_LOADER_H

#include "../structures/rb_hashmap.h"

/*
 * Membaca dataset kamus format pipe:
 *   english|indonesia|TIPE
 * dan mengisi kedua instance Red-Black Tree Hashmap (EN->ID & ID->EN).
 * Mengembalikan jumlah baris valid yang berhasil dimuat, atau -1 jika file gagal dibuka.
 */
int load_kamus_txt(const char *filepath, RBHashMap *en_to_id, RBHashMap *id_to_en);

#endif
