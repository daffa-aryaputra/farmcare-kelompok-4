#include "include/file_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FILE_TANAMAN    "test/data_tanaman.txt"
#define FILE_PANEN      "test/data_panen.txt"
#define FILE_BIAYA      "test/data_biaya.txt"
#define FILE_TRANSAKSI  "test/data_transaksi.txt"
#define FILE_DISTRIBUSI "test/data_distribusi.txt"

#define PANJANG_BARIS_FILE 512

/* --- FUNGSI BANTU INTERNAL (STATIC) --- */

/* Menulis teks ke file sambil mengganti karakter pemisah '|' atau newline
   agar format kolom file teks tetap aman. */
static void tulisTeksAman(FILE *fp, const char *teks) {
    if (fp == NULL || teks == NULL) {
        return;
    }
    for (size_t i = 0; teks[i] != '\0'; i++) {
        if (teks[i] == '|' || teks[i] == '\n' || teks[i] == '\r') {
            fputc(' ', fp);
        } else {
            fputc(teks[i], fp);
        }
    }
}

/* Memecah satu baris teks berpemisah '|' menjadi array pointer kolom.
   Mengembalikan jumlah kolom yang ditemukan. */
static int pecahKolom(char *baris, char *kolom[], int maks_kolom) {
    if (baris == NULL || kolom == NULL || maks_kolom <= 0) {
        return 0;
    }

    size_t len = strlen(baris);
    while (len > 0 && (baris[len - 1] == '\n' || baris[len - 1] == '\r')) {
        baris[len - 1] = '\0';
        len--;
    }

    if (len == 0) {
        return 0;
    }

    int jumlah = 0;
    char *awal = baris;
    while (jumlah < maks_kolom) {
        kolom[jumlah++] = awal;
        char *pemisah = strchr(awal, '|');
        if (pemisah == NULL) {
            break;
        }
        *pemisah = '\0';
        awal = pemisah + 1;
    }
    return jumlah;
}

/* --- FUNGSI SIMPAN INTERNAL (STATIC) --- */

static int simpanTanaman(const SistemFarmCare *app) {
    if (app == NULL) {
        return 0;
    }
    FILE *fp = fopen(FILE_TANAMAN, "w");
    if (fp == NULL) {
        printf("[ERROR] Gagal membuka file %s untuk menyimpan!\n", FILE_TANAMAN);
        return 0;
    }

    const NodeTanaman *curr = app->head_tanaman;
    while (curr != NULL) {
        fprintf(fp, "%d|", curr->data.id);
        tulisTeksAman(fp, curr->data.nama);
        fputc('|', fp);
        tulisTeksAman(fp, curr->data.kategori);
        fputc('|', fp);
        tulisTeksAman(fp, curr->data.satuan);
        fprintf(fp, "|%.2f|%.2f\n", curr->data.harga_jual, curr->data.stok);
        curr = curr->next;
    }

    fclose(fp);
    return 1;
}

static int simpanPanen(const SistemFarmCare *app) {
    if (app == NULL) {
        return 0;
    }
    FILE *fp = fopen(FILE_PANEN, "w");
    if (fp == NULL) {
        printf("[ERROR] Gagal membuka file %s untuk menyimpan!\n", FILE_PANEN);
        return 0;
    }

    const NodePanen *curr = app->head_panen;
    while (curr != NULL) {
        fprintf(fp, "%d|%d|", curr->data.id_panen, curr->data.id_tanaman);
        tulisTeksAman(fp, curr->data.tanggal);
        fprintf(fp, "|%.2f|", curr->data.jumlah_panen);
        tulisTeksAman(fp, curr->data.kualitas);
        fputc('|', fp);
        tulisTeksAman(fp, curr->data.lokasi);
        fputc('\n', fp);
        curr = curr->next;
    }

    fclose(fp);
    return 1;
}

