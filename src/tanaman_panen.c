#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "include/tanaman_panen.h"
#include "include/utility.h"
#include "include/laporan_riwayat.h"   /* untuk pushRiwayat() */

#define BATAS_FLOAT_MAKS 1000000000.0f
#define STOK_MINIMUM_DEFAULT 10.0f

/* ===================== FUNGSI INTERNAL (static) ===================== */

/* Membuat ID tanaman baru = ID terbesar + 1 (mulai dari 1) */


/* Membuat ID panen baru = ID terbesar + 1 (mulai dari 1) */
static int generateIdPanen(SistemFarmCare *app)
{
    int id_maks = 0;
    NodePanen *bantu;

    if (app == NULL) return 1;
    for (bantu = app->head_panen; bantu != NULL; bantu = bantu->next) {
        if (bantu->data.id_panen > id_maks) id_maks = bantu->data.id_panen;
    }
    return id_maks + 1;
}

/* Mengembalikan 1 jika tanaman masih dipakai di panen/biaya/transaksi/distribusi */
static int cekRelasiTanaman(SistemFarmCare *app, int id_tanaman)
{
    NodePanen *p;
    NodeBiaya *b;
    NodeTransaksi *t;
    NodeDistribusi *d;

    if (app == NULL) return 0;

    for (p = app->head_panen; p != NULL; p = p->next)
        if (p->data.id_tanaman == id_tanaman) return 1;
    for (b = app->head_biaya; b != NULL; b = b->next)
        if (b->data.id_tanaman == id_tanaman) return 1;
    for (t = app->head_transaksi; t != NULL; t = t->next)
        if (t->data.id_tanaman == id_tanaman) return 1;
    for (d = app->head_distribusi; d != NULL; d = d->next)
        if (d->data.id_tanaman == id_tanaman) return 1;

    return 0;
}

/* Mengembalikan 1 jika 'teks' mengandung 'kata' (tanpa membedakan huruf besar/kecil) */
static int mengandungKata(const char *teks, const char *kata)
{
    size_t i, j;
    size_t panjang_teks = strlen(teks);
    size_t panjang_kata = strlen(kata);

    if (panjang_kata == 0) return 1;
    if (panjang_kata > panjang_teks) return 0;

    for (i = 0; i + panjang_kata <= panjang_teks; i++) {
        for (j = 0; j < panjang_kata; j++) {
            if (tolower((unsigned char)teks[i + j]) !=
                tolower((unsigned char)kata[j])) {
                break;
            }
        }
        if (j == panjang_kata) return 1;
    }
    return 0;
}

/* Mengembalikan 1 jika nama sama persis (tanpa beda kapital) sudah dipakai tanaman lain */
static int namaSudahAda(SistemFarmCare *app, const char *nama, int id_diabaikan)
{
    NodeTanaman *bantu;
    size_t i;
    size_t panjang = strlen(nama);

    for (bantu = app->head_tanaman; bantu != NULL; bantu = bantu->next) {
        if (bantu->data.id == id_diabaikan) continue;
        if (strlen(bantu->data.nama) != panjang) continue;
        for (i = 0; i < panjang; i++) {
            if (tolower((unsigned char)bantu->data.nama[i]) !=
                tolower((unsigned char)nama[i])) {
                break;
            }
        }
        if (i == panjang) return 1;
    }
    return 0;
}

/* Mengambil nama tanaman berdasarkan ID (untuk tampilan tabel panen) */
static const char* ambilNamaTanaman(SistemFarmCare *app, int id_tanaman)
{
    NodeTanaman *node = cariTanamanByID(app, id_tanaman);
    if (node == NULL) return "(tidak ditemukan)";
    return node->data.nama;
}

/* ===================== FUNGSI PUBLIK: PEMBANTU ===================== */

NodeTanaman* cariTanamanByID(SistemFarmCare *app, int id)
{
    NodeTanaman *bantu;

    if (app == NULL) return NULL;
    for (bantu = app->head_tanaman; bantu != NULL; bantu = bantu->next) {
        if (bantu->data.id == id) return bantu;
    }
    return NULL;
}

