#ifndef TANAMAN_PANEN_H
#define TANAMAN_PANEN_H

#include "data.h"

/* Fungsi Pembantu Pencarian (Mengembalikan pointer node) */
NodeTanaman* cariTanamanByID(SistemFarmCare *app, int id);

/* Menu 2: Kelola Data Tanaman (F01, F02, F03) */
void menuKelolaTanaman(SistemFarmCare *app);
void tambahTanaman(SistemFarmCare *app);
void tampilkanDaftarTanaman(SistemFarmCare *app);
void ubahTanaman(SistemFarmCare *app);
void hapusTanaman(SistemFarmCare *app);
void tampilkanTanamanByKategori(SistemFarmCare *app);

/* Menu 3: Pencatatan Hasil Panen (F04) */
void menuCatatPanen(SistemFarmCare *app);
void catatHasilPanen(SistemFarmCare *app);
void tampilkanRiwayatPanen(SistemFarmCare *app);

/* Menu 4: Pengelolaan Persediaan (F05) */
void menuPersediaan(SistemFarmCare *app);
void tampilkanStok(SistemFarmCare *app);
void cekStokMinimum(SistemFarmCare *app, float batas_minimum);

/* Menu 6: Harga Jual (F08) */
void menuHargaJual(SistemFarmCare *app);
void aturHargaJual(SistemFarmCare *app);

void cariTanamanByNama(SistemFarmCare *app);
void tampilkanHargaJual(SistemFarmCare *app);

#endif