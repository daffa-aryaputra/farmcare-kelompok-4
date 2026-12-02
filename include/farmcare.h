<<<<<<< HEAD
/* ===== STUB UJI LOKAL — BUKAN farmcare.h FINAL TIM =====
 * Bagian bertanda [PDF] disalin dari Bagian 7 PDF tugas.
 * Bagian bertanda [ASUMSI] harus dicocokkan dengan farmcare.h tim. */
#ifndef FARMCARE_H
#define FARMCARE_H
=======
/*
 * farmcare.h - Kontrak bersama program FarmCare (draf v1, menunggu persetujuan tim)
 * Bahasa C (C99/C11). Jangan mendefinisikan ulang tipe di file .c.
 */
#ifndef FARMCARE_H
#define FARMCARE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

/* ===================== KONSTANTA ===================== */

/* Ukuran array karakter, sudah termasuk '\0' */
#define MAX_NAMA        50
#define MAX_KATEGORI    30
#define MAX_SATUAN      15
#define MAX_KETERANGAN  100
#define MAX_TANGGAL     11   /* DD-MM-YYYY */
#define MAX_PERIODE     16   /* kode periode panen, contoh: 2026-1 */
#define MAX_KUALITAS    20
#define MAX_DESKRIPSI   100
#define MAX_BARIS       512  /* satu baris input atau file */

#define JUMLAH_BULAN        12  /* indeks 0 = Januari ... 11 = Desember */
#define JUMLAH_JENIS_BIAYA  6   /* indeks = nilai enum JenisBiaya */

#define SATUAN_UTAMA    "kg"
#define EPSILON         0.000001
#define MAX_ANGKA       1000000000000.0  /* batas atas input angka */
#define PEMISAH_FILE    '|'

#define FILE_TANAMAN     "data/tanaman.txt"
#define FILE_PANEN       "data/panen.txt"
#define FILE_BIAYA       "data/biaya.txt"
#define FILE_PENJUALAN   "data/penjualan.txt"
#define FILE_DISTRIBUSI  "data/distribusi.txt"
#define FILE_MUTASI      "data/mutasi.txt"
#define FILE_PENGATURAN  "data/pengaturan.txt"

/* ===================== ENUM ===================== */

typedef enum {
    STATUS_OK = 0,
    STATUS_INPUT_TIDAK_VALID,
    STATUS_TIDAK_DITEMUKAN,
    STATUS_DUPLIKAT,
    STATUS_STOK_KURANG,
    STATUS_MASIH_DIPAKAI,
    STATUS_MEMORI_PENUH,
    STATUS_GAGAL_FILE,
    STATUS_DATA_RUSAK,
    STATUS_TIDAK_DIDUKUNG,
    STATUS_KOSONG,
    STATUS_INPUT_BERAKHIR
} StatusOperasi;

/* Kategori biaya */
typedef enum {
    BIAYA_BIBIT = 0,
    BIAYA_PUPUK,
    BIAYA_PESTISIDA,
    BIAYA_TENAGA_KERJA,
    BIAYA_SEWA_ALAT,
    BIAYA_LAINNYA
} JenisBiaya;

/* Tag union: menentukan anggota NilaiBiaya yang aktif */
typedef enum {
    NILAI_RUPIAH = 0,   /* nilai.biayaRupiah */
    NILAI_HARI_KERJA,   /* nilai.tenagaKerja */
    NILAI_BARANG        /* nilai.barang      */
} TipeNilaiBiaya;

typedef enum {
    DISTRIBUSI_DIKEMAS = 0,
    DISTRIBUSI_DIKIRIM,
    DISTRIBUSI_DITERIMA,
    DISTRIBUSI_DIBATALKAN
} StatusDistribusi;

typedef enum {
    MUTASI_PANEN = 0,
    MUTASI_PENJUALAN,
    MUTASI_BATAL_PANEN,
    MUTASI_BATAL_PENJUALAN
} JenisMutasi;

/* Hanya tindakan berikut yang didukung undo */
typedef enum {
    AKSI_TAMBAH_PANEN = 0,
    AKSI_UBAH_HARGA,
    AKSI_TAMBAH_PENJUALAN
} JenisAksi;