static int simpanBiaya(const SistemFarmCare *app) {
    if (app == NULL) {
        return 0;
    }
    FILE *fp = fopen(FILE_BIAYA, "w");
    if (fp == NULL) {
        printf("[ERROR] Gagal membuka file %s untuk menyimpan!\n", FILE_BIAYA);
        return 0;
    }

    const NodeBiaya *curr = app->head_biaya;
    while (curr != NULL) {
        fprintf(fp, "%d|%d|", curr->data.id_biaya, curr->data.id_tanaman);
        tulisTeksAman(fp, curr->data.tanggal);
        fprintf(fp, "|%d|", (int)curr->data.jenis);

        /* Wajib periksa enum penanda sebelum membaca anggota union NilaiBiaya */
        switch (curr->data.jenis) {
            case BIAYA_BIBIT:
            case BIAYA_LAINNYA:
                fprintf(fp, "%.2f", curr->data.nilai.biaya_rupiah);
                break;
            case BIAYA_PUPUK:
                fprintf(fp, "%.2f", curr->data.nilai.jumlah_barang);
                break;
            case BIAYA_TENAGA_KERJA:
                fprintf(fp, "%d", curr->data.nilai.jumlah_hari_kerja);
                break;
            default:
                fprintf(fp, "0.00");
                break;
        }

        fprintf(fp, "|%.2f|%.2f\n", curr->data.tarif_satuan, curr->data.total_rupiah);
        curr = curr->next;
    }

    fclose(fp);
    return 1;
}

static int simpanTransaksi(const SistemFarmCare *app) {
    if (app == NULL) {
        return 0;
    }
    FILE *fp = fopen(FILE_TRANSAKSI, "w");
    if (fp == NULL) {
        printf("[ERROR] Gagal membuka file %s untuk menyimpan!\n", FILE_TRANSAKSI);
        return 0;
    }

    const NodeTransaksi *curr = app->head_transaksi;
    while (curr != NULL) {
        fprintf(fp, "%d|%d|", curr->data.id_transaksi, curr->data.id_tanaman);
        tulisTeksAman(fp, curr->data.nama_pembeli);
        fputc('|', fp);
        tulisTeksAman(fp, curr->data.tanggal);
        fprintf(fp, "|%.2f|%.2f|%.2f\n",
                curr->data.jumlah,
                curr->data.harga_satuan,
                curr->data.total_penjualan);
        curr = curr->next;
    }

    fclose(fp);
    return 1;
}

static int simpanDistribusi(const SistemFarmCare *app) {
    if (app == NULL) {
        return 0;
    }
    FILE *fp = fopen(FILE_DISTRIBUSI, "w");
    if (fp == NULL) {
        printf("[ERROR] Gagal membuka file %s untuk menyimpan!\n", FILE_DISTRIBUSI);
        return 0;
    }

    const NodeDistribusi *curr = app->head_distribusi;
    while (curr != NULL) {
        fprintf(fp, "%d|%d|%d|",
                curr->data.id_distribusi,
                curr->data.id_transaksi,
                curr->data.id_tanaman);
        tulisTeksAman(fp, curr->data.tujuan);
        fputc('|', fp);
        tulisTeksAman(fp, curr->data.penerima);
        fputc('|', fp);
        tulisTeksAman(fp, curr->data.tanggal);
        fprintf(fp, "|%.2f|%.2f|", curr->data.jumlah, curr->data.biaya_distribusi);
        tulisTeksAman(fp, curr->data.status);
        fputc('\n', fp);
        curr = curr->next;
    }

    fclose(fp);
    return 1;
}

/* --- FUNGSI MUAT INTERNAL (STATIC) --- */