float hitungTotalPanenTanaman(SistemFarmCare *app, int id_tanaman)
{
    float total = 0.0f;
    NodePanen *bantu;

    if (app == NULL) return 0.0f;
    for (bantu = app->head_panen; bantu != NULL; bantu = bantu->next) {
        if (bantu->data.id_tanaman == id_tanaman) {
            total += bantu->data.jumlah_panen;
        }
    }
    return total;
}

/* ===================== MENU 2: KELOLA TANAMAN ===================== */

void menuKelolaTanaman(SistemFarmCare *app)
{
    int pilihan;

    if (app == NULL) return;

    do {
        printf("\n===== KELOLA DATA TANAMAN =====\n");
        printf("1. Tambah Tanaman\n");
        printf("2. Tampilkan Daftar Tanaman\n");
        printf("3. Ubah Tanaman\n");
        printf("4. Hapus Tanaman\n");
        printf("5. Cari Tanaman (Nama)\n");
        printf("6. Tampilkan Tanaman Berdasarkan Kategori\n");
        printf("0. Kembali\n");
        pilihan = inputInt("Pilih menu: ", 0, 6);

        switch (pilihan) {
            case 1: tambahTanaman(app); break;
            case 2: tampilkanDaftarTanaman(app); break;
            case 3: ubahTanaman(app); break;
            case 4: hapusTanaman(app); break;
            case 5: cariTanamanByNama(app); break;
            case 6: tampilkanTanamanByKategori(app); break;
            default: break;
        }
    } while (pilihan != 0);
}

void tambahTanaman(SistemFarmCare *app) {
    NodeTanaman *baru;
    NodeTanaman *ujung;
    int id_baru;

    if (app == NULL) {
        return;
    }

    printf("\n--- Tambah Tanaman ---\n");

    /* Minta ID manual; rentang 1-999999 agar konsisten dengan menu ubah, hapus, panen, & harga */
    id_baru = inputInt("ID tanaman (1-999999)      : ", 1, 999999);
    if (cariTanamanByID(app, id_baru) != NULL) {
        printf("Gagal: tanaman dengan ID %d sudah terdaftar.\n", id_baru);
        return;
    }

    baru = (NodeTanaman *)malloc(sizeof(NodeTanaman));
    if (baru == NULL) {
        printf("Gagal: memori tidak cukup.\n");
        return;
    }

    baru->data.id = id_baru;

    inputTeksWajib("Nama tanaman               : ", baru->data.nama, sizeof(baru->data.nama));
    if (namaSudahAda(app, baru->data.nama, 0)) {
        printf("Gagal: tanaman dengan nama tersebut sudah ada.\n");
        free(baru);
        return;
    }

    inputTeksWajib("Kategori                   : ", baru->data.kategori, sizeof(baru->data.kategori));
    inputTeksWajib("Satuan (ons/kg/ikat)       : ", baru->data.satuan, sizeof(baru->data.satuan));
    baru->data.harga_jual = inputFloat("Harga jual per satuan (Rp) : ", 0.0f, BATAS_FLOAT_MAKS);
    baru->data.stok = 0.0f; /* Stok awal 0, bertambah lewat pencatatan panen */
    baru->next = NULL;

    /* Sambungkan ke akhir linked list */
    if (app->head_tanaman == NULL) {
        app->head_tanaman = baru;
    } else {
        ujung = app->head_tanaman;
        while (ujung->next != NULL) {
            ujung = ujung->next;
        }
        ujung->next = baru;
    }

    printf("Tanaman berhasil ditambahkan dengan ID %d.\n", baru->data.id);
}

void tampilkanDaftarTanaman(SistemFarmCare *app)
{
    NodeTanaman *bantu;
    char buf_harga[40];

    if (app == NULL) return;

    printf("\n--- Daftar Tanaman ---\n");
    if (app->head_tanaman == NULL) {
        printf("Belum ada data tanaman.\n");
        return;
    }

    printf("%-4s %-22s %-14s %-8s %-16s %-10s\n",
           "ID", "Nama", "Kategori", "Satuan", "Harga Jual", "Stok");
    printf("-------------------------------------------------------------------------------\n");
    for (bantu = app->head_tanaman; bantu != NULL; bantu = bantu->next) {
        formatRupiah(bantu->data.harga_jual, buf_harga, sizeof(buf_harga));
        printf("%-4d %-22s %-14s %-8s %-16s %-10.2f\n",
               bantu->data.id, bantu->data.nama, bantu->data.kategori,
               bantu->data.satuan, buf_harga, bantu->data.stok);
    }
}

