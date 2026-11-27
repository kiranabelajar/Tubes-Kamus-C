#ifndef GIMMICK_H
#define GIMMICK_H

#include "../structures/rb_hashmap.h"

#define KWITANG_VIDEO_PATH "assets/kwitang.mp4"

/* Cek apakah kata termasuk trigger Easter Egg Kwitang ("book" EN->ID atau "buku" ID->EN) */
int is_kwitang_easter_egg(const char *word, int mode, WordType tipe);

/*
 * Memutar video assets/kwitang.mp4 di background Linux:
 * - Prioritas: ffplay -noborder -autoexit -x 360 -y 640 assets/kwitang.mp4 &
 * - Fallback : xdg-open assets/kwitang.mp4 &
 * Return:
 *   1 = diputar dengan ffplay
 *   2 = diputar dengan xdg-open
 *   0 = file video tidak ditemukan / gagal diputar
 */
int trigger_kwitang_gimmick(const char *video_path);

#endif
