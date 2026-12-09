#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "include/utility.h"
#include "include/transaksi_distribusi.h"

/* ---------- Konstanta ---------- */
#define MAKS_ID          999999
#define MAKS_NILAI       1000000000.0f
#define MAKS_HARI_KERJA  365
#define UKURAN_RUPIAH    32
#define UKURAN_TANGGAL   11

#define STATUS_DIPROSES  "Diproses"
#define STATUS_DIKIRIM   "Dikirim"
#define STATUS_SELESAI   "Selesai"

/* =========================================================
 * FUNGSI INTERNAL (static)
 * ========================================================= */

/* ID baru = ID terbesar yang ada + 1 */
static int generateIdBiaya(const SistemFarmCare *app)
{
    int maks = 0;
    const NodeBiaya *cur = app->head_biaya;
    while (cur != NULL) {
        if (cur->data.id_biaya > maks) maks = cur->data.id_biaya;
        cur = cur->next;
    }
    return maks + 1;
}

static int generateIdTransaksi(const SistemFarmCare *app)
{
    int maks = 0;
    const NodeTransaksi *cur = app->head_transaksi;
    while (cur != NULL) {
        if (cur->data.id_transaksi > maks) maks = cur->data.id_transaksi;
        cur = cur->next;
    }
    return maks + 1;
}

static int generateIdDistribusi(const SistemFarmCare *app)
{
    int maks = 0;
    const NodeDistribusi *cur = app->head_distribusi;
    while (cur != NULL) {
        if (cur->data.id_distribusi > maks) maks = cur->data.id_distribusi;
        cur = cur->next;
    }
    return maks + 1;
}

/* Mengembalikan 1 jika transaksi sudah punya distribusi, 0 jika belum */
static int cekTransaksiSudahDidistribusi(const SistemFarmCare *app, int id_transaksi)
{
    const NodeDistribusi *cur = app->head_distribusi;
    while (cur != NULL) {
        if (cur->data.id_transaksi == id_transaksi) return 1;
        cur = cur->next;
    }
    return 0;
}

static const char *namaJenisBiaya(JenisBiaya jenis)
{
    switch (jenis) {
        case BIAYA_BIBIT:        return "Bibit";
        case BIAYA_PUPUK:        return "Pupuk";
        case BIAYA_TENAGA_KERJA: return "Tenaga Kerja";
        case BIAYA_LAINNYA:      return "Lainnya";
        default:                 return "Tidak dikenal";
    }
}

/* Cari tanaman berdasarkan ID (helper lokal, tidak bergantung modul lain) */
static Tanaman *cariTanamanById(SistemFarmCare *app, int id_tanaman)
{
    NodeTanaman *cur = app->head_tanaman;
    while (cur != NULL) {
        if (cur->data.id == id_tanaman) return &cur->data;
        cur = cur->next;
    }
    return NULL;
}

/* Tampilkan daftar tanaman singkat agar pengguna tahu ID yang valid */
static void tampilkanTanamanRingkas(SistemFarmCare *app)
{
    const NodeTanaman *cur = app->head_tanaman;
    printf("\n%-5s %-25s %-10s\n", "ID", "Nama", "Stok");
    printf("---------------------------------------------\n");
    while (cur != NULL) {
        printf("%-5d %-25s %-8.2f %s\n", cur->data.id, cur->data.nama,
               cur->data.stok, cur->data.satuan);
        cur = cur->next;
    }
}

/* Minta pengguna memilih ID tanaman yang ada. Mengembalikan pointer, atau NULL jika tidak ketemu */
static Tanaman *pilihTanaman(SistemFarmCare *app)
{
    int id;
    Tanaman *t;

    if (app->head_tanaman == NULL) {
        printf("Belum ada data tanaman. Tambahkan tanaman terlebih dahulu.\n");
        return NULL;
    }
    tampilkanTanamanRingkas(app);
    id = inputInt("Masukkan ID tanaman: ", 1, MAKS_ID);
    t = cariTanamanById(app, id);
    if (t == NULL) {
        printf("Tanaman dengan ID %d tidak ditemukan.\n", id);
    }
    return t;
}