void ubahTanaman(SistemFarmCare *app)
{
    NodeTanaman *node;
    char nama_baru[50];
    char kategori_baru[30];
    char satuan_baru[15];
    int id;

    if (app == NULL) return;
    if (app->head_tanaman == NULL) {
        printf("\nBelum ada data tanaman.\n");
        return;
    }

    tampilkanDaftarTanaman(app);
    id = inputInt("\nMasukkan ID tanaman yang diubah: ", 1, 999999);
    node = cariTanamanByID(app, id);
    if (node == NULL) {
        printf("Tanaman dengan ID %d tidak ditemukan.\n", id);
        return;
    }

    printf("Mengubah: %s (harga & stok diatur lewat menu lain)\n", node->data.nama);
    inputTeksWajib("Nama baru     : ", nama_baru, sizeof(nama_baru));
    if (namaSudahAda(app, nama_baru, node->data.id)) {
        printf("Gagal: nama tersebut sudah dipakai tanaman lain.\n");
        return;
    }
    inputTeksWajib("Kategori baru : ", kategori_baru, sizeof(kategori_baru));
    inputTeksWajib("Satuan baru   : ", satuan_baru, sizeof(satuan_baru));

    if (!inputKonfirmasi("Simpan perubahan? (y/n):")) {
        printf("Perubahan dibatalkan.\n");
        return;
    }

    snprintf(node->data.nama, sizeof(node->data.nama), "%s", nama_baru);
    snprintf(node->data.kategori, sizeof(node->data.kategori), "%s", kategori_baru);
    snprintf(node->data.satuan, sizeof(node->data.satuan), "%s", satuan_baru);
    printf("Data tanaman berhasil diubah.\n");
}

void hapusTanaman(SistemFarmCare *app)
{
    NodeTanaman *node;
    NodeTanaman *sebelum;
    int id;

    if (app == NULL) return;
    if (app->head_tanaman == NULL) {
        printf("\nBelum ada data tanaman.\n");
        return;
    }

    tampilkanDaftarTanaman(app);
    id = inputInt("\nMasukkan ID tanaman yang dihapus: ", 1, 999999);
    node = cariTanamanByID(app, id);
    if (node == NULL) {
        printf("Tanaman dengan ID %d tidak ditemukan.\n", id);
        return;
    }

    /* Cegah penghapusan jika masih dipakai di data lain */
    if (cekRelasiTanaman(app, id)) {
        printf("Gagal: tanaman '%s' masih dipakai di data panen/biaya/penjualan/distribusi.\n",
               node->data.nama);
        return;
    }

    if (!inputKonfirmasi("Yakin ingin menghapus tanaman ini? (y/n): ")) {
        printf("Penghapusan dibatalkan.\n");
        return;
    }

    /* Lepaskan node dari linked list */
    if (app->head_tanaman == node) {
        app->head_tanaman = node->next;
    } else {
        sebelum = app->head_tanaman;
        while (sebelum != NULL && sebelum->next != node) {
            sebelum = sebelum->next;
        }
        if (sebelum == NULL) return;   /* Pengaman, seharusnya tidak terjadi */
        sebelum->next = node->next;
    }

    free(node);
    node = NULL;
    printf("Tanaman berhasil dihapus.\n");
}

void cariTanamanByNama(SistemFarmCare *app)
{
    NodeTanaman *bantu;
    char kata[50];
    char buf_harga[40];
    int ditemukan = 0;

    if (app == NULL) return;

    inputTeksWajib("\nMasukkan kata kunci nama: ", kata, sizeof(kata));

    printf("\n--- Hasil Pencarian ---\n");
    for (bantu = app->head_tanaman; bantu != NULL; bantu = bantu->next) {
        if (mengandungKata(bantu->data.nama, kata)) {
            if (!ditemukan) {
                printf("%-4s %-22s %-14s %-16s %-10s\n",
                       "ID", "Nama", "Kategori", "Harga Jual", "Stok");
                printf("----------------------------------------------------------------------\n");
            }
            formatRupiah(bantu->data.harga_jual, buf_harga, sizeof(buf_harga));
            printf("%-4d %-22s %-14s %-16s %-10.2f\n",
                   bantu->data.id, bantu->data.nama, bantu->data.kategori,
                   buf_harga, bantu->data.stok);
            ditemukan = 1;
        }
    }
    if (!ditemukan) printf("Tidak ada tanaman yang cocok dengan '%s'.\n", kata);
}