static int muatTanaman(SistemFarmCare *app) {
    if (app == NULL) {
        return 0;
    }
    FILE *fp = fopen(FILE_TANAMAN, "r");
    if (fp == NULL) {
        printf("[INFO] File %s belum ada, memulai daftar tanaman kosong.\n", FILE_TANAMAN);
        return 0;
    }

    char baris[PANJANG_BARIS_FILE];
    char *kolom[6];
    NodeTanaman *tail = NULL;
    int jumlah = 0;

    while (fgets(baris, (int)sizeof(baris), fp) != NULL) {
        if (pecahKolom(baris, kolom, 6) != 6) {
            continue;
        }

        NodeTanaman *baru = (NodeTanaman *)malloc(sizeof(NodeTanaman));
        if (baru == NULL) {
            printf("[ERROR] Alokasi memori gagal saat memuat data tanaman!\n");
            break;
        }

        baru->data.id = (int)strtol(kolom[0], NULL, 10);
        snprintf(baru->data.nama, sizeof(baru->data.nama), "%s", kolom[1]);
        snprintf(baru->data.kategori, sizeof(baru->data.kategori), "%s", kolom[2]);
        snprintf(baru->data.satuan, sizeof(baru->data.satuan), "%s", kolom[3]);
        baru->data.harga_jual = strtof(kolom[4], NULL);
        baru->data.stok = strtof(kolom[5], NULL);
        baru->next = NULL;

        if (app->head_tanaman == NULL) {
            app->head_tanaman = baru;
        } else {
            tail->next = baru;
        }
        tail = baru;
        jumlah++;
    }

    fclose(fp);
    return jumlah;
}

static int muatPanen(SistemFarmCare *app) {
    if (app == NULL) {
        return 0;
    }
    FILE *fp = fopen(FILE_PANEN, "r");
    if (fp == NULL) {
        printf("[INFO] File %s belum ada, memulai data panen kosong.\n", FILE_PANEN);
        return 0;
    }

    char baris[PANJANG_BARIS_FILE];
    char *kolom[6];
    NodePanen *tail = NULL;
    int jumlah = 0;

    while (fgets(baris, (int)sizeof(baris), fp) != NULL) {
        if (pecahKolom(baris, kolom, 6) != 6) {
            continue;
        }

        NodePanen *baru = (NodePanen *)malloc(sizeof(NodePanen));
        if (baru == NULL) {
            printf("[ERROR] Alokasi memori gagal saat memuat data panen!\n");
            break;
        }

        baru->data.id_panen = (int)strtol(kolom[0], NULL, 10);
        baru->data.id_tanaman = (int)strtol(kolom[1], NULL, 10);
        snprintf(baru->data.tanggal, sizeof(baru->data.tanggal), "%s", kolom[2]);
        baru->data.jumlah_panen = strtof(kolom[3], NULL);
        snprintf(baru->data.kualitas, sizeof(baru->data.kualitas), "%s", kolom[4]);
        snprintf(baru->data.lokasi, sizeof(baru->data.lokasi), "%s", kolom[5]);
        baru->next = NULL;

        if (app->head_panen == NULL) {
            app->head_panen = baru;
        } else {
            tail->next = baru;
        }
        tail = baru;
        jumlah++;
    }

    fclose(fp);
    return jumlah;
}

static int muatBiaya(SistemFarmCare *app) {
    if (app == NULL) {
        return 0;
    }
    FILE *fp = fopen(FILE_BIAYA, "r");
    if (fp == NULL) {
        printf("[INFO] File %s belum ada, memulai data biaya kosong.\n", FILE_BIAYA);
        return 0;
    }

    char baris[PANJANG_BARIS_FILE];
    char *kolom[7];
    NodeBiaya *tail = NULL;
    int jumlah = 0;

    while (fgets(baris, (int)sizeof(baris), fp) != NULL) {
        if (pecahKolom(baris, kolom, 7) != 7) {
            continue;
        }

        NodeBiaya *baru = (NodeBiaya *)malloc(sizeof(NodeBiaya));
        if (baru == NULL) {
            printf("[ERROR] Alokasi memori gagal saat memuat data biaya!\n");
            break;
        }

        baru->data.id_biaya = (int)strtol(kolom[0], NULL, 10);
        baru->data.id_tanaman = (int)strtol(kolom[1], NULL, 10);
        snprintf(baru->data.tanggal, sizeof(baru->data.tanggal), "%s", kolom[2]);
        baru->data.jenis = (JenisBiaya)strtol(kolom[3], NULL, 10);

        /* Isi anggota union NilaiBiaya yang aktif sesuai enum penandanya */
        switch (baru->data.jenis) {
            case BIAYA_BIBIT:
            case BIAYA_LAINNYA:
                baru->data.nilai.biaya_rupiah = strtof(kolom[4], NULL);
                break;
            case BIAYA_PUPUK:
                baru->data.nilai.jumlah_barang = strtof(kolom[4], NULL);
                break;
            case BIAYA_TENAGA_KERJA:
                baru->data.nilai.jumlah_hari_kerja = (int)strtol(kolom[4], NULL, 10);
                break;
            default:
                baru->data.jenis = BIAYA_LAINNYA;
                baru->data.nilai.biaya_rupiah = strtof(kolom[4], NULL);
                break;
        }

        baru->data.tarif_satuan = strtof(kolom[5], NULL);
        baru->data.total_rupiah = strtof(kolom[6], NULL);
        baru->next = NULL;

        if (app->head_biaya == NULL) {
            app->head_biaya = baru;
        } else {
            tail->next = baru;
        }
        tail = baru;
        jumlah++;
    }

    fclose(fp);
    return jumlah;
}