/* Ubah teks status menjadi urutan: 1=Diproses, 2=Dikirim, 3=Selesai (0 jika tak dikenal) */
static int urutanStatus(const char *status)
{
    if (strcmp(status, STATUS_DIPROSES) == 0) return 1;
    if (strcmp(status, STATUS_DIKIRIM) == 0)  return 2;
    if (strcmp(status, STATUS_SELESAI) == 0)  return 3;
    return 0;
}

/* =========================================================
 * MENU 5: BIAYA PRODUKSI
 * ========================================================= */

void menuBiayaProduksi(SistemFarmCare *app)
{
    int pilihan;
    if (app == NULL) return;

    do {
        printf("\n=== BIAYA PRODUKSI ===\n");
        printf("1. Tambah biaya produksi\n");
        printf("2. Tampilkan rincian biaya\n");
        printf("0. Kembali\n");
        pilihan = inputInt("Pilih menu: ", 0, 2);

        switch (pilihan) {
            case 1: tambahBiayaProduksi(app);   break;
            case 2: tampilkanRincianBiaya(app); break;
            default: break;
        }
    } while (pilihan != 0);
}

void tambahBiayaProduksi(SistemFarmCare *app)
{
    Tanaman *tanaman;
    NodeBiaya *baru;
    NodeBiaya *cur;
    int pilihan_jenis;
    char tanggal[UKURAN_TANGGAL];
    float input_nilai = 0.0f;
    int input_hari = 0;
    float tarif = 1.0f;

    if (app == NULL) return;

    tanaman = pilihTanaman(app);
    if (tanaman == NULL) return;

    printf("\nJenis biaya:\n");
    printf("1. Bibit (input rupiah)\n");
    printf("2. Pupuk (jumlah barang x tarif per satuan)\n");
    printf("3. Tenaga kerja (hari kerja x upah per hari)\n");
    printf("4. Lainnya (input rupiah)\n");
    pilihan_jenis = inputInt("Pilih jenis biaya: ", BIAYA_BIBIT, BIAYA_LAINNYA);

    inputTanggal("Tanggal biaya (DD-MM-YYYY): ", tanggal, sizeof(tanggal));

    /* Minta input sesuai jenis (anggota union yang akan aktif) */
    switch ((JenisBiaya)pilihan_jenis) {
        case BIAYA_BIBIT:
        case BIAYA_LAINNYA:
            input_nilai = inputFloat("Biaya (Rp): ", 1.0f, MAKS_NILAI);
            tarif = 1.0f;
            break;
        case BIAYA_PUPUK:
            input_nilai = inputFloat("Jumlah pupuk (kg/liter): ", 0.01f, MAKS_NILAI);
            tarif = inputFloat("Harga per kg/liter (Rp): ", 1.0f, MAKS_NILAI);
            break;
        case BIAYA_TENAGA_KERJA:
            input_hari = inputInt("Jumlah hari kerja: ", 1, MAKS_HARI_KERJA);
            tarif = inputFloat("Upah per hari (Rp): ", 1.0f, MAKS_NILAI);
            break;
        default:
            printf("Jenis biaya tidak valid.\n");
            return;
    }

    baru = (NodeBiaya *)malloc(sizeof(NodeBiaya));
    if (baru == NULL) {
        printf("Gagal mengalokasikan memori.\n");
        return;
    }
    memset(baru, 0, sizeof(NodeBiaya));

    baru->data.id_biaya = generateIdBiaya(app);
    baru->data.id_tanaman = tanaman->id;
    snprintf(baru->data.tanggal, sizeof(baru->data.tanggal), "%s", tanggal);
    baru->data.jenis = (JenisBiaya)pilihan_jenis;
    baru->data.tarif_satuan = tarif;
    baru->next = NULL;

    /* Isi hanya anggota union yang aktif sesuai penanda jenis */
    switch (baru->data.jenis) {
        case BIAYA_BIBIT:
        case BIAYA_LAINNYA:
            baru->data.nilai.biaya_rupiah = input_nilai;
            baru->data.total_rupiah = baru->data.nilai.biaya_rupiah * tarif;
            break;
        case BIAYA_PUPUK:
            baru->data.nilai.jumlah_barang = input_nilai;
            baru->data.total_rupiah = baru->data.nilai.jumlah_barang * tarif;
            break;
        case BIAYA_TENAGA_KERJA:
            baru->data.nilai.jumlah_hari_kerja = input_hari;
            baru->data.total_rupiah = (float)baru->data.nilai.jumlah_hari_kerja * tarif;
            break;
        default:
            break;
    }

    /* Sisipkan di akhir list */
    if (app->head_biaya == NULL) {
        app->head_biaya = baru;
    } else {
        cur = app->head_biaya;
        while (cur->next != NULL) cur = cur->next;
        cur->next = baru;
    }

    {
        char buf[UKURAN_RUPIAH];
        formatRupiah(baru->data.total_rupiah, buf, sizeof(buf));
        printf("Biaya produksi berhasil dicatat (ID %d). Total: %s\n",
               baru->data.id_biaya, buf);
    }
}