/* Opsional: gunakan helper ini jika ingin pencocokan kategori sama persis (tanpa beda kapital) */
static int samaTanpaKapital(const char *a, const char *b) {
    size_t i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) {
            return 0;
        }
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}

void tampilkanTanamanByKategori(SistemFarmCare *app) {
    NodeTanaman *bantu;
    char kategori_cari[30];
    char buf_harga[40];
    int ditemukan = 0;

    if (app == NULL) return;
    if (app->head_tanaman == NULL) {
        printf("\nBelum ada data tanaman.\n");
        return;
    }

    inputTeksWajib("\nMasukkan kategori yang ingin ditampilkan (mis. Sayuran/Buah-buahan): ",
                   kategori_cari, sizeof(kategori_cari));

    printf("\n--- Daftar Tanaman Kategori: %s ---\n", kategori_cari);
    for (bantu = app->head_tanaman; bantu != NULL; bantu = bantu->next) {
        /* Ganti samaTanpaKapital(...) menjadi mengandungKata(...) jika ingin pencarian parsial */
        if (samaTanpaKapital(bantu->data.kategori, kategori_cari)) {
            if (!ditemukan) {
                printf("%-4s %-22s %-14s %-8s %-16s %-10s\n",
                       "ID", "Nama", "Kategori", "Satuan", "Harga Jual", "Stok");
                printf("------------------------------------------------------------------------------\n");
            }
            formatRupiah(bantu->data.harga_jual, buf_harga, sizeof(buf_harga));
            printf("%-4d %-22s %-14s %-8s %-16s %-10.2f\n",
                   bantu->data.id, bantu->data.nama, bantu->data.kategori,
                   bantu->data.satuan, buf_harga, bantu->data.stok);
            ditemukan = 1;
        }
    }

    if (!ditemukan) {
        printf("Tidak ada tanaman dengan kategori '%s'.\n", kategori_cari);
    }
}

/* ===================== MENU 3: CATAT PANEN ===================== */

void menuCatatPanen(SistemFarmCare *app)
{
    int pilihan;

    if (app == NULL) return;

    do {
        printf("\n===== CATAT HASIL PANEN =====\n");
        printf("1. Catat Hasil Panen\n");
        printf("2. Tampilkan Riwayat Panen\n");
        printf("0. Kembali\n");
        pilihan = inputInt("Pilih menu: ", 0, 2);

        switch (pilihan) {
            case 1: catatHasilPanen(app); break;
            case 2: tampilkanRiwayatPanen(app); break;
            default: break;
        }
    } while (pilihan != 0);
}