static int muatTransaksi(SistemFarmCare *app) {
    if (app == NULL) {
        return 0;
    }
    FILE *fp = fopen(FILE_TRANSAKSI, "r");
    if (fp == NULL) {
        printf("[INFO] File %s belum ada, memulai data transaksi kosong.\n", FILE_TRANSAKSI);
        return 0;
    }

    char baris[PANJANG_BARIS_FILE];
    char *kolom[7];
    NodeTransaksi *tail = NULL;
    int jumlah = 0;

    while (fgets(baris, (int)sizeof(baris), fp) != NULL) {
        if (pecahKolom(baris, kolom, 7) != 7) {
            continue;
        }

        NodeTransaksi *baru = (NodeTransaksi *)malloc(sizeof(NodeTransaksi));
        if (baru == NULL) {
            printf("[ERROR] Alokasi memori gagal saat memuat data transaksi!\n");
            break;
        }

        baru->data.id_transaksi = (int)strtol(kolom[0], NULL, 10);
        baru->data.id_tanaman = (int)strtol(kolom[1], NULL, 10);
        snprintf(baru->data.nama_pembeli, sizeof(baru->data.nama_pembeli), "%s", kolom[2]);
        snprintf(baru->data.tanggal, sizeof(baru->data.tanggal), "%s", kolom[3]);
        baru->data.jumlah = strtof(kolom[4], NULL);
        baru->data.harga_satuan = strtof(kolom[5], NULL);
        baru->data.total_penjualan = strtof(kolom[6], NULL);
        baru->next = NULL;

        if (app->head_transaksi == NULL) {
            app->head_transaksi = baru;
        } else {
            tail->next = baru;
        }
        tail = baru;
        jumlah++;
    }

    fclose(fp);
    return jumlah;
}

static int muatDistribusi(SistemFarmCare *app) {
    if (app == NULL) {
        return 0;
    }
    FILE *fp = fopen(FILE_DISTRIBUSI, "r");
    if (fp == NULL) {
        printf("[INFO] File %s belum ada, memulai data distribusi kosong.\n", FILE_DISTRIBUSI);
        return 0;
    }

    char baris[PANJANG_BARIS_FILE];
    char *kolom[9];
    NodeDistribusi *tail = NULL;
    int jumlah = 0;

    while (fgets(baris, (int)sizeof(baris), fp) != NULL) {
        if (pecahKolom(baris, kolom, 9) != 9) {
            continue;
        }

        NodeDistribusi *baru = (NodeDistribusi *)malloc(sizeof(NodeDistribusi));
        if (baru == NULL) {
            printf("[ERROR] Alokasi memori gagal saat memuat data distribusi!\n");
            break;
        }

        baru->data.id_distribusi = (int)strtol(kolom[0], NULL, 10);
        baru->data.id_transaksi = (int)strtol(kolom[1], NULL, 10);
        baru->data.id_tanaman = (int)strtol(kolom[2], NULL, 10);
        snprintf(baru->data.tujuan, sizeof(baru->data.tujuan), "%s", kolom[3]);
        snprintf(baru->data.penerima, sizeof(baru->data.penerima), "%s", kolom[4]);
        snprintf(baru->data.tanggal, sizeof(baru->data.tanggal), "%s", kolom[5]);
        baru->data.jumlah = strtof(kolom[6], NULL);
        baru->data.biaya_distribusi = strtof(kolom[7], NULL);
        snprintf(baru->data.status, sizeof(baru->data.status), "%s", kolom[8]);
        baru->next = NULL;

        if (app->head_distribusi == NULL) {
            app->head_distribusi = baru;
        } else {
            tail->next = baru;
        }
        tail = baru;
        jumlah++;
    }

    fclose(fp);
    return jumlah;
}