typedef enum {
    HASIL_RUGI = 0,
    HASIL_IMPAS,
    HASIL_UNTUNG
} StatusKeuntungan;

/* ===================== UNION ===================== */

typedef struct {
    int jumlahHari;
    double upahPerHari;
} UpahHarian;

typedef struct {
    double jumlahBarang;
    double hargaPerBarang;
} PemakaianBarang;

/* Baca hanya anggota yang sesuai dengan DataBiaya.tipeNilai */
typedef union {
    double biayaRupiah;
    UpahHarian tenagaKerja;
    PemakaianBarang barang;
} NilaiBiaya;

/* ===================== STRUCT ENTITAS ===================== */

typedef struct {
    int idTanaman;                    /* > 0, unik, diisi pengguna */
    char nama[MAX_NAMA];
    char kategori[MAX_KATEGORI];
    char satuan[MAX_SATUAN];
    char keterangan[MAX_KETERANGAN];  /* boleh kosong */
    double hargaJual;                 /* rupiah per satuan, 0 = belum diatur */
    double stok;                      /* hanya diubah oleh ubahStok() */
    double stokMinimum;
} Tanaman;

typedef struct {
    int idPanen;
    int idTanaman;
    char periode[MAX_PERIODE];
    char tanggal[MAX_TANGGAL];
    double jumlahPanen;
    char kualitas[MAX_KUALITAS];      /* boleh kosong */
    char lokasi[MAX_NAMA];            /* boleh kosong */
} DataPanen;

typedef struct {
    int idBiaya;
    int idTanaman;
    char periode[MAX_PERIODE];
    char tanggal[MAX_TANGGAL];
    JenisBiaya jenis;
    TipeNilaiBiaya tipeNilai;
    NilaiBiaya nilai;
    char keterangan[MAX_KETERANGAN];  /* boleh kosong */
} DataBiaya;

typedef struct {
    int idTransaksi;
    int idTanaman;
    char periode[MAX_PERIODE];        /* periode panen asal produk */
    char namaPembeli[MAX_NAMA];
    char tanggal[MAX_TANGGAL];
    double jumlah;
    double hargaSatuan;               /* salinan harga saat transaksi */
    double totalPenjualan;
} TransaksiPenjualan;

typedef struct {
    int idDistribusi;
    int idTransaksi;                  /* wajib merujuk penjualan */
    char tujuan[MAX_KETERANGAN];
    char penerima[MAX_NAMA];
    char tanggal[MAX_TANGGAL];
    double jumlah;
    double biayaDistribusi;
    StatusDistribusi status;
} Distribusi;

typedef struct {
    int idMutasi;
    int idTanaman;
    JenisMutasi jenis;
    int idReferensi;                  /* idPanen atau idTransaksi */
    char tanggal[MAX_TANGGAL];        /* tanggal data rujukan */
    double perubahan;                 /* positif = masuk, negatif = keluar */
    double stokSesudah;
} MutasiStok;

/* ===================== LINKED LIST ===================== */

typedef struct NodeTanaman {
    Tanaman data;
    struct NodeTanaman *next;
} NodeTanaman;

typedef struct NodePanen {
    DataPanen data;
    struct NodePanen *next;
} NodePanen;

typedef struct NodeBiaya {
    DataBiaya data;
    struct NodeBiaya *next;
} NodeBiaya;

typedef struct NodePenjualan {
    TransaksiPenjualan data;
    struct NodePenjualan *next;
} NodePenjualan;

typedef struct NodeDistribusi {
    Distribusi data;
    struct NodeDistribusi *next;
} NodeDistribusi;

typedef struct NodeMutasi {
    MutasiStok data;
    struct NodeMutasi *next;
} NodeMutasi;

/* ===================== STACK RIWAYAT ===================== */

typedef struct NodeRiwayat {
    JenisAksi jenisAksi;
    int idTanaman;
    int idData;                       /* idPanen/idTransaksi, 0 untuk harga */
    double hargaLama;                 /* hanya untuk AKSI_UBAH_HARGA */
    char deskripsi[MAX_DESKRIPSI];
    struct NodeRiwayat *next;
} NodeRiwayat;

typedef struct {
    NodeRiwayat *top;
    int jumlah;
} Riwayat;

/* ===================== WADAH DATA ===================== */