void tampilkanRincianBiaya(SistemFarmCare *app)
{
    const NodeBiaya *cur;
    char detail[64];
    char total[UKURAN_RUPIAH];

    if (app == NULL) return;

    if (app->head_biaya == NULL) {
        printf("Belum ada data biaya produksi.\n");
        return;
    }

    printf("\n%-4s %-8s %-11s %-13s %-30s %s\n",
           "ID", "Tanaman", "Tanggal", "Jenis", "Rincian", "Total");
    printf("------------------------------------------------------------------------------------\n");

    cur = app->head_biaya;
    while (cur != NULL) {
        char tarif_buf[UKURAN_RUPIAH];
        formatRupiah(cur->data.tarif_satuan, tarif_buf, sizeof(tarif_buf));

        /* Baca anggota union yang aktif saja, berdasarkan penanda jenis */
        switch (cur->data.jenis) {
            case BIAYA_BIBIT:
            case BIAYA_LAINNYA:
                formatRupiah(cur->data.nilai.biaya_rupiah, detail, sizeof(detail));
                break;
            case BIAYA_PUPUK:
                snprintf(detail, sizeof(detail), "%.2f x %s",
                         cur->data.nilai.jumlah_barang, tarif_buf);
                break;
            case BIAYA_TENAGA_KERJA:
                snprintf(detail, sizeof(detail), "%d hari x %s",
                         cur->data.nilai.jumlah_hari_kerja, tarif_buf);
                break;
            default:
                snprintf(detail, sizeof(detail), "-");
                break;
        }

        formatRupiah(cur->data.total_rupiah, total, sizeof(total));
        printf("%-4d %-8d %-11s %-13s %-30s %s\n",
               cur->data.id_biaya, cur->data.id_tanaman, cur->data.tanggal,
               namaJenisBiaya(cur->data.jenis), detail, total);
        cur = cur->next;
    }
}

float hitungTotalBiayaTanaman(SistemFarmCare *app, int id_tanaman)
{
    float total = 0.0f;
    const NodeBiaya *cur;

    if (app == NULL) return 0.0f;

    cur = app->head_biaya;
    while (cur != NULL) {
        if (cur->data.id_tanaman == id_tanaman) {
            total += cur->data.total_rupiah;
        }
        cur = cur->next;
    }
    return total;
}

/* =========================================================
 * MENU 7: PENJUALAN
 * ========================================================= */