/* --- FUNGSI PUBLIK --- */

void muatSemuaData(SistemFarmCare *app) {
    if (app == NULL) {
        return;
    }

    /* Bersihkan memori lama sebelum memuat ulang agar tidak terjadi memory leak / duplikasi */
    bebaskanSemuaMemori(app);

    int c_tanaman = muatTanaman(app);
    int c_panen = muatPanen(app);
    int c_biaya = muatBiaya(app);
    int c_transaksi = muatTransaksi(app);
    int c_distribusi = muatDistribusi(app);

    printf("[SUKSES] Data dimuat -> Tanaman: %d, Panen: %d, Biaya: %d, Transaksi: %d, Distribusi: %d\n",
           c_tanaman, c_panen, c_biaya, c_transaksi, c_distribusi);
}

void simpanSemuaData(SistemFarmCare *app) {
    if (app == NULL) {
        return;
    }

    int ok_tanaman = simpanTanaman(app);
    int ok_panen = simpanPanen(app);
    int ok_biaya = simpanBiaya(app);
    int ok_transaksi = simpanTransaksi(app);
    int ok_distribusi = simpanDistribusi(app);

    if (ok_tanaman && ok_panen && ok_biaya && ok_transaksi && ok_distribusi) {
        printf("[SUKSES] Seluruh data (5 file) berhasil disimpan ke disk.\n");
    } else {
        printf("[PERINGATAN] Sebagian file gagal disimpan. Periksa izin tulis folder.\n");
    }
}

void bebaskanSemuaMemori(SistemFarmCare *app) {
    if (app == NULL) {
        return;
    }

    NodeTanaman *curr_tanaman = app->head_tanaman;
    while (curr_tanaman != NULL) {
        NodeTanaman *next = curr_tanaman->next;
        free(curr_tanaman);
        curr_tanaman = next;
    }
    app->head_tanaman = NULL;

    NodePanen *curr_panen = app->head_panen;
    while (curr_panen != NULL) {
        NodePanen *next = curr_panen->next;
        free(curr_panen);
        curr_panen = next;
    }
    app->head_panen = NULL;

    NodeBiaya *curr_biaya = app->head_biaya;
    while (curr_biaya != NULL) {
        NodeBiaya *next = curr_biaya->next;
        free(curr_biaya);
        curr_biaya = next;
    }
    app->head_biaya = NULL;

    NodeTransaksi *curr_trx = app->head_transaksi;
    while (curr_trx != NULL) {
        NodeTransaksi *next = curr_trx->next;
        free(curr_trx);
        curr_trx = next;
    }
    app->head_transaksi = NULL;

    NodeDistribusi *curr_dist = app->head_distribusi;
    while (curr_dist != NULL) {
        NodeDistribusi *next = curr_dist->next;
        free(curr_dist);
        curr_dist = next;
    }
    app->head_distribusi = NULL;

    NodeRiwayat *curr_riwayat = app->top_riwayat;
    while (curr_riwayat != NULL) {
        NodeRiwayat *next = curr_riwayat->next;
        free(curr_riwayat);
        curr_riwayat = next;
    }
    app->top_riwayat = NULL;
}