typedef struct {
    NodeTanaman *daftarTanaman;
    NodePanen *daftarPanen;
    NodeBiaya *daftarBiaya;
    NodePenjualan *daftarPenjualan;
    NodeDistribusi *daftarDistribusi;
    NodeMutasi *daftarMutasi;
    int idPanenBerikutnya;
    int idBiayaBerikutnya;
    int idTransaksiBerikutnya;
    int idDistribusiBerikutnya;
    int idMutasiBerikutnya;
    int adaPerubahan;                 /* 1 = ada data belum disimpan */
} FarmData;

/* ===================== STRUCT LAPORAN ===================== */

typedef struct {
    int idTanaman;                    /* 0 = semua */
    char tanggalAwal[MAX_TANGGAL];    /* "" = tanpa batas */
    char tanggalAkhir[MAX_TANGGAL];   /* "" = tanpa batas */
} FilterLaporan;

typedef struct {
    double pendapatan;
    double biayaProduksi;             /* yang dialokasikan */
    double biayaDistribusi;
    double keuntungan;
    StatusKeuntungan status;
} RingkasanKeuntungan;

/* ============================================================
 * PROTOTYPE
 * Parameter idTanaman = 0 berarti semua tanaman, dan periode = NULL
 * berarti semua periode, hanya pada fungsi hitung/rekap.
 * ============================================================ */

/* === MODUL: utilitas.c === */
/* Mengosongkan FarmData dan mengisi ID awal dengan 1 */
void inisialisasiData(FarmData *data);
/* Membebaskan semua linked list di dalam FarmData */
void bebaskanData(FarmData *data);
/* Membaca bilangan bulat dalam rentang, mengulang jika salah */
StatusOperasi bacaInt(const char *prompt, int minimum, int maksimum, int *hasil);
/* Membaca bilangan desimal dalam rentang, menolak nan dan inf */
StatusOperasi bacaDouble(const char *prompt, double minimum, double maksimum, double *hasil);
/* Membaca teks tanpa karakter pemisah file */
StatusOperasi bacaTeks(const char *prompt, char *tujuan, size_t ukuran, int bolehKosong);
/* Membaca tanggal DD-MM-YYYY yang valid */
StatusOperasi bacaTanggal(const char *prompt, char tujuan[MAX_TANGGAL]);
/* Memeriksa panjang dan karakter teks, 1 jika valid */
int teksValid(const char *teks, size_t ukuran, int bolehKosong);
/* Memeriksa format dan keberadaan tanggal, 1 jika valid */
int tanggalValid(const char *tanggal);
/* Mengubah tanggal valid menjadi YYYYMMDD untuk perbandingan */
int tanggalKeAngka(const char *tanggal);
/* Mengembalikan pesan untuk suatu kode status */
const char *pesanStatus(StatusOperasi status);

/* === MODUL: tanaman.c === */
/* Submenu kelola tanaman */
void menuTanaman(FarmData *data, Riwayat *riwayat);
/* Memvalidasi lalu menambah tanaman baru dengan stok 0 (F01) */
StatusOperasi tambahTanaman(FarmData *data, const Tanaman *tanaman);
/* Menambah node apa adanya, dipakai tambahTanaman dan muatData */
StatusOperasi sisipkanTanaman(FarmData *data, const Tanaman *tanaman);
/* Mencari tanaman, NULL jika tidak ada */
Tanaman *cariTanaman(const FarmData *data, int idTanaman);
/* Menampilkan seluruh tanaman (F02) */
void tampilkanDaftarTanaman(const FarmData *data);
/* Mengubah info dasar dan stok minimum, bukan ID, stok, atau harga (F03) */
StatusOperasi ubahTanaman(FarmData *data, int idTanaman, const Tanaman *dataBaru);
/* Memeriksa apakah tanaman dirujuk panen, biaya, penjualan, atau mutasi */
int punyaRelasiTanaman(const FarmData *data, int idTanaman);
/* Menghapus tanaman yang tidak punya relasi (F03) */
StatusOperasi hapusTanaman(FarmData *data, int idTanaman);
/* Membebaskan linked list tanaman */
void bebaskanDaftarTanaman(FarmData *data);