void menuPenjualan(SistemFarmCare *app)
{
    int pilihan;
    if (app == NULL) return;

    do {
        printf("\n=== PENJUALAN ===\n");
        printf("1. Catat penjualan\n");
        printf("2. Tampilkan daftar penjualan\n");
        printf("3. Cari transaksi berdasarkan ID\n");
        printf("0. Kembali\n");
        pilihan = inputInt("Pilih menu: ", 0, 3);

        switch (pilihan) {
            case 1: catatPenjualan(app); break;
            case 2: tampilkanDaftarPenjualan(app); break;
            case 3: {
                int id = inputInt("Masukkan ID transaksi: ", 1, MAKS_ID);
                const NodeTransaksi *t = cariTransaksiByID(app, id);
                if (t == NULL) {
                    printf("Transaksi ID %d tidak ditemukan.\n", id);
                } else {
                    char harga[UKURAN_RUPIAH];
                    char total[UKURAN_RUPIAH];
                    formatRupiah(t->data.harga_satuan, harga, sizeof(harga));
                    formatRupiah(t->data.total_penjualan, total, sizeof(total));
                    printf("\nID Transaksi : %d\n", t->data.id_transaksi);
                    printf("ID Tanaman   : %d\n", t->data.id_tanaman);
                    printf("Pembeli      : %s\n", t->data.nama_pembeli);
                    printf("Tanggal      : %s\n", t->data.tanggal);
                    printf("Jumlah       : %.2f\n", t->data.jumlah);
                    printf("Harga satuan : %s\n", harga);
                    printf("Total        : %s\n", total);
                    printf("Distribusi   : %s\n",
                           cekTransaksiSudahDidistribusi(app, t->data.id_transaksi)
                               ? "Sudah" : "Belum");
                }
                break;
            }
            default: break;
        }
    } while (pilihan != 0);
}

void catatPenjualan(SistemFarmCare *app)
{
    Tanaman *tanaman;
    NodeTransaksi *baru;
    NodeTransaksi *cur;
    char pembeli[50];
    char tanggal[UKURAN_TANGGAL];
    float jumlah;
    char harga_buf[UKURAN_RUPIAH];
    char total_buf[UKURAN_RUPIAH];

    if (app == NULL) return;

    tanaman = pilihTanaman(app);
    if (tanaman == NULL) return;

    if (tanaman->stok <= 0.0f) {
        printf("Stok %s kosong. Penjualan ditolak.\n", tanaman->nama);
        return;
    }

    printf("Stok tersedia: %.2f %s\n", tanaman->stok, tanaman->satuan);

    inputTeksWajib("Nama pembeli: ", pembeli, sizeof(pembeli));
    inputTanggal("Tanggal penjualan (DD-MM-YYYY): ", tanggal, sizeof(tanggal));
    jumlah = inputFloat("Jumlah dijual: ", 0.01f, MAKS_NILAI);

    /* Tolak jika melebihi stok */
    if (jumlah > tanaman->stok) {
        printf("Penjualan ditolak: jumlah (%.2f) melebihi stok (%.2f).\n",
               jumlah, tanaman->stok);
        return;
    }

    baru = (NodeTransaksi *)malloc(sizeof(NodeTransaksi));
    if (baru == NULL) {
        printf("Gagal mengalokasikan memori.\n");
        return;
    }
    memset(baru, 0, sizeof(NodeTransaksi));

    baru->data.id_transaksi = generateIdTransaksi(app);
    baru->data.id_tanaman = tanaman->id;
    snprintf(baru->data.nama_pembeli, sizeof(baru->data.nama_pembeli), "%s", pembeli);
    snprintf(baru->data.tanggal, sizeof(baru->data.tanggal), "%s", tanggal);
    baru->data.jumlah = jumlah;
    baru->data.harga_satuan = tanaman->harga_jual;
    baru->data.total_penjualan = jumlah * tanaman->harga_jual;
    baru->next = NULL;

    /* Potong stok hanya setelah node berhasil dibuat */
    tanaman->stok -= jumlah;

    if (app->head_transaksi == NULL) {
        app->head_transaksi = baru;
    } else {
        cur = app->head_transaksi;
        while (cur->next != NULL) cur = cur->next;
        cur->next = baru;
    }

    formatRupiah(baru->data.harga_satuan, harga_buf, sizeof(harga_buf));
    formatRupiah(baru->data.total_penjualan, total_buf, sizeof(total_buf));
    printf("Penjualan berhasil (ID %d). %.2f x %s = %s\n",
           baru->data.id_transaksi, jumlah, harga_buf, total_buf);
    printf("Sisa stok %s: %.2f %s\n", tanaman->nama, tanaman->stok, tanaman->satuan);
}