void catatHasilPanen(SistemFarmCare *app)
{
    NodePanen *baru;
    NodePanen *ujung;
    NodeTanaman *tanaman;
    char deskripsi[100];
    float stok_lama;
    int id;

    if (app == NULL) return;
    if (app->head_tanaman == NULL) {
        printf("\nBelum ada tanaman. Tambahkan tanaman terlebih dahulu.\n");
        return;
    }

    tampilkanDaftarTanaman(app);
    id = inputInt("\nMasukkan ID tanaman yang dipanen: ", 1, 999999);
    tanaman = cariTanamanByID(app, id);
    if (tanaman == NULL) {
        printf("Tanaman dengan ID %d tidak ditemukan.\n", id);
        return;
    }

    baru = (NodePanen *)malloc(sizeof(NodePanen));
    if (baru == NULL) {
        printf("Gagal: memori tidak cukup.\n");
        return;
    }

    baru->data.id_tanaman = id;
    inputTanggal("Tanggal panen (DD-MM-YYYY): ", baru->data.tanggal, sizeof(baru->data.tanggal));
    baru->data.jumlah_panen = inputFloat("Jumlah panen: ", 0.01f, BATAS_FLOAT_MAKS);
    inputTeksWajib("Kualitas (mis. A/B/C): ", baru->data.kualitas, sizeof(baru->data.kualitas));
    inputTeksWajib("Lokasi lahan: ", baru->data.lokasi, sizeof(baru->data.lokasi));

    if (!inputKonfirmasi("Simpan catatan panen ini? (y/n): ")) {
        printf("Pencatatan dibatalkan.\n");
        free(baru);
        return;
    }

    baru->data.id_panen = generateIdPanen(app);
    baru->next = NULL;

    /* Sambungkan ke akhir list panen */
    if (app->head_panen == NULL) {
        app->head_panen = baru;
    } else {
        ujung = app->head_panen;
        while (ujung->next != NULL) ujung = ujung->next;
        ujung->next = baru;
    }

    /* Catat riwayat (nilai_lama = stok sebelum panen), lalu tambah stok otomatis */
    stok_lama = tanaman->data.stok;
    snprintf(deskripsi, sizeof(deskripsi), "Panen %s +%.2f %s",
             tanaman->data.nama, baru->data.jumlah_panen, tanaman->data.satuan);
    pushRiwayat(app, deskripsi, AKSI_TAMBAH_PANEN, id, stok_lama);
    tanaman->data.stok += baru->data.jumlah_panen;

    printf("Panen tercatat (ID %d). Stok %s sekarang: %.2f %s\n",
           baru->data.id_panen, tanaman->data.nama,
           tanaman->data.stok, tanaman->data.satuan);
}

void tampilkanRiwayatPanen(SistemFarmCare *app)
{
    NodePanen *bantu;

    if (app == NULL) return;

    printf("\n--- Riwayat Panen ---\n");
    if (app->head_panen == NULL) {
        printf("Belum ada catatan panen.\n");
        return;
    }

    printf("%-4s %-20s %-12s %-10s %-9s %-18s\n",
           "ID", "Tanaman", "Tanggal", "Jumlah", "Kualitas", "Lokasi");
    printf("-------------------------------------------------------------------------------\n");
    for (bantu = app->head_panen; bantu != NULL; bantu = bantu->next) {
        printf("%-4d %-20s %-12s %-10.2f %-9s %-18s\n",
               bantu->data.id_panen,
               ambilNamaTanaman(app, bantu->data.id_tanaman),
               bantu->data.tanggal, bantu->data.jumlah_panen,
               bantu->data.kualitas, bantu->data.lokasi);
    }
}

/* ===================== MENU 4: PERSEDIAAN ===================== */

void menuPersediaan(SistemFarmCare *app)
{
    int pilihan;
    float batas;

    if (app == NULL) return;

    do {
        printf("\n===== PERSEDIAAN / STOK =====\n");
        printf("1. Tampilkan Stok\n");
        printf("2. Cek Stok Minimum\n");
        printf("0. Kembali\n");
        pilihan = inputInt("Pilih menu: ", 0, 2);

        switch (pilihan) {
            case 1:
                tampilkanStok(app);
                break;
            case 2:
                batas = inputFloat("Batas stok minimum (default 10): ", 0.0f, BATAS_FLOAT_MAKS);
                cekStokMinimum(app, batas);
                break;
            default:
                break;
        }
    } while (pilihan != 0);
}

void tampilkanStok(SistemFarmCare *app)
{
    NodeTanaman *bantu;

    if (app == NULL) return;

    printf("\n--- Persediaan Saat Ini ---\n");
    if (app->head_tanaman == NULL) {
        printf("Belum ada data tanaman.\n");
        return;
    }

    printf("%-4s %-22s %-12s %-8s %-10s\n", "ID", "Nama", "Stok", "Satuan", "Status");
    printf("--------------------------------------------------------------\n");
    for (bantu = app->head_tanaman; bantu != NULL; bantu = bantu->next) {
        printf("%-4d %-22s %-12.2f %-8s %-10s\n",
               bantu->data.id, bantu->data.nama, bantu->data.stok, bantu->data.satuan,
               (bantu->data.stok <= 0.0f) ? "HABIS" :
               (bantu->data.stok < STOK_MINIMUM_DEFAULT) ? "MENIPIS" : "AMAN");
    }
    printf("(Status MENIPIS jika stok < %.0f)\n", STOK_MINIMUM_DEFAULT);
}

