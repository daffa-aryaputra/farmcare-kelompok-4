#include <stdio.h>

#include "include/data.h"
#include "include/file_manager.h"
#include "include/laporan_riwayat.h"
#include "include/tanaman_panen.h"
#include "include/transaksi_distribusi.h"
#include "include/utility.h"

/* --- DEKLARASI FUNGSI INTERNAL (STATIC) --- */
static void inisialisasiSistem(SistemFarmCare *app);
static void tampilkanMenuUtama(void);
static void jedaLayar(void);

/* Mengatur seluruh pointer Linked List dan Stack ke NULL sebelum dipakai */
static void inisialisasiSistem(SistemFarmCare *app) {
    if (app == NULL) {
        return;
    }

    app->head_tanaman = NULL;
    app->head_panen = NULL;
    app->head_biaya = NULL;
    app->head_transaksi = NULL;
    app->head_distribusi = NULL;
    app->top_riwayat = NULL;
}

/* Menampilkan 12 menu utama sesuai pemetaan header seluruh modul FarmCare */
static void tampilkanMenuUtama(void) {
    printf("\n====================================================\n");
    printf("   FARMCARE - SISTEM PANEN & DISTRIBUSI PERTANIAN   \n");
    printf("====================================================\n");
    printf("   1. Dashboard Ringkasan\n");
    printf("   2. Kelola Data Tanaman\n");
    printf("   3. Pencatatan Hasil Panen\n");
    printf("   4. Pengelolaan Persediaan (Stok)\n");
    printf("   5. Biaya Produksi\n");
    printf("   6. Pengaturan Harga Jual\n");
    printf("   7. Transaksi Penjualan\n");
    printf("   8. Distribusi Hasil Panen\n");
    printf("   9. Laporan Panen Bulanan & Estimasi Keuntungan\n");
    printf("  10. Riwayat Aktivitas & Undo\n");
    printf("  11. Simpan / Muat Data File\n");
    printf("  12. Keluar Aplikasi\n");
    printf("====================================================\n");
}

/* Menahan layar secara portabel lintas OS tanpa <conio.h> atau system("pause") */
static void jedaLayar(void) {
    char dummy[8];
    printf("\nTekan [Enter] untuk kembali ke menu utama...");
    bacaBaris(dummy, sizeof(dummy));
}

int main(void) {
    SistemFarmCare app;
    int berjalan = 1;
    int ada_perubahan = 0;

    inisialisasiSistem(&app);

    /* Muat seluruh data tersimpan dari 5 file teks saat startup */
    printf("Memuat data FarmCare...\n");
    muatSemuaData(&app);

    while (berjalan) {
        tampilkanMenuUtama();

        int pilihan = inputInt("Pilih menu (1-12): ", 1, 12);
        printf("\n");

        switch (pilihan) {
            /* Menu 1: laporan_riwayat.h */
            case 1:
                tampilkanDashboard(&app);
                break;

            /* Menu 2, 3, 4: tanaman_panen.h */
            case 2:
                menuKelolaTanaman(&app);
                ada_perubahan = 1;
                break;
            case 3:
                menuCatatPanen(&app);
                ada_perubahan = 1;
                break;
            case 4:
                menuPersediaan(&app);
                break;

            /* Menu 5: transaksi_distribusi.h */
            case 5:
                menuBiayaProduksi(&app);
                ada_perubahan = 1;
                break;

            /* Menu 6: tanaman_panen.h */
            case 6:
                menuHargaJual(&app);
                ada_perubahan = 1;
                break;

            /* Menu 7, 8: transaksi_distribusi.h */
            case 7:
                menuPenjualan(&app);
                ada_perubahan = 1;
                break;
            case 8:
                menuDistribusi(&app);
                ada_perubahan = 1;
                break;

            /* Menu 9: laporan_riwayat.h (Sub-pilihan laporan) */
            
/* Menu 9: laporan_riwayat.h */
            case 9:
                menuLaporanKeuntungan(&app);
                break;

            /* Menu 10: laporan_riwayat.h */
            case 10:
                menuRiwayatUndo(&app);
                ada_perubahan = 1;
                break;

            /* Menu 11: file_manager.h */
            case 11: {
                printf("--- MANAJEMEN FILE DATA ---\n");
                printf("1. Simpan Semua Data ke File\n");
                printf("2. Muat Ulang Data dari File\n");
                printf("0. Kembali\n");
                int sub_file = inputInt("Pilih aksi (0-2): ", 0, 2);
                printf("\n");

                if (sub_file == 1) {
                    simpanSemuaData(&app);
                    ada_perubahan = 0;
                } else if (sub_file == 2) {
                    int lanjut = 1;
                    if (ada_perubahan) {
                        lanjut = inputKonfirmasi(
                            "Perubahan yang belum disimpan akan hilang. Tetap muat ulang? (y/n): "
                        );
                    }
                    if (lanjut) {
                        muatSemuaData(&app);
                        ada_perubahan = 0;
                    }
                }
                break;
            }

            /* Menu 12: Keluar dengan pengingat simpan */
            case 12:
                if (ada_perubahan) {
                    int simpan = inputKonfirmasi(
                        "Ada perubahan data yang belum disimpan. Simpan sebelum keluar? (y/n): "
                    );
                    if (simpan) {
                        simpanSemuaData(&app);
                        ada_perubahan = 0;
                    }
                }
                berjalan = 0;
                break;

            default:
                printf("[!] Pilihan menu tidak dikenali.\n");
                break;
        }

        if (berjalan) {
            jedaLayar();
        }
    }

    /* Bebaskan seluruh memori Linked List & Stack sebelum program berakhir */
    bebaskanSemuaMemori(&app);
    printf("\nTerima kasih telah menggunakan FarmCare. Sampai jumpa!\n");

    return 0;
}