/* === MODUL: panen.c === */
/* Submenu pencatatan panen */
void menuPanen(FarmData *data, Riwayat *riwayat);
/* Mencatat panen, mengisi idPanen, dan menambah stok (F04, F05) */
StatusOperasi catatPanen(FarmData *data, DataPanen *panen);
/* Menambah node apa adanya tanpa mengubah stok */
StatusOperasi sisipkanPanen(FarmData *data, const DataPanen *panen);
/* Mencari data panen, NULL jika tidak ada */
DataPanen *cariPanen(const FarmData *data, int idPanen);
/* Menghapus panen dan mengurangi stok, dipakai undo */
StatusOperasi batalkanPanen(FarmData *data, int idPanen);
/* Menampilkan riwayat panen */
void tampilkanRiwayatPanen(const FarmData *data);
/* Menjumlahkan panen per tanaman dan periode */
double hitungTotalPanen(const FarmData *data, int idTanaman, const char *periode);
/* Mengisi array rekap panen 12 bulan pada satu tahun */
void hitungRekapPanenBulanan(const FarmData *data, int idTanaman, int tahun,
                             double rekap[JUMLAH_BULAN]);
/* Membebaskan linked list panen */
void bebaskanDaftarPanen(FarmData *data);

/* === MODUL: persediaan.c === */
/* Submenu persediaan */
void menuPersediaan(const FarmData *data);
/* Satu-satunya pengubah stok, sekaligus mencatat mutasi (F05, F13) */
StatusOperasi ubahStok(FarmData *data, int idTanaman, double perubahan,
                       JenisMutasi jenis, int idReferensi, const char *tanggal);
/* Menghitung sisa stok satu periode: panen dikurangi penjualan */
double hitungStokPeriode(const FarmData *data, int idTanaman, const char *periode);
/* Menolak jumlah yang melebihi stok total atau stok periode (F10) */
StatusOperasi validasiStok(const FarmData *data, int idTanaman,
                           const char *periode, double jumlah);
/* Menambah node mutasi apa adanya */
StatusOperasi sisipkanMutasi(FarmData *data, const MutasiStok *mutasi);
/* Menampilkan stok semua komoditas (F05) */
void tampilkanStok(const FarmData *data);
/* Menampilkan stok satu komoditas beserta rincian per periode */
void tampilkanStokTanaman(const FarmData *data, int idTanaman);
/* Menampilkan komoditas dengan stok di bawah atau sama dengan minimum */
void tampilkanStokMinimum(const FarmData *data);
/* Menampilkan riwayat perubahan stok */
void tampilkanMutasiStok(const FarmData *data);
/* Membebaskan linked list mutasi */
void bebaskanDaftarMutasi(FarmData *data);

/* === MODUL: biaya.c === */
/* Submenu biaya produksi */
void menuBiaya(FarmData *data);
/* Memvalidasi biaya, mengisi idBiaya, dan menyimpannya (F06) */
StatusOperasi tambahBiaya(FarmData *data, DataBiaya *biaya);
/* Menambah node apa adanya */
StatusOperasi sisipkanBiaya(FarmData *data, const DataBiaya *biaya);
/* Menghitung rupiah satu biaya sesuai tag union */
double hitungNilaiBiaya(const DataBiaya *biaya);
/* Menjumlahkan biaya per tanaman dan periode (F07) */
double hitungTotalBiaya(const FarmData *data, int idTanaman, const char *periode);
/* Mengisi array total biaya per jenis */
void hitungRekapBiaya(const FarmData *data, int idTanaman, const char *periode,
                      double rekap[JUMLAH_JENIS_BIAYA]);
/* Menghitung biaya produksi yang dialokasikan ke satu transaksi (F14) */
double hitungBiayaDialokasikan(const FarmData *data, const TransaksiPenjualan *transaksi);
/* Menampilkan rincian biaya */
void tampilkanDaftarBiaya(const FarmData *data);
/* Membebaskan linked list biaya */
void bebaskanDaftarBiaya(FarmData *data);