void cekStokMinimum(SistemFarmCare *app, float batas_minimum)
{
    NodeTanaman *bantu;
    int jumlah = 0;

    if (app == NULL) return;

    printf("\n--- Tanaman dengan Stok di Bawah %.2f ---\n", batas_minimum);
    for (bantu = app->head_tanaman; bantu != NULL; bantu = bantu->next) {
        if (bantu->data.stok < batas_minimum) {
            printf("- [%d] %s: stok %.2f %s\n", bantu->data.id, bantu->data.nama,
                   bantu->data.stok, bantu->data.satuan);
            jumlah++;
        }
    }
    if (jumlah == 0) {
        printf("Semua stok masih di atas batas minimum.\n");
    } else {
        printf("Total %d tanaman perlu diperhatikan.\n", jumlah);
    }
}

/* ===================== MENU 6: HARGA JUAL ===================== */

void menuHargaJual(SistemFarmCare *app)
{
    int pilihan;

    if (app == NULL) return;

    do {
        printf("\n===== HARGA JUAL =====\n");
        printf("1. Tampilkan Harga Jual\n");
        printf("2. Atur Harga Jual\n");
        printf("0. Kembali\n");
        pilihan = inputInt("Pilih menu: ", 0, 2);

        switch (pilihan) {
            case 1: tampilkanHargaJual(app); break;
            case 2: aturHargaJual(app); break;
            default: break;
        }
    } while (pilihan != 0);
}

void tampilkanHargaJual(SistemFarmCare *app)
{
    NodeTanaman *bantu;
    char buf_harga[40];

    if (app == NULL) return;

    printf("\n--- Daftar Harga Jual ---\n");
    if (app->head_tanaman == NULL) {
        printf("Belum ada data tanaman.\n");
        return;
    }

    printf("%-4s %-22s %-8s %-18s\n", "ID", "Nama", "Satuan", "Harga Jual");
    printf("-----------------------------------------------------\n");
    for (bantu = app->head_tanaman; bantu != NULL; bantu = bantu->next) {
        formatRupiah(bantu->data.harga_jual, buf_harga, sizeof(buf_harga));
        printf("%-4d %-22s %-8s %-18s\n",
               bantu->data.id, bantu->data.nama, bantu->data.satuan, buf_harga);
    }
}

void aturHargaJual(SistemFarmCare *app)
{
    NodeTanaman *node;
    char deskripsi[100];
    char buf_lama[40];
    char buf_baru[40];
    float harga_lama;
    float harga_baru;
    int id;

    if (app == NULL) return;
    if (app->head_tanaman == NULL) {
        printf("\nBelum ada data tanaman.\n");
        return;
    }

    tampilkanHargaJual(app);
    id = inputInt("\nMasukkan ID tanaman: ", 1, 999999);
    node = cariTanamanByID(app, id);
    if (node == NULL) {
        printf("Tanaman dengan ID %d tidak ditemukan.\n", id);
        return;
    }

    harga_lama = node->data.harga_jual;
    harga_baru = inputFloat("Harga jual baru (Rp): ", 0.0f, BATAS_FLOAT_MAKS);

    formatRupiah(harga_lama, buf_lama, sizeof(buf_lama));
    formatRupiah(harga_baru, buf_baru, sizeof(buf_baru));
    printf("Perubahan: %s -> %s\n", buf_lama, buf_baru);
    if (!inputKonfirmasi("Simpan harga baru? (y/n):")) {
        printf("Perubahan dibatalkan.\n");
        return;
    }

    /* Catat riwayat (nilai_lama = harga lama) sebelum harga diubah */
/* Batasi panjang tiap string: 17 teks statis + 30 + 25 + 25 + 1 ('\0') = 98 byte (<= 100) */
    snprintf(deskripsi, sizeof(deskripsi), "Ubah harga %.30s: %.25s -> %.25s",
             node->data.nama, buf_lama, buf_baru);
    pushRiwayat(app, deskripsi, AKSI_UBAH_HARGA, id, harga_lama);
    node->data.harga_jual = harga_baru;

    printf("Harga jual %s berhasil diperbarui.\n", node->data.nama);
}