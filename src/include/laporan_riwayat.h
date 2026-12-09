#ifndef LAPORAN_RIWAYAT_H
#define LAPORAN_RIWAYAT_H

#include "data.h"

/* Menu 1: Ringkasan untuk Dashboard */
void tampilkanDashboard(SistemFarmCare *app);

/* Menu 9: Laporan dan Estimasi Keuntungan (F14, F15) */
void menuLaporanKeuntungan(SistemFarmCare *app);
void tampilkanRekapPanenBulanan(SistemFarmCare *app); /* Menggunakan Array[12] */
void tampilkanEstimasiKeuntungan(SistemFarmCare *app);

/* Menu 10: Riwayat / Undo (Stack LIFO) */
void menuRiwayatUndo(SistemFarmCare *app);
void pushRiwayat(SistemFarmCare *app, const char *deskripsi, JenisAksi aksi, int id_tanaman, float nilai_lama);
void tampilkanRiwayat(SistemFarmCare *app);
void undoAksiTerakhir(SistemFarmCare *app);

#endif