void tampilkanDaftarPenjualan(SistemFarmCare *app)
{
    const NodeTransaksi *cur;
    char harga[UKURAN_RUPIAH];
    char total[UKURAN_RUPIAH];

    if (app == NULL) return;

    if (app->head_transaksi == NULL) {
        printf("Belum ada data penjualan.\n");
        return;
    }

    printf("\n%-4s %-8s %-20s %-11s %-9s %-16s %-16s\n",
           "ID", "Tanaman", "Pembeli", "Tanggal", "Jumlah", "Harga", "Total");
    printf("---------------------------------------------------------------------------------------\n");

    cur = app->head_transaksi;
    while (cur != NULL) {
        formatRupiah(cur->data.harga_satuan, harga, sizeof(harga));
        formatRupiah(cur->data.total_penjualan, total, sizeof(total));
        printf("%-4d %-8d %-20s %-11s %-9.2f %-16s %-16s\n",
               cur->data.id_transaksi, cur->data.id_tanaman,
               cur->data.nama_pembeli, cur->data.tanggal,
               cur->data.jumlah, harga, total);
        cur = cur->next;
    }
}

NodeTransaksi *cariTransaksiByID(SistemFarmCare *app, int id_transaksi)
{
    NodeTransaksi *cur;

    if (app == NULL) return NULL;

    cur = app->head_transaksi;
    while (cur != NULL) {
        if (cur->data.id_transaksi == id_transaksi) return cur;
        cur = cur->next;
    }
    return NULL;
}

/* =========================================================
 * PEMBANTU LINTAS MODUL (untuk Laporan)
 * ========================================================= */

float hitungTotalTerjualTanaman(SistemFarmCare *app, int id_tanaman)
{
    float total = 0.0f;
    const NodeTransaksi *cur;

    if (app == NULL) return 0.0f;

    cur = app->head_transaksi;
    while (cur != NULL) {
        if (cur->data.id_tanaman == id_tanaman) total += cur->data.jumlah;
        cur = cur->next;
    }
    return total;
}

float hitungTotalPenjualanTanaman(SistemFarmCare *app, int id_tanaman)
{
    float total = 0.0f;
    const NodeTransaksi *cur;

    if (app == NULL) return 0.0f;

    cur = app->head_transaksi;
    while (cur != NULL) {
        if (cur->data.id_tanaman == id_tanaman) total += cur->data.total_penjualan;
        cur = cur->next;
    }
    return total;
}

/* Total BIAYA distribusi untuk satu tanaman (untuk perhitungan keuntungan) */
float hitungTotalDistribusiTanaman(SistemFarmCare *app, int id_tanaman)
{
    float total = 0.0f;
    const NodeDistribusi *cur;

    if (app == NULL) return 0.0f;

    cur = app->head_distribusi;
    while (cur != NULL) {
        if (cur->data.id_tanaman == id_tanaman) total += cur->data.biaya_distribusi;
        cur = cur->next;
    }
    return total;
}

/* =========================================================
 * MENU 8: DISTRIBUSI
 * ========================================================= */

