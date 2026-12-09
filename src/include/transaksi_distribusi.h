#ifndef TRANSAKSI_DISTRIBUSI_H
#define TRANSAKSI_DISTRIBUSI_H

#include "data.h"

/* Menu 5: Biaya Produksi (F06, F07) */
void menuBiayaProduksi(SistemFarmCare *app);
void tambahBiayaProduksi(SistemFarmCare *app);
void tampilkanRincianBiaya(SistemFarmCare *app);
float hitungTotalBiayaTanaman(SistemFarmCare *app, int id_tanaman);

/* Menu 7: Penjualan (F09, F10, F11, F13) */
void menuPenjualan(SistemFarmCare *app);
void catatPenjualan(SistemFarmCare *app);
void tampilkanDaftarPenjualan(SistemFarmCare *app);

/* Menu 8: Distribusi (F12, F13) */
void menuDistribusi(SistemFarmCare *app);
void catatDistribusi(SistemFarmCare *app);
void tampilkanDaftarDistribusi(SistemFarmCare *app);
void ubahStatusDistribusi(SistemFarmCare *app);

NodeTransaksi *cariTransaksiByID(SistemFarmCare *app, int id_transaksi);

#endif