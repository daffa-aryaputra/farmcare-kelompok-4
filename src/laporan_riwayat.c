#include "include/laporan_riwayat.h"
#include "include/utility.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define JUMLAH_BULAN 12
#define BATAS_STOK_MENIPIS 10.0f
#define EPSILON_LABA 0.01f

/* --- FUNGSI INTERNAL (STATIC) --- */

/* Mengekstrak bulan (1-12) dari string tanggal berformat DD-MM-YYYY.
   Mengembalikan 0 jika format tanggal tidak valid. */
static int ekstrakBulan(const char *tanggal) {
    if (tanggal == NULL || strlen(tanggal) < 10) {
        return 0;
    }
    if (tanggal[2] != '-' || tanggal[5] != '-') {
        return 0;
    }
    if (!isdigit((unsigned char)tanggal[3]) || !isdigit((unsigned char)tanggal[4])) {
        return 0;
    }

    int bulan = (tanggal[3] - '0') * 10 + (tanggal[4] - '0');
    if (bulan < 1 || bulan > 12) {
        return 0;
    }
    return bulan;
}

/* Mengekstrak tahun (YYYY) dari string tanggal berformat DD-MM-YYYY.
   Mengembalikan 0 jika tidak valid. */
static int ekstrakTahun(const char *tanggal) {
    if (tanggal == NULL || strlen(tanggal) < 10) {
        return 0;
    }
    for (int i = 6; i < 10; i++) {
        if (!isdigit((unsigned char)tanggal[i])) {
            return 0;
        }
    }
    return (int)strtol(tanggal + 6, NULL, 10);
}

/* Menghitung estimasi keuntungan proporsional untuk satu tanaman.
   Proporsi biaya produksi dihitung berdasarkan perbandingan jumlah terjual
   terhadap total volume tersedia (terjual + sisa stok). */
static float hitungKeuntunganTanaman(
    const SistemFarmCare *app,
    const Tanaman *tanaman,
    float *out_terjual,
    float *out_pendapatan,
    float *out_biaya_prod_total,
    float *out_biaya_proporsional,
    float *out_biaya_dist
) {
    if (app == NULL || tanaman == NULL) {
        return 0.0f;
    }

    float total_terjual = 0.0f;
    float total_pendapatan = 0.0f;
    float total_biaya_prod = 0.0f;
    float total_biaya_dist = 0.0f;

    /* Akumulasi penjualan untuk tanaman terkait */
    const NodeTransaksi *curr_trx = app->head_transaksi;
    while (curr_trx != NULL) {
        if (curr_trx->data.id_tanaman == tanaman->id) {
            total_terjual += curr_trx->data.jumlah;
            total_pendapatan += curr_trx->data.total_penjualan;
        }
        curr_trx = curr_trx->next;
    }

    /* Akumulasi seluruh biaya produksi untuk tanaman terkait */
    const NodeBiaya *curr_biaya = app->head_biaya;
    while (curr_biaya != NULL) {
        if (curr_biaya->data.id_tanaman == tanaman->id) {
            total_biaya_prod += curr_biaya->data.total_rupiah;
        }
        curr_biaya = curr_biaya->next;
    }

    /* Akumulasi seluruh biaya distribusi untuk tanaman terkait */
    const NodeDistribusi *curr_dist = app->head_distribusi;
    while (curr_dist != NULL) {
        if (curr_dist->data.id_tanaman == tanaman->id) {
            total_biaya_dist += curr_dist->data.biaya_distribusi;
        }
        curr_dist = curr_dist->next;
    }

    /* Hitung HPP (biaya produksi) secara proporsional terhadap barang yang terjual */
    float total_volume = total_terjual + tanaman->stok;
    float proporsi_terjual = 0.0f;
    if (total_volume > 0.0f) {
        proporsi_terjual = total_terjual / total_volume;
        if (proporsi_terjual > 1.0f) {
            proporsi_terjual = 1.0f;
        }
    } else if (total_terjual > 0.0f) {
        proporsi_terjual = 1.0f;
    }

    float biaya_proporsional = total_biaya_prod * proporsi_terjual;
    float estimasi_laba = total_pendapatan - biaya_proporsional - total_biaya_dist;

    if (out_terjual != NULL) *out_terjual = total_terjual;
    if (out_pendapatan != NULL) *out_pendapatan = total_pendapatan;
    if (out_biaya_prod_total != NULL) *out_biaya_prod_total = total_biaya_prod;
    if (out_biaya_proporsional != NULL) *out_biaya_proporsional = biaya_proporsional;
    if (out_biaya_dist != NULL) *out_biaya_dist = total_biaya_dist;

    return estimasi_laba;
}