/* === MODUL: penjualan.c === */
/* Submenu harga jual */
void menuHargaJual(FarmData *data, Riwayat *riwayat);
/* Menambah atau memperbarui harga jual (F08) */
StatusOperasi tetapkanHargaJual(FarmData *data, int idTanaman, double hargaJual);
/* Menampilkan harga jual semua komoditas */
void tampilkanDaftarHarga(const FarmData *data);
/* Submenu penjualan */
void menuPenjualan(FarmData *data, Riwayat *riwayat);
/* Menghitung jumlah dikali harga satuan (F11) */
double hitungNilaiPenjualan(double jumlah, double hargaSatuan);
/* Validasi stok, ambil harga berlaku, catat, potong stok (F09, F10, F13) */
StatusOperasi catatPenjualan(FarmData *data, TransaksiPenjualan *transaksi);
/* Menambah node apa adanya tanpa mengubah stok */
StatusOperasi sisipkanPenjualan(FarmData *data, const TransaksiPenjualan *transaksi);
/* Mencari transaksi, NULL jika tidak ada */
TransaksiPenjualan *cariPenjualan(const FarmData *data, int idTransaksi);
/* Menghapus transaksi tanpa distribusi dan mengembalikan stok, dipakai undo */
StatusOperasi batalkanPenjualan(FarmData *data, int idTransaksi);
/* Menampilkan daftar transaksi */
void tampilkanDaftarPenjualan(const FarmData *data);
/* Membebaskan linked list penjualan */
void bebaskanDaftarPenjualan(FarmData *data);

/* === MODUL: distribusi.c === */
/* Submenu distribusi */
void menuDistribusi(FarmData *data);
/* Mencatat pengiriman atas suatu transaksi tanpa memotong stok (F12) */
StatusOperasi catatDistribusi(FarmData *data, Distribusi *distribusi);
/* Menambah node apa adanya */
StatusOperasi sisipkanDistribusi(FarmData *data, const Distribusi *distribusi);
/* Mencari distribusi, NULL jika tidak ada */
Distribusi *cariDistribusi(const FarmData *data, int idDistribusi);
/* Mengubah status sesuai alur yang diizinkan */
StatusOperasi ubahStatusDistribusi(FarmData *data, int idDistribusi,
                                   StatusDistribusi statusBaru);
/* Menjumlahkan produk terkirim atau dikemas, kecuali yang dibatalkan */
double hitungJumlahTerdistribusi(const FarmData *data, int idTransaksi);
/* Menjumlahkan biaya kirim satu transaksi, 0 = semua, kecuali yang batal */
double hitungBiayaDistribusi(const FarmData *data, int idTransaksi);
/* Menampilkan daftar distribusi dan statusnya */
void tampilkanDaftarDistribusi(const FarmData *data);
/* Membebaskan linked list distribusi */
void bebaskanDaftarDistribusi(FarmData *data);

/* === MODUL: laporan.c === */
/* Menampilkan ringkasan dashboard */
void tampilkanDashboard(const FarmData *data);
/* Submenu laporan */
void menuLaporan(const FarmData *data);
/* Laporan panen sesuai filter */
void tampilkanLaporanPanen(const FarmData *data, const FilterLaporan *filter);
/* Laporan stok, memakai idTanaman pada filter */
void tampilkanLaporanStok(const FarmData *data, const FilterLaporan *filter);
/* Laporan penjualan sesuai filter */
void tampilkanLaporanPenjualan(const FarmData *data, const FilterLaporan *filter);
/* Laporan distribusi sesuai filter */
void tampilkanLaporanDistribusi(const FarmData *data, const FilterLaporan *filter);
/* Menghitung estimasi keuntungan sesuai filter (F14) */
StatusOperasi hitungKeuntungan(const FarmData *data, const FilterLaporan *filter,
                               RingkasanKeuntungan *hasil);
/* Menampilkan keuntungan dan klasifikasi untung, impas, rugi */
void tampilkanLaporanKeuntungan(const FarmData *data, const FilterLaporan *filter);