void menuDistribusi(SistemFarmCare *app)
{
    int pilihan;
    if (app == NULL) return;

    do {
        printf("\n=== DISTRIBUSI ===\n");
        printf("1. Catat distribusi\n");
        printf("2. Tampilkan daftar distribusi\n");
        printf("3. Ubah status distribusi\n");
        printf("0. Kembali\n");
        pilihan = inputInt("Pilih menu: ", 0, 3);

        switch (pilihan) {
            case 1: catatDistribusi(app);          break;
            case 2: tampilkanDaftarDistribusi(app); break;
            case 3: ubahStatusDistribusi(app);     break;
            default: break;
        }
    } while (pilihan != 0);
}

void catatDistribusi(SistemFarmCare *app)
{
    NodeDistribusi *baru;
    NodeDistribusi *cur;
    NodeTransaksi *transaksi = NULL;
    Tanaman *tanaman = NULL;
    int id_transaksi;
    int id_tanaman;
    float jumlah;
    float biaya;
    char tujuan[50];
    char penerima[50];
    char tanggal[UKURAN_TANGGAL];

    if (app == NULL) return;

    printf("\nDistribusi terkait transaksi penjualan? (stok TIDAK dipotong lagi)\n");
    printf("Isi 0 jika distribusi tidak terkait penjualan (stok akan dipotong).\n");
    id_transaksi = inputInt("ID transaksi (0 = tanpa transaksi): ", 0, MAKS_ID);

    if (id_transaksi > 0) {
        /* --- Jalur A: terhubung ke transaksi, stok sudah dipotong saat penjualan --- */
        transaksi = cariTransaksiByID(app, id_transaksi);
        if (transaksi == NULL) {
            printf("Transaksi ID %d tidak ditemukan.\n", id_transaksi);
            return;
        }
        if (cekTransaksiSudahDidistribusi(app, id_transaksi)) {
            printf("Transaksi ID %d sudah pernah didistribusikan.\n", id_transaksi);
            return;
        }
        id_tanaman = transaksi->data.id_tanaman;
        printf("Transaksi ditemukan: pembeli %s, jumlah %.2f\n",
               transaksi->data.nama_pembeli, transaksi->data.jumlah);
        jumlah = inputFloat("Jumlah dikirim: ", 0.01f, transaksi->data.jumlah);
    } else {
        /* --- Jalur B: distribusi mandiri, stok dipotong di sini --- */
        tanaman = pilihTanaman(app);
        if (tanaman == NULL) return;
        if (tanaman->stok <= 0.0f) {
            printf("Stok %s kosong. Distribusi ditolak.\n", tanaman->nama);
            return;
        }
        id_tanaman = tanaman->id;
        printf("Stok tersedia: %.2f %s\n", tanaman->stok, tanaman->satuan);
        jumlah = inputFloat("Jumlah dikirim: ", 0.01f, tanaman->stok);
        if (jumlah > tanaman->stok) {
            printf("Distribusi ditolak: jumlah melebihi stok.\n");
            return;
        }
    }

    inputTeksWajib("Tujuan pengiriman: ", tujuan, sizeof(tujuan));
    inputTeksWajib("Nama penerima: ", penerima, sizeof(penerima));
    inputTanggal("Tanggal distribusi (DD-MM-YYYY): ", tanggal, sizeof(tanggal));
    biaya = inputFloat("Biaya distribusi (Rp): ", 0.0f, MAKS_NILAI);

    baru = (NodeDistribusi *)malloc(sizeof(NodeDistribusi));
    if (baru == NULL) {
        printf("Gagal mengalokasikan memori.\n");
        return;
    }
    memset(baru, 0, sizeof(NodeDistribusi));

    baru->data.id_distribusi = generateIdDistribusi(app);
    baru->data.id_transaksi = id_transaksi;
    baru->data.id_tanaman = id_tanaman;
    snprintf(baru->data.tujuan, sizeof(baru->data.tujuan), "%s", tujuan);
    snprintf(baru->data.penerima, sizeof(baru->data.penerima), "%s", penerima);
    snprintf(baru->data.tanggal, sizeof(baru->data.tanggal), "%s", tanggal);
    baru->data.jumlah = jumlah;
    baru->data.biaya_distribusi = biaya;
    snprintf(baru->data.status, sizeof(baru->data.status), "%s", STATUS_DIPROSES);
    baru->next = NULL;

    /* Potong stok HANYA untuk distribusi mandiri (tidak terkait transaksi) */
    if (id_transaksi == 0 && tanaman != NULL) {
        tanaman->stok -= jumlah;
    }

    if (app->head_distribusi == NULL) {
        app->head_distribusi = baru;
    } else {
        cur = app->head_distribusi;
        while (cur->next != NULL) cur = cur->next;
        cur->next = baru;
    }

    printf("Distribusi berhasil dicatat (ID %d, status: %s).\n",
           baru->data.id_distribusi, baru->data.status);
    if (id_transaksi > 0) {
        printf("Stok tidak dipotong lagi karena sudah dipotong saat penjualan.\n");
    }
}