/* Mencari node tanaman berdasarkan ID */
static NodeTanaman *cariTanamanById(SistemFarmCare *app, int id_tanaman) {
    if (app == NULL) {
        return NULL;
    }
    NodeTanaman *curr = app->head_tanaman;
    while (curr != NULL) {
        if (curr->data.id == id_tanaman) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

/* --- FUNGSI PUBLIK --- */

void tampilkanDashboard(SistemFarmCare *app) {
    if (app == NULL) {
        return;
    }

    int jml_tanaman = 0;
    float total_stok = 0.0f;
    const NodeTanaman *curr_t = app->head_tanaman;
    while (curr_t != NULL) {
        jml_tanaman++;
        total_stok += curr_t->data.stok;
        curr_t = curr_t->next;
    }

    int jml_panen = 0;
    float total_panen = 0.0f;
    const NodePanen *curr_p = app->head_panen;
    while (curr_p != NULL) {
        jml_panen++;
        total_panen += curr_p->data.jumlah_panen;
        curr_p = curr_p->next;
    }

    int jml_biaya = 0;
    float total_biaya_prod = 0.0f;
    const NodeBiaya *curr_b = app->head_biaya;
    while (curr_b != NULL) {
        jml_biaya++;
        total_biaya_prod += curr_b->data.total_rupiah;
        curr_b = curr_b->next;
    }

    int jml_trx = 0;
    float total_pendapatan = 0.0f;
    const NodeTransaksi *curr_trx = app->head_transaksi;
    while (curr_trx != NULL) {
        jml_trx++;
        total_pendapatan += curr_trx->data.total_penjualan;
        curr_trx = curr_trx->next;
    }

    int jml_dist = 0;
    float total_biaya_dist = 0.0f;
    const NodeDistribusi *curr_d = app->head_distribusi;
    while (curr_d != NULL) {
        jml_dist++;
        total_biaya_dist += curr_d->data.biaya_distribusi;
        curr_d = curr_d->next;
    }

    int jml_riwayat = 0;
    const NodeRiwayat *curr_r = app->top_riwayat;
    while (curr_r != NULL) {
        jml_riwayat++;
        curr_r = curr_r->next;
    }

    char buf_biaya_prod[40];
    char buf_biaya_dist[40];
    char buf_pendapatan[40];
    char buf_arus_kas[40];

    float arus_kas = total_pendapatan - (total_biaya_prod + total_biaya_dist);
    formatRupiah(total_biaya_prod, buf_biaya_prod, (int)sizeof(buf_biaya_prod));
    formatRupiah(total_biaya_dist, buf_biaya_dist, (int)sizeof(buf_biaya_dist));
    formatRupiah(total_pendapatan, buf_pendapatan, (int)sizeof(buf_pendapatan));
    formatRupiah(arus_kas, buf_arus_kas, (int)sizeof(buf_arus_kas));

    printf("\n============================================================\n");
    printf("                  DASHBOARD RINGKASAN FARMCARE              \n");
    printf("============================================================\n");
    printf(" Data Master & Stok:\n");
    printf("   - Jenis Tanaman Terdaftar  : %d jenis\n", jml_tanaman);
    printf("   - Total Stok Gudang        : %.2f unit\n", total_stok);
    printf("   - Catatan Panen            : %d entri (Total: %.2f unit)\n", jml_panen, total_panen);
    printf("------------------------------------------------------------\n");
    printf(" Operasional & Keuangan:\n");
    printf("   - Catatan Biaya Produksi   : %d entri (%s)\n", jml_biaya, buf_biaya_prod);
    printf("   - Transaksi Penjualan      : %d entri (%s)\n", jml_trx, buf_pendapatan);
    printf("   - Pengiriman / Distribusi  : %d entri (Ongkir: %s)\n", jml_dist, buf_biaya_dist);
    printf("   - Arus Kas Bersih (Cashflow): %s\n", buf_arus_kas);
    printf("------------------------------------------------------------\n");
    printf(" Riwayat Aksi (Undo Stack)    : %d aksi tersimpan\n", jml_riwayat);

    /* Tampilkan peringatan jika ada tanaman dengan stok menipis atau habis */
    printf("------------------------------------------------------------\n");
    printf(" Peringatan Stok Menipis (<= %.0f unit):\n", BATAS_STOK_MENIPIS);
    int ada_menipis = 0;
    curr_t = app->head_tanaman;
    while (curr_t != NULL) {
        if (curr_t->data.stok <= BATAS_STOK_MENIPIS) {
            printf("   [!] ID %d - %-20s : %.2f %s\n",
                   curr_t->data.id,
                   curr_t->data.nama,
                   curr_t->data.stok,
                   curr_t->data.satuan);
            ada_menipis = 1;
        }
        curr_t = curr_t->next;
    }
    if (!ada_menipis) {
        printf("   Semua stok tanaman dalam kondisi aman.\n");
    }
    printf("============================================================\n");
}

void tampilkanRekapPanenBulanan(SistemFarmCare *app) {
    if (app == NULL) {
        return;
    }

    printf("\n============================================================\n");
    printf("                 REKAP HASIL PANEN 12 BULAN                 \n");
    printf("============================================================\n");

    if (app->head_panen == NULL) {
        printf("Belum ada data panen yang tercatat.\n");
        return;
    }

    int filter_tahun = inputInt("Masukkan tahun rekap (0 untuk semua tahun): ", 0, 9999);

    /* Array tetap 12 elemen sesuai spesifikasi */
    float total_per_bulan[JUMLAH_BULAN] = {0.0f};
    int frekuensi_per_bulan[JUMLAH_BULAN] = {0};

    const char *nama_bulan[JUMLAH_BULAN] = {
        "Januari", "Februari", "Maret", "April",
        "Mei", "Juni", "Juli", "Agustus",
        "September", "Oktober", "November", "Desember"
    };

    float total_tahunan = 0.0f;
    int total_frekuensi = 0;

    const NodePanen *curr = app->head_panen;
    while (curr != NULL) {
        int bulan = ekstrakBulan(curr->data.tanggal);
        int tahun = ekstrakTahun(curr->data.tanggal);

        if (bulan >= 1 && bulan <= JUMLAH_BULAN) {
            if (filter_tahun == 0 || tahun == filter_tahun) {
                total_per_bulan[bulan - 1] += curr->data.jumlah_panen;
                frekuensi_per_bulan[bulan - 1]++;
                total_tahunan += curr->data.jumlah_panen;
                total_frekuensi++;
            }
        }
        curr = curr->next;
    }

    if (filter_tahun == 0) {
        printf("\nPeriode: Semua Tahun\n");
    } else {
        printf("\nPeriode: Tahun %d\n", filter_tahun);
    }

    printf("------------------------------------------------------------\n");
    printf(" %-12s | %-12s | %-18s\n", "Bulan", "Jml Panen", "Total Hasil");
    printf("------------------------------------------------------------\n");

    for (int i = 0; i < JUMLAH_BULAN; i++) {
        printf(" %-12s | %-12d | %10.2f unit\n",
               nama_bulan[i],
               frekuensi_per_bulan[i],
               total_per_bulan[i]);
    }

    printf("------------------------------------------------------------\n");
    printf(" %-12s | %-12d | %10.2f unit\n", "TOTAL", total_frekuensi, total_tahunan);
    printf("============================================================\n");
}

void tampilkanEstimasiKeuntungan(SistemFarmCare *app) {
    if (app == NULL) {
        return;
    }

    printf("\n============================================================\n");
    printf("       LAPORAN ESTIMASI KEUNTUNGAN PROPORSIONAL             \n");
    printf("============================================================\n");

    if (app->head_tanaman == NULL) {
        printf("Belum ada data tanaman terdaftar.\n");
        return;
    }

    float grand_pendapatan = 0.0f;
    float grand_biaya_prop = 0.0f;
    float grand_biaya_dist = 0.0f;
    float grand_laba = 0.0f;

    const NodeTanaman *curr = app->head_tanaman;
    while (curr != NULL) {
        float terjual = 0.0f;
        float pendapatan = 0.0f;
        float biaya_prod_total = 0.0f;
        float biaya_prop = 0.0f;
        float biaya_dist = 0.0f;

        float estimasi_laba = hitungKeuntunganTanaman(
            app,
            &curr->data,
            &terjual,
            &pendapatan,
            &biaya_prod_total,
            &biaya_prop,
            &biaya_dist
        );

        const char *status = "IMPAS";
        if (estimasi_laba > EPSILON_LABA) {
            status = "UNTUNG";
        } else if (estimasi_laba < -EPSILON_LABA) {
            status = "RUGI";
        }

        char buf_pendapatan[40];
        char buf_biaya_total[40];
        char buf_biaya_prop[40];
        char buf_biaya_dist[40];
        char buf_laba[40];

        formatRupiah(pendapatan, buf_pendapatan, (int)sizeof(buf_pendapatan));
        formatRupiah(biaya_prod_total, buf_biaya_total, (int)sizeof(buf_biaya_total));
        formatRupiah(biaya_prop, buf_biaya_prop, (int)sizeof(buf_biaya_prop));
        formatRupiah(biaya_dist, buf_biaya_dist, (int)sizeof(buf_biaya_dist));
        formatRupiah(estimasi_laba, buf_laba, (int)sizeof(buf_laba));

        printf("ID: %d | %s (%s)\n", curr->data.id, curr->data.nama, curr->data.kategori);
        printf("  Terjual / Sisa Stok     : %.2f / %.2f %s\n",
               terjual, curr->data.stok, curr->data.satuan);
        printf("  Total Pendapatan        : %s\n", buf_pendapatan);
        printf("  Biaya Prod. Keseluruhan : %s\n", buf_biaya_total);
        printf("  Biaya Prod. Proporsional: %s\n", buf_biaya_prop);
        printf("  Biaya Distribusi        : %s\n", buf_biaya_dist);
        printf("  Estimasi Laba/Rugi      : %s [%s]\n", buf_laba, status);
        printf("------------------------------------------------------------\n");

        grand_pendapatan += pendapatan;
        grand_biaya_prop += biaya_prop;
        grand_biaya_dist += biaya_dist;
        grand_laba += estimasi_laba;

        curr = curr->next;
    }

    const char *status_total = "IMPAS";
    if (grand_laba > EPSILON_LABA) {
        status_total = "UNTUNG";
    } else if (grand_laba < -EPSILON_LABA) {
        status_total = "RUGI";
    }

    char buf_g_pendapatan[40];
    char buf_g_biaya_prop[40];
    char buf_g_biaya_dist[40];
    char buf_g_laba[40];

    formatRupiah(grand_pendapatan, buf_g_pendapatan, (int)sizeof(buf_g_pendapatan));
    formatRupiah(grand_biaya_prop, buf_g_biaya_prop, (int)sizeof(buf_g_biaya_prop));
    formatRupiah(grand_biaya_dist, buf_g_biaya_dist, (int)sizeof(buf_g_biaya_dist));
    formatRupiah(grand_laba, buf_g_laba, (int)sizeof(buf_g_laba));

    printf(" REKAP TOTAL KESELURUHAN:\n");
    printf("  Total Pendapatan        : %s\n", buf_g_pendapatan);
    printf("  Total Biaya Proporsional: %s\n", buf_g_biaya_prop);
    printf("  Total Biaya Distribusi  : %s\n", buf_g_biaya_dist);
    printf("  Total Estimasi Laba/Rugi: %s [%s]\n", buf_g_laba, status_total);
    printf("============================================================\n");
}

void menuLaporanKeuntungan(SistemFarmCare *app) {
    if (app == NULL) {
        return;
    }

    int pilihan = -1;
    do {
        printf("\n--- MENU LAPORAN & ESTIMASI KEUNTUNGAN ---\n");
        printf("1. Rekap Panen 12 Bulan (Array Tetap)\n");
        printf("2. Estimasi Keuntungan Proporsional per Tanaman\n");
        printf("0. Kembali ke Menu Utama\n");

        pilihan = inputInt("Pilih submenu (0-2): ", 0, 2);

        switch (pilihan) {
            case 1:
                tampilkanRekapPanenBulanan(app);
                break;
            case 2:
                tampilkanEstimasiKeuntungan(app);
                break;
            case 0:
                printf("Kembali ke menu utama...\n");
                break;
            default:
                printf("Pilihan tidak valid.\n");
                break;
        }
    } while (pilihan != 0);
}

void pushRiwayat(SistemFarmCare *app, const char *deskripsi, JenisAksi aksi, int id_tanaman, float nilai_lama) {
    if (app == NULL) {
        return;
    }

    NodeRiwayat *baru = (NodeRiwayat *)malloc(sizeof(NodeRiwayat));
    if (baru == NULL) {
        printf("[ERROR] Gagal mengalokasikan memori untuk riwayat aksi!\n");
        return;
    }

    if (deskripsi != NULL) {
        snprintf(baru->deskripsi, sizeof(baru->deskripsi), "%s", deskripsi);
    } else {
        baru->deskripsi[0] = '\0';
    }

    baru->jenis_aksi = aksi;
    baru->id_tanaman = id_tanaman;
    baru->nilai_lama = nilai_lama;

    /* Push ke puncak Stack (LIFO) */
    baru->next = app->top_riwayat;
    app->top_riwayat = baru;
}

void tampilkanRiwayat(SistemFarmCare *app) {
    if (app == NULL) {
        return;
    }

    printf("\n============================================================\n");
    printf("              RIWAYAT AKSI TERBARU (STACK LIFO)             \n");
    printf("============================================================\n");

    if (app->top_riwayat == NULL) {
        printf("Stack riwayat kosong. Belum ada aksi yang dapat di-undo.\n");
        printf("============================================================\n");
        return;
    }

    int urutan = 1;
    const NodeRiwayat *curr = app->top_riwayat;
    while (curr != NULL) {
        const char *label_aksi = "AKSI LAIN";
        if (curr->jenis_aksi == AKSI_TAMBAH_PANEN) {
            label_aksi = "TAMBAH PANEN";
        } else if (curr->jenis_aksi == AKSI_UBAH_HARGA) {
            label_aksi = "UBAH HARGA";
        }

        printf(" %2d. [%s] ID Tanaman: %d | Nilai Lama: %.2f\n",
               urutan, label_aksi, curr->id_tanaman, curr->nilai_lama);
        printf("     Keterangan: %s\n", curr->deskripsi);

        curr = curr->next;
        urutan++;
    }
    printf("============================================================\n");
}

void undoAksiTerakhir(SistemFarmCare *app) {
    if (app == NULL) {
        return;
    }

    if (app->top_riwayat == NULL) {
        printf("[INFO] Riwayat kosong, tidak ada aksi yang dapat di-undo.\n");
        return;
    }

    NodeRiwayat *target = app->top_riwayat;

    printf("\nAksi terakhir yang akan di-Undo:\n");
    printf("  Deskripsi  : %s\n", target->deskripsi);
    printf("  ID Tanaman : %d\n", target->id_tanaman);
    printf("  Nilai Lama : %.2f\n", target->nilai_lama);

    if (!inputKonfirmasi("Yakin ingin membatalkan (Undo) aksi ini?")) {
        printf("Proses Undo dibatalkan.\n");
        return;
    }

    NodeTanaman *tanaman = cariTanamanById(app, target->id_tanaman);
    if (tanaman == NULL) {
        printf("[PERINGATAN] Tanaman ID %d tidak ditemukan (mungkin sudah dihapus).\n",
               target->id_tanaman);
        printf("Entri riwayat tetap dihapus dari Stack.\n");
    } else {
        switch (target->jenis_aksi) {
            case AKSI_TAMBAH_PANEN:
                tanaman->data.stok = (target->nilai_lama >= 0.0f) ? target->nilai_lama : 0.0f;
                printf("[SUKSES] Stok '%s' dikembalikan ke nilai sebelum panen (%.2f %s).\n",
                       tanaman->data.nama, tanaman->data.stok, tanaman->data.satuan);
                break;

            case AKSI_UBAH_HARGA: {
                char buf_harga[40];
                tanaman->data.harga_jual = (target->nilai_lama >= 0.0f) ? target->nilai_lama : 0.0f;
                formatRupiah(tanaman->data.harga_jual, buf_harga, (int)sizeof(buf_harga));
                printf("[SUKSES] Harga jual '%s' dikembalikan ke %s.\n",
                       tanaman->data.nama, buf_harga);
                break;
            }

            default:
                printf("[PERINGATAN] Jenis aksi tidak dikenali.\n");
                break;
        }
    }

    /* Pop dari Stack dan bebaskan memori node */
    app->top_riwayat = target->next;
    free(target);
    target = NULL;
}

void menuRiwayatUndo(SistemFarmCare *app) {
    if (app == NULL) {
        return;
    }

    int pilihan = -1;
    do {
        printf("\n--- MENU RIWAYAT & UNDO (STACK LIFO) ---\n");
        printf("1. Tampilkan Daftar Riwayat Aksi\n");
        printf("2. Undo Aksi Terakhir\n");
        printf("0. Kembali ke Menu Utama\n");

        pilihan = inputInt("Pilih submenu (0-2): ", 0, 2);

        switch (pilihan) {
            case 1:
                tampilkanRiwayat(app);
                break;
            case 2:
                undoAksiTerakhir(app);
                break;
            case 0:
                printf("Kembali ke menu utama...\n");
                break;
            default:
                printf("Pilihan tidak valid.\n");
                break;
        }
    } while (pilihan != 0);
}