/* === MODUL: riwayat.c === */
/* Mengosongkan stack baru, bukan untuk stack yang masih berisi */
void inisialisasiRiwayat(Riwayat *riwayat);
/* Menyalin aksi ke puncak stack, field next sumber diabaikan */
StatusOperasi pushRiwayat(Riwayat *riwayat, const NodeRiwayat *aksi);
/* Menyalin puncak ke hasil (boleh NULL) lalu membebaskan node */
StatusOperasi popRiwayat(Riwayat *riwayat, NodeRiwayat *hasil);
/* Menampilkan riwayat dari yang terbaru */
void tampilkanRiwayat(const Riwayat *riwayat);
/* Membatalkan aksi teratas, pop hanya jika berhasil */
StatusOperasi undoAksiTerakhir(FarmData *data, Riwayat *riwayat);
/* Membuang semua entri milik tanaman yang sudah dihapus */
void hapusRiwayatTanaman(Riwayat *riwayat, int idTanaman);
/* Membebaskan seluruh stack */
void bebaskanRiwayat(Riwayat *riwayat);
/* Submenu riwayat dan undo */
void menuRiwayat(FarmData *data, Riwayat *riwayat);

/* === MODUL: file.c === */
/* Menyimpan seluruh data melalui file sementara (F15) */
StatusOperasi simpanData(FarmData *data);
/* Memuat dan memvalidasi, data lama tidak berubah jika gagal (F15).
 * STATUS_KOSONG jika belum ada satu pun file. */
StatusOperasi muatData(FarmData *data);

#endif /* FARMCARE_H */
>>>>>>> 15a1c16db763bf9520498a8d50e9b4fd0f486cc6

/* [PDF] */
typedef enum { BIAYA_BIBIT, BIAYA_PUPUK, BIAYA_TENAGA_KERJA, BIAYA_LAINNYA } JenisBiaya;
typedef union { float biaya_rupiah; int jumlah_hari_kerja; float jumlah_barang; } NilaiBiaya;
typedef struct { int id; char nama[50]; char kategori[30]; char satuan[15]; float harga_jual; float stok; } Tanaman;
typedef struct { int id_transaksi; int id_tanaman; char nama_pembeli[50]; char tanggal[11];
                 float jumlah; float harga_satuan; float total_penjualan; } TransaksiPenjualan;
typedef struct NodeTanaman { Tanaman data; struct NodeTanaman *next; } NodeTanaman;

/* [ASUMSI] tag kedua untuk union: jenis biaya saja tidak cukup menentukan anggota aktif */
typedef enum { NILAI_RUPIAH, NILAI_HARI_KERJA, NILAI_JUMLAH_BARANG } TipeNilaiBiaya;
/* [ASUMSI] record biaya */
typedef struct {
    int id_biaya; int id_tanaman; char periode[8]; /* MM-YYYY */
    JenisBiaya jenis; TipeNilaiBiaya tipe_nilai; NilaiBiaya nilai;
    float tarif_satuan; /* Rp/hari kerja atau Rp/unit barang; 0 jika NILAI_RUPIAH */
    char keterangan[50];
} CatatanBiaya;
typedef struct NodeBiaya { CatatanBiaya data; struct NodeBiaya *next; } NodeBiaya;
typedef struct NodeTransaksi { TransaksiPenjualan data; struct NodeTransaksi *next; } NodeTransaksi;

/* [ASUMSI] milik modul lain */
NodeTanaman *cariTanaman(NodeTanaman *head, int id);
int kurangiStok(NodeTanaman *head, int id_tanaman, float jumlah); /* 1=berhasil, 0=gagal; SUDAH mengurangi stok */

/* Milik kita (biaya.c) */
int  hitungRupiahBiaya(const CatatanBiaya *b, double *hasil);
double hitungTotalBiaya(const NodeBiaya *head, int id_tanaman, const char *periode);
void tambahBiaya(NodeBiaya **head, NodeTanaman *tanaman);
void tampilkanRincianBiaya(const NodeBiaya *head, int id_tanaman, const char *periode);
void tampilkanRekapBiaya(const NodeBiaya *head, const NodeTanaman *tanaman);
void bebaskanDaftarBiaya(NodeBiaya **head);
/* Milik kita (penjualan.c) */
double hitungTotalPenjualan(float jumlah, float harga_satuan);
void tampilkanHargaJual(const NodeTanaman *tanaman);
void aturHargaJual(NodeTanaman *tanaman);
int  catatPenjualan(NodeTanaman *tanaman, NodeTransaksi **head);
void tampilkanRiwayatTransaksi(const NodeTransaksi *head);
void bebaskanDaftarTransaksi(NodeTransaksi **head);
#endif