void tampilkanDaftarDistribusi(SistemFarmCare *app)
{
    const NodeDistribusi *cur;
    char biaya[UKURAN_RUPIAH];

    if (app == NULL) return;

    if (app->head_distribusi == NULL) {
        printf("Belum ada data distribusi.\n");
        return;
    }

    printf("\n%-4s %-7s %-8s %-16s %-16s %-11s %-8s %-14s %-9s\n",
           "ID", "Trans.", "Tanaman", "Tujuan", "Penerima",
           "Tanggal", "Jumlah", "Biaya", "Status");
    printf("--------------------------------------------------------------------------------------------------------\n");

    cur = app->head_distribusi;
    while (cur != NULL) {
        formatRupiah(cur->data.biaya_distribusi, biaya, sizeof(biaya));
        printf("%-4d %-7d %-8d %-16s %-16s %-11s %-8.2f %-14s %-9s\n",
               cur->data.id_distribusi, cur->data.id_transaksi,
               cur->data.id_tanaman, cur->data.tujuan, cur->data.penerima,
               cur->data.tanggal, cur->data.jumlah, biaya, cur->data.status);
        cur = cur->next;
    }
}

void ubahStatusDistribusi(SistemFarmCare *app)
{
    NodeDistribusi *cur;
    int id;
    int urutan_sekarang;
    int urutan_baru;

    if (app == NULL) return;

    if (app->head_distribusi == NULL) {
        printf("Belum ada data distribusi.\n");
        return;
    }

    tampilkanDaftarDistribusi(app);
    id = inputInt("Masukkan ID distribusi: ", 1, MAKS_ID);

    cur = app->head_distribusi;
    while (cur != NULL && cur->data.id_distribusi != id) {
        cur = cur->next;
    }
    if (cur == NULL) {
        printf("Distribusi ID %d tidak ditemukan.\n", id);
        return;
    }

    urutan_sekarang = urutanStatus(cur->data.status);
    if (urutan_sekarang == 3) {
        printf("Distribusi sudah Selesai dan tidak dapat diubah lagi.\n");
        return;
    }

    printf("Status saat ini: %s\n", cur->data.status);
    printf("1. %s\n2. %s\n3. %s\n", STATUS_DIPROSES, STATUS_DIKIRIM, STATUS_SELESAI);
    urutan_baru = inputInt("Pilih status baru: ", 1, 3);

    /* Status hanya boleh maju: Diproses -> Dikirim -> Selesai */
    if (urutan_baru <= urutan_sekarang) {
        printf("Status baru harus lebih lanjut dari status saat ini.\n");
        return;
    }

    switch (urutan_baru) {
        case 2:
            snprintf(cur->data.status, sizeof(cur->data.status), "%s", STATUS_DIKIRIM);
            break;
        case 3:
            snprintf(cur->data.status, sizeof(cur->data.status), "%s", STATUS_SELESAI);
            break;
        default:
            break;
    }
    printf("Status distribusi ID %d diubah menjadi %s.\n", id, cur->data